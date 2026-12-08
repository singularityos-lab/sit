/* GTK - The GIMP Toolkit
 *
 * Copyright (C) 2003 Ricardo Fernandez Pascual
 * Copyright (C) 2004 Paolo Borelli
 * Copyright (C) 2012 Bastien Nocera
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

/**
 * SitMenuButton:
 *
 * Displays a popup when clicked.
 *
 * <picture>
 *   <source srcset="menu-button-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitMenuButton" src="menu-button.png">
 * </picture>
 *
 * This popup can be provided either as a `SitPopover` or as an abstract
 * `GMenuModel`.
 *
 * The `SitMenuButton` widget can show either an icon (set with the
 * [property@Sit.MenuButton:icon-name] property) or a label (set with the
 * [property@Sit.MenuButton:label] property). If neither is explicitly set,
 * a [class@Sit.Image] is automatically created, using an arrow image oriented
 * according to [property@Sit.MenuButton:direction] or the generic
 * “open-menu-symbolic” icon if the direction is not set.
 *
 * The positioning of the popup is determined by the
 * [property@Sit.MenuButton:direction] property of the menu button.
 *
 * For menus, the [property@Sit.Widget:halign] and [property@Sit.Widget:valign]
 * properties of the menu are also taken into account. For example, when the
 * direction is %SIT_ARROW_DOWN and the horizontal alignment is %SIT_ALIGN_START,
 * the menu will be positioned below the button, with the starting edge
 * (depending on the text direction) of the menu aligned with the starting
 * edge of the button. If there is not enough space below the button, the
 * menu is popped up above the button instead. If the alignment would move
 * part of the menu offscreen, it is “pushed in”.
 *
 * |           | start                | center                | end                |
 * | -         | ---                  | ---                   | ---                |
 * | **down**  | ![](down-start.png)  | ![](down-center.png)  | ![](down-end.png)  |
 * | **up**    | ![](up-start.png)    | ![](up-center.png)    | ![](up-end.png)    |
 * | **left**  | ![](left-start.png)  | ![](left-center.png)  | ![](left-end.png)  |
 * | **right** | ![](right-start.png) | ![](right-center.png) | ![](right-end.png) |
 *
 * # CSS nodes
 *
 * ```
 * menubutton
 * ╰── button.toggle
 *     ╰── <content>
 *          ╰── [arrow]
 * ```
 *
 * `SitMenuButton` has a single CSS node with name `menubutton`
 * which contains a `button` node with a `.toggle` style class.
 *
 * If the button contains an icon, it will have the `.image-button` style class,
 * if it contains text, it will have `.text-button` style class. If an arrow is
 * visible in addition to an icon, text or a custom child, it will also have
 * `.arrow-button` style class.
 *
 * Inside the toggle button content, there is an `arrow` node for
 * the indicator, which will carry one of the `.none`, `.up`, `.down`,
 * `.left` or `.right` style classes to indicate the direction that
 * the menu will appear in. The CSS is expected to provide a suitable
 * image for each of these cases using the `-sit-icon-source` property.
 *
 * Optionally, the `menubutton` node can carry the `.circular` style class
 * to request a round appearance.
 *
 * # Accessibility
 *
 * `SitMenuButton` uses the [enum@Sit.AccessibleRole.button] role.
 */

#include "config.h"

#include "sitactionable.h"
#include "sitbinlayout.h"
#include "sitbuildable.h"
#include "sitbuiltiniconprivate.h"
#include "sitgizmoprivate.h"
#include "sitimage.h"
#include "sitmain.h"
#include "sitmenubutton.h"
#include "sitmenubuttonprivate.h"
#include "sitpopover.h"
#include "sitpopovermenu.h"
#include "sitprivate.h"
#include "sittypebuiltins.h"
#include "sitlabel.h"
#include "sitbox.h"
#include "sitwidgetprivate.h"
#include "sitbuttonprivate.h"
#include "sitnative.h"
#include "sitwindow.h"
#include "sitbuilderprivate.h"

typedef struct _SitMenuButtonClass   SitMenuButtonClass;
typedef struct _SitMenuButtonPrivate SitMenuButtonPrivate;

struct _SitMenuButton
{
  SitWidget parent_instance;

  SitWidget *button;
  SitWidget *popover; /* Only one at a time can be set */
  GMenuModel *model;

  SitMenuButtonCreatePopupFunc create_popup_func;
  gpointer create_popup_user_data;
  GDestroyNotify create_popup_destroy_notify;

  SitWidget *label_widget;
  SitWidget *image_widget;
  SitWidget *arrow_widget;
  SitWidget *child;
  SitArrowType arrow_type;
  gboolean always_show_arrow;

  gboolean primary;
  gboolean can_shrink;
};

struct _SitMenuButtonClass
{
  SitWidgetClass parent_class;

  void (* activate) (SitMenuButton *self);
};

enum
{
  PROP_0,
  PROP_MENU_MODEL,
  PROP_DIRECTION,
  PROP_POPOVER,
  PROP_ICON_NAME,
  PROP_ALWAYS_SHOW_ARROW,
  PROP_LABEL,
  PROP_USE_UNDERLINE,
  PROP_HAS_FRAME,
  PROP_PRIMARY,
  PROP_CHILD,
  PROP_ACTIVE,
  PROP_CAN_SHRINK,
  LAST_PROP
};

enum {
  ACTIVATE,
  LAST_SIGNAL
};

static GParamSpec *menu_button_props[LAST_PROP];
static guint signals[LAST_SIGNAL] = { 0 };

static void sit_menu_button_buildable_iface_init (SitBuildableIface *iface);

G_DEFINE_TYPE_WITH_CODE (SitMenuButton, sit_menu_button, SIT_TYPE_WIDGET,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE, sit_menu_button_buildable_iface_init))

static void sit_menu_button_dispose (GObject *object);

static void
sit_menu_button_set_property (GObject      *object,
                              guint         property_id,
                              const GValue *value,
                              GParamSpec   *pspec)
{
  SitMenuButton *self = SIT_MENU_BUTTON (object);

  switch (property_id)
    {
      case PROP_MENU_MODEL:
        sit_menu_button_set_menu_model (self, g_value_get_object (value));
        break;
      case PROP_DIRECTION:
        sit_menu_button_set_direction (self, g_value_get_enum (value));
        break;
      case PROP_POPOVER:
        sit_menu_button_set_popover (self, g_value_get_object (value));
        break;
      case PROP_ICON_NAME:
        sit_menu_button_set_icon_name (self, g_value_get_string (value));
        break;
      case PROP_ALWAYS_SHOW_ARROW:
        sit_menu_button_set_always_show_arrow (self, g_value_get_boolean (value));
        break;
      case PROP_LABEL:
        sit_menu_button_set_label (self, g_value_get_string (value));
        break;
      case PROP_USE_UNDERLINE:
        sit_menu_button_set_use_underline (self, g_value_get_boolean (value));
        break;
      case PROP_HAS_FRAME:
        sit_menu_button_set_has_frame (self, g_value_get_boolean (value));
        break;
      case PROP_PRIMARY:
        sit_menu_button_set_primary (self, g_value_get_boolean (value));
        break;
      case PROP_CHILD:
        sit_menu_button_set_child (self, g_value_get_object (value));
        break;
      case PROP_ACTIVE:
        sit_menu_button_set_active (self, g_value_get_boolean (value));
        break;
      case PROP_CAN_SHRINK:
        sit_menu_button_set_can_shrink (self, g_value_get_boolean (value));
        break;
      default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
    }
}

static void
sit_menu_button_get_property (GObject    *object,
                              guint       property_id,
                              GValue     *value,
                              GParamSpec *pspec)
{
  SitMenuButton *self = SIT_MENU_BUTTON (object);

  switch (property_id)
    {
      case PROP_MENU_MODEL:
        g_value_set_object (value, self->model);
        break;
      case PROP_DIRECTION:
        g_value_set_enum (value, self->arrow_type);
        break;
      case PROP_POPOVER:
        g_value_set_object (value, self->popover);
        break;
      case PROP_ICON_NAME:
        g_value_set_string (value, sit_menu_button_get_icon_name (SIT_MENU_BUTTON (object)));
        break;
      case PROP_ALWAYS_SHOW_ARROW:
        g_value_set_boolean (value, sit_menu_button_get_always_show_arrow (self));
        break;
      case PROP_LABEL:
        g_value_set_string (value, sit_menu_button_get_label (SIT_MENU_BUTTON (object)));
        break;
      case PROP_USE_UNDERLINE:
        g_value_set_boolean (value, sit_menu_button_get_use_underline (SIT_MENU_BUTTON (object)));
        break;
      case PROP_HAS_FRAME:
        g_value_set_boolean (value, sit_menu_button_get_has_frame (SIT_MENU_BUTTON (object)));
        break;
      case PROP_PRIMARY:
        g_value_set_boolean (value, sit_menu_button_get_primary (SIT_MENU_BUTTON (object)));
        break;
      case PROP_CHILD:
        g_value_set_object (value, sit_menu_button_get_child (self));
        break;
      case PROP_ACTIVE:
        g_value_set_boolean (value, sit_menu_button_get_active (self));
        break;
      case PROP_CAN_SHRINK:
        g_value_set_boolean (value, sit_menu_button_get_can_shrink (self));
        break;
      default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
    }
}

static void
sit_menu_button_notify (GObject    *object,
                        GParamSpec *pspec)
{
  if (strcmp (pspec->name, "focus-on-click") == 0)
    {
      SitMenuButton *self = SIT_MENU_BUTTON (object);

      sit_widget_set_focus_on_click (self->button,
                                     sit_widget_get_focus_on_click (SIT_WIDGET (self)));
    }

  if (G_OBJECT_CLASS (sit_menu_button_parent_class)->notify)
    G_OBJECT_CLASS (sit_menu_button_parent_class)->notify (object, pspec);
}

static void
sit_menu_button_state_flags_changed (SitWidget    *widget,
                                     SitStateFlags previous_state_flags)
{
  SitMenuButton *self = SIT_MENU_BUTTON (widget);

  if (!sit_widget_is_sensitive (widget))
    {
      if (self->popover)
        sit_widget_set_visible (self->popover, FALSE);
    }
}

static void
sit_menu_button_toggled (SitMenuButton *self)
{
  const gboolean active = sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (self->button));

  /* Might set a new menu/popover */
  if (active && self->create_popup_func)
    {
      self->create_popup_func (self, self->create_popup_user_data);
    }

  if (self->popover)
    {
      if (active)
        {
          sit_popover_popup (SIT_POPOVER (self->popover));
          sit_accessible_update_state (SIT_ACCESSIBLE (self),
                                       SIT_ACCESSIBLE_STATE_EXPANDED, TRUE,
                                       -1);
        }
      else
        {
          sit_popover_popdown (SIT_POPOVER (self->popover));
          sit_accessible_reset_state (SIT_ACCESSIBLE (self),
                                      SIT_ACCESSIBLE_STATE_EXPANDED);
        }
    }

  g_object_notify_by_pspec (G_OBJECT (self), menu_button_props[PROP_ACTIVE]);
}

static void
sit_menu_button_measure (SitWidget      *widget,
                         SitOrientation  orientation,
                         int             for_size,
                         int            *minimum,
                         int            *natural,
                         int            *minimum_baseline,
                         int            *natural_baseline)
{
  SitMenuButton *self = SIT_MENU_BUTTON (widget);

  sit_widget_measure (self->button,
                      orientation,
                      for_size,
                      minimum, natural,
                      minimum_baseline, natural_baseline);

}

static void
sit_menu_button_size_allocate (SitWidget *widget,
                               int        width,
                               int        height,
                               int        baseline)
{
  SitMenuButton *self= SIT_MENU_BUTTON (widget);

  sit_widget_size_allocate (self->button,
                            &(SitAllocation) { 0, 0, width, height },
                            baseline);
  if (self->popover)
    sit_popover_present (SIT_POPOVER (self->popover));
}

static gboolean
sit_menu_button_focus (SitWidget        *widget,
                       SitDirectionType  direction)
{
  SitMenuButton *self = SIT_MENU_BUTTON (widget);

  if (self->popover && sit_widget_get_visible (self->popover))
    return sit_widget_child_focus (self->popover, direction);
  else
    return sit_widget_child_focus (self->button, direction);
}

static gboolean
sit_menu_button_grab_focus (SitWidget *widget)
{
  SitMenuButton *self = SIT_MENU_BUTTON (widget);

  return sit_widget_grab_focus (self->button);
}

static void
sit_menu_button_activate (SitMenuButton *self)
{
  sit_widget_activate (self->button);
}

static void sit_menu_button_root (SitWidget *widget);
static void sit_menu_button_unroot (SitWidget *widget);

static void
sit_menu_button_class_init (SitMenuButtonClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  gobject_class->set_property = sit_menu_button_set_property;
  gobject_class->get_property = sit_menu_button_get_property;
  gobject_class->notify = sit_menu_button_notify;
  gobject_class->dispose = sit_menu_button_dispose;

  widget_class->root = sit_menu_button_root;
  widget_class->unroot = sit_menu_button_unroot;
  widget_class->measure = sit_menu_button_measure;
  widget_class->size_allocate = sit_menu_button_size_allocate;
  widget_class->state_flags_changed = sit_menu_button_state_flags_changed;
  widget_class->focus = sit_menu_button_focus;
  widget_class->grab_focus = sit_menu_button_grab_focus;

  klass->activate = sit_menu_button_activate;

  /**
   * SitMenuButton:menu-model:
   *
   * The `GMenuModel` from which the popup will be created.
   *
   * See [method@Sit.MenuButton.set_menu_model] for the interaction
   * with the [property@Sit.MenuButton:popover] property.
   */
  menu_button_props[PROP_MENU_MODEL] =
      g_param_spec_object ("menu-model", NULL, NULL,
                           G_TYPE_MENU_MODEL,
                           SIT_PARAM_READWRITE);

  /**
   * SitMenuButton:direction:
   *
   * The `SitArrowType` representing the direction in which the
   * menu or popover will be popped out.
   */
  menu_button_props[PROP_DIRECTION] =
      g_param_spec_enum ("direction", NULL, NULL,
                         SIT_TYPE_ARROW_TYPE,
                         SIT_ARROW_DOWN,
                         SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitMenuButton:popover:
   *
   * The `SitPopover` that will be popped up when the button is clicked.
   */
  menu_button_props[PROP_POPOVER] =
      g_param_spec_object ("popover", NULL, NULL,
                           SIT_TYPE_POPOVER,
                           G_PARAM_READWRITE);

  /**
   * SitMenuButton:icon-name:
   *
   * The name of the icon used to automatically populate the button.
   */
  menu_button_props[PROP_ICON_NAME] =
      g_param_spec_string ("icon-name", NULL, NULL,
                           NULL,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitMenuButton:always-show-arrow:
   *
   * Whether to show a dropdown arrow even when using an icon or a custom child.
   *
   * Since: 4.4
   */
  menu_button_props[PROP_ALWAYS_SHOW_ARROW] =
      g_param_spec_boolean ("always-show-arrow", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitMenuButton:label:
   *
   * The label for the button.
   */
  menu_button_props[PROP_LABEL] =
      g_param_spec_string ("label", NULL, NULL,
                           NULL,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitMenuButton:use-underline:
   *
   * If set an underscore in the text indicates a mnemonic.
   */
  menu_button_props[PROP_USE_UNDERLINE] =
      g_param_spec_boolean ("use-underline", NULL, NULL,
                           FALSE,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitMenuButton:has-frame:
   *
   * Whether the button has a frame.
   */
  menu_button_props[PROP_HAS_FRAME] =
    g_param_spec_boolean ("has-frame", NULL, NULL,
                          TRUE,
                          SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitMenuButton:primary:
   *
   * Whether the menu button acts as a primary menu.
   *
   * Primary menus can be opened using the <kbd>F10</kbd> key
   *
   * Since: 4.4
   */
  menu_button_props[PROP_PRIMARY] =
    g_param_spec_boolean ("primary", NULL, NULL,
                          FALSE,
                          SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitMenuButton:child:
   *
   * The child widget.
   *
   * Since: 4.6
   */
  menu_button_props[PROP_CHILD] =
    g_param_spec_object ("child", NULL, NULL,
                         SIT_TYPE_WIDGET,
                         SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitMenuButton:active:
   *
   * Whether the menu button is active.
   *
   * Since: 4.10
   */
  menu_button_props[PROP_ACTIVE] =
    g_param_spec_boolean ("active", NULL, NULL,
                          FALSE,
                          SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitMenuButton:can-shrink:
   *
   * Whether the size of the button can be made smaller than the natural
   * size of its contents.
   *
   * Since: 4.12
   */
  menu_button_props[PROP_CAN_SHRINK] =
    g_param_spec_boolean ("can-shrink", NULL, NULL,
                          FALSE,
                          SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (gobject_class, LAST_PROP, menu_button_props);

  /**
   * SitMenuButton::activate:
   * @widget: the object which received the signal.
   *
   * Emitted to when the menu button is activated.
   *
   * The `::activate` signal on `SitMenuButton` is an action signal and
   * emitting it causes the button to pop up its menu.
   *
   * Since: 4.4
   */
  signals[ACTIVATE] =
      g_signal_new (I_ ("activate"),
                    G_OBJECT_CLASS_TYPE (gobject_class),
                    G_SIGNAL_RUN_FIRST | G_SIGNAL_ACTION,
                    G_STRUCT_OFFSET (SitMenuButtonClass, activate),
                    NULL, NULL,
                    NULL,
                    G_TYPE_NONE, 0);

  sit_widget_class_set_activate_signal (widget_class, signals[ACTIVATE]);

  sit_widget_class_set_css_name (widget_class, I_("menubutton"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_BUTTON);
}

static void
set_arrow_type (SitWidget    *arrow,
                SitArrowType  arrow_type,
                gboolean      visible)
{
  sit_widget_remove_css_class (arrow, "none");
  sit_widget_remove_css_class (arrow, "down");
  sit_widget_remove_css_class (arrow, "up");
  sit_widget_remove_css_class (arrow, "left");
  sit_widget_remove_css_class (arrow, "right");
  switch (arrow_type)
    {
    case SIT_ARROW_NONE:
      sit_widget_add_css_class (arrow, "none");
      break;
    case SIT_ARROW_DOWN:
      sit_widget_add_css_class (arrow, "down");
      break;
    case SIT_ARROW_UP:
      sit_widget_add_css_class (arrow, "up");
      break;
    case SIT_ARROW_LEFT:
      sit_widget_add_css_class (arrow, "left");
      break;
    case SIT_ARROW_RIGHT:
      sit_widget_add_css_class (arrow, "right");
      break;
    default:
      break;
    }

  sit_widget_set_visible (arrow, visible);
}

static void
update_style_classes (SitMenuButton *menu_button)
{
  gboolean has_icon = menu_button->image_widget != NULL;
  gboolean has_label = menu_button->label_widget != NULL;
  gboolean has_only_arrow = menu_button->arrow_widget == sit_button_get_child (SIT_BUTTON (menu_button->button));
  gboolean has_arrow = sit_widget_get_visible (menu_button->arrow_widget);

  if (has_only_arrow || has_icon)
    sit_widget_add_css_class (menu_button->button, "image-button");
  else
    sit_widget_remove_css_class (menu_button->button, "image-button");

  if (has_label)
    sit_widget_add_css_class (menu_button->button, "text-button");
  else
    sit_widget_remove_css_class (menu_button->button, "text-button");

  if (has_arrow && !has_only_arrow)
    sit_widget_add_css_class (menu_button->button, "arrow-button");
  else
    sit_widget_remove_css_class (menu_button->button, "arrow-button");
}

static void
update_arrow (SitMenuButton *menu_button)
{
  gboolean has_only_arrow, is_text_button;

  if (menu_button->arrow_widget == NULL)
    return;

  has_only_arrow = menu_button->arrow_widget == sit_button_get_child (SIT_BUTTON (menu_button->button));
  is_text_button = menu_button->label_widget != NULL;

  set_arrow_type (menu_button->arrow_widget,
                  menu_button->arrow_type,
                  has_only_arrow ||
                  ((is_text_button || menu_button->always_show_arrow) &&
                   (menu_button->arrow_type != SIT_ARROW_NONE)));

  update_style_classes (menu_button);
}

static void
add_arrow (SitMenuButton *self)
{
  SitWidget *arrow;

  arrow = sit_builtin_icon_new ("arrow");
  sit_widget_set_halign (arrow, SIT_ALIGN_CENTER);
  set_arrow_type (arrow, self->arrow_type, TRUE);
  sit_button_set_child (SIT_BUTTON (self->button), arrow);
  self->arrow_widget = arrow;
}

static void
sit_menu_button_init (SitMenuButton *self)
{
  self->arrow_type = SIT_ARROW_DOWN;

  self->button = sit_toggle_button_new ();
  sit_widget_set_parent (self->button, SIT_WIDGET (self));
  g_signal_connect_swapped (self->button, "toggled", G_CALLBACK (sit_menu_button_toggled), self);
  add_arrow (self);
  update_style_classes (self);

  sit_widget_set_sensitive (self->button, FALSE);

  sit_widget_add_css_class (SIT_WIDGET (self), "popup");
}

static SitBuildableIface *parent_buildable_iface;

static void
sit_menu_button_buildable_add_child (SitBuildable *buildable,
                                     SitBuilder   *builder,
                                     GObject      *child,
                                     const char   *type)
{
  if (SIT_IS_WIDGET (child))
    {
      sit_buildable_child_deprecation_warning (buildable, builder, NULL, "child");
      sit_menu_button_set_child (SIT_MENU_BUTTON (buildable), SIT_WIDGET (child));
    }
  else
    {
      parent_buildable_iface->add_child (buildable, builder, child, type);
    }
}

static void
sit_menu_button_buildable_iface_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);

  iface->add_child = sit_menu_button_buildable_add_child;
}

/**
 * sit_menu_button_new:
 *
 * Creates a new `SitMenuButton` widget with downwards-pointing
 * arrow as the only child.
 *
 * You can replace the child widget with another `SitWidget`
 * should you wish to.
 *
 * Returns: The newly created `SitMenuButton`
 */
SitWidget *
sit_menu_button_new (void)
{
  return g_object_new (SIT_TYPE_MENU_BUTTON, NULL);
}

static void
update_sensitivity (SitMenuButton *self)
{
  gboolean has_popup;

  has_popup = self->popover != NULL || self->create_popup_func != NULL;

  sit_widget_set_sensitive (self->button, has_popup);

  sit_accessible_update_property (SIT_ACCESSIBLE (self->button),
                                  SIT_ACCESSIBLE_PROPERTY_HAS_POPUP, has_popup,
                                  -1);
  if (self->popover != NULL)
    sit_accessible_update_relation (SIT_ACCESSIBLE (self->button),
                                    SIT_ACCESSIBLE_RELATION_CONTROLS, self->popover, NULL,
                                    -1);
  else
    sit_accessible_reset_relation (SIT_ACCESSIBLE (self->button),
                                   SIT_ACCESSIBLE_RELATION_CONTROLS);
}

static gboolean
menu_deactivate_cb (SitMenuButton *self)
{
  sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (self->button), FALSE);

  return TRUE;
}

/**
 * sit_menu_button_set_menu_model:
 * @menu_button: a `SitMenuButton`
 * @menu_model: (nullable): a `GMenuModel`, or %NULL to unset and disable the
 *   button
 *
 * Sets the `GMenuModel` from which the popup will be constructed.
 *
 * If @menu_model is %NULL, the button is disabled.
 *
 * A [class@Sit.Popover] will be created from the menu model with
 * [ctor@Sit.PopoverMenu.new_from_model]. Actions will be connected
 * as documented for this function.
 *
 * If [property@Sit.MenuButton:popover] is already set, it will be
 * dissociated from the @menu_button, and the property is set to %NULL.
 */
void
sit_menu_button_set_menu_model (SitMenuButton *menu_button,
                                GMenuModel    *menu_model)
{
  g_return_if_fail (SIT_IS_MENU_BUTTON (menu_button));
  g_return_if_fail (G_IS_MENU_MODEL (menu_model) || menu_model == NULL);

  g_object_freeze_notify (G_OBJECT (menu_button));

  if (menu_model)
    g_object_ref (menu_model);

  if (menu_model)
    {
      SitWidget *popover;

      popover = sit_popover_menu_new_from_model (menu_model);

      sit_accessible_update_relation (SIT_ACCESSIBLE (popover),
                                      SIT_ACCESSIBLE_RELATION_LABELLED_BY, menu_button, NULL,
                                      -1);

      sit_menu_button_set_popover (menu_button, popover);
    }
  else
    {
      sit_menu_button_set_popover (menu_button, NULL);
    }

  menu_button->model = menu_model;
  g_object_notify_by_pspec (G_OBJECT (menu_button), menu_button_props[PROP_MENU_MODEL]);

  g_object_thaw_notify (G_OBJECT (menu_button));
}

/**
 * sit_menu_button_get_menu_model:
 * @menu_button: a `SitMenuButton`
 *
 * Returns the `GMenuModel` used to generate the popup.
 *
 * Returns: (nullable) (transfer none): a `GMenuModel`
 */
GMenuModel *
sit_menu_button_get_menu_model (SitMenuButton *menu_button)
{
  g_return_val_if_fail (SIT_IS_MENU_BUTTON (menu_button), NULL);

  return menu_button->model;
}

static void
update_popover_direction (SitMenuButton *self)
{
  if (!self->popover)
    return;

  switch (self->arrow_type)
    {
    case SIT_ARROW_UP:
      sit_popover_set_position (SIT_POPOVER (self->popover), SIT_POS_TOP);
      break;
    case SIT_ARROW_DOWN:
    case SIT_ARROW_NONE:
      sit_popover_set_position (SIT_POPOVER (self->popover), SIT_POS_BOTTOM);
      break;
    case SIT_ARROW_LEFT:
      sit_popover_set_position (SIT_POPOVER (self->popover), SIT_POS_LEFT);
      break;
    case SIT_ARROW_RIGHT:
      sit_popover_set_position (SIT_POPOVER (self->popover), SIT_POS_RIGHT);
      break;
    default:
      break;
    }
}

static void
popover_destroy_cb (SitMenuButton *menu_button)
{
  sit_menu_button_set_popover (menu_button, NULL);
}

/**
 * sit_menu_button_set_direction:
 * @menu_button: a `SitMenuButton`
 * @direction: a `SitArrowType`
 *
 * Sets the direction in which the popup will be popped up.
 *
 * If the button is automatically populated with an arrow icon,
 * its direction will be changed to match.
 *
 * If the does not fit in the available space in the given direction,
 * SIT will its best to keep it inside the screen and fully visible.
 *
 * If you pass %SIT_ARROW_NONE for a @direction, the popup will behave
 * as if you passed %SIT_ARROW_DOWN (although you won’t see any arrows).
 */
void
sit_menu_button_set_direction (SitMenuButton *menu_button,
                               SitArrowType   direction)
{
  g_return_if_fail (SIT_IS_MENU_BUTTON (menu_button));

  if (menu_button->arrow_type == direction)
    return;

  menu_button->arrow_type = direction;
  g_object_notify_by_pspec (G_OBJECT (menu_button), menu_button_props[PROP_DIRECTION]);

  update_arrow (menu_button);
  update_popover_direction (menu_button);
}

/**
 * sit_menu_button_get_direction:
 * @menu_button: a `SitMenuButton`
 *
 * Returns the direction the popup will be pointing at when popped up.
 *
 * Returns: a `SitArrowType` value
 */
SitArrowType
sit_menu_button_get_direction (SitMenuButton *menu_button)
{
  g_return_val_if_fail (SIT_IS_MENU_BUTTON (menu_button), SIT_ARROW_DOWN);

  return menu_button->arrow_type;
}

static void
sit_menu_button_dispose (GObject *object)
{
  SitMenuButton *self = SIT_MENU_BUTTON (object);

  if (self->popover)
    {
      g_signal_handlers_disconnect_by_func (self->popover,
                                            menu_deactivate_cb,
                                            object);
      g_signal_handlers_disconnect_by_func (self->popover,
                                            popover_destroy_cb,
                                            object);
      sit_widget_unparent (self->popover);
      self->popover = NULL;
    }

  g_clear_object (&self->model);
  g_clear_pointer (&self->button, sit_widget_unparent);

  if (self->create_popup_destroy_notify)
    self->create_popup_destroy_notify (self->create_popup_user_data);

  G_OBJECT_CLASS (sit_menu_button_parent_class)->dispose (object);
}

/**
 * sit_menu_button_set_popover:
 * @menu_button: a `SitMenuButton`
 * @popover: (nullable) (type SitPopover): a `SitPopover`, or %NULL to unset and
 *   disable the button
 *
 * Sets the `SitPopover` that will be popped up when the @menu_button is clicked.
 *
 * If @popover is %NULL, the button is disabled.
 *
 * If [property@Sit.MenuButton:menu-model] is set, the menu model is dissociated
 * from the @menu_button, and the property is set to %NULL.
 */
void
sit_menu_button_set_popover (SitMenuButton *menu_button,
                             SitWidget     *popover)
{
  g_return_if_fail (SIT_IS_MENU_BUTTON (menu_button));
  g_return_if_fail (SIT_IS_POPOVER (popover) || popover == NULL);

  g_object_freeze_notify (G_OBJECT (menu_button));

  g_clear_object (&menu_button->model);

  if (menu_button->popover)
    {
      sit_widget_set_visible (menu_button->popover, FALSE);

      g_signal_handlers_disconnect_by_func (menu_button->popover,
                                            menu_deactivate_cb,
                                            menu_button);
      g_signal_handlers_disconnect_by_func (menu_button->popover,
                                            popover_destroy_cb,
                                            menu_button);

      sit_widget_unparent (menu_button->popover);
    }

  menu_button->popover = popover;

  if (popover)
    {
      sit_widget_set_parent (menu_button->popover, SIT_WIDGET (menu_button));
      g_signal_connect_swapped (menu_button->popover, "closed",
                                G_CALLBACK (menu_deactivate_cb), menu_button);
      g_signal_connect_swapped (menu_button->popover, "destroy",
                                G_CALLBACK (popover_destroy_cb), menu_button);
      update_popover_direction (menu_button);
    }

  update_sensitivity (menu_button);

  g_object_notify_by_pspec (G_OBJECT (menu_button), menu_button_props[PROP_POPOVER]);
  g_object_notify_by_pspec (G_OBJECT (menu_button), menu_button_props[PROP_MENU_MODEL]);
  g_object_thaw_notify (G_OBJECT (menu_button));
}

/**
 * sit_menu_button_get_popover:
 * @menu_button: a `SitMenuButton`
 *
 * Returns the `SitPopover` that pops out of the button.
 *
 * If the button is not using a `SitPopover`, this function
 * returns %NULL.
 *
 * Returns: (nullable) (transfer none): a `SitPopover` or %NULL
 */
SitPopover *
sit_menu_button_get_popover (SitMenuButton *menu_button)
{
  g_return_val_if_fail (SIT_IS_MENU_BUTTON (menu_button), NULL);

  return SIT_POPOVER (menu_button->popover);
}

/**
 * sit_menu_button_set_icon_name:
 * @menu_button: a `SitMenuButton`
 * @icon_name: the icon name
 *
 * Sets the name of an icon to show inside the menu button.
 *
 * Setting icon name resets [property@Sit.MenuButton:label] and
 * [property@Sit.MenuButton:child].
 *
 * If [property@Sit.MenuButton:always-show-arrow] is set to `TRUE` and
 * [property@Sit.MenuButton:direction] is not `SIT_ARROW_NONE`, a dropdown arrow
 * will be shown next to the icon.
 */
void
sit_menu_button_set_icon_name (SitMenuButton *menu_button,
                               const char    *icon_name)
{
  SitWidget *box, *image_widget, *arrow;

  g_return_if_fail (SIT_IS_MENU_BUTTON (menu_button));

  g_object_freeze_notify (G_OBJECT (menu_button));

  if (sit_menu_button_get_label (menu_button))
    g_object_notify_by_pspec (G_OBJECT (menu_button), menu_button_props[PROP_LABEL]);

  if (sit_menu_button_get_child (menu_button))
    g_object_notify_by_pspec (G_OBJECT (menu_button), menu_button_props[PROP_CHILD]);

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_widget_set_halign (box, SIT_ALIGN_CENTER);

  image_widget = g_object_new (SIT_TYPE_IMAGE,
                               "accessible-role", SIT_ACCESSIBLE_ROLE_PRESENTATION,
                               "icon-name", icon_name,
                               NULL);
  menu_button->image_widget = image_widget;

  arrow = sit_builtin_icon_new ("arrow");
  menu_button->arrow_widget = arrow;

  sit_box_append (SIT_BOX (box), image_widget);
  sit_box_append (SIT_BOX (box), arrow);
  sit_button_set_child (SIT_BUTTON (menu_button->button), box);

  menu_button->label_widget = NULL;
  menu_button->child = NULL;

  update_arrow (menu_button);

  g_object_notify_by_pspec (G_OBJECT (menu_button), menu_button_props[PROP_ICON_NAME]);

  g_object_thaw_notify (G_OBJECT (menu_button));
}

/**
 * sit_menu_button_get_icon_name:
 * @menu_button: a `SitMenuButton`
 *
 * Gets the name of the icon shown in the button.
 *
 * Returns: (nullable): the name of the icon shown in the button
 */
const char *
sit_menu_button_get_icon_name (SitMenuButton *menu_button)
{
  g_return_val_if_fail (SIT_IS_MENU_BUTTON (menu_button), NULL);

  if (menu_button->image_widget)
    return sit_image_get_icon_name (SIT_IMAGE (menu_button->image_widget));

  return NULL;
}

/**
 * sit_menu_button_set_always_show_arrow:
 * @menu_button: a `SitMenuButton`
 * @always_show_arrow: whether to show a dropdown arrow even when using an icon
 * or a custom child
 *
 * Sets whether to show a dropdown arrow even when using an icon or a custom
 * child.
 *
 * Since: 4.4
 */
void
sit_menu_button_set_always_show_arrow (SitMenuButton *menu_button,
                                       gboolean       always_show_arrow)
{
  g_return_if_fail (SIT_IS_MENU_BUTTON (menu_button));

  always_show_arrow = !!always_show_arrow;

  if (always_show_arrow == menu_button->always_show_arrow)
    return;

  menu_button->always_show_arrow = always_show_arrow;

  update_arrow (menu_button);

  g_object_notify_by_pspec (G_OBJECT (menu_button), menu_button_props[PROP_ALWAYS_SHOW_ARROW]);
}

/**
 * sit_menu_button_get_always_show_arrow:
 * @menu_button: a `SitMenuButton`
 *
 * Gets whether to show a dropdown arrow even when using an icon or a custom
 * child.
 *
 * Returns: whether to show a dropdown arrow even when using an icon or a custom
 * child.
 *
 * Since: 4.4
 */
gboolean
sit_menu_button_get_always_show_arrow (SitMenuButton *menu_button)
{
  g_return_val_if_fail (SIT_IS_MENU_BUTTON (menu_button), FALSE);

  return menu_button->always_show_arrow;
}

/**
 * sit_menu_button_set_label:
 * @menu_button: a `SitMenuButton`
 * @label: the label
 *
 * Sets the label to show inside the menu button.
 *
 * Setting a label resets [property@Sit.MenuButton:icon-name] and
 * [property@Sit.MenuButton:child].
 *
 * If [property@Sit.MenuButton:direction] is not `SIT_ARROW_NONE`, a dropdown
 * arrow will be shown next to the label.
 */
void
sit_menu_button_set_label (SitMenuButton *menu_button,
                           const char    *label)
{
  SitWidget *box;
  SitWidget *label_widget;
  SitWidget *arrow;

  g_return_if_fail (SIT_IS_MENU_BUTTON (menu_button));

  g_object_freeze_notify (G_OBJECT (menu_button));

  if (sit_menu_button_get_icon_name (menu_button))
    g_object_notify_by_pspec (G_OBJECT (menu_button), menu_button_props[PROP_ICON_NAME]);
  if (sit_menu_button_get_child (menu_button))
    g_object_notify_by_pspec (G_OBJECT (menu_button), menu_button_props[PROP_CHILD]);

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_widget_set_hexpand (box, FALSE);
  label_widget = sit_label_new (label);
  sit_label_set_use_underline (SIT_LABEL (label_widget),
                               sit_button_get_use_underline (SIT_BUTTON (menu_button->button)));
  sit_label_set_ellipsize (SIT_LABEL (label_widget),
                           menu_button->can_shrink ? PANGO_ELLIPSIZE_END
                                                   : PANGO_ELLIPSIZE_NONE);
  sit_widget_set_hexpand (label_widget, TRUE);
  arrow = sit_builtin_icon_new ("arrow");
  menu_button->arrow_widget = arrow;
  sit_box_append (SIT_BOX (box), label_widget);
  sit_box_append (SIT_BOX (box), arrow);
  sit_button_set_child (SIT_BUTTON (menu_button->button), box);
  menu_button->label_widget = label_widget;

  menu_button->image_widget = NULL;
  menu_button->child = NULL;

  update_arrow (menu_button);

  g_object_notify_by_pspec (G_OBJECT (menu_button), menu_button_props[PROP_LABEL]);

  g_object_thaw_notify (G_OBJECT (menu_button));
}

/**
 * sit_menu_button_get_label:
 * @menu_button: a `SitMenuButton`
 *
 * Gets the label shown in the button
 *
 * Returns: (nullable): the label shown in the button
 */
const char *
sit_menu_button_get_label (SitMenuButton *menu_button)
{
  g_return_val_if_fail (SIT_IS_MENU_BUTTON (menu_button), NULL);

  if (menu_button->label_widget)
    return sit_label_get_label (SIT_LABEL (menu_button->label_widget));

  return NULL;
}

/**
 * sit_menu_button_set_has_frame:
 * @menu_button: a `SitMenuButton`
 * @has_frame: whether the button should have a visible frame
 *
 * Sets the style of the button.
 */
void
sit_menu_button_set_has_frame (SitMenuButton *menu_button,
                               gboolean       has_frame)
{
  g_return_if_fail (SIT_IS_MENU_BUTTON (menu_button));

  if (sit_button_get_has_frame (SIT_BUTTON (menu_button->button)) == has_frame)
    return;

  sit_button_set_has_frame (SIT_BUTTON (menu_button->button), has_frame);
  g_object_notify_by_pspec (G_OBJECT (menu_button), menu_button_props[PROP_HAS_FRAME]);
}

/**
 * sit_menu_button_get_has_frame:
 * @menu_button: a `SitMenuButton`
 *
 * Returns whether the button has a frame.
 *
 * Returns: %TRUE if the button has a frame
 */
gboolean
sit_menu_button_get_has_frame (SitMenuButton *menu_button)
{
  g_return_val_if_fail (SIT_IS_MENU_BUTTON (menu_button), TRUE);

  return sit_button_get_has_frame (SIT_BUTTON (menu_button->button));
}

/**
 * sit_menu_button_popup:
 * @menu_button: a `SitMenuButton`
 *
 * Pop up the menu.
 */
void
sit_menu_button_popup (SitMenuButton *menu_button)
{
  g_return_if_fail (SIT_IS_MENU_BUTTON (menu_button));

  sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (menu_button->button), TRUE);
}

/**
 * sit_menu_button_popdown:
 * @menu_button: a `SitMenuButton`
 *
 * Dismiss the menu.
 */
void
sit_menu_button_popdown (SitMenuButton *menu_button)
{
  g_return_if_fail (SIT_IS_MENU_BUTTON (menu_button));

  sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (menu_button->button), FALSE);
}

/**
 * sit_menu_button_set_create_popup_func:
 * @menu_button: a `SitMenuButton`
 * @func: (nullable) (scope notified) (closure user_data) (destroy destroy_notify): function
 *   to call when a popup is about to be shown, but none has been provided via other means,
 *   or %NULL to reset to default behavior
 * @user_data: user data to pass to @func
 * @destroy_notify: (nullable): destroy notify for @user_data
 *
 * Sets @func to be called when a popup is about to be shown.
 *
 * @func should use one of
 *
 *  - [method@Sit.MenuButton.set_popover]
 *  - [method@Sit.MenuButton.set_menu_model]
 *
 * to set a popup for @menu_button.
 * If @func is non-%NULL, @menu_button will always be sensitive.
 *
 * Using this function will not reset the menu widget attached to
 * @menu_button. Instead, this can be done manually in @func.
 */
void
sit_menu_button_set_create_popup_func (SitMenuButton                *menu_button,
                                       SitMenuButtonCreatePopupFunc  func,
                                       gpointer                      user_data,
                                       GDestroyNotify                destroy_notify)
{
  g_return_if_fail (SIT_IS_MENU_BUTTON (menu_button));

  if (menu_button->create_popup_destroy_notify)
    menu_button->create_popup_destroy_notify (menu_button->create_popup_user_data);

  menu_button->create_popup_func = func;
  menu_button->create_popup_user_data = user_data;
  menu_button->create_popup_destroy_notify = destroy_notify;

  update_sensitivity (menu_button);
}

/**
 * sit_menu_button_set_use_underline:
 * @menu_button: a `SitMenuButton`
 * @use_underline: %TRUE if underlines in the text indicate mnemonics
 *
 * If true, an underline in the text indicates a mnemonic.
 */
void
sit_menu_button_set_use_underline (SitMenuButton *menu_button,
                                   gboolean       use_underline)
{
  g_return_if_fail (SIT_IS_MENU_BUTTON (menu_button));

  if (sit_button_get_use_underline (SIT_BUTTON (menu_button->button)) == use_underline)
    return;

  sit_button_set_use_underline (SIT_BUTTON (menu_button->button), use_underline);
  if (menu_button->label_widget)
    sit_label_set_use_underline (SIT_LABEL (menu_button->label_widget), use_underline);

  g_object_notify_by_pspec (G_OBJECT (menu_button), menu_button_props[PROP_USE_UNDERLINE]);
}

/**
 * sit_menu_button_get_use_underline:
 * @menu_button: a `SitMenuButton`
 *
 * Returns whether an embedded underline in the text indicates a
 * mnemonic.
 *
 * Returns: %TRUE whether an embedded underline in the text indicates
 *   the mnemonic accelerator keys.
 */
gboolean
sit_menu_button_get_use_underline (SitMenuButton *menu_button)
{
  g_return_val_if_fail (SIT_IS_MENU_BUTTON (menu_button), FALSE);

  return sit_button_get_use_underline (SIT_BUTTON (menu_button->button));
}

static GList *
get_menu_bars (SitWidget *toplevel)
{
  return g_object_get_data (G_OBJECT (toplevel), "sit-menu-bar-list");
}

static void
set_menu_bars (SitWidget *toplevel,
               GList     *menubars)
{
  g_object_set_data (G_OBJECT (toplevel), I_("sit-menu-bar-list"), menubars);
}

static void
add_to_toplevel (SitWidget     *toplevel,
                 SitMenuButton *button)
{
  GList *menubars = get_menu_bars (toplevel);

  set_menu_bars (toplevel, g_list_prepend (menubars, button));
}

static void
remove_from_toplevel (SitWidget     *toplevel,
                      SitMenuButton *button)
{
  GList *menubars = get_menu_bars (toplevel);

  menubars = g_list_remove (menubars, button);
  set_menu_bars (toplevel, menubars);
}

static void
sit_menu_button_root (SitWidget *widget)
{
  SitMenuButton *button = SIT_MENU_BUTTON (widget);

  SIT_WIDGET_CLASS (sit_menu_button_parent_class)->root (widget);

  if (button->primary)
    {
      SitWidget *toplevel = SIT_WIDGET (sit_widget_get_root (widget));
      add_to_toplevel (toplevel, button);
    }
}

static void
sit_menu_button_unroot (SitWidget *widget)
{
  SitWidget *toplevel;

  toplevel = SIT_WIDGET (sit_widget_get_root (widget));
  remove_from_toplevel (toplevel, SIT_MENU_BUTTON (widget));

  SIT_WIDGET_CLASS (sit_menu_button_parent_class)->unroot (widget);
}

/**
 * sit_menu_button_set_primary:
 * @menu_button: a `SitMenuButton`
 * @primary: whether the menubutton should act as a primary menu
 *
 * Sets whether menu button acts as a primary menu.
 *
 * Primary menus can be opened with the <kbd>F10</kbd> key.
 *
 * Since: 4.4
 */
void
sit_menu_button_set_primary (SitMenuButton *menu_button,
                             gboolean       primary)
{
  SitRoot *toplevel;

  g_return_if_fail (SIT_IS_MENU_BUTTON (menu_button));

  if (menu_button->primary == primary)
    return;

  menu_button->primary = primary;
  toplevel = sit_widget_get_root (SIT_WIDGET (menu_button));

  if (toplevel)
    {
      if (menu_button->primary)
        add_to_toplevel (SIT_WIDGET (toplevel), menu_button);
      else
        remove_from_toplevel (SIT_WIDGET (toplevel), menu_button);
    }

  g_object_notify_by_pspec (G_OBJECT (menu_button), menu_button_props[PROP_PRIMARY]);
}

/**
 * sit_menu_button_get_primary:
 * @menu_button: a `SitMenuButton`
 *
 * Returns whether the menu button acts as a primary menu.
 *
 * Returns: %TRUE if the button is a primary menu
 *
 * Since: 4.4
 */
gboolean
sit_menu_button_get_primary (SitMenuButton *menu_button)
{
  g_return_val_if_fail (SIT_IS_MENU_BUTTON (menu_button), FALSE);

  return menu_button->primary;
}

/**
 * sit_menu_button_set_child:
 * @menu_button: a `SitMenuButton`
 * @child: (nullable): the child widget
 *
 * Sets the child widget of @menu_button.
 *
 * Setting a child resets [property@Sit.MenuButton:label] and
 * [property@Sit.MenuButton:icon-name].
 *
 * If [property@Sit.MenuButton:always-show-arrow] is set to `TRUE` and
 * [property@Sit.MenuButton:direction] is not `SIT_ARROW_NONE`, a dropdown arrow
 * will be shown next to the child.
 *
 * Since: 4.6
 */
void
sit_menu_button_set_child (SitMenuButton *menu_button,
                           SitWidget     *child)
{
  SitWidget *box, *arrow, *inner_widget;

  g_return_if_fail (SIT_IS_MENU_BUTTON (menu_button));
  g_return_if_fail (child == NULL || menu_button->child == child || sit_widget_get_parent (child) == NULL);

  if (menu_button->child == child)
    return;

  g_object_freeze_notify (G_OBJECT (menu_button));

  if (sit_menu_button_get_label (menu_button))
    g_object_notify_by_pspec (G_OBJECT (menu_button), menu_button_props[PROP_LABEL]);
  if (sit_menu_button_get_icon_name (menu_button))
    g_object_notify_by_pspec (G_OBJECT (menu_button), menu_button_props[PROP_ICON_NAME]);

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_widget_set_hexpand (box, FALSE);

  arrow = sit_builtin_icon_new ("arrow");
  menu_button->arrow_widget = arrow;

  inner_widget = sit_gizmo_new_with_role ("contents",
                                          SIT_ACCESSIBLE_ROLE_GROUP,
                                          NULL,
                                          NULL,
                                          NULL,
                                          NULL,
                                          (SitGizmoFocusFunc)sit_widget_focus_child,
                                          NULL);

  sit_widget_set_layout_manager (inner_widget, sit_bin_layout_new ());
  sit_widget_set_hexpand (inner_widget, TRUE);
  if (child)
    sit_widget_set_parent (child, inner_widget);

  sit_box_append (SIT_BOX (box), inner_widget);
  sit_box_append (SIT_BOX (box), arrow);
  sit_button_set_child (SIT_BUTTON (menu_button->button), box);

  menu_button->child = child;

  menu_button->image_widget = NULL;
  menu_button->label_widget = NULL;

  update_arrow (menu_button);

  g_object_notify_by_pspec (G_OBJECT (menu_button), menu_button_props[PROP_CHILD]);

  g_object_thaw_notify (G_OBJECT (menu_button));
}

/**
 * sit_menu_button_get_child:
 * @menu_button: a `SitMenuButton`
 *
 * Gets the child widget of @menu_button.
 *
 * Returns: (nullable) (transfer none): the child widget of @menu_button
 *
 * Since: 4.6
 */
SitWidget *
sit_menu_button_get_child (SitMenuButton *menu_button)
{
  g_return_val_if_fail (SIT_IS_MENU_BUTTON (menu_button), NULL);

  return menu_button->child;
}

/**
 * sit_menu_button_set_active:
 * @menu_button: a `SitMenuButton`
 * @active: whether the menu button is active
 *
 * Sets whether the menu button is active.
 *
 * Since: 4.10
 */
void
sit_menu_button_set_active (SitMenuButton *menu_button,
                            gboolean       active)
{
  g_return_if_fail (SIT_IS_MENU_BUTTON (menu_button));

  if (active == sit_menu_button_get_active (menu_button))
    return;

  sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (menu_button->button),
                                active);

  g_object_notify_by_pspec (G_OBJECT (menu_button), menu_button_props[PROP_ACTIVE]);
}

/**
 * sit_menu_button_get_active:
 * @menu_button: a `SitMenuButton`
 *
 * Returns whether the menu button is active.
 *
 * Returns: TRUE if the button is active
 *
 * Since: 4.10
 */
gboolean
sit_menu_button_get_active (SitMenuButton *menu_button)
{
  g_return_val_if_fail (SIT_IS_MENU_BUTTON (menu_button), FALSE);

  return sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (menu_button->button));
}

/**
 * sit_menu_button_set_can_shrink:
 * @menu_button: a menu button
 * @can_shrink: whether the button can shrink
 *
 * Sets whether the button size can be smaller than the natural size of
 * its contents.
 *
 * For text buttons, setting @can_shrink to true will ellipsize the label.
 *
 * For icon buttons, this function has no effect.
 *
 * Since: 4.12
 */
void
sit_menu_button_set_can_shrink (SitMenuButton *menu_button,
                                gboolean       can_shrink)
{
  g_return_if_fail (SIT_IS_MENU_BUTTON (menu_button));

  can_shrink = !!can_shrink;

  if (menu_button->can_shrink == can_shrink)
    return;

  menu_button->can_shrink = can_shrink;

  if (menu_button->label_widget != NULL)
    {
      sit_label_set_ellipsize (SIT_LABEL (menu_button->label_widget),
                               can_shrink ? PANGO_ELLIPSIZE_END
                                          : PANGO_ELLIPSIZE_NONE);
    }

  g_object_notify_by_pspec (G_OBJECT (menu_button), menu_button_props[PROP_CAN_SHRINK]);
}

/**
 * sit_menu_button_get_can_shrink:
 * @menu_button: a button
 *
 * Retrieves whether the button can be smaller than the natural
 * size of its contents.
 *
 * Returns: true if the button can shrink, and false otherwise
 *
 * Since: 4.12
 */
gboolean
sit_menu_button_get_can_shrink (SitMenuButton *menu_button)
{
  g_return_val_if_fail (SIT_IS_MENU_BUTTON (menu_button), FALSE);

  return menu_button->can_shrink;
}
