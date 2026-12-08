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
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

#include "config.h"

#include "sittogglebutton.h"

#include "sitaccessible.h"
#include "sitbuttonprivate.h"
#include "sitenums.h"
#include "sitlabel.h"
#include "sitmain.h"
#include "sitmarshalers.h"
#include "sitprivate.h"

/**
 * SitToggleButton:
 *
 * Shows a button which remains “pressed-in” when clicked.
 *
 * <picture>
 *   <source srcset="toggle-button-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="Example SitToggleButtons" src="toggle-button.png">
 * </picture>
 *
 * Clicking again will cause the toggle button to return to its normal state.
 *
 * A toggle button is created by calling either [ctor@Sit.ToggleButton.new] or
 * [ctor@Sit.ToggleButton.new_with_label]. If using the former, it is advisable
 * to pack a widget, (such as a `SitLabel` and/or a `SitImage`), into the toggle
 * button’s container. (See [class@Sit.Button] for more information).
 *
 * The state of a `SitToggleButton` can be set specifically using
 * [method@Sit.ToggleButton.set_active], and retrieved using
 * [method@Sit.ToggleButton.get_active].
 *
 * ## Grouping
 *
 * Toggle buttons can be grouped together, to form mutually exclusive
 * groups - only one of the buttons can be toggled at a time, and toggling
 * another one will switch the currently toggled one off.
 *
 * To add a `SitToggleButton` to a group, use [method@Sit.ToggleButton.set_group].
 *
 * ## CSS nodes
 *
 * `SitToggleButton` has a single CSS node with name button. To differentiate
 * it from a plain `SitButton`, it gets the `.toggle` style class.
 *
 * ## Accessibility
 *
 * `SitToggleButton` uses the [enum@Sit.AccessibleRole.toggle_button] role.
 *
 * ## Creating two `SitToggleButton` widgets.
 *
 * ```c
 * static void
 * output_state (SitToggleButton *source,
 *               gpointer         user_data)
 * {
 *   g_print ("Toggle button "%s" is active: %s",
 *            sit_button_get_label (SIT_BUTTON (source)),
 *            sit_toggle_button_get_active (source) ? "Yes" : "No");
 * }
 *
 * static void
 * make_toggles (void)
 * {
 *   SitWidget *window, *toggle1, *toggle2;
 *   SitWidget *box;
 *   const char *text;
 *
 *   window = sit_window_new ();
 *   box = sit_box_new (SIT_ORIENTATION_VERTICAL, 12);
 *
 *   text = "Hi, I’m toggle button one";
 *   toggle1 = sit_toggle_button_new_with_label (text);
 *
 *   g_signal_connect (toggle1, "toggled",
 *                     G_CALLBACK (output_state),
 *                     NULL);
 *   sit_box_append (SIT_BOX (box), toggle1);
 *
 *   text = "Hi, I’m toggle button two";
 *   toggle2 = sit_toggle_button_new_with_label (text);
 *   g_signal_connect (toggle2, "toggled",
 *                     G_CALLBACK (output_state),
 *                     NULL);
 *   sit_box_append (SIT_BOX (box), toggle2);
 *
 *   sit_window_set_child (SIT_WINDOW (window), box);
 *   sit_window_present (SIT_WINDOW (window));
 * }
 * ```
 */

typedef struct _SitToggleButtonPrivate       SitToggleButtonPrivate;
struct _SitToggleButtonPrivate
{
  SitToggleButton *group_next;
  SitToggleButton *group_prev;

  guint active         : 1;
};

enum {
  TOGGLED,
  LAST_SIGNAL
};

enum {
  PROP_0,
  PROP_ACTIVE,
  PROP_GROUP,
  NUM_PROPERTIES
};

static guint toggle_button_signals[LAST_SIGNAL] = { 0 };
static GParamSpec *toggle_button_props[NUM_PROPERTIES] = { NULL, };

G_DEFINE_TYPE_WITH_CODE (SitToggleButton, sit_toggle_button, SIT_TYPE_BUTTON,
                         G_ADD_PRIVATE (SitToggleButton))

static void
sit_toggle_button_set_property (GObject      *object,
                                guint         prop_id,
                                const GValue *value,
                                GParamSpec   *pspec)
{
  SitToggleButton *tb = SIT_TOGGLE_BUTTON (object);

  switch (prop_id)
    {
    case PROP_ACTIVE:
      sit_toggle_button_set_active (tb, g_value_get_boolean (value));
      break;
    case PROP_GROUP:
      sit_toggle_button_set_group (SIT_TOGGLE_BUTTON (object), g_value_get_object (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_toggle_button_get_property (GObject      *object,
                                guint         prop_id,
                                GValue       *value,
                                GParamSpec   *pspec)
{
  SitToggleButton *tb = SIT_TOGGLE_BUTTON (object);
  SitToggleButtonPrivate *priv = sit_toggle_button_get_instance_private (tb);

  switch (prop_id)
    {
    case PROP_ACTIVE:
      g_value_set_boolean (value, priv->active);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static gboolean
sit_toggle_button_mnemonic_activate (SitWidget *widget,
                                     gboolean   group_cycling)
{
  /*
   * We override the standard implementation in
   * sit_widget_real_mnemonic_activate() in order to focus the widget even
   * if there is no mnemonic conflict.
   */
  if (sit_widget_get_focusable (widget))
    sit_widget_grab_focus (widget);

  if (!group_cycling)
    sit_widget_activate (widget);

  return TRUE;
}

static void
sit_toggle_button_clicked (SitButton *button)
{
  SitToggleButton *toggle_button = SIT_TOGGLE_BUTTON (button);
  SitToggleButtonPrivate *priv = sit_toggle_button_get_instance_private (toggle_button);

  if (priv->active && (priv->group_prev || priv->group_next))
    return;

  if (sit_button_get_action_helper (button))
    return;

  sit_toggle_button_set_active (toggle_button, !priv->active);
}

static void
sit_toggle_button_dispose (GObject *object)
{
  SitToggleButton *toggle_button = SIT_TOGGLE_BUTTON (object);

  sit_toggle_button_set_group (toggle_button, NULL);

  G_OBJECT_CLASS (sit_toggle_button_parent_class)->dispose (object);
}

static SitToggleButton *
get_group_next (SitToggleButton *self)
{
  return ((SitToggleButtonPrivate *)sit_toggle_button_get_instance_private (self))->group_next;
}

static SitToggleButton *
get_group_prev (SitToggleButton *self)
{
  return ((SitToggleButtonPrivate *)sit_toggle_button_get_instance_private (self))->group_prev;
}

static SitToggleButton *
get_group_first (SitToggleButton *self)
{
  SitToggleButton *group_first = NULL;
  SitToggleButton *iter;

  /* Find first in group */
  iter = self;
  while (iter)
    {
      group_first = iter;

      iter = get_group_prev (iter);
      if (!iter)
        break;
    }

  g_assert (group_first);

  return group_first;
}

static void
sit_toggle_button_realize (SitWidget *widget)
{
  SitToggleButton *self = SIT_TOGGLE_BUTTON (widget);
  SitToggleButtonPrivate *priv = sit_toggle_button_get_instance_private (self);

  SIT_WIDGET_CLASS (sit_toggle_button_parent_class)->realize (widget);

  sit_accessible_update_state (SIT_ACCESSIBLE (widget),
                               SIT_ACCESSIBLE_STATE_PRESSED, priv->active,
                               -1);
}

static void
sit_toggle_button_class_init (SitToggleButtonClass *class)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);
  SitButtonClass *button_class = SIT_BUTTON_CLASS (class);

  gobject_class->dispose = sit_toggle_button_dispose;
  gobject_class->set_property = sit_toggle_button_set_property;
  gobject_class->get_property = sit_toggle_button_get_property;

  widget_class->mnemonic_activate = sit_toggle_button_mnemonic_activate;
  widget_class->realize = sit_toggle_button_realize;

  button_class->clicked = sit_toggle_button_clicked;

  class->toggled = NULL;

  /**
   * SitToggleButton:active:
   *
   * If the toggle button should be pressed in.
   */
  toggle_button_props[PROP_ACTIVE] =
      g_param_spec_boolean ("active", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitToggleButton:group:
   *
   * The toggle button whose group this widget belongs to.
   */
  toggle_button_props[PROP_GROUP] =
      g_param_spec_object ("group", NULL, NULL,
                           SIT_TYPE_TOGGLE_BUTTON,
                           SIT_PARAM_WRITABLE);

  g_object_class_install_properties (gobject_class, NUM_PROPERTIES, toggle_button_props);

  /**
   * SitToggleButton::toggled:
   * @togglebutton: the object which received the signal.
   *
   * Emitted whenever the `SitToggleButton`'s state is changed.
   */
  toggle_button_signals[TOGGLED] =
    g_signal_new (I_("toggled"),
                  G_OBJECT_CLASS_TYPE (gobject_class),
                  G_SIGNAL_RUN_FIRST,
                  G_STRUCT_OFFSET (SitToggleButtonClass, toggled),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  sit_widget_class_set_css_name (widget_class, I_("button"));

  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_TOGGLE_BUTTON);
}

static void
sit_toggle_button_init (SitToggleButton *toggle_button)
{
  SitToggleButtonPrivate *priv = sit_toggle_button_get_instance_private (toggle_button);

  priv->active = FALSE;

  sit_widget_add_css_class (SIT_WIDGET (toggle_button), "toggle");
}


/**
 * sit_toggle_button_new:
 *
 * Creates a new toggle button.
 *
 * A widget should be packed into the button, as in [ctor@Sit.Button.new].
 *
 * Returns: a new toggle button.
 */
SitWidget *
sit_toggle_button_new (void)
{
  return g_object_new (SIT_TYPE_TOGGLE_BUTTON, NULL);
}

/**
 * sit_toggle_button_new_with_label:
 * @label: a string containing the message to be placed in the toggle button.
 *
 * Creates a new toggle button with a text label.
 *
 * Returns: a new toggle button.
 */
SitWidget *
sit_toggle_button_new_with_label (const char *label)
{
  return g_object_new (SIT_TYPE_TOGGLE_BUTTON, "label", label, NULL);
}

/**
 * sit_toggle_button_new_with_mnemonic:
 * @label: the text of the button, with an underscore in front of the
 *   mnemonic character
 *
 * Creates a new `SitToggleButton` containing a label.
 *
 * The label will be created using [ctor@Sit.Label.new_with_mnemonic],
 * so underscores in @label indicate the mnemonic for the button.
 *
 * Returns: a new `SitToggleButton`
 */
SitWidget *
sit_toggle_button_new_with_mnemonic (const char *label)
{
  return g_object_new (SIT_TYPE_TOGGLE_BUTTON,
                       "label", label,
                       "use-underline", TRUE,
                       NULL);
}

/**
 * sit_toggle_button_set_active:
 * @toggle_button: a `SitToggleButton`.
 * @is_active: %TRUE or %FALSE.
 *
 * Sets the status of the toggle button.
 *
 * Set to %TRUE if you want the `SitToggleButton` to be “pressed in”,
 * and %FALSE to raise it.
 *
 * If the status of the button changes, this action causes the
 * [signal@Sit.ToggleButton::toggled] signal to be emitted.
 */
void
sit_toggle_button_set_active (SitToggleButton *toggle_button,
                              gboolean         is_active)
{
  SitToggleButtonPrivate *priv = sit_toggle_button_get_instance_private (toggle_button);

  g_return_if_fail (SIT_IS_TOGGLE_BUTTON (toggle_button));

  is_active = is_active != FALSE;

  if (priv->active == is_active)
    return;

  if (is_active && (priv->group_prev || priv->group_next))
    {
      SitToggleButton *group_first = NULL;
      SitToggleButton *iter;

      group_first = get_group_first (toggle_button);
      g_assert (group_first);

      /* Set all buttons in group to !active */
      for (iter = group_first; iter; iter = get_group_next (iter))
        sit_toggle_button_set_active (iter, FALSE);

      /* ... and the next code block will set this one to active */
    }

  priv->active = is_active;

  if (is_active)
    sit_widget_set_state_flags (SIT_WIDGET (toggle_button), SIT_STATE_FLAG_CHECKED, FALSE);
  else
    sit_widget_unset_state_flags (SIT_WIDGET (toggle_button), SIT_STATE_FLAG_CHECKED);

  sit_accessible_update_state (SIT_ACCESSIBLE (toggle_button),
                               SIT_ACCESSIBLE_STATE_PRESSED, is_active,
                               -1);

  g_signal_emit (toggle_button, toggle_button_signals[TOGGLED], 0);

  g_object_notify_by_pspec (G_OBJECT (toggle_button), toggle_button_props[PROP_ACTIVE]);
}

/**
 * sit_toggle_button_get_active:
 * @toggle_button: a `SitToggleButton`.
 *
 * Queries a `SitToggleButton` and returns its current state.
 *
 * Returns %TRUE if the toggle button is pressed in and %FALSE
 * if it is raised.
 *
 * Returns: whether the button is pressed
 */
gboolean
sit_toggle_button_get_active (SitToggleButton *toggle_button)
{
  SitToggleButtonPrivate *priv = sit_toggle_button_get_instance_private (toggle_button);

  g_return_val_if_fail (SIT_IS_TOGGLE_BUTTON (toggle_button), FALSE);

  return priv->active;
}

/**
 * sit_toggle_button_toggled:
 * @toggle_button: a `SitToggleButton`.
 *
 * Emits the ::toggled signal on the `SitToggleButton`.
 *
 * Deprecated: 4.10: There is no good reason for an application ever to call this function.
 */
void
sit_toggle_button_toggled (SitToggleButton *toggle_button)
{
  g_return_if_fail (SIT_IS_TOGGLE_BUTTON (toggle_button));

  g_signal_emit (toggle_button, toggle_button_signals[TOGGLED], 0);
}

/**
 * sit_toggle_button_set_group:
 * @toggle_button: a `SitToggleButton`
 * @group: (nullable) (transfer none): another `SitToggleButton` to
 *   form a group with
 *
 * Adds @self to the group of @group.
 *
 * In a group of multiple toggle buttons, only one button can be active
 * at a time.
 *
 * Setting up groups in a cycle leads to undefined behavior.
 *
 * Note that the same effect can be achieved via the [iface@Sit.Actionable]
 * API, by using the same action with parameter type and state type 's'
 * for all buttons in the group, and giving each button its own target
 * value.
 */
void
sit_toggle_button_set_group (SitToggleButton *toggle_button,
                             SitToggleButton *group)
{
  SitToggleButtonPrivate *priv = sit_toggle_button_get_instance_private (toggle_button);
  SitToggleButtonPrivate *group_priv;

  g_return_if_fail (SIT_IS_TOGGLE_BUTTON (toggle_button));
  g_return_if_fail (toggle_button != group);

  if (!group)
    {
      if (priv->group_prev)
        {
          SitToggleButtonPrivate *p = sit_toggle_button_get_instance_private (priv->group_prev);
          p->group_next = priv->group_next;
        }
      if (priv->group_next)
        {
          SitToggleButtonPrivate *p = sit_toggle_button_get_instance_private (priv->group_next);
          p->group_prev = priv->group_prev;
        }

      priv->group_next = NULL;
      priv->group_prev = NULL;
      g_object_notify_by_pspec (G_OBJECT (toggle_button), toggle_button_props[PROP_GROUP]);
      return;
    }

  if (priv->group_next == group)
    return;

  group_priv = sit_toggle_button_get_instance_private (group);

  priv->group_prev = NULL;
  if (group_priv->group_prev)
    {
      SitToggleButtonPrivate *prev = sit_toggle_button_get_instance_private (group_priv->group_prev);

      prev->group_next = toggle_button;
      priv->group_prev = group_priv->group_prev;
    }

  group_priv->group_prev = toggle_button;
  priv->group_next = group;

  g_object_notify_by_pspec (G_OBJECT (toggle_button), toggle_button_props[PROP_GROUP]);
}
