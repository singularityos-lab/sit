/* GTK - The GIMP Toolkit
 * Copyright (C) 2019 Red Hat, Inc.
 *
 * Authors:
 * - Matthias Clasen <mclasen@redhat.com>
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

#include "config.h"

#include "sitpasswordentryprivate.h"

#include "sitaccessibleprivate.h"
#include "sittextprivate.h"
#include "siteditable.h"
#include "siteventcontrollerkey.h"
#include "sitgestureclick.h"
#include <glib/gi18n-lib.h>
#include "sitmarshalers.h"
#include "sitpasswordentrybuffer.h"
#include "sitprivate.h"
#include "sitwidgetprivate.h"
#include "sitcsspositionvalueprivate.h"
#include "sitcssnodeprivate.h"
#include "sitjoinedmenuprivate.h"


/**
 * SitPasswordEntry:
 *
 * A single-line text entry widget for entering passwords and other secrets.
 *
 * <picture>
 *   <source srcset="password-entry-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitPasswordEntry" src="password-entry.png">
 * </picture>
 *
 * It does not show its contents in clear text, does not allow to copy it
 * to the clipboard, and it shows a warning when Caps Lock is engaged. If
 * the underlying platform allows it, `SitPasswordEntry` will also place
 * the text in a non-pageable memory area, to avoid it being written out
 * to disk by the operating system.
 *
 * Optionally, it can offer a way to reveal the contents in clear text.
 *
 * `SitPasswordEntry` provides only minimal API and should be used with
 * the [iface@Sit.Editable] API.
 *
 * # CSS Nodes
 *
 * ```
 * entry.password
 * ╰── text
 *     ├── image.caps-lock-indicator
 *     ┊
 * ```
 *
 * `SitPasswordEntry` has a single CSS node with name entry that carries
 * a .passwordstyle class. The text Css node below it has a child with
 * name image and style class .caps-lock-indicator for the Caps Lock
 * icon, and possibly other children.
 *
 * # Accessibility
 *
 * `SitPasswordEntry` uses the [enum@Sit.AccessibleRole.text_box] role.
 */

struct _SitPasswordEntry
{
  SitWidget parent_instance;

  SitWidget *entry;
  SitWidget *icon;
  SitWidget *peek_icon;
  SitDevice *keyboard;
  GMenuModel *extra_menu;
};

struct _SitPasswordEntryClass
{
  SitWidgetClass parent_class;
};

enum {
  ACTIVATE,
  LAST_SIGNAL
};

static guint signals[LAST_SIGNAL] = { 0, };

enum {
  PROP_PLACEHOLDER_TEXT = 1,
  PROP_ACTIVATES_DEFAULT,
  PROP_SHOW_PEEK_ICON,
  PROP_EXTRA_MENU,
  NUM_PROPERTIES 
};

static GParamSpec *props[NUM_PROPERTIES] = { NULL, };

static void sit_password_entry_editable_init (SitEditableInterface *iface);
static void sit_password_entry_accessible_init (SitAccessibleInterface *iface);

G_DEFINE_TYPE_WITH_CODE (SitPasswordEntry, sit_password_entry, SIT_TYPE_WIDGET,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_ACCESSIBLE, sit_password_entry_accessible_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_EDITABLE, sit_password_entry_editable_init))

static void
caps_lock_state_changed (SitDevice  *device,
                         GParamSpec *pspec,
                        SitWidget   *widget)
{
  SitPasswordEntry *entry = SIT_PASSWORD_ENTRY (widget);

  sit_widget_set_visible (entry->icon, sit_editable_get_editable (SIT_EDITABLE (entry)) &&
                                       sit_widget_has_focus (entry->entry) &&
                                       !sit_text_get_visibility (SIT_TEXT (entry->entry)) &&
                                       sit_device_get_caps_lock_state (device));
}

static void
focus_changed (SitWidget *widget)
{
  SitPasswordEntry *entry = SIT_PASSWORD_ENTRY (widget);

  if (entry->keyboard)
    caps_lock_state_changed (entry->keyboard, NULL, widget);
}

static void
sit_password_entry_icon_press (SitGesture *gesture)
{
  sit_gesture_set_state (gesture, SIT_EVENT_SEQUENCE_CLAIMED);
}

/*< private >
 * sit_password_entry_toggle_peek:
 * @entry: a `SitPasswordEntry`
 *
 * Toggles the text visibility.
 */
void
sit_password_entry_toggle_peek (SitPasswordEntry *entry)
{
  gboolean visibility;

  visibility = sit_text_get_visibility (SIT_TEXT (entry->entry));
  sit_text_set_visibility (SIT_TEXT (entry->entry), !visibility);
}

static void
visibility_toggled (GObject          *object,
                    GParamSpec       *pspec,
                    SitPasswordEntry *entry)
{
  if (sit_text_get_visibility (SIT_TEXT (entry->entry)))
    {
      sit_image_set_from_icon_name (SIT_IMAGE (entry->peek_icon), "view-conceal-symbolic");
      sit_widget_set_tooltip_text (entry->peek_icon, _("Hide Text"));
    }
  else
    {
      sit_image_set_from_icon_name (SIT_IMAGE (entry->peek_icon), "view-reveal-symbolic");
      sit_widget_set_tooltip_text (entry->peek_icon, _("Show Text"));
    }

  if (entry->keyboard)
    caps_lock_state_changed (entry->keyboard, NULL, SIT_WIDGET (entry));
}

static void
activate_cb (SitPasswordEntry *entry)
{
  g_signal_emit (entry, signals[ACTIVATE], 0);
}

static void
catchall_click_press (SitGestureClick *gesture,
                      int              n_press,
                      double           x,
                      double           y,
                      gpointer         user_data)
{
  sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_CLAIMED);
}

static void
sit_password_entry_init (SitPasswordEntry *entry)
{
  SitGesture *catchall;
  SitEntryBuffer *buffer = sit_password_entry_buffer_new ();

  entry->entry = sit_text_new ();
  sit_text_set_buffer (SIT_TEXT (entry->entry), buffer);
  sit_text_set_visibility (SIT_TEXT (entry->entry), FALSE);
  sit_text_set_input_purpose (SIT_TEXT (entry->entry), SIT_INPUT_PURPOSE_PASSWORD);
  sit_widget_set_parent (entry->entry, SIT_WIDGET (entry));
  sit_editable_init_delegate (SIT_EDITABLE (entry));
  g_signal_connect_swapped (entry->entry, "notify::has-focus", G_CALLBACK (focus_changed), entry);
  g_signal_connect_swapped (entry->entry, "activate", G_CALLBACK (activate_cb), entry);

  entry->icon = g_object_new (SIT_TYPE_IMAGE,
                              "icon-name", "caps-lock-symbolic",
                              "accessible-role", SIT_ACCESSIBLE_ROLE_ALERT,
                              NULL);
  sit_widget_set_tooltip_text (entry->icon, _("Caps Lock is on"));
  sit_widget_add_css_class (entry->icon, "caps-lock-indicator");
  sit_widget_set_cursor (entry->icon, sit_widget_get_cursor (entry->entry));
  sit_widget_set_parent (entry->icon, SIT_WIDGET (entry));

  catchall = sit_gesture_click_new ();
  g_signal_connect (catchall, "pressed",
                    G_CALLBACK (catchall_click_press), entry);
  sit_widget_add_controller (SIT_WIDGET (entry),
                             SIT_EVENT_CONTROLLER (catchall));

  sit_widget_add_css_class (SIT_WIDGET (entry), I_("password"));

  sit_password_entry_set_extra_menu (entry, NULL);

  /* Transfer ownership to the SitText widget */
  g_object_unref (buffer);
}

static void
sit_password_entry_realize (SitWidget *widget)
{
  SitPasswordEntry *entry = SIT_PASSWORD_ENTRY (widget);
  SitSeat *seat;

  SIT_WIDGET_CLASS (sit_password_entry_parent_class)->realize (widget);

  seat = sit_display_get_default_seat (sit_widget_get_display (widget));
  if (seat)
    entry->keyboard = sit_seat_get_keyboard (seat);

  if (entry->keyboard)
    {
      g_signal_connect (entry->keyboard, "notify::caps-lock-state",
                        G_CALLBACK (caps_lock_state_changed), entry);
      caps_lock_state_changed (entry->keyboard, NULL, widget);
    }
}

static void
sit_password_entry_unrealize (SitWidget *widget)
{
  SitPasswordEntry *entry = SIT_PASSWORD_ENTRY (widget);

  if (entry->keyboard)
    {
      g_signal_handlers_disconnect_by_func (entry->keyboard, caps_lock_state_changed, entry);
      entry->keyboard = NULL;
    }

  SIT_WIDGET_CLASS (sit_password_entry_parent_class)->unrealize (widget);
}

static void
sit_password_entry_dispose (GObject *object)
{
  SitPasswordEntry *entry = SIT_PASSWORD_ENTRY (object);

  if (entry->entry)
    sit_editable_finish_delegate (SIT_EDITABLE (entry));

  g_clear_pointer (&entry->entry, sit_widget_unparent);
  g_clear_pointer (&entry->icon, sit_widget_unparent);
  g_clear_pointer (&entry->peek_icon, sit_widget_unparent);
  g_clear_object (&entry->extra_menu);

  G_OBJECT_CLASS (sit_password_entry_parent_class)->dispose (object);
}

static void
sit_password_entry_set_property (GObject      *object,
                                 guint         prop_id,
                                 const GValue *value,
                                 GParamSpec   *pspec)
{
  SitPasswordEntry *entry = SIT_PASSWORD_ENTRY (object);
  const char *text;

  if (sit_editable_delegate_set_property (object, prop_id, value, pspec))
    {
      if (prop_id == NUM_PROPERTIES + SIT_EDITABLE_PROP_EDITABLE)
        {
          sit_accessible_update_property (SIT_ACCESSIBLE (entry),
                                          SIT_ACCESSIBLE_PROPERTY_READ_ONLY, !g_value_get_boolean (value),
                                          -1);
        }
      return;
    }

  switch (prop_id)
    {
    case PROP_PLACEHOLDER_TEXT:
      text = g_value_get_string (value);
      sit_text_set_placeholder_text (SIT_TEXT (entry->entry), text);
      sit_accessible_update_property (SIT_ACCESSIBLE (entry),
                                      SIT_ACCESSIBLE_PROPERTY_PLACEHOLDER, text,
                                      -1);
      break;

    case PROP_ACTIVATES_DEFAULT:
      if (sit_text_get_activates_default (SIT_TEXT (entry->entry)) != g_value_get_boolean (value))
        {
          sit_text_set_activates_default (SIT_TEXT (entry->entry), g_value_get_boolean (value));
          g_object_notify_by_pspec (object, pspec);
        }
      break;

    case PROP_SHOW_PEEK_ICON:
      sit_password_entry_set_show_peek_icon (entry, g_value_get_boolean (value));
      break;

    case PROP_EXTRA_MENU:
      sit_password_entry_set_extra_menu (entry, g_value_get_object (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_password_entry_get_property (GObject    *object,
                                 guint       prop_id,
                                 GValue     *value,
                                 GParamSpec *pspec)
{
  SitPasswordEntry *entry = SIT_PASSWORD_ENTRY (object);

  if (sit_editable_delegate_get_property (object, prop_id, value, pspec))
    return;

  switch (prop_id)
    {
    case PROP_PLACEHOLDER_TEXT:
      g_value_set_string (value, sit_text_get_placeholder_text (SIT_TEXT (entry->entry)));
      break;

    case PROP_ACTIVATES_DEFAULT:
      g_value_set_boolean (value, sit_text_get_activates_default (SIT_TEXT (entry->entry)));
      break;

    case PROP_SHOW_PEEK_ICON:
      g_value_set_boolean (value, sit_password_entry_get_show_peek_icon (entry));
      break;

    case PROP_EXTRA_MENU:
      g_value_set_object (value, entry->extra_menu);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_password_entry_measure (SitWidget      *widget,
                            SitOrientation  orientation,
                            int             for_size,
                            int            *minimum,
                            int            *natural,
                            int            *minimum_baseline,
                            int            *natural_baseline)
{
  SitPasswordEntry *entry = SIT_PASSWORD_ENTRY (widget);
  int icon_min = 0, icon_nat = 0;

  sit_widget_measure (entry->entry, orientation, for_size,
                      minimum, natural,
                      minimum_baseline, natural_baseline);

  if (entry->icon && sit_widget_get_visible (entry->icon))
    sit_widget_measure (entry->icon, orientation, for_size,
                        &icon_min, &icon_nat,
                        NULL, NULL);

  if (entry->peek_icon && sit_widget_get_visible (entry->peek_icon))
    sit_widget_measure (entry->peek_icon, orientation, for_size,
                        &icon_min, &icon_nat,
                        NULL, NULL);
}

static void
sit_password_entry_size_allocate (SitWidget *widget,
                                  int        width,
                                  int        height,
                                  int        baseline)
{
  SitPasswordEntry *entry = SIT_PASSWORD_ENTRY (widget);
  SitCssStyle *style = sit_css_node_get_style (sit_widget_get_css_node (widget));
  int icon_min = 0, icon_nat = 0;
  int peek_min = 0, peek_nat = 0;
  int text_width;
  int spacing;

  spacing = _sit_css_position_value_get_x (style->size->border_spacing, 100);

  if (entry->icon && sit_widget_get_visible (entry->icon))
    sit_widget_measure (entry->icon, SIT_ORIENTATION_HORIZONTAL, -1,
                        &icon_min, &icon_nat,
                        NULL, NULL);

  if (entry->peek_icon && sit_widget_get_visible (entry->peek_icon))
    sit_widget_measure (entry->peek_icon, SIT_ORIENTATION_HORIZONTAL, -1,
                        &peek_min, &peek_nat,
                        NULL, NULL);

  text_width = width - (icon_nat + (icon_nat > 0 ? spacing : 0))
                     - (peek_nat + (peek_nat > 0 ? spacing : 0));

  sit_widget_size_allocate (entry->entry,
                            &(SitAllocation) { 0, 0, text_width, height },
                            baseline);

  if (entry->icon && sit_widget_get_visible (entry->icon))
    sit_widget_size_allocate (entry->icon,
                              &(SitAllocation) { text_width + spacing, 0, icon_nat, height },
                              baseline);

  if (entry->peek_icon && sit_widget_get_visible (entry->peek_icon))
    sit_widget_size_allocate (entry->peek_icon,
                              &(SitAllocation) { text_width + spacing + icon_nat + (icon_nat > 0 ? spacing : 0), 0, peek_nat, height },
                              baseline);
}

static gboolean
sit_password_entry_mnemonic_activate (SitWidget *widget,
                                      gboolean   group_cycling)
{
  SitPasswordEntry *entry = SIT_PASSWORD_ENTRY (widget);

  sit_widget_grab_focus (entry->entry);

  return TRUE;
}

static void
sit_password_entry_class_init (SitPasswordEntryClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->dispose = sit_password_entry_dispose;
  object_class->get_property = sit_password_entry_get_property;
  object_class->set_property = sit_password_entry_set_property;

  widget_class->realize = sit_password_entry_realize;
  widget_class->unrealize = sit_password_entry_unrealize;
  widget_class->measure = sit_password_entry_measure;
  widget_class->size_allocate = sit_password_entry_size_allocate;
  widget_class->mnemonic_activate = sit_password_entry_mnemonic_activate;
  widget_class->grab_focus = sit_widget_grab_focus_child;
  widget_class->focus = sit_widget_focus_child;

  /**
   * SitPasswordEntry:placeholder-text:
   *
   * The text that will be displayed in the `SitPasswordEntry`
   * when it is empty and unfocused.
   */
  props[PROP_PLACEHOLDER_TEXT] =
      g_param_spec_string ("placeholder-text", NULL, NULL,
                           NULL,
                           SIT_PARAM_READWRITE);

  /**
   * SitPasswordEntry:activates-default:
   *
   * Whether to activate the default widget when Enter is pressed.
   */
  props[PROP_ACTIVATES_DEFAULT] =
      g_param_spec_boolean ("activates-default", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitPasswordEntry:show-peek-icon:
   *
   * Whether to show an icon for revealing the content.
   */
  props[PROP_SHOW_PEEK_ICON] =
      g_param_spec_boolean ("show-peek-icon", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitPasswordEntry:extra-menu:
   *
   * A menu model whose contents will be appended to
   * the context menu.
   */
  props[PROP_EXTRA_MENU] =
      g_param_spec_object ("extra-menu", NULL, NULL,
                           G_TYPE_MENU_MODEL,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, NUM_PROPERTIES, props);
  sit_editable_install_properties (object_class, NUM_PROPERTIES);

  /**
   * SitPasswordEntry::activate:
   * @self: The widget on which the signal is emitted
   *
   * Emitted when the entry is activated.
   *
   * The keybindings for this signal are all forms of the Enter key.
   */
  signals[ACTIVATE] =
    g_signal_new (I_("activate"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  0,
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  sit_widget_class_set_css_name (widget_class, I_("entry"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_TEXT_BOX);
}

static SitEditable *
sit_password_entry_get_delegate (SitEditable *editable)
{
  SitPasswordEntry *entry = SIT_PASSWORD_ENTRY (editable);

  return SIT_EDITABLE (entry->entry);
}

static void
sit_password_entry_editable_init (SitEditableInterface *iface)
{
  iface->get_delegate = sit_password_entry_get_delegate;
}

static gboolean
sit_password_entry_accessible_get_platform_state (SitAccessible              *self,
                                                  SitAccessiblePlatformState  state)
{
  return sit_editable_delegate_get_accessible_platform_state (SIT_EDITABLE (self), state);
}

static void
sit_password_entry_accessible_init (SitAccessibleInterface *iface)
{
  SitAccessibleInterface *parent_iface = g_type_interface_peek_parent (iface);
  iface->get_at_context = parent_iface->get_at_context;
  iface->get_platform_state = sit_password_entry_accessible_get_platform_state;
}

/*< private >
 * sit_password_entry_get_text_widget
 * @entry: a `SitPasswordEntry`
 *
 * Retrieves the `SitText` delegate of the `SitPasswordEntry`.
 *
 * Returns: (transfer none): the `SitText` delegate widget
 */
SitText *
sit_password_entry_get_text_widget (SitPasswordEntry *entry)
{
  g_return_val_if_fail (SIT_IS_PASSWORD_ENTRY (entry), NULL);

  return SIT_TEXT (entry->entry);
}

/**
 * sit_password_entry_new:
 *
 * Creates a `SitPasswordEntry`.
 *
 * Returns: a new `SitPasswordEntry`
 */
SitWidget *
sit_password_entry_new (void)
{
  return SIT_WIDGET (g_object_new (SIT_TYPE_PASSWORD_ENTRY, NULL));
}

/**
 * sit_password_entry_set_show_peek_icon:
 * @entry: a `SitPasswordEntry`
 * @show_peek_icon: whether to show the peek icon
 *
 * Sets whether the entry should have a clickable icon
 * to reveal the contents.
 *
 * Setting this to %FALSE also hides the text again.
 */
void
sit_password_entry_set_show_peek_icon (SitPasswordEntry *entry,
                                       gboolean          show_peek_icon)
{
  g_return_if_fail (SIT_IS_PASSWORD_ENTRY (entry));

  show_peek_icon = !!show_peek_icon;

  if (show_peek_icon == (entry->peek_icon != NULL))
    return;

  if (show_peek_icon)
    {
      SitGesture *press;

      entry->peek_icon = sit_image_new_from_icon_name ("view-reveal-symbolic");
      sit_widget_set_tooltip_text (entry->peek_icon, _("Show Text"));
      sit_widget_set_parent (entry->peek_icon, SIT_WIDGET (entry));

      press = sit_gesture_click_new ();
      g_signal_connect (press, "pressed",
                        G_CALLBACK (sit_password_entry_icon_press), entry);
      g_signal_connect_swapped (press, "released",
                                G_CALLBACK (sit_password_entry_toggle_peek), entry);
      sit_widget_add_controller (entry->peek_icon, SIT_EVENT_CONTROLLER (press));

      g_signal_connect (entry->entry, "notify::visibility",
                        G_CALLBACK (visibility_toggled), entry);
      visibility_toggled (G_OBJECT (entry->entry), NULL, entry);
    }
  else
    {
      g_clear_pointer (&entry->peek_icon, sit_widget_unparent);
      sit_text_set_visibility (SIT_TEXT (entry->entry), FALSE);
      g_signal_handlers_disconnect_by_func (entry->entry,
                                            visibility_toggled,
                                            entry);
    }

  if (entry->keyboard)
    caps_lock_state_changed (entry->keyboard, NULL, SIT_WIDGET (entry));

  g_object_notify_by_pspec (G_OBJECT (entry), props[PROP_SHOW_PEEK_ICON]);
}

/**
 * sit_password_entry_get_show_peek_icon:
 * @entry: a `SitPasswordEntry`
 *
 * Returns whether the entry is showing an icon to
 * reveal the contents.
 *
 * Returns: %TRUE if an icon is shown
 */
gboolean
sit_password_entry_get_show_peek_icon (SitPasswordEntry *entry)
{
  g_return_val_if_fail (SIT_IS_PASSWORD_ENTRY (entry), FALSE);

  return entry->peek_icon != NULL;
}

/**
 * sit_password_entry_set_extra_menu:
 * @entry: a `SitPasswordEntry`
 * @model: (nullable): a `GMenuModel`
 *
 * Sets a menu model to add when constructing
 * the context menu for @entry.
 */
void
sit_password_entry_set_extra_menu (SitPasswordEntry *entry,
                                   GMenuModel       *model)
{
  SitJoinedMenu *joined;
  GMenu *menu;
  GMenu *section;
  GMenuItem *item;

  g_return_if_fail (SIT_IS_PASSWORD_ENTRY (entry));

  /* bypass this check for the initial call from init */
  if (entry->extra_menu)
    {
      if (!g_set_object (&entry->extra_menu, model))
        return;
    }

  joined = sit_joined_menu_new ();
  menu = g_menu_new ();

  section = g_menu_new ();
  item = g_menu_item_new (_("_Show Text"), "misc.toggle-visibility");
  g_menu_item_set_attribute (item, "touch-icon", "s", "view-reveal-symbolic");
  g_menu_append_item (section, item);
  g_object_unref (item);

  g_menu_append_section (menu, NULL, G_MENU_MODEL (section));
  g_object_unref (section);

  sit_joined_menu_append_menu (joined, G_MENU_MODEL (menu));
  g_object_unref (menu);

  if (model)
    sit_joined_menu_append_menu (joined, model);

  sit_text_set_extra_menu (SIT_TEXT (entry->entry), G_MENU_MODEL (joined));

  g_object_unref (joined);

  g_object_notify_by_pspec (G_OBJECT (entry), props[PROP_EXTRA_MENU]);
}

/**
 * sit_password_entry_get_extra_menu:
 * @entry: a `SitPasswordEntry`
 *
 * Gets the menu model set with sit_password_entry_set_extra_menu().
 *
 * Returns: (transfer none) (nullable): the menu model
 */
GMenuModel *
sit_password_entry_get_extra_menu (SitPasswordEntry *entry)
{
  return entry->extra_menu;
}
