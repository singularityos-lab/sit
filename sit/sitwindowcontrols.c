/*
 * Copyright (c) 2020 Alexander Mikhaylenko <alexm@gnome.org>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
 * or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Lesser General Public
 * License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program; if not, write to the Free Software Foundation,
 * Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
 */

#include "config.h"

#include "sitwindowcontrols.h"

#include "sitaccessible.h"
#include "sitactionable.h"
#include "sitboxlayout.h"
#include "sitbutton.h"
#include "sitenums.h"
#include "siticontheme.h"
#include "sitimage.h"
#include <glib/gi18n-lib.h>
#include "sitprivate.h"
#include "sittypebuiltins.h"
#include "sitwindowprivate.h"

#ifdef GDK_WINDOWING_MACOS
#include "sitwindowbuttonsquartzprivate.h"
#endif

/**
 * SitWindowControls:
 *
 * Shows window frame controls.
 *
 * Typical window frame controls are minimize, maximize and close buttons,
 * and the window icon.
 *
 * <picture>
 *   <source srcset="windowcontrols-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitWindowControls" src="windowcontrols.png">
 * </picture>
 *
 * `SitWindowControls` only displays start or end side of the controls (see
 * [property@Sit.WindowControls:side]), so it's intended to be always used
 * in pair with another `SitWindowControls` for the opposite side, for example:
 *
 * ```xml
 * <object class="SitBox">
 *   <child>
 *     <object class="SitWindowControls">
 *       <property name="side">start</property>
 *     </object>
 *   </child>
 *
 *   ...
 *
 *   <child>
 *     <object class="SitWindowControls">
 *       <property name="side">end</property>
 *     </object>
 *   </child>
 * </object>
 * ```
 *
 * # CSS nodes
 *
 * ```
 * windowcontrols
 * ├── [image.icon]
 * ├── [button.minimize]
 * ├── [button.maximize]
 * ╰── [button.close]
 * ```
 *
 * A `SitWindowControls`' CSS node is called windowcontrols. It contains
 * subnodes corresponding to each title button. Which of the title buttons
 * exist and where they are placed exactly depends on the desktop environment
 * and [property@Sit.WindowControls:decoration-layout] value.
 *
 * When [property@Sit.WindowControls:empty] is true, it gets the .empty
 * style class.
 *
 * # Accessibility
 *
 * `SitWindowControls` uses the [enum@Sit.AccessibleRole.group] role.
 */

struct _SitWindowControls {
  SitWidget parent_instance;

  SitPackType side;
  char *decoration_layout;

  gboolean use_native_controls;
  gboolean empty;
};

enum {
  PROP_0,
  PROP_SIDE,
  PROP_DECORATION_LAYOUT,
  PROP_USE_NATIVE_CONTROLS,
  PROP_EMPTY,
  LAST_PROP
};

static GParamSpec *props[LAST_PROP] = { NULL, };

#define WINDOW_ICON_SIZE 16

G_DEFINE_TYPE (SitWindowControls, sit_window_controls, SIT_TYPE_WIDGET)

static char *
get_layout (SitWindowControls *self)
{
  SitWidget *widget = SIT_WIDGET (self);
  SitRoot *root;
  char *layout_desc, *layout_half;
  char **tokens;

  root = sit_widget_get_root (widget);
  if (!root || !SIT_IS_WINDOW (root))
    return NULL;

  if (self->decoration_layout)
    layout_desc = g_strdup (self->decoration_layout);
  else
    g_object_get (sit_widget_get_settings (widget),
                  "gtk-decoration-layout", &layout_desc,
                  NULL);

  if (layout_desc == NULL || layout_desc[0] == '\0')
    {
      g_free (layout_desc);
      return NULL;
    }

  tokens = g_strsplit (layout_desc, ":", 2);

  if (tokens[1] == NULL)
    {
      layout_half = g_strdup (tokens[0]);
    }
  else
    {
      switch (self->side)
        {
        case SIT_PACK_START:
          layout_half = g_strdup (tokens[0]);
          break;

        case SIT_PACK_END:
          layout_half = g_strdup (tokens[1]);
          break;

        default:
          g_assert_not_reached ();
        }
    }

  g_free (layout_desc);
  g_strfreev (tokens);

  return layout_half;
}

static GdkPaintable *
get_default_icon (SitWidget *widget)
{
  GdkDisplay *display = sit_widget_get_display (widget);
  SitIconPaintable *info;
  int scale = sit_widget_get_scale_factor (widget);

  info = sit_icon_theme_lookup_icon (sit_icon_theme_get_for_display (display),
                                     sit_window_get_default_icon_name (),
                                     NULL,
                                     WINDOW_ICON_SIZE,
                                     scale,
                                     sit_widget_get_direction (widget),
                                     0);

  return GDK_PAINTABLE (info);
}

static gboolean
update_window_icon (SitWindow *window,
                    SitWidget *icon)
{
  GdkPaintable *paintable;

  if (window)
    paintable = sit_window_get_icon_for_size (window, WINDOW_ICON_SIZE);
  else
    paintable = get_default_icon (icon);

  if (paintable)
    {
      sit_image_set_from_paintable (SIT_IMAGE (icon), paintable);
      g_object_unref (paintable);
      sit_widget_set_visible (icon, TRUE);

      return TRUE;
    }

  return FALSE;
}

static void
set_empty (SitWindowControls *self,
           gboolean           empty)
{
  if (empty == self->empty)
    return;

  self->empty = empty;

  if (empty)
    sit_widget_add_css_class (SIT_WIDGET (self), "empty");
  else
    sit_widget_remove_css_class (SIT_WIDGET (self), "empty");

  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_EMPTY]);
}

static void
clear_controls (SitWindowControls *self)
{
  SitWidget *child = sit_widget_get_first_child (SIT_WIDGET (self));

  while (child)
    {
      SitWidget *next = sit_widget_get_next_sibling (child);

      sit_widget_unparent (child);

      child = next;
    }
}

static void
update_window_buttons (SitWindowControls *self)
{
  SitWidget *widget = SIT_WIDGET (self);
  char *layout;
  char **tokens;
  int i;
  gboolean is_sovereign_window;
  gboolean maximized;
  gboolean resizable;
  gboolean deletable;
  gboolean empty = TRUE;
  SitRoot *root;
  SitWindow *window = NULL;

  root = sit_widget_get_root (widget);
  if (!root || !SIT_IS_WINDOW (root))
    {
      set_empty (self, TRUE);

      return;
    }

#ifdef GDK_WINDOWING_MACOS
  if (self->use_native_controls)
    {
      if (SIT_IS_WINDOW_BUTTONS_QUARTZ (sit_widget_get_first_child (widget)))
        return;

      clear_controls (self);

      if (self->side == SIT_PACK_START)
        {
          SitWidget *controls = g_object_new (SIT_TYPE_WINDOW_BUTTONS_QUARTZ, NULL);
          g_object_bind_property (self, "decoration-layout",
                                  controls, "decoration-layout",
                                  G_BINDING_SYNC_CREATE);
          sit_widget_set_parent (controls, SIT_WIDGET (self));

          sit_widget_add_css_class (SIT_WIDGET (self), "native");
          empty = FALSE;
        }

      set_empty (self, empty);

      return;
    }
  else
    {
      sit_widget_remove_css_class (SIT_WIDGET (self), "native");
    }
#endif

  clear_controls (self);

  window = SIT_WINDOW (root);
  is_sovereign_window = !sit_window_get_modal (window) &&
                         sit_window_get_transient_for (window) == NULL;
  maximized = sit_window_is_maximized (window);
  resizable = sit_window_get_resizable (window);
  deletable = sit_window_get_deletable (window);

  layout = get_layout (self);

  if (!layout)
    {
      set_empty (self, TRUE);

      return;
    }

  tokens = g_strsplit (layout, ",", -1);

  for (i = 0; tokens[i]; i++)
    {
      SitWidget *button = NULL;
      SitWidget *image = NULL;

      if (strcmp (tokens[i], "icon") == 0 &&
          is_sovereign_window)
        {
          /* The icon is not relevant for accessibility purposes */
          button = g_object_new (SIT_TYPE_IMAGE,
                                 "accessible-role", SIT_ACCESSIBLE_ROLE_PRESENTATION,
                                 NULL);
          sit_widget_set_valign (button, SIT_ALIGN_CENTER);
          sit_widget_add_css_class (button, "icon");

          if (!update_window_icon (window, button))
            {
              g_object_ref_sink (button);
              g_object_unref (button);
              button = NULL;
            }
        }
      else if (strcmp (tokens[i], "minimize") == 0 &&
               is_sovereign_window)
        {
          button = sit_button_new ();
          sit_widget_add_css_class (button, "minimize");
          /* The icon is not relevant for accessibility purposes */
          image = g_object_new (SIT_TYPE_IMAGE,
                                "accessible-role", SIT_ACCESSIBLE_ROLE_PRESENTATION,
                                "icon-name", "window-minimize-symbolic",
                                "valign", SIT_ALIGN_CENTER,
                                "halign", SIT_ALIGN_CENTER,
                                NULL);
          g_object_set (image, "use-fallback", TRUE, NULL);
          sit_button_set_child (SIT_BUTTON (button), image);
          sit_widget_set_can_focus (button, FALSE);
          sit_actionable_set_action_name (SIT_ACTIONABLE (button),
                                          "window.minimize");
          sit_accessible_update_property (SIT_ACCESSIBLE (button),
                                          SIT_ACCESSIBLE_PROPERTY_LABEL, _("Minimize"),
                                          SIT_ACCESSIBLE_PROPERTY_DESCRIPTION,
                                            _("Minimize the window"),
                                          -1);
        }
      else if (strcmp (tokens[i], "maximize") == 0 &&
               resizable &&
               is_sovereign_window)
        {
          const char *icon_name;

          icon_name = maximized ? "window-restore-symbolic" : "window-maximize-symbolic";
          button = sit_button_new ();
          sit_widget_add_css_class (button, "maximize");
          /* The icon is not relevant for accessibility purposes */
          image = g_object_new (SIT_TYPE_IMAGE,
                                "accessible-role", SIT_ACCESSIBLE_ROLE_PRESENTATION,
                                "icon-name", icon_name,
                                "valign", SIT_ALIGN_CENTER,
                                "halign", SIT_ALIGN_CENTER,
                                NULL);
          g_object_set (image, "use-fallback", TRUE, NULL);
          sit_button_set_child (SIT_BUTTON (button), image);
          sit_widget_set_can_focus (button, FALSE);
          sit_actionable_set_action_name (SIT_ACTIONABLE (button),
                                          "window.toggle-maximized");
          sit_accessible_update_property (SIT_ACCESSIBLE (button),
                                          SIT_ACCESSIBLE_PROPERTY_LABEL, _("Maximize"),
                                          SIT_ACCESSIBLE_PROPERTY_DESCRIPTION,
                                            _("Maximize the window"),
                                          -1);
        }
      else if (strcmp (tokens[i], "close") == 0 &&
               deletable)
        {
          button = sit_button_new ();
          /* The icon is not relevant for accessibility purposes */
          image = g_object_new (SIT_TYPE_IMAGE,
                                "accessible-role", SIT_ACCESSIBLE_ROLE_PRESENTATION,
                                "icon-name", "window-close-symbolic",
                                "valign", SIT_ALIGN_CENTER,
                                "halign", SIT_ALIGN_CENTER,
                                "use-fallback", TRUE,
                                NULL);
          sit_widget_add_css_class (button, "close");
          sit_button_set_child (SIT_BUTTON (button), image);
          sit_widget_set_can_focus (button, FALSE);
          sit_actionable_set_action_name (SIT_ACTIONABLE (button),
                                          "window.close");
          sit_accessible_update_property (SIT_ACCESSIBLE (button),
                                          SIT_ACCESSIBLE_PROPERTY_LABEL, _("Close"),
                                          SIT_ACCESSIBLE_PROPERTY_DESCRIPTION,
                                            _("Close the window"),
                                          -1);
        }

      if (button)
        {
          sit_widget_set_parent (button, widget);
          empty = FALSE;
        }
    }
  g_free (layout);
  g_strfreev (tokens);

  set_empty (self, empty);
}

static void
window_notify_cb (SitWindowControls *self,
                  GParamSpec        *pspec,
                  SitWindow         *window)
{
  if (pspec->name == I_("deletable") ||
      pspec->name == I_("icon-name") ||
      pspec->name == I_("maximized") ||
      pspec->name == I_("modal") ||
      pspec->name == I_("resizable") ||
      pspec->name == I_("transient-for"))
    update_window_buttons (self);
}

static void
sit_window_controls_root (SitWidget *widget)
{
  SitSettings *settings;
  SitWidget *root;

  SIT_WIDGET_CLASS (sit_window_controls_parent_class)->root (widget);

  settings = sit_widget_get_settings (widget);
  g_signal_connect_swapped (settings, "notify::gtk-decoration-layout",
                            G_CALLBACK (update_window_buttons), widget);

  root = SIT_WIDGET (sit_widget_get_root (widget));

  if (SIT_IS_WINDOW (root))
    g_signal_connect_swapped (root, "notify",
                              G_CALLBACK (window_notify_cb), widget);

  update_window_buttons (SIT_WINDOW_CONTROLS (widget));
}

static void
sit_window_controls_unroot (SitWidget *widget)
{
  SitSettings *settings;

  settings = sit_widget_get_settings (widget);

  g_signal_handlers_disconnect_by_func (settings, update_window_buttons, widget);
  g_signal_handlers_disconnect_by_func (sit_widget_get_root (widget), window_notify_cb, widget);

  SIT_WIDGET_CLASS (sit_window_controls_parent_class)->unroot (widget);
}

static void
sit_window_controls_dispose (GObject *object)
{
  SitWindowControls *self = SIT_WINDOW_CONTROLS (object);

  clear_controls (self);

  G_OBJECT_CLASS (sit_window_controls_parent_class)->dispose (object);
}

static void
sit_window_controls_finalize (GObject *object)
{
  SitWindowControls *self = SIT_WINDOW_CONTROLS (object);

  g_free (self->decoration_layout);

  G_OBJECT_CLASS (sit_window_controls_parent_class)->finalize (object);
}

static void
sit_window_controls_get_property (GObject    *object,
                                  guint       prop_id,
                                  GValue     *value,
                                  GParamSpec *pspec)
{
  SitWindowControls *self = SIT_WINDOW_CONTROLS (object);

  switch (prop_id)
    {
    case PROP_SIDE:
      g_value_set_enum (value, sit_window_controls_get_side (self));
      break;

    case PROP_DECORATION_LAYOUT:
      g_value_set_string (value, sit_window_controls_get_decoration_layout (self));
      break;

    case PROP_USE_NATIVE_CONTROLS:
      g_value_set_boolean (value, sit_window_controls_get_use_native_controls (self));
      break;

    case PROP_EMPTY:
      g_value_set_boolean (value, sit_window_controls_get_empty (self));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_window_controls_set_property (GObject      *object,
                                  guint         prop_id,
                                  const GValue *value,
                                  GParamSpec   *pspec)
{
  SitWindowControls *self = SIT_WINDOW_CONTROLS (object);

  switch (prop_id)
    {
    case PROP_SIDE:
      sit_window_controls_set_side (self, g_value_get_enum (value));
      break;

    case PROP_DECORATION_LAYOUT:
      sit_window_controls_set_decoration_layout (self, g_value_get_string (value));
      break;

    case PROP_USE_NATIVE_CONTROLS:
      sit_window_controls_set_use_native_controls (self, g_value_get_boolean (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_window_controls_class_init (SitWindowControlsClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->dispose = sit_window_controls_dispose;
  object_class->finalize = sit_window_controls_finalize;
  object_class->get_property = sit_window_controls_get_property;
  object_class->set_property = sit_window_controls_set_property;

  widget_class->root = sit_window_controls_root;
  widget_class->unroot = sit_window_controls_unroot;

  /**
   * SitWindowControls:side:
   *
   * Whether the widget shows start or end side of the decoration layout.
   *
   * See [property@Sit.WindowControls:decoration_layout].
   */
  props[PROP_SIDE] =
      g_param_spec_enum ("side", NULL, NULL,
                         SIT_TYPE_PACK_TYPE,
                         SIT_PACK_START,
                         SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitWindowControls:decoration-layout:
   *
   * The decoration layout for window buttons.
   *
   * If this property is not set, the
   * [property@Sit.Settings:gtk-decoration-layout] setting is used.
   */
  props[PROP_DECORATION_LAYOUT] =
      g_param_spec_string ("decoration-layout", NULL, NULL,
                           NULL,
                           SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);


  /**
   * SitWindowControls:use-native-controls:
   *
   * Whether to show platform native close/minimize/maximize buttons.
   *
   * For macOS, the [property@Sit.HeaderBar:decoration-layout] property
   * controls the use of native window controls.
   *
   * On other platforms, this option has no effect.
   *
   * See also [Using GTK on Apple macOS](osx.html?native-window-controls).
   *
   * Since: 4.18
   */
  props[PROP_USE_NATIVE_CONTROLS] =
      g_param_spec_boolean ("use-native-controls", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitWindowControls:empty:
   *
   * Whether the widget has any window buttons.
   */
  props[PROP_EMPTY] =
    g_param_spec_boolean ("empty", NULL, NULL,
                          TRUE,
                          SIT_PARAM_READABLE | G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, LAST_PROP, props);

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BOX_LAYOUT);
  sit_widget_class_set_css_name (widget_class, I_("windowcontrols"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_GROUP);
}

static void
sit_window_controls_init (SitWindowControls *self)
{
  self->decoration_layout = NULL;
  self->side = SIT_PACK_START;
  self->use_native_controls = FALSE;
  self->empty = TRUE;

  sit_widget_add_css_class (SIT_WIDGET (self), "empty");
  sit_widget_add_css_class (SIT_WIDGET (self), "start");

  sit_widget_set_can_focus (SIT_WIDGET (self), FALSE);
}

/**
 * sit_window_controls_new:
 * @side: the side
 *
 * Creates a new `SitWindowControls`.
 *
 * Returns: a new `SitWindowControls`
 **/
SitWidget *
sit_window_controls_new (SitPackType side)
{
  return g_object_new (SIT_TYPE_WINDOW_CONTROLS,
                       "side", side,
                       NULL);
}

/**
 * sit_window_controls_get_side:
 * @self: a window controls widget
 *
 * Gets the side to which this window controls widget belongs.
 *
 * Returns: the side
 */
SitPackType
sit_window_controls_get_side (SitWindowControls *self)
{
  g_return_val_if_fail (SIT_IS_WINDOW_CONTROLS (self), SIT_PACK_START);

  return self->side;
}

/**
 * sit_window_controls_set_side:
 * @self: a window controls widget
 * @side: a side
 *
 * Determines which part of decoration layout
 * the window controls widget uses.
 *
 * See [property@Sit.WindowControls:decoration-layout].
 */
void
sit_window_controls_set_side (SitWindowControls *self,
                              SitPackType        side)
{
  g_return_if_fail (SIT_IS_WINDOW_CONTROLS (self));

  if (self->side == side)
    return;

  self->side = side;

  switch (side)
    {
    case SIT_PACK_START:
      sit_widget_add_css_class (SIT_WIDGET (self), "start");
      sit_widget_remove_css_class (SIT_WIDGET (self), "end");
      break;

    case SIT_PACK_END:
      sit_widget_add_css_class (SIT_WIDGET (self), "end");
      sit_widget_remove_css_class (SIT_WIDGET (self), "start");
      break;

    default:
      g_warning ("Unexpected side: %d", side);
      break;
    }

  update_window_buttons (self);

  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_SIDE]);
}

/**
 * sit_window_controls_get_decoration_layout:
 * @self: a window controls widget
 *
 * Gets the decoration layout of this window controls widget
 *
 * Returns: (nullable): the decoration layout
 */
const char *
sit_window_controls_get_decoration_layout (SitWindowControls *self)
{
  g_return_val_if_fail (SIT_IS_WINDOW_CONTROLS (self), NULL);

  return self->decoration_layout;
}

/**
 * sit_window_controls_set_decoration_layout:
 * @self: a window controls widget
 * @layout: (nullable): a decoration layout, or `NULL` to unset the layout
 *
 * Sets the decoration layout for the title buttons.
 *
 * This overrides the [property@Sit.Settings:gtk-decoration-layout]
 * setting.
 *
 * The format of the string is button names, separated by commas.
 * A colon separates the buttons that should appear on the left
 * from those on the right. Recognized button names are minimize,
 * maximize, close and icon (the window icon).
 *
 * For example, “icon:minimize,maximize,close” specifies a icon
 * on the left, and minimize, maximize and close buttons on the right.
 *
 * If [property@Sit.WindowControls:side] value is [enum@Sit.PackType.start],
 * @self will display the part before the colon, otherwise after that.
 */
void
sit_window_controls_set_decoration_layout (SitWindowControls *self,
                                           const char        *layout)
{
  g_return_if_fail (SIT_IS_WINDOW_CONTROLS (self));

  g_set_str (&self->decoration_layout, layout);

  update_window_buttons (self);

  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_DECORATION_LAYOUT]);
}


/**
 * sit_window_controls_get_use_native_controls:
 * @self: a window controls widget
 *
 * Returns whether platform native window controls are shown.
 *
 * Returns: true if native window controls are shown
 *
 * Since: 4.18
 */
gboolean
sit_window_controls_get_use_native_controls (SitWindowControls *self)
{
  g_return_val_if_fail (SIT_IS_WINDOW_CONTROLS (self), FALSE);

  return self->use_native_controls;
}

/**
 * sit_window_controls_set_use_native_controls:
 * @self: a window_controls widget
 * @setting: true to show native window controls
 *
 * Sets whether platform native window controls are used.
 *
 * This option shows the "stoplight" buttons on macOS.
 * For Linux, this option has no effect.
 *
 * See also [Using GTK on Apple macOS](osx.html?native-window-controls).
 *
 * Since: 4.18
 */
void
sit_window_controls_set_use_native_controls (SitWindowControls *self,
                                             gboolean           setting)
{
  g_return_if_fail (SIT_IS_WINDOW_CONTROLS (self));

  setting = setting != FALSE;

  if (self->use_native_controls == setting)
    return;

  self->use_native_controls = setting;

  update_window_buttons (self);

  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_USE_NATIVE_CONTROLS]);
}

/**
 * sit_window_controls_get_empty:
 * @self: a window controls widget
 *
 * Gets whether the widget has any window buttons.
 *
 * Returns: true if the widget has window buttons
 */
gboolean
sit_window_controls_get_empty (SitWindowControls *self)
{
  g_return_val_if_fail (SIT_IS_WINDOW_CONTROLS (self), FALSE);

  return self->empty;
}

