/* GTK - The GIMP Toolkit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

/*
 * Modified by the GTK+ Team and others 1997-2001.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

/**
 * SitButton:
 *
 * Calls a callback function when the button is clicked.
 *
 * <picture>
 *   <source srcset="button-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitButton" src="button.png">
 * </picture>
 *
 * The `SitButton` widget can hold any valid child widget. That is, it can hold
 * almost any other standard `SitWidget`. The most commonly used child is the
 * `SitLabel`.
 *
 * # Shortcuts and Gestures
 *
 * The following signals have default keybindings:
 *
 * - [signal@Sit.Button::activate]
 *
 * # CSS nodes
 *
 * `SitButton` has a single CSS node with name button. The node will get the
 * style classes .image-button or .text-button, if the content is just an
 * image or label, respectively. It may also receive the .flat style class.
 * When activating a button via the keyboard, the button will temporarily
 * gain the .keyboard-activating style class.
 *
 * Other style classes that are commonly used with `SitButton` include
 * .suggested-action and .destructive-action. In special cases, buttons
 * can be made round by adding the .circular style class.
 *
 * Button-like widgets like [class@Sit.ToggleButton], [class@Sit.MenuButton],
 * [class@Sit.VolumeButton], [class@Sit.LockButton], [class@Sit.ColorButton]
 * or [class@Sit.FontButton] use style classes such as .toggle, .popup, .scale,
 * .lock, .color on the button node to differentiate themselves from a plain
 * `SitButton`.
 *
 * # Accessibility
 *
 * `SitButton` uses the [enum@Sit.AccessibleRole.button] role.
 */

#include "config.h"

#include "sitbuttonprivate.h"

#include "sitactionhelperprivate.h"
#include "sitbuildable.h"
#include "sitgestureclick.h"
#include "siteventcontrollerkey.h"
#include "sitbinlayout.h"
#include "sitimage.h"
#include "sitlabel.h"
#include "sitmarshalers.h"
#include "sitprivate.h"
#include "sittypebuiltins.h"
#include "sitwidgetprivate.h"
#include "sitshortcuttrigger.h"
#include "sitbuilderprivate.h"

#include <string.h>

/* Time out before giving up on getting a key release when animating
 * the close button.
 */
#define ACTIVATE_TIMEOUT 250

struct _SitButtonPrivate
{
  SitWidget             *child;

  SitActionHelper       *action_helper;

  SitGesture            *gesture;

  guint                  activate_timeout;

  guint          button_down           : 1;
  guint          use_underline         : 1;
  guint          child_type            : 2;
  guint          can_shrink            : 1;
};

enum {
  CLICKED,
  ACTIVATE,
  LAST_SIGNAL
};

enum {
  PROP_0,
  PROP_LABEL,
  PROP_HAS_FRAME,
  PROP_USE_UNDERLINE,
  PROP_ICON_NAME,
  PROP_CHILD,
  PROP_CAN_SHRINK,

  /* actionable properties */
  PROP_ACTION_NAME,
  PROP_ACTION_TARGET,
  LAST_PROP = PROP_ACTION_NAME
};

enum {
  LABEL_CHILD,
  ICON_CHILD,
  WIDGET_CHILD
};


static void sit_button_dispose        (GObject            *object);
static void sit_button_set_property   (GObject            *object,
                                       guint               prop_id,
                                       const GValue       *value,
                                       GParamSpec         *pspec);
static void sit_button_get_property   (GObject            *object,
                                       guint               prop_id,
                                       GValue             *value,
                                       GParamSpec         *pspec);
static void sit_button_unrealize (SitWidget * widget);
static void sit_real_button_clicked (SitButton * button);
static void sit_real_button_activate  (SitButton          *button);
static void sit_button_finish_activate (SitButton         *button,
                                        gboolean           do_it);

static void sit_button_state_flags_changed (SitWidget     *widget,
                                            SitStateFlags  previous_state);
static void sit_button_do_release      (SitButton             *button,
                                        gboolean               emit_clicked);
static void sit_button_set_child_type (SitButton *button, guint child_type);

static void sit_button_buildable_iface_init      (SitBuildableIface *iface);
static void sit_button_actionable_iface_init     (SitActionableInterface *iface);

static GParamSpec *props[LAST_PROP] = { NULL, };
static guint button_signals[LAST_SIGNAL] = { 0 };

G_DEFINE_TYPE_WITH_CODE (SitButton, sit_button, SIT_TYPE_WIDGET,
                         G_ADD_PRIVATE (SitButton)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE, sit_button_buildable_iface_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_ACTIONABLE, sit_button_actionable_iface_init))

static void
sit_button_compute_expand (SitWidget *widget,
                           gboolean  *hexpand,
                           gboolean  *vexpand)
{
  SitButtonPrivate *priv = sit_button_get_instance_private (SIT_BUTTON (widget));

  if (priv->child)
    {
      *hexpand = sit_widget_compute_expand (priv->child, SIT_ORIENTATION_HORIZONTAL);
      *vexpand = sit_widget_compute_expand (priv->child, SIT_ORIENTATION_VERTICAL);
    }
  else
    {
      *hexpand = FALSE;
      *vexpand = FALSE;
    }
}

static SitSizeRequestMode
sit_button_get_request_mode (SitWidget *widget)
{
  SitButtonPrivate *priv = sit_button_get_instance_private (SIT_BUTTON (widget));

  if (priv->child)
    return sit_widget_get_request_mode (priv->child);
  else
    return SIT_SIZE_REQUEST_CONSTANT_SIZE;
}

static void
sit_button_class_init (SitButtonClass *klass)
{
  const guint activate_keyvals[] = { GDK_KEY_space, GDK_KEY_KP_Space, GDK_KEY_Return,
                                     GDK_KEY_ISO_Enter, GDK_KEY_KP_Enter };
  GObjectClass *gobject_class;
  SitWidgetClass *widget_class;
  SitShortcutAction *activate_action;

  gobject_class = G_OBJECT_CLASS (klass);
  widget_class = (SitWidgetClass*) klass;

  gobject_class->dispose      = sit_button_dispose;
  gobject_class->set_property = sit_button_set_property;
  gobject_class->get_property = sit_button_get_property;

  widget_class->unrealize = sit_button_unrealize;
  widget_class->state_flags_changed = sit_button_state_flags_changed;
  widget_class->compute_expand = sit_button_compute_expand;
  widget_class->get_request_mode = sit_button_get_request_mode;

  klass->clicked = NULL;
  klass->activate = sit_real_button_activate;

  /**
   * SitButton:label:
   *
   * Text of the label inside the button, if the button contains a label widget.
   */
  props[PROP_LABEL] =
    g_param_spec_string ("label", NULL, NULL,
                         NULL,
                         SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitButton:use-underline:
   *
   * If set, an underline in the text indicates that the following character is
   * to be used as mnemonic.
   */
  props[PROP_USE_UNDERLINE] =
    g_param_spec_boolean ("use-underline", NULL, NULL,
                          FALSE,
                          SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitButton:has-frame:
   *
   * Whether the button has a frame.
   */
  props[PROP_HAS_FRAME] =
    g_param_spec_boolean ("has-frame", NULL, NULL,
                          TRUE,
                          SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitButton:icon-name:
   *
   * The name of the icon used to automatically populate the button.
   */
  props[PROP_ICON_NAME] =
    g_param_spec_string ("icon-name", NULL, NULL,
                         NULL,
                         SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitButton:child:
   *
   * The child widget.
   */
  props[PROP_CHILD] =
    g_param_spec_object ("child", NULL, NULL,
                         SIT_TYPE_WIDGET,
                         SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitButton:can-shrink:
   *
   * Whether the size of the button can be made smaller than the natural
   * size of its contents.
   *
   * For text buttons, setting this property will allow ellipsizing the label.
   *
   * If the contents of a button are an icon or a custom widget, setting this
   * property has no effect.
   *
   * Since: 4.12
   */
  props[PROP_CAN_SHRINK] =
    g_param_spec_boolean ("can-shrink", NULL, NULL,
                          FALSE,
                          SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (gobject_class, LAST_PROP, props);

  g_object_class_override_property (gobject_class, PROP_ACTION_NAME, "action-name");
  g_object_class_override_property (gobject_class, PROP_ACTION_TARGET, "action-target");

  /**
   * SitButton::clicked:
   * @button: the object that received the signal
   *
   * Emitted when the button has been activated (pressed and released).
   */
  button_signals[CLICKED] =
    g_signal_new (I_("clicked"),
                  G_OBJECT_CLASS_TYPE (gobject_class),
                  G_SIGNAL_RUN_FIRST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitButtonClass, clicked),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  /**
   * SitButton::activate:
   * @widget: the object which received the signal.
   *
   * Emitted to animate press then release.
   *
   * This is an action signal. Applications should never connect
   * to this signal, but use the [signal@Sit.Button::clicked] signal.
   *
   * The default bindings for this signal are all forms of the
   * <kbd>␣</kbd> and <kbd>Enter</kbd> keys.
   */
  button_signals[ACTIVATE] =
    g_signal_new (I_("activate"),
                  G_OBJECT_CLASS_TYPE (gobject_class),
                  G_SIGNAL_RUN_FIRST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitButtonClass, activate),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  sit_widget_class_set_activate_signal (widget_class, button_signals[ACTIVATE]);

  activate_action = sit_signal_action_new ("activate");
  for (guint i = 0; i < G_N_ELEMENTS (activate_keyvals); i++)
    {
      SitShortcut *activate_shortcut = sit_shortcut_new (sit_keyval_trigger_new (activate_keyvals[i], 0),
                                                         g_object_ref (activate_action));

      sit_widget_class_add_shortcut (widget_class, activate_shortcut);
      g_object_unref (activate_shortcut);
    }
  g_object_unref (activate_action);

  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_BUTTON);
  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);
  sit_widget_class_set_css_name (widget_class, I_("button"));
}

static void
click_pressed_cb (SitGestureClick *gesture,
                  guint            n_press,
                  double           x,
                  double           y,
                  SitWidget       *widget)
{
  SitButton *button = SIT_BUTTON (widget);
  SitButtonPrivate *priv = sit_button_get_instance_private (button);

  if (sit_widget_get_focus_on_click (widget) && !sit_widget_has_focus (widget))
    sit_widget_grab_focus (widget);

  if (!priv->activate_timeout)
    priv->button_down = TRUE;
}

static void
click_released_cb (SitGestureClick *gesture,
                   guint            n_press,
                   double           x,
                   double           y,
                   SitWidget       *widget)
{
  SitButton *button = SIT_BUTTON (widget);

  sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_CLAIMED);
  sit_button_do_release (button,
                         sit_widget_is_sensitive (SIT_WIDGET (button)) &&
                         sit_widget_contains (widget, x, y));
}

static void
click_gesture_cancel_cb (SitGesture       *gesture,
                         GdkEventSequence *sequence,
                         SitButton        *button)
{
  SitButtonPrivate *priv = sit_button_get_instance_private (button);

  if (priv->activate_timeout)
    sit_button_finish_activate (button, FALSE);

  sit_button_do_release (button, FALSE);
}

static gboolean
key_controller_key_pressed_cb (SitEventControllerKey *controller,
                               guint                  keyval,
                               guint                  keycode,
                               guint                  modifiers,
                               SitButton             *button)
{
  SitButtonPrivate *priv = sit_button_get_instance_private (button);

  return priv->activate_timeout != 0;
}

static void
key_controller_key_released_cb (SitEventControllerKey *controller,
                                guint                  keyval,
                                guint                  keycode,
                                guint                  modifiers,
                                SitButton             *button)
{
  SitButtonPrivate *priv = sit_button_get_instance_private (button);

  if (priv->activate_timeout)
    sit_button_finish_activate (button, TRUE);
}

static inline void
add_or_remove_class (SitWidget  *widget,
                     gboolean    add,
                     const char *class)
{
  if (add)
    sit_widget_add_css_class (widget, class);
  else
    sit_widget_remove_css_class (widget, class);
}

static void
update_style_classes_from_child_type (SitButton *button,
                                      guint      child_type)
{
  add_or_remove_class (SIT_WIDGET (button), child_type == LABEL_CHILD, "text-button");
  add_or_remove_class (SIT_WIDGET (button), child_type == ICON_CHILD, "image-button");
}

static void
sit_button_set_child_type (SitButton *button,
                           guint      child_type)
{
  SitButtonPrivate *priv = sit_button_get_instance_private (button);

  if (priv->child_type == child_type)
    return;

  update_style_classes_from_child_type (button, child_type);

  if (child_type != LABEL_CHILD)
    g_object_notify_by_pspec (G_OBJECT (button), props[PROP_LABEL]);
  else if (child_type != ICON_CHILD)
    g_object_notify_by_pspec (G_OBJECT (button), props[PROP_ICON_NAME]);

  priv->child_type = child_type;
}

static void
sit_button_init (SitButton *button)
{
  SitButtonPrivate *priv = sit_button_get_instance_private (button);
  SitEventController *key_controller;

  sit_widget_set_focusable (SIT_WIDGET (button), TRUE);
  sit_widget_set_receives_default (SIT_WIDGET (button), TRUE);

  priv->button_down = FALSE;
  priv->use_underline = FALSE;
  priv->child_type = WIDGET_CHILD;

  priv->gesture = sit_gesture_click_new ();
  sit_gesture_single_set_touch_only (SIT_GESTURE_SINGLE (priv->gesture), FALSE);
  sit_gesture_single_set_button (SIT_GESTURE_SINGLE (priv->gesture), GDK_BUTTON_PRIMARY);
  g_signal_connect (priv->gesture, "pressed", G_CALLBACK (click_pressed_cb), button);
  g_signal_connect (priv->gesture, "released", G_CALLBACK (click_released_cb), button);
  g_signal_connect (priv->gesture, "cancel", G_CALLBACK (click_gesture_cancel_cb), button);
  sit_event_controller_set_propagation_phase (SIT_EVENT_CONTROLLER (priv->gesture), SIT_PHASE_CAPTURE);
  sit_widget_add_controller (SIT_WIDGET (button), SIT_EVENT_CONTROLLER (priv->gesture));

  key_controller = sit_event_controller_key_new ();
  g_signal_connect (key_controller, "key-pressed", G_CALLBACK (key_controller_key_pressed_cb), button);
  g_signal_connect (key_controller, "key-released", G_CALLBACK (key_controller_key_released_cb), button);
  sit_widget_add_controller (SIT_WIDGET (button), key_controller);
}

static void
sit_button_dispose (GObject *object)
{
  SitButton *button = SIT_BUTTON (object);
  SitButtonPrivate *priv = sit_button_get_instance_private (button);

  g_clear_pointer (&priv->child, sit_widget_unparent);
  g_clear_object (&priv->action_helper);

  G_OBJECT_CLASS (sit_button_parent_class)->dispose (object);
}

static void
sit_button_set_action_name (SitActionable *actionable,
                            const char    *action_name)
{
  SitButton *button = SIT_BUTTON (actionable);
  SitButtonPrivate *priv = sit_button_get_instance_private (button);

  if (!priv->action_helper)
    priv->action_helper = sit_action_helper_new (actionable);

  g_signal_handlers_disconnect_by_func (button, sit_real_button_clicked, NULL);
  if (action_name)
    g_signal_connect_after (button, "clicked", G_CALLBACK (sit_real_button_clicked), NULL);

  sit_action_helper_set_action_name (priv->action_helper, action_name);
}

static void
sit_button_set_action_target_value (SitActionable *actionable,
                                    GVariant      *action_target)
{
  SitButton *button = SIT_BUTTON (actionable);
  SitButtonPrivate *priv = sit_button_get_instance_private (button);

  if (!priv->action_helper)
    priv->action_helper = sit_action_helper_new (actionable);

  sit_action_helper_set_action_target_value (priv->action_helper, action_target);
}

static void
sit_button_set_property (GObject         *object,
                         guint            prop_id,
                         const GValue    *value,
                         GParamSpec      *pspec)
{
  SitButton *button = SIT_BUTTON (object);

  switch (prop_id)
    {
    case PROP_LABEL:
      sit_button_set_label (button, g_value_get_string (value));
      break;
    case PROP_HAS_FRAME:
      sit_button_set_has_frame (button, g_value_get_boolean (value));
      break;
    case PROP_USE_UNDERLINE:
      sit_button_set_use_underline (button, g_value_get_boolean (value));
      break;
    case PROP_ICON_NAME:
      sit_button_set_icon_name (button, g_value_get_string (value));
      break;
    case PROP_CHILD:
      sit_button_set_child (button, g_value_get_object (value));
      break;
    case PROP_CAN_SHRINK:
      sit_button_set_can_shrink (button, g_value_get_boolean (value));
      break;
    case PROP_ACTION_NAME:
      sit_button_set_action_name (SIT_ACTIONABLE (button), g_value_get_string (value));
      break;
    case PROP_ACTION_TARGET:
      sit_button_set_action_target_value (SIT_ACTIONABLE (button), g_value_get_variant (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_button_get_property (GObject         *object,
                         guint            prop_id,
                         GValue          *value,
                         GParamSpec      *pspec)
{
  SitButton *button = SIT_BUTTON (object);
  SitButtonPrivate *priv = sit_button_get_instance_private (button);

  switch (prop_id)
    {
    case PROP_LABEL:
      g_value_set_string (value, sit_button_get_label (button));
      break;
    case PROP_HAS_FRAME:
      g_value_set_boolean (value, sit_button_get_has_frame (button));
      break;
    case PROP_USE_UNDERLINE:
      g_value_set_boolean (value, priv->use_underline);
      break;
    case PROP_ICON_NAME:
      g_value_set_string (value, sit_button_get_icon_name (button));
      break;
    case PROP_CHILD:
      g_value_set_object (value, priv->child);
      break;
    case PROP_CAN_SHRINK:
      g_value_set_boolean (value, priv->can_shrink);
      break;
    case PROP_ACTION_NAME:
      g_value_set_string (value, sit_action_helper_get_action_name (priv->action_helper));
      break;
    case PROP_ACTION_TARGET:
      g_value_set_variant (value, sit_action_helper_get_action_target_value (priv->action_helper));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static const char *
sit_button_get_action_name (SitActionable *actionable)
{
  SitButton *button = SIT_BUTTON (actionable);
  SitButtonPrivate *priv = sit_button_get_instance_private (button);

  return sit_action_helper_get_action_name (priv->action_helper);
}

static GVariant *
sit_button_get_action_target_value (SitActionable *actionable)
{
  SitButton *button = SIT_BUTTON (actionable);
  SitButtonPrivate *priv = sit_button_get_instance_private (button);

  return sit_action_helper_get_action_target_value (priv->action_helper);
}

static void
sit_button_actionable_iface_init (SitActionableInterface *iface)
{
  iface->get_action_name = sit_button_get_action_name;
  iface->set_action_name = sit_button_set_action_name;
  iface->get_action_target_value = sit_button_get_action_target_value;
  iface->set_action_target_value = sit_button_set_action_target_value;
}

static SitBuildableIface *parent_buildable_iface;

static void
sit_button_buildable_add_child (SitBuildable *buildable,
                                SitBuilder   *builder,
                                GObject      *child,
                                const char   *type)
{
  if (SIT_IS_WIDGET (child))
    {
      sit_buildable_child_deprecation_warning (buildable, builder, NULL, "child");
      sit_button_set_child (SIT_BUTTON (buildable), SIT_WIDGET (child));
    }
  else
    {
      parent_buildable_iface->add_child (buildable, builder, child, type);
    }
}

static void
sit_button_buildable_iface_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);

  iface->add_child = sit_button_buildable_add_child;
}

/**
 * sit_button_new:
 *
 * Creates a new `SitButton` widget.
 *
 * To add a child widget to the button, use [method@Sit.Button.set_child].
 *
 * Returns: The newly created `SitButton` widget.
 */
SitWidget*
sit_button_new (void)
{
  return g_object_new (SIT_TYPE_BUTTON, NULL);
}

/**
 * sit_button_new_with_label:
 * @label: The text you want the `SitLabel` to hold
 *
 * Creates a `SitButton` widget with a `SitLabel` child.
 *
 * Returns: The newly created `SitButton` widget
 */
SitWidget*
sit_button_new_with_label (const char *label)
{
  return g_object_new (SIT_TYPE_BUTTON, "label", label, NULL);
}

/**
 * sit_button_new_from_icon_name:
 * @icon_name: an icon name
 *
 * Creates a new button containing an icon from the current icon theme.
 *
 * If the icon name isn’t known, a “broken image” icon will be
 * displayed instead. If the current icon theme is changed, the icon
 * will be updated appropriately.
 *
 * Returns: a new `SitButton` displaying the themed icon
 */
SitWidget*
sit_button_new_from_icon_name (const char *icon_name)
{
  SitWidget *button;

  button = g_object_new (SIT_TYPE_BUTTON,
                         "icon-name", icon_name,
                         NULL);

  return button;
}

/**
 * sit_button_new_with_mnemonic:
 * @label: The text of the button, with an underscore in front of the
 *   mnemonic character
 *
 * Creates a new `SitButton` containing a label.
 *
 * If characters in @label are preceded by an underscore, they are underlined.
 * If you need a literal underscore character in a label, use “__” (two
 * underscores). The first underlined character represents a keyboard
 * accelerator called a mnemonic. Pressing <kbd>Alt</kbd> and that key
 * activates the button.
 *
 * Returns: a new `SitButton`
 */
SitWidget*
sit_button_new_with_mnemonic (const char *label)
{
  return g_object_new (SIT_TYPE_BUTTON, "label", label, "use-underline", TRUE,  NULL);
}

/**
 * sit_button_set_has_frame:
 * @button: a `SitButton`
 * @has_frame: whether the button should have a visible frame
 *
 * Sets the style of the button.
 *
 * Buttons can have a flat appearance or have a frame drawn around them.
 */
void
sit_button_set_has_frame (SitButton *button,
                          gboolean   has_frame)
{

  g_return_if_fail (SIT_IS_BUTTON (button));

  if (sit_button_get_has_frame (button) == has_frame)
    return;

  if (has_frame)
    sit_widget_remove_css_class (SIT_WIDGET (button), "flat");
  else
    sit_widget_add_css_class (SIT_WIDGET (button), "flat");

  g_object_notify_by_pspec (G_OBJECT (button), props[PROP_HAS_FRAME]);
}

/**
 * sit_button_get_has_frame:
 * @button: a `SitButton`
 *
 * Returns whether the button has a frame.
 *
 * Returns: %TRUE if the button has a frame
 */
gboolean
sit_button_get_has_frame (SitButton *button)
{
  g_return_val_if_fail (SIT_IS_BUTTON (button), TRUE);

  return !sit_widget_has_css_class (SIT_WIDGET (button), "flat");
}

static void
sit_button_unrealize (SitWidget *widget)
{
  SitButton *button = SIT_BUTTON (widget);
  SitButtonPrivate *priv = sit_button_get_instance_private (button);

  if (priv->activate_timeout)
    sit_button_finish_activate (button, FALSE);

  SIT_WIDGET_CLASS (sit_button_parent_class)->unrealize (widget);
}

static void
sit_button_do_release (SitButton *button,
                       gboolean   emit_clicked)
{
  SitButtonPrivate *priv = sit_button_get_instance_private (button);

  if (priv->button_down)
    {
      priv->button_down = FALSE;

      if (priv->activate_timeout)
        return;

      if (emit_clicked)
        g_signal_emit (button, button_signals[CLICKED], 0);
    }
}

static void
sit_real_button_clicked (SitButton *button)
{
  SitButtonPrivate *priv = sit_button_get_instance_private (button);

  if (priv->action_helper)
    sit_action_helper_activate (priv->action_helper);
}

static gboolean
button_activate_timeout (gpointer data)
{
  sit_button_finish_activate (data, TRUE);

  return FALSE;
}

static void
sit_real_button_activate (SitButton *button)
{
  SitWidget *widget = SIT_WIDGET (button);
  SitButtonPrivate *priv = sit_button_get_instance_private (button);

  if (sit_widget_get_realized (widget) && !priv->activate_timeout)
    {
      priv->activate_timeout = g_timeout_add (ACTIVATE_TIMEOUT, button_activate_timeout, button);
      gdk_source_set_static_name_by_id (priv->activate_timeout, "[gtk] button_activate_timeout");

      sit_widget_add_css_class (SIT_WIDGET (button), "keyboard-activating");
      priv->button_down = TRUE;
    }
}

static void
sit_button_finish_activate (SitButton *button,
                            gboolean   do_it)
{
  SitButtonPrivate *priv = sit_button_get_instance_private (button);

  sit_widget_remove_css_class (SIT_WIDGET (button), "keyboard-activating");

  g_source_remove (priv->activate_timeout);
  priv->activate_timeout = 0;

  priv->button_down = FALSE;

  if (do_it)
    g_signal_emit (button, button_signals[CLICKED], 0);
}

/**
 * sit_button_set_label:
 * @button: a `SitButton`
 * @label: a string
 *
 * Sets the text of the label of the button to @label.
 *
 * This will also clear any previously set labels.
 */
void
sit_button_set_label (SitButton  *button,
                      const char *label)
{
  SitButtonPrivate *priv = sit_button_get_instance_private (button);
  SitWidget *child;

  g_return_if_fail (SIT_IS_BUTTON (button));

  if (priv->child_type != LABEL_CHILD || priv->child == NULL)
    {
      child = sit_label_new (NULL);
      sit_button_set_child (button,  child);
      if (priv->use_underline)
        {
          sit_label_set_use_underline (SIT_LABEL (child), priv->use_underline);
          sit_label_set_mnemonic_widget (SIT_LABEL (child), SIT_WIDGET (button));
        }
      else
        {
          sit_accessible_update_relation (SIT_ACCESSIBLE (button),
                                          SIT_ACCESSIBLE_RELATION_LABELLED_BY, child, NULL,
                                          -1);
        }
    }

  sit_label_set_label (SIT_LABEL (priv->child), label);
  sit_label_set_ellipsize (SIT_LABEL (priv->child),
                           priv->can_shrink ? PANGO_ELLIPSIZE_END
                                            : PANGO_ELLIPSIZE_NONE);

  sit_button_set_child_type (button, LABEL_CHILD);

  g_object_notify_by_pspec (G_OBJECT (button), props[PROP_LABEL]);
}

/**
 * sit_button_get_label:
 * @button: a `SitButton`
 *
 * Fetches the text from the label of the button.
 *
 * If the label text has not been set with [method@Sit.Button.set_label]
 * the return value will be %NULL. This will be the case if you create
 * an empty button with [ctor@Sit.Button.new] to use as a container.
 *
 * Returns: (nullable): The text of the label widget. This string is owned
 * by the widget and must not be modified or freed.
 */
const char *
sit_button_get_label (SitButton *button)
{
  SitButtonPrivate *priv = sit_button_get_instance_private (button);

  g_return_val_if_fail (SIT_IS_BUTTON (button), NULL);

  if (priv->child_type == LABEL_CHILD)
    return sit_label_get_label (SIT_LABEL (priv->child));

  return NULL;
}

/**
 * sit_button_set_use_underline:
 * @button: a `SitButton`
 * @use_underline: %TRUE if underlines in the text indicate mnemonics
 *
 * Sets whether to use underlines as mnemonics.
 *
 * If true, an underline in the text of the button label indicates
 * the next character should be used for the mnemonic accelerator key.
 */
void
sit_button_set_use_underline (SitButton *button,
                              gboolean   use_underline)
{
  SitButtonPrivate *priv = sit_button_get_instance_private (button);

  g_return_if_fail (SIT_IS_BUTTON (button));

  use_underline = use_underline != FALSE;

  if (use_underline != priv->use_underline)
    {
      if (priv->child_type == LABEL_CHILD)
        {
          sit_label_set_use_underline (SIT_LABEL (priv->child), use_underline);
          sit_label_set_mnemonic_widget (SIT_LABEL (priv->child), SIT_WIDGET (button));
        }

      priv->use_underline = use_underline;
      g_object_notify_by_pspec (G_OBJECT (button), props[PROP_USE_UNDERLINE]);
    }
}

/**
 * sit_button_get_use_underline:
 * @button: a `SitButton`
 *
 * gets whether underlines are interpreted as mnemonics.
 *
 * See [method@Sit.Button.set_use_underline].
 *
 * Returns: %TRUE if an embedded underline in the button label
 *   indicates the mnemonic accelerator keys.
 */
gboolean
sit_button_get_use_underline (SitButton *button)
{
  SitButtonPrivate *priv = sit_button_get_instance_private (button);

  g_return_val_if_fail (SIT_IS_BUTTON (button), FALSE);

  return priv->use_underline;
}

static void
sit_button_state_flags_changed (SitWidget     *widget,
                                SitStateFlags  previous_state)
{
  SitButton *button = SIT_BUTTON (widget);

  if (!sit_widget_is_sensitive (widget))
    sit_button_do_release (button, FALSE);
}

/**
 * sit_button_set_icon_name:
 * @button: A `SitButton`
 * @icon_name: An icon name
 *
 * Adds a `SitImage` with the given icon name as a child.
 *
 * If @button already contains a child widget, that child widget will
 * be removed and replaced with the image.
 */
void
sit_button_set_icon_name (SitButton  *button,
                          const char *icon_name)
{
  SitButtonPrivate *priv = sit_button_get_instance_private (button);

  g_return_if_fail (SIT_IS_BUTTON (button));
  g_return_if_fail (icon_name != NULL);

  if (priv->child_type != ICON_CHILD || priv->child == NULL)
    {
      SitWidget *child = g_object_new (SIT_TYPE_IMAGE,
                                       "accessible-role", SIT_ACCESSIBLE_ROLE_PRESENTATION,
                                       "icon-name", icon_name,
                                       NULL);
      sit_button_set_child (SIT_BUTTON (button), child);
      sit_widget_set_valign (child, SIT_ALIGN_CENTER);
    }
  else
    {
      sit_image_set_from_icon_name (SIT_IMAGE (priv->child), icon_name);
    }

  sit_button_set_child_type (button, ICON_CHILD);
  g_object_notify_by_pspec (G_OBJECT (button), props[PROP_ICON_NAME]);
}

/**
 * sit_button_get_icon_name:
 * @button: A `SitButton`
 *
 * Returns the icon name of the button.
 *
 * If the icon name has not been set with [method@Sit.Button.set_icon_name]
 * the return value will be %NULL. This will be the case if you create
 * an empty button with [ctor@Sit.Button.new] to use as a container.
 *
 * Returns: (nullable): The icon name set via [method@Sit.Button.set_icon_name]
 */
const char *
sit_button_get_icon_name (SitButton *button)
{
  SitButtonPrivate *priv = sit_button_get_instance_private (button);

  g_return_val_if_fail (SIT_IS_BUTTON (button), NULL);

  if (priv->child_type == ICON_CHILD)
    return sit_image_get_icon_name (SIT_IMAGE (priv->child));

  return NULL;
}

SitGesture *
sit_button_get_gesture (SitButton *button)
{
  SitButtonPrivate *priv = sit_button_get_instance_private (button);

  return priv->gesture;
}

SitActionHelper *
sit_button_get_action_helper (SitButton *button)
{
  SitButtonPrivate *priv = sit_button_get_instance_private (button);

  return priv->action_helper;
}

/**
 * sit_button_set_child:
 * @button: a `SitButton`
 * @child: (nullable): the child widget
 *
 * Sets the child widget of @button.
 *
 * Note that by using this API, you take full responsibility for setting
 * up the proper accessibility label and description information for @button.
 * Most likely, you'll either set the accessibility label or description
 * for @button explicitly, or you'll set a labelled-by or described-by
 * relations from @child to @button.
 */
void
sit_button_set_child (SitButton *button,
                      SitWidget *child)
{
  SitButtonPrivate *priv = sit_button_get_instance_private (button);

  g_return_if_fail (SIT_IS_BUTTON (button));
  g_return_if_fail (child == NULL || priv->child == child || sit_widget_get_parent (child) == NULL);

  if (priv->child == child)
    return;

  g_clear_pointer (&priv->child, sit_widget_unparent);

  priv->child = child;

  if (priv->child)
    sit_widget_set_parent (priv->child, SIT_WIDGET (button));

  sit_button_set_child_type (button, WIDGET_CHILD);

  if (SIT_IS_IMAGE (child))
    update_style_classes_from_child_type (button, ICON_CHILD);
  else if (SIT_IS_LABEL (child))
    update_style_classes_from_child_type (button, LABEL_CHILD);

  g_object_notify_by_pspec (G_OBJECT (button), props[PROP_CHILD]);
}

/**
 * sit_button_get_child:
 * @button: a `SitButton`
 *
 * Gets the child widget of @button.
 *
 * Returns: (nullable) (transfer none): the child widget of @button
 */
SitWidget *
sit_button_get_child (SitButton *button)
{
  SitButtonPrivate *priv = sit_button_get_instance_private (button);

  g_return_val_if_fail (SIT_IS_BUTTON (button), NULL);

  return priv->child;
}

/**
 * sit_button_set_can_shrink:
 * @button: a button
 * @can_shrink: whether the button can shrink
 *
 * Sets whether the button size can be smaller than the natural size of
 * its contents.
 *
 * For text buttons, setting @can_shrink to true will ellipsize the label.
 *
 * For icons and custom children, this function has no effect.
 *
 * Since: 4.12
 */
void
sit_button_set_can_shrink (SitButton *button,
                           gboolean   can_shrink)
{
  SitButtonPrivate *priv = sit_button_get_instance_private (button);

  g_return_if_fail (SIT_IS_BUTTON (button));

  can_shrink = !!can_shrink;

  if (priv->can_shrink != can_shrink)
    {
      priv->can_shrink = can_shrink;

      switch (priv->child_type)
        {
        case LABEL_CHILD:
          sit_label_set_ellipsize (SIT_LABEL (priv->child),
                                   priv->can_shrink ? PANGO_ELLIPSIZE_END
                                                    : PANGO_ELLIPSIZE_NONE);
          break;

        case ICON_CHILD:
        case WIDGET_CHILD:
          break;

        default:
          g_assert_not_reached ();
          break;
        }

      g_object_notify_by_pspec (G_OBJECT (button), props[PROP_CAN_SHRINK]);
    }
}

/**
 * sit_button_get_can_shrink:
 * @button: a button
 *
 * Retrieves whether the button can be smaller than the natural
 * size of its contents.
 *
 * Returns: true if the button can shrink, and false otherwise
 *
 * Since: 4.12
 */
gboolean
sit_button_get_can_shrink (SitButton *button)
{
  SitButtonPrivate *priv = sit_button_get_instance_private (button);

  g_return_val_if_fail (SIT_IS_BUTTON (button), FALSE);

  return priv->can_shrink;
}
