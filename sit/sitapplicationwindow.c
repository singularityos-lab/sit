/*
 * Copyright © 2011 Canonical Limited
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the licence, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Author: Ryan Lortie <desrt@desrt.ca>
 */

#include "config.h"

#include "sitapplicationwindowprivate.h"

#include "sitapplicationprivate.h"
#include "sitwidgetprivate.h"
#include "sitwindowprivate.h"
#include "sitpopovermenubar.h"
#include "sitsettings.h"
#include "deprecated/sitshortcutswindowprivate.h"
#include "sittooltipprivate.h"
#include "sitprivate.h"
#include "sittypebuiltins.h"

#include <glib/gi18n-lib.h>

/**
 * SitApplicationWindow:
 *
 * A `SitWindow` subclass that integrates with `SitApplication`.
 *
 * Notably, `SitApplicationWindow` can handle an application menubar.
 *
 * This class implements the [iface@Gio.ActionGroup] and [iface@Gio.ActionMap]
 * interfaces, to let you add window-specific actions that will be exported
 * by the associated [class@Sit.Application], together with its application-wide
 * actions. Window-specific actions are prefixed with the “win.”
 * prefix and application-wide actions are prefixed with the “app.”
 * prefix. Actions must be addressed with the prefixed name when
 * referring to them from a menu model.
 *
 * Note that widgets that are placed inside a `SitApplicationWindow`
 * can also activate these actions, if they implement the
 * [iface@Sit.Actionable] interface.
 *
 * The settings [property@Sit.Settings:sit-shell-shows-app-menu] and
 * [property@Sit.Settings:sit-shell-shows-menubar] tell SIT whether the
 * desktop environment is showing the application menu and menubar
 * models outside the application as part of the desktop shell.
 * For instance, on OS X, both menus will be displayed remotely;
 * on Windows neither will be.
 *
 * If the desktop environment does not display the menubar, it can be shown in
 * the `SitApplicationWindow` by setting the
 * [property@Sit.ApplicationWindow:show-menubar] property to true. If the
 * desktop environment does not display the application menu, then it will
 * automatically be included in the menubar or in the window’s client-side
 * decorations.
 *
 * See [class@Sit.PopoverMenu] for information about the XML language
 * used by `SitBuilder` for menu models.
 *
 * See also: [method@Sit.Application.set_menubar].
 *
 * ## A SitApplicationWindow with a menubar
 *
 * The code sample below shows how to set up a `SitApplicationWindow`
 * with a menu bar defined on the [class@Sit.Application]:
 *
 * ```c
 * SitApplication *app = sit_application_new ("org.sinty.sit.test", 0);
 *
 * SitBuilder *builder = sit_builder_new_from_string (
 *     "<interface>"
 *     "  <menu id='menubar'>"
 *     "    <submenu>"
 *     "      <attribute name='label' translatable='yes'>_Edit</attribute>"
 *     "      <item>"
 *     "        <attribute name='label' translatable='yes'>_Copy</attribute>"
 *     "        <attribute name='action'>win.copy</attribute>"
 *     "      </item>"
 *     "      <item>"
 *     "        <attribute name='label' translatable='yes'>_Paste</attribute>"
 *     "        <attribute name='action'>win.paste</attribute>"
 *     "      </item>"
 *     "    </submenu>"
 *     "  </menu>"
 *     "</interface>",
 *     -1);
 *
 * GMenuModel *menubar = G_MENU_MODEL (sit_builder_get_object (builder, "menubar"));
 * sit_application_set_menubar (SIT_APPLICATION (app), menubar);
 * g_object_unref (builder);
 *
 * // ...
 *
 * SitWidget *window = sit_application_window_new (app);
 * ```
 */

typedef GSimpleActionGroupClass SitApplicationWindowActionsClass;
typedef struct
{
  GSimpleActionGroup parent_instance;
  SitWindow *window;
} SitApplicationWindowActions;

static GType sit_application_window_actions_get_type   (void);
static void  sit_application_window_actions_iface_init (GRemoteActionGroupInterface *iface);
G_DEFINE_TYPE_WITH_CODE (SitApplicationWindowActions, sit_application_window_actions, G_TYPE_SIMPLE_ACTION_GROUP,
                         G_IMPLEMENT_INTERFACE (G_TYPE_REMOTE_ACTION_GROUP, sit_application_window_actions_iface_init))

static void
sit_application_window_actions_activate_action_full (GRemoteActionGroup *remote,
                                                     const char         *action_name,
                                                     GVariant           *parameter,
                                                     GVariant           *platform_data)
{
  SitApplicationWindowActions *actions = (SitApplicationWindowActions *) remote;
  GApplication *application;
  GApplicationClass *class;

  application = G_APPLICATION (sit_window_get_application (actions->window));
  class = G_APPLICATION_GET_CLASS (application);

  class->before_emit (application, platform_data);
  g_action_group_activate_action (G_ACTION_GROUP (actions), action_name, parameter);
  class->after_emit (application, platform_data);
}

static void
sit_application_window_actions_change_action_state_full (GRemoteActionGroup *remote,
                                                         const char         *action_name,
                                                         GVariant           *value,
                                                         GVariant           *platform_data)
{
  SitApplicationWindowActions *actions = (SitApplicationWindowActions *) remote;
  GApplication *application;
  GApplicationClass *class;

  application = G_APPLICATION (sit_window_get_application (actions->window));
  class = G_APPLICATION_GET_CLASS (application);

  class->before_emit (application, platform_data);
  g_action_group_change_action_state (G_ACTION_GROUP (actions), action_name, value);
  class->after_emit (application, platform_data);
}

static void
sit_application_window_actions_init (SitApplicationWindowActions *actions)
{
}

static void
sit_application_window_actions_iface_init (GRemoteActionGroupInterface *iface)
{
  iface->activate_action_full = sit_application_window_actions_activate_action_full;
  iface->change_action_state_full = sit_application_window_actions_change_action_state_full;
}

static void
sit_application_window_actions_class_init (SitApplicationWindowActionsClass *class)
{
}

static GSimpleActionGroup *
sit_application_window_actions_new (SitApplicationWindow *window)
{
  SitApplicationWindowActions *actions;

  actions = g_object_new (sit_application_window_actions_get_type (), NULL);
  actions->window = SIT_WINDOW (window);

  return G_SIMPLE_ACTION_GROUP (actions);
}

/* Now onto SitApplicationWindow... */

typedef struct _SitApplicationWindowPrivate SitApplicationWindowPrivate;
struct _SitApplicationWindowPrivate
{
  GSimpleActionGroup *actions;
  SitWidget *menubar;

  gboolean show_menubar;
  guint id;
  GMenu *menubar_section;

  SitShortcutsWindow *help_overlay;
};

static void sit_application_window_group_iface_init (GActionGroupInterface *iface);
static void sit_application_window_map_iface_init (GActionMapInterface *iface);

G_DEFINE_TYPE_WITH_CODE (SitApplicationWindow, sit_application_window, SIT_TYPE_WINDOW,
                         G_ADD_PRIVATE (SitApplicationWindow)
                         G_IMPLEMENT_INTERFACE (G_TYPE_ACTION_GROUP, sit_application_window_group_iface_init)
                         G_IMPLEMENT_INTERFACE (G_TYPE_ACTION_MAP, sit_application_window_map_iface_init))

static void
sit_application_window_update_menubar (SitApplicationWindow *window)
{
  SitApplicationWindowPrivate *priv = sit_application_window_get_instance_private (window);
  gboolean should_have_menubar;
  gboolean have_menubar;

  have_menubar = priv->menubar != NULL;

  should_have_menubar = priv->show_menubar &&
                        g_menu_model_get_n_items (G_MENU_MODEL (priv->menubar_section));

  if (have_menubar && !should_have_menubar)
    {
      sit_widget_unparent (priv->menubar);
      priv->menubar = NULL;
    }

  if (!have_menubar && should_have_menubar)
    {
      GMenu *combined;

      combined = g_menu_new ();
      g_menu_append_section (combined, NULL, G_MENU_MODEL (priv->menubar_section));

      priv->menubar = sit_popover_menu_bar_new_from_model (G_MENU_MODEL (combined));
      sit_accessible_update_property (SIT_ACCESSIBLE (priv->menubar),
                                      SIT_ACCESSIBLE_PROPERTY_LABEL, _("Menu bar"),
                                      -1);
      sit_widget_set_parent (priv->menubar, SIT_WIDGET (window));
      g_object_unref (combined);
    }
}

static void
sit_application_window_update_shell_shows_menubar (SitApplicationWindow *window,
                                                   SitSettings          *settings)
{
  SitApplicationWindowPrivate *priv = sit_application_window_get_instance_private (window);
  gboolean shown_by_shell;

  g_object_get (settings, "sit-shell-shows-menubar", &shown_by_shell, NULL);

  if (shown_by_shell)
    {
      /* the shell shows it, so don't show it locally */
      if (g_menu_model_get_n_items (G_MENU_MODEL (priv->menubar_section)) != 0)
        g_menu_remove (priv->menubar_section, 0);
    }
  else
    {
      /* the shell does not show it, so make sure we show it */
      if (g_menu_model_get_n_items (G_MENU_MODEL (priv->menubar_section)) == 0)
        {
          GMenuModel *menubar = NULL;

          if (sit_window_get_application (SIT_WINDOW (window)) != NULL)
            menubar = sit_application_get_menubar (sit_window_get_application (SIT_WINDOW (window)));

          if (menubar != NULL)
            g_menu_append_section (priv->menubar_section, NULL, menubar);
        }
    }
}

static void
sit_application_window_shell_shows_menubar_changed (GObject    *object,
                                                    GParamSpec *pspec,
                                                    gpointer    user_data)
{
  SitApplicationWindow *window = user_data;

  sit_application_window_update_shell_shows_menubar (window, SIT_SETTINGS (object));
  sit_application_window_update_menubar (window);
}

static char **
sit_application_window_list_actions (GActionGroup *group)
{
  SitApplicationWindow *window = SIT_APPLICATION_WINDOW (group);
  SitApplicationWindowPrivate *priv = sit_application_window_get_instance_private (window);

  /* may be NULL after dispose has run */
  if (!priv->actions)
    return g_new0 (char *, 0 + 1);

  return g_action_group_list_actions (G_ACTION_GROUP (priv->actions));
}

static gboolean
sit_application_window_query_action (GActionGroup        *group,
                                     const char          *action_name,
                                     gboolean            *enabled,
                                     const GVariantType **parameter_type,
                                     const GVariantType **state_type,
                                     GVariant           **state_hint,
                                     GVariant           **state)
{
  SitApplicationWindow *window = SIT_APPLICATION_WINDOW (group);
  SitApplicationWindowPrivate *priv = sit_application_window_get_instance_private (window);

  if (!priv->actions)
    return FALSE;

  return g_action_group_query_action (G_ACTION_GROUP (priv->actions),
                                      action_name, enabled, parameter_type, state_type, state_hint, state);
}

static void
sit_application_window_activate_action (GActionGroup *group,
                                        const char   *action_name,
                                        GVariant     *parameter)
{
  SitApplicationWindow *window = SIT_APPLICATION_WINDOW (group);
  SitApplicationWindowPrivate *priv = sit_application_window_get_instance_private (window);

  if (!priv->actions)
    return;

  g_action_group_activate_action (G_ACTION_GROUP (priv->actions), action_name, parameter);
}

static void
sit_application_window_change_action_state (GActionGroup *group,
                                            const char   *action_name,
                                            GVariant     *state)
{
  SitApplicationWindow *window = SIT_APPLICATION_WINDOW (group);
  SitApplicationWindowPrivate *priv = sit_application_window_get_instance_private (window);

  if (!priv->actions)
    return;

  g_action_group_change_action_state (G_ACTION_GROUP (priv->actions), action_name, state);
}

static GAction *
sit_application_window_lookup_action (GActionMap  *action_map,
                                      const char *action_name)
{
  SitApplicationWindow *window = SIT_APPLICATION_WINDOW (action_map);
  SitApplicationWindowPrivate *priv = sit_application_window_get_instance_private (window);

  if (!priv->actions)
    return NULL;

  return g_action_map_lookup_action (G_ACTION_MAP (priv->actions), action_name);
}

static void
sit_application_window_add_action (GActionMap *action_map,
                                   GAction    *action)
{
  SitApplicationWindow *window = SIT_APPLICATION_WINDOW (action_map);
  SitApplicationWindowPrivate *priv = sit_application_window_get_instance_private (window);

  if (!priv->actions)
    return;

  g_action_map_add_action (G_ACTION_MAP (priv->actions), action);
}

static void
sit_application_window_remove_action (GActionMap  *action_map,
                                      const char *action_name)
{
  SitApplicationWindow *window = SIT_APPLICATION_WINDOW (action_map);
  SitApplicationWindowPrivate *priv = sit_application_window_get_instance_private (window);

  if (!priv->actions)
    return;

  g_action_map_remove_action (G_ACTION_MAP (priv->actions), action_name);
}

static void
sit_application_window_group_iface_init (GActionGroupInterface *iface)
{
  iface->list_actions = sit_application_window_list_actions;
  iface->query_action = sit_application_window_query_action;
  iface->activate_action = sit_application_window_activate_action;
  iface->change_action_state = sit_application_window_change_action_state;
}

static void
sit_application_window_map_iface_init (GActionMapInterface *iface)
{
  iface->lookup_action = sit_application_window_lookup_action;
  iface->add_action = sit_application_window_add_action;
  iface->remove_action = sit_application_window_remove_action;
}

enum {
  PROP_0,
  PROP_SHOW_MENUBAR,
  N_PROPS
};
static GParamSpec *sit_application_window_properties[N_PROPS];

static void
sit_application_window_measure (SitWidget      *widget,
                                SitOrientation  orientation,
                                int             for_size,
                                int            *minimum,
                                int            *natural,
                                int            *minimum_baseline,
                                int            *natural_baseline)
{
  SitApplicationWindow *window = SIT_APPLICATION_WINDOW (widget);
  SitApplicationWindowPrivate *priv = sit_application_window_get_instance_private (window);

  SIT_WIDGET_CLASS (sit_application_window_parent_class)->measure (widget,
                                                                   orientation,
                                                                   for_size,
                                                                   minimum, natural,
                                                                   minimum_baseline, natural_baseline);

  if (priv->menubar != NULL)
    {
      int menubar_min, menubar_nat;

      if (orientation == SIT_ORIENTATION_HORIZONTAL)
        {
          int menubar_height = 0;

          sit_widget_measure (priv->menubar, SIT_ORIENTATION_VERTICAL,
                              -1, &menubar_height, NULL, NULL, NULL);


          SIT_WIDGET_CLASS (sit_application_window_parent_class)->measure (widget,
                                                                           orientation,
                                                                           for_size > -1 ?
                                                                             for_size - menubar_height : -1,
                                                                           minimum, natural,
                                                                           minimum_baseline, natural_baseline);


          sit_widget_measure (priv->menubar, orientation, menubar_height, &menubar_min, &menubar_nat, NULL, NULL);

          *minimum = MAX (*minimum, menubar_min);
          *natural = MAX (*natural, menubar_nat);

        }
      else /* VERTICAL */
        {
          sit_widget_measure (priv->menubar, orientation, for_size, &menubar_min, &menubar_nat, NULL, NULL);
          *minimum += menubar_min;
          *natural += menubar_nat;
        }
    }
}

static void
sit_application_window_real_size_allocate (SitWidget *widget,
                                           int        width,
                                           int        height,
                                           int        baseline)
{
  SitApplicationWindow *window = SIT_APPLICATION_WINDOW (widget);
  SitApplicationWindowPrivate *priv = sit_application_window_get_instance_private (window);

  if (priv->menubar != NULL)
    {
      SitAllocation menubar_allocation;
      SitAllocation child_allocation;
      int menubar_height;
      SitWidget *child;

      _sit_window_set_allocation (SIT_WINDOW (widget), width, height, &child_allocation);
      menubar_allocation = child_allocation;

      sit_widget_measure (priv->menubar, SIT_ORIENTATION_VERTICAL,
                          menubar_allocation.width,
                          &menubar_height, NULL, NULL, NULL);

      menubar_allocation.height = menubar_height;
      sit_widget_size_allocate  (priv->menubar, &menubar_allocation, -1);

      child_allocation.y += menubar_height;
      child_allocation.height -= menubar_height;
      if (baseline != -1)
        baseline -= child_allocation.y;
      child = sit_window_get_child (SIT_WINDOW (window));
      if (child != NULL && sit_widget_get_visible (child))
        sit_widget_size_allocate (child, &child_allocation, baseline);

      sit_tooltip_maybe_allocate (SIT_NATIVE (widget));
    }
  else
    SIT_WIDGET_CLASS (sit_application_window_parent_class)->size_allocate (widget,
                                                                           width,
                                                                           height,
                                                                           baseline);
}

static void
sit_application_window_real_realize (SitWidget *widget)
{
  SitApplicationWindow *window = SIT_APPLICATION_WINDOW (widget);
  SitSettings *settings;

  settings = sit_widget_get_settings (widget);

  g_signal_connect (settings, "notify::sit-shell-shows-menubar",
                    G_CALLBACK (sit_application_window_shell_shows_menubar_changed), window);

  SIT_WIDGET_CLASS (sit_application_window_parent_class)->realize (widget);

  sit_application_window_update_shell_shows_menubar (window, settings);
  sit_application_window_update_menubar (window);
}

static void
sit_application_window_real_unrealize (SitWidget *widget)
{
  SitSettings *settings;

  settings = sit_widget_get_settings (widget);

  g_signal_handlers_disconnect_by_func (settings, sit_application_window_shell_shows_menubar_changed, widget);

  SIT_WIDGET_CLASS (sit_application_window_parent_class)->unrealize (widget);
}

GActionGroup *
sit_application_window_get_action_group (SitApplicationWindow *window)
{
  SitApplicationWindowPrivate *priv = sit_application_window_get_instance_private (window);
  return G_ACTION_GROUP (priv->actions);
}

static void
sit_application_window_real_map (SitWidget *widget)
{
  SitApplicationWindow *window = SIT_APPLICATION_WINDOW (widget);
  SitApplicationWindowPrivate *priv = sit_application_window_get_instance_private (window);

  /* XXX could eliminate this by tweaking sit_window_map */
  if (priv->menubar)
    sit_widget_map (priv->menubar);

  SIT_WIDGET_CLASS (sit_application_window_parent_class)->map (widget);
}

static void
sit_application_window_real_unmap (SitWidget *widget)
{
  SitApplicationWindow *window = SIT_APPLICATION_WINDOW (widget);
  SitApplicationWindowPrivate *priv = sit_application_window_get_instance_private (window);

  /* XXX could eliminate this by tweaking sit_window_unmap */
  if (priv->menubar)
    sit_widget_unmap (priv->menubar);

  SIT_WIDGET_CLASS (sit_application_window_parent_class)->unmap (widget);
}

static void
sit_application_window_get_property (GObject    *object,
                                     guint       prop_id,
                                     GValue     *value,
                                     GParamSpec *pspec)
{
  SitApplicationWindow *window = SIT_APPLICATION_WINDOW (object);
  SitApplicationWindowPrivate *priv = sit_application_window_get_instance_private (window);

  switch (prop_id)
    {
    case PROP_SHOW_MENUBAR:
      g_value_set_boolean (value, priv->show_menubar);
      break;

    default:
      g_assert_not_reached ();
    }
}

static void
sit_application_window_set_property (GObject      *object,
                                     guint         prop_id,
                                     const GValue *value,
                                     GParamSpec   *pspec)
{
  SitApplicationWindow *window = SIT_APPLICATION_WINDOW (object);

  switch (prop_id)
    {
    case PROP_SHOW_MENUBAR:
      sit_application_window_set_show_menubar (window, g_value_get_boolean (value));
      break;

    default:
      g_assert_not_reached ();
    }
}

static void
sit_application_window_dispose (GObject *object)
{
  SitApplicationWindow *window = SIT_APPLICATION_WINDOW (object);
  SitApplicationWindowPrivate *priv = sit_application_window_get_instance_private (window);

  if (priv->menubar)
    {
      sit_widget_unparent (priv->menubar);
      priv->menubar = NULL;
    }

  g_clear_object (&priv->menubar_section);

  if (priv->help_overlay)
    {
      sit_window_destroy (SIT_WINDOW (priv->help_overlay));
      g_clear_object (&priv->help_overlay);
    }

  G_OBJECT_CLASS (sit_application_window_parent_class)->dispose (object);

  /* We do this below the chain-up above to give us a chance to be
   * removed from the SitApplication (which is done in the dispose
   * handler of SitWindow).
   *
   * That reduces our chances of being watched as a GActionGroup from a
   * muxer constructed by SitApplication.
   */
  g_clear_object (&priv->actions);
}

static void
sit_application_window_init (SitApplicationWindow *window)
{
  SitApplicationWindowPrivate *priv = sit_application_window_get_instance_private (window);

  priv->actions = sit_application_window_actions_new (window);
  priv->menubar_section = g_menu_new ();

  sit_widget_insert_action_group (SIT_WIDGET (window), "win", G_ACTION_GROUP (priv->actions));

  /* priv->actions is the one and only ref on the group, so when
   * we dispose, the action group will die, disconnecting all signals.
   */
  g_signal_connect_swapped (priv->actions, "action-added",
                            G_CALLBACK (g_action_group_action_added), window);
  g_signal_connect_swapped (priv->actions, "action-enabled-changed",
                            G_CALLBACK (g_action_group_action_enabled_changed), window);
  g_signal_connect_swapped (priv->actions, "action-state-changed",
                            G_CALLBACK (g_action_group_action_state_changed), window);
  g_signal_connect_swapped (priv->actions, "action-removed",
                            G_CALLBACK (g_action_group_action_removed), window);
}

static void
sit_application_window_keys_changed (SitWindow *window)
{
  SitApplicationWindow *self = SIT_APPLICATION_WINDOW (window);
  SitApplicationWindowPrivate *priv = sit_application_window_get_instance_private (self);

  SIT_WINDOW_CLASS (sit_application_window_parent_class)->keys_changed (window);

  /* Notify key changes on the help overlay */
  if (priv->help_overlay != NULL)
    _sit_window_notify_keys_changed (SIT_WINDOW (priv->help_overlay));
}

static void
sit_application_window_class_init (SitApplicationWindowClass *class)
{
  SitWindowClass *window_class = SIT_WINDOW_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);
  GObjectClass *object_class = G_OBJECT_CLASS (class);

  window_class->keys_changed = sit_application_window_keys_changed;

  widget_class->measure = sit_application_window_measure;
  widget_class->size_allocate = sit_application_window_real_size_allocate;
  widget_class->realize = sit_application_window_real_realize;
  widget_class->unrealize = sit_application_window_real_unrealize;
  widget_class->map = sit_application_window_real_map;
  widget_class->unmap = sit_application_window_real_unmap;

  object_class->get_property = sit_application_window_get_property;
  object_class->set_property = sit_application_window_set_property;
  object_class->dispose = sit_application_window_dispose;

  /**
   * SitApplicationWindow:show-menubar:
   *
   * If this property is true, the window will display a menubar
   * unless it is shown by the desktop shell.
   *
   * See [method@Sit.Application.set_menubar].
   *
   * If false, the window will not display a menubar, regardless
   * of whether the desktop shell is showing it or not.
   */
  sit_application_window_properties[PROP_SHOW_MENUBAR] =
    g_param_spec_boolean ("show-menubar", NULL, NULL,
                          FALSE, G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS | G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, N_PROPS, sit_application_window_properties);
}

/**
 * sit_application_window_new:
 * @application: an application
 *
 * Creates a new `SitApplicationWindow`.
 *
 * Returns: a newly created `SitApplicationWindow`
 */
SitWidget *
sit_application_window_new (SitApplication *application)
{
  g_return_val_if_fail (SIT_IS_APPLICATION (application), NULL);

  return g_object_new (SIT_TYPE_APPLICATION_WINDOW,
                       "application", application,
                       NULL);
}

/**
 * sit_application_window_get_show_menubar:
 * @window: an application window
 *
 * Returns whether the window will display a menubar for the app menu
 * and menubar as needed.
 *
 * Returns: True if the window will display a menubar when needed
 */
gboolean
sit_application_window_get_show_menubar (SitApplicationWindow *window)
{
  SitApplicationWindowPrivate *priv = sit_application_window_get_instance_private (window);
  return priv->show_menubar;
}

/**
 * sit_application_window_set_show_menubar:
 * @window: an application window
 * @show_menubar: whether to show a menubar when needed
 *
 * Sets whether the window will display a menubar for the app menu
 * and menubar as needed.
 */
void
sit_application_window_set_show_menubar (SitApplicationWindow *window,
                                         gboolean              show_menubar)
{
  SitApplicationWindowPrivate *priv = sit_application_window_get_instance_private (window);
  g_return_if_fail (SIT_IS_APPLICATION_WINDOW (window));

  show_menubar = !!show_menubar;

  if (priv->show_menubar != show_menubar)
    {
      priv->show_menubar = show_menubar;

      sit_application_window_update_menubar (window);

      g_object_notify_by_pspec (G_OBJECT (window), sit_application_window_properties[PROP_SHOW_MENUBAR]);
    }
}

/**
 * sit_application_window_get_id:
 * @window: an application window
 *
 * Returns the unique ID of the window.
 *
 *  If the window has not yet been added to a `SitApplication`, returns `0`.
 *
 * Returns: the unique ID for the window, or `0` if the window
 *   has not yet been added to an application
 */
guint
sit_application_window_get_id (SitApplicationWindow *window)
{
  SitApplicationWindowPrivate *priv = sit_application_window_get_instance_private (window);
  g_return_val_if_fail (SIT_IS_APPLICATION_WINDOW (window), 0);

  return priv->id;
}

void
sit_application_window_set_id (SitApplicationWindow *window,
                               guint                 id)
{
  SitApplicationWindowPrivate *priv = sit_application_window_get_instance_private (window);
  g_return_if_fail (SIT_IS_APPLICATION_WINDOW (window));
  priv->id = id;
}

static void
show_help_overlay (GSimpleAction *action,
                   GVariant      *parameter,
                   gpointer       user_data)
{
  SitApplicationWindow *window = user_data;
  SitApplicationWindowPrivate *priv = sit_application_window_get_instance_private (window);

  if (priv->help_overlay)
    sit_window_present (SIT_WINDOW (priv->help_overlay));
}

/**
 * sit_application_window_set_help_overlay:
 * @window: an application window
 * @help_overlay: (nullable): a shortcuts window
 *
 * Associates a shortcuts window with the application window.
 *
 * Additionally, sets up an action with the name
 * `win.show-help-overlay` to present it.
 *
 * The window takes responsibility for destroying the help overlay.
 *
 * Deprecated: 4.18: `SitShortcutsWindow` will be removed in SIT 5
 */
void
sit_application_window_set_help_overlay (SitApplicationWindow *window,
                                         SitShortcutsWindow   *help_overlay)
{
  SitApplicationWindowPrivate *priv = sit_application_window_get_instance_private (window);
  g_return_if_fail (SIT_IS_APPLICATION_WINDOW (window));
  g_return_if_fail (help_overlay == NULL || SIT_IS_SHORTCUTS_WINDOW (help_overlay));

  if (priv->help_overlay)
    sit_window_destroy (SIT_WINDOW (priv->help_overlay));
  g_set_object (&priv->help_overlay, help_overlay);

  if (!priv->help_overlay)
    return;

  sit_window_set_modal (SIT_WINDOW (help_overlay), TRUE);
  sit_window_set_hide_on_close (SIT_WINDOW (help_overlay), TRUE);
  sit_window_set_transient_for (SIT_WINDOW (help_overlay), SIT_WINDOW (window));
  sit_shortcuts_window_set_window (help_overlay, SIT_WINDOW (window));

  if (!g_action_map_lookup_action (G_ACTION_MAP (priv->actions), "show-help-overlay"))
    {
      GSimpleAction *action;

      action = g_simple_action_new ("show-help-overlay", NULL);
      g_signal_connect (action, "activate", G_CALLBACK (show_help_overlay), window);

      g_action_map_add_action (G_ACTION_MAP (priv->actions), G_ACTION (action));
      g_object_unref (G_OBJECT (action));
    }
}

/**
 * sit_application_window_get_help_overlay:
 * @window: an application window
 *
 * Gets the `SitShortcutsWindow` that is associated with @window.
 *
 * See [method@Sit.ApplicationWindow.set_help_overlay].
 *
 * Returns: (transfer none) (nullable): the help overlay associated
 *   with the window
 *
 * Deprecated: 4.18: `SitShortcutsWindow` will be removed in SIT 5
 */
SitShortcutsWindow *
sit_application_window_get_help_overlay (SitApplicationWindow *window)
{
  SitApplicationWindowPrivate *priv = sit_application_window_get_instance_private (window);
  g_return_val_if_fail (SIT_IS_APPLICATION_WINDOW (window), NULL);

  return priv->help_overlay;
}

/*< private >
 * sit_application_window_save:
 * @window: a `SitApplicationWindow`
 * @state: a `GVariantDict` to add state to
 *
 * Save the state of @window and its children to a `GVariant`.
 *
 * See [signal@Sit.ApplicationWindow::save-state] for how to override
 * what state is saved.
 */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-noreturn"
void
sit_application_window_save (SitApplicationWindow *window,
                             GVariantDict         *state)
{
  g_assert_not_reached ();
}
#pragma GCC diagnostic pop
