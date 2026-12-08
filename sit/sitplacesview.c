/* sitplacesview.c
 *
 * Copyright (C) 2015 Georges Basile Stavracas Neto <georges.stavracas@gmail.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 2.1 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "config.h"

#include <gio/gio.h>
#include <gio/gvfs.h>
#include <sit/sit.h>

#include "sitprivate.h"
#include <glib/gi18n-lib.h>
#include "sitmarshalers.h"
#include "sitplacesviewprivate.h"
#include "sitplacesviewrowprivate.h"
#include "sittypebuiltins.h"
#include "sitprivatetypebuiltins.h"
#include "siteventcontrollerkey.h"
#include "sitpopovermenu.h"

/*< private >
 * SitPlacesView:
 *
 * SitPlacesView is a widget that displays a list of persistent drives
 * such as harddisk partitions and networks.  SitPlacesView does not monitor
 * removable devices.
 *
 * The places view displays drives and networks, and will automatically mount
 * them when the user activates. Network addresses are stored even if they fail
 * to connect. When the connection is successful, the connected network is
 * shown at the network list.
 *
 * To make use of the places view, an application at least needs to connect
 * to the SitPlacesView::open-location signal. This is emitted when the user
 * selects a location to open in the view.
 */

struct _SitPlacesViewClass
{
  SitBoxClass parent_class;

  void     (* open_location)        (SitPlacesView          *view,
                                     GFile                  *location,
                                     SitPlacesOpenFlags  open_flags);

  void    (* show_error_message)     (SitPlacesSidebar      *sidebar,
                                      const char            *primary,
                                      const char            *secondary);
};

struct _SitPlacesView
{
  SitBox parent_instance;

  GVolumeMonitor                *volume_monitor;
  SitPlacesOpenFlags             open_flags;
  SitPlacesOpenFlags             current_open_flags;

  GFile                         *server_list_file;
  GFileMonitor                  *server_list_monitor;
  GFileMonitor                  *network_monitor;

  GCancellable                  *cancellable;

  char                          *search_query;

  SitWidget                     *actionbar;
  SitWidget                     *address_entry;
  SitWidget                     *connect_button;
  SitWidget                     *listbox;
  SitWidget                     *popup_menu;
  SitWidget                     *recent_servers_listbox;
  SitWidget                     *recent_servers_popover;
  SitWidget                     *recent_servers_stack;
  SitWidget                     *stack;
  SitWidget                     *server_adresses_popover;
  SitWidget                     *available_protocols_grid;
  SitWidget                     *network_placeholder;
  SitWidget                     *network_placeholder_label;

  SitSizeGroup                  *path_size_group;
  SitSizeGroup                  *space_size_group;

  GCancellable                  *networks_fetching_cancellable;

  SitPlacesViewRow              *row_for_action;

  guint                          should_open_location : 1;
  guint                          should_pulse_entry : 1;
  guint                          entry_pulse_timeout_id;
  guint                          connecting_to_server : 1;
  guint                          mounting_volume : 1;
  guint                          unmounting_mount : 1;
  guint                          fetching_networks : 1;
  guint                          loading : 1;
  guint                          destroyed : 1;
};

static void        mount_volume                                  (SitPlacesView *view,
                                                                  GVolume       *volume);

static void        on_eject_button_clicked                       (SitWidget        *widget,
                                                                  SitPlacesViewRow *row);

static gboolean on_row_popup_menu (SitWidget *widget,
                                   GVariant  *args,
                                   gpointer   user_data);

static void click_cb (SitGesture *gesture,
                      int         n_press,
                      double      x,
                      double      y,
                      gpointer    user_data);

static void        populate_servers                              (SitPlacesView *view);

static gboolean    sit_places_view_get_fetching_networks         (SitPlacesView *view);

static void        sit_places_view_set_fetching_networks         (SitPlacesView *view,
                                                                  gboolean       fetching_networks);

static void        sit_places_view_set_loading                   (SitPlacesView *view,
                                                                  gboolean       loading);

static void        update_loading                                (SitPlacesView *view);

G_DEFINE_TYPE (SitPlacesView, sit_places_view, SIT_TYPE_BOX)

/* SitPlacesView properties & signals */
enum {
  PROP_0,
  PROP_OPEN_FLAGS,
  PROP_FETCHING_NETWORKS,
  PROP_LOADING,
  LAST_PROP
};

enum {
  OPEN_LOCATION,
  SHOW_ERROR_MESSAGE,
  LAST_SIGNAL
};

const char *unsupported_protocols [] =
{
  "file", "afc", "obex", "http",
  "trash", "burn", "computer",
  "archive", "recent", "localtest",
  NULL
};

static guint places_view_signals [LAST_SIGNAL] = { 0 };
static GParamSpec *properties [LAST_PROP];

static void
emit_open_location (SitPlacesView      *view,
                    GFile              *location,
                    SitPlacesOpenFlags  open_flags)
{
  if ((open_flags & view->open_flags) == 0)
    open_flags = SIT_PLACES_OPEN_NORMAL;

  g_signal_emit (view, places_view_signals[OPEN_LOCATION], 0, location, open_flags);
}

static void
emit_show_error_message (SitPlacesView *view,
                         char          *primary_message,
                         char          *secondary_message)
{
  g_signal_emit (view, places_view_signals[SHOW_ERROR_MESSAGE],
                         0, primary_message, secondary_message);
}

static void
server_file_changed_cb (SitPlacesView *view)
{
  populate_servers (view);
}

static GBookmarkFile *
server_list_load (SitPlacesView *view)
{
  GBookmarkFile *bookmarks;
  GError *error = NULL;
  char *datadir;
  char *filename;

  bookmarks = g_bookmark_file_new ();
  datadir = g_build_filename (g_get_user_config_dir (), "gtk-4.0", NULL);
  filename = g_build_filename (datadir, "servers", NULL);

  g_mkdir_with_parents (datadir, 0700);
  g_bookmark_file_load_from_file (bookmarks, filename, &error);

  if (error)
    {
      if (!g_error_matches (error, G_FILE_ERROR, G_FILE_ERROR_NOENT))
        {
          /* only warn if the file exists */
          g_warning ("Unable to open server bookmarks: %s", error->message);
          g_clear_pointer (&bookmarks, g_bookmark_file_free);
        }

      g_clear_error (&error);
    }

  /* Monitor the file in case it's modified outside this code */
  if (!view->server_list_monitor)
    {
      view->server_list_file = g_file_new_for_path (filename);

      if (view->server_list_file)
        {
          view->server_list_monitor = g_file_monitor_file (view->server_list_file,
                                                           G_FILE_MONITOR_NONE,
                                                           NULL,
                                                           &error);

          if (error)
            {
              g_warning ("Cannot monitor server file: %s", error->message);
              g_clear_error (&error);
            }
          else
            {
              g_signal_connect_swapped (view->server_list_monitor,
                                        "changed",
                                        G_CALLBACK (server_file_changed_cb),
                                        view);
            }
        }

      g_clear_object (&view->server_list_file);
    }

  g_free (datadir);
  g_free (filename);

  return bookmarks;
}

static void
server_list_save (GBookmarkFile *bookmarks)
{
  char *filename;

  filename = g_build_filename (g_get_user_config_dir (), "gtk-4.0", "servers", NULL);
  g_bookmark_file_to_file (bookmarks, filename, NULL);
  g_free (filename);
}

static void
server_list_add_server (SitPlacesView *view,
                        GFile         *file)
{
  GBookmarkFile *bookmarks;
  GFileInfo *info;
  GError *error;
  char *title;
  char *uri;
  GDateTime *now;

  error = NULL;
  bookmarks = server_list_load (view);

  if (!bookmarks)
    return;

  uri = g_file_get_uri (file);

  info = g_file_query_info (file,
                            G_FILE_ATTRIBUTE_STANDARD_DISPLAY_NAME,
                            G_FILE_QUERY_INFO_NONE,
                            NULL,
                            &error);
  title = g_file_info_get_attribute_as_string (info, G_FILE_ATTRIBUTE_STANDARD_DISPLAY_NAME);

  g_bookmark_file_set_title (bookmarks, uri, title);
  now = g_date_time_new_now_utc ();
  g_bookmark_file_set_visited_date_time (bookmarks, uri, now);
  g_date_time_unref (now);
  g_bookmark_file_add_application (bookmarks, uri, NULL, NULL);

  server_list_save (bookmarks);

  g_bookmark_file_free (bookmarks);
  g_clear_object (&info);
  g_free (title);
  g_free (uri);
}

static void
server_list_remove_server (SitPlacesView *view,
                           const char    *uri)
{
  GBookmarkFile *bookmarks;

  bookmarks = server_list_load (view);

  if (!bookmarks)
    return;

  g_bookmark_file_remove_item (bookmarks, uri, NULL);
  server_list_save (bookmarks);

  g_bookmark_file_free (bookmarks);
}

/* Returns a toplevel SitWindow, or NULL if none */
static SitWindow *
get_toplevel (SitWidget *widget)
{
  SitWidget *toplevel;

  toplevel = SIT_WIDGET (sit_widget_get_root (widget));
  if (SIT_IS_WINDOW (toplevel))
    return SIT_WINDOW (toplevel);
  else
    return NULL;
}

static void
set_busy_cursor (SitPlacesView *view,
                 gboolean       busy)
{
  SitWidget *widget;
  SitWindow *toplevel;

  toplevel = get_toplevel (SIT_WIDGET (view));
  widget = SIT_WIDGET (toplevel);
  if (!toplevel || !sit_widget_get_realized (widget))
    return;

  if (busy)
    sit_widget_set_cursor_from_name (widget, "progress");
  else
    sit_widget_set_cursor (widget, NULL);
}

/* Activates the given row, with the given flags as parameter */
static void
activate_row (SitPlacesView      *view,
              SitPlacesViewRow   *row,
              SitPlacesOpenFlags  flags)
{
  GVolume *volume;
  GMount *mount;
  GFile *file;

  mount = sit_places_view_row_get_mount (row);
  volume = sit_places_view_row_get_volume (row);
  file = sit_places_view_row_get_file (row);

  if (file)
    {
      emit_open_location (view, file, flags);
    }
  else if (mount)
    {
      GFile *location = g_mount_get_default_location (mount);

      emit_open_location (view, location, flags);

      g_object_unref (location);
    }
  else if (volume && g_volume_can_mount (volume))
    {
      /*
       * When the row is activated, the unmounted volume shall
       * be mounted and opened right after.
       */
      view->should_open_location = TRUE;

      sit_places_view_row_set_busy (row, TRUE);
      mount_volume (view, volume);
    }
}

static void update_places (SitPlacesView *view);

static void
sit_places_view_finalize (GObject *object)
{
  SitPlacesView *view = (SitPlacesView *)object;

  if (view->entry_pulse_timeout_id > 0)
    g_source_remove (view->entry_pulse_timeout_id);

  g_clear_pointer (&view->search_query, g_free);
  g_clear_object (&view->server_list_file);
  g_clear_object (&view->server_list_monitor);
  g_clear_object (&view->volume_monitor);
  g_clear_object (&view->network_monitor);
  g_clear_object (&view->cancellable);
  g_clear_object (&view->networks_fetching_cancellable);
  g_clear_object (&view->path_size_group);
  g_clear_object (&view->space_size_group);

  G_OBJECT_CLASS (sit_places_view_parent_class)->finalize (object);
}

static void
sit_places_view_dispose (GObject *object)
{
  SitPlacesView *view = (SitPlacesView *)object;

  view->destroyed = 1;

  g_signal_handlers_disconnect_by_func (view->volume_monitor, update_places, object);

  if (view->network_monitor)
    g_signal_handlers_disconnect_by_func (view->network_monitor, update_places, object);

  if (view->server_list_monitor)
    g_signal_handlers_disconnect_by_func (view->server_list_monitor, server_file_changed_cb, object);

  g_cancellable_cancel (view->cancellable);
  g_cancellable_cancel (view->networks_fetching_cancellable);
  g_clear_pointer (&view->popup_menu, sit_widget_unparent);

  G_OBJECT_CLASS (sit_places_view_parent_class)->dispose (object);
}

static void
sit_places_view_get_property (GObject    *object,
                              guint       prop_id,
                              GValue     *value,
                              GParamSpec *pspec)
{
  SitPlacesView *self = SIT_PLACES_VIEW (object);

  switch (prop_id)
    {
    case PROP_LOADING:
      g_value_set_boolean (value, sit_places_view_get_loading (self));
      break;

    case PROP_OPEN_FLAGS:
      g_value_set_flags (value, sit_places_view_get_open_flags (self));
      break;

    case PROP_FETCHING_NETWORKS:
      g_value_set_boolean (value, sit_places_view_get_fetching_networks (self));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
sit_places_view_set_property (GObject      *object,
                              guint         prop_id,
                              const GValue *value,
                              GParamSpec   *pspec)
{
  SitPlacesView *self = SIT_PLACES_VIEW (object);

  switch (prop_id)
    {
    case PROP_OPEN_FLAGS:
      sit_places_view_set_open_flags (self, g_value_get_flags (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static gboolean
is_external_volume (GVolume *volume)
{
  gboolean is_external;
  GDrive *drive;
  char *id;

  drive = g_volume_get_drive (volume);
  id = g_volume_get_identifier (volume, G_VOLUME_IDENTIFIER_KIND_CLASS);

  is_external = g_volume_can_eject (volume);

  /* NULL volume identifier only happens on removable devices */
  is_external |= !id;

  if (drive)
    is_external |= g_drive_is_removable (drive);

  g_clear_object (&drive);
  g_free (id);

  return is_external;
}

typedef struct
{
  char          *uri;
  SitPlacesView *view;
} RemoveServerData;

static void
on_remove_server_button_clicked (RemoveServerData *data)
{
  server_list_remove_server (data->view, data->uri);

  populate_servers (data->view);
}

static void
populate_servers (SitPlacesView *view)
{
  GBookmarkFile *server_list;
  SitWidget *child;
  char **uris;
  gsize num_uris;
  int i;

  server_list = server_list_load (view);

  if (!server_list)
    return;

  uris = g_bookmark_file_get_uris (server_list, &num_uris);

  sit_stack_set_visible_child_name (SIT_STACK (view->recent_servers_stack),
                                    num_uris > 0 ? "list" : "empty");

  if (!uris)
    {
      g_bookmark_file_free (server_list);
      return;
    }

  /* clear previous items */
  while ((child = sit_widget_get_first_child (SIT_WIDGET (view->recent_servers_listbox))))
    sit_list_box_remove (SIT_LIST_BOX (view->recent_servers_listbox), child);

  for (i = 0; i < num_uris; i++)
    {
      RemoveServerData *data;
      SitWidget *row;
      SitWidget *grid;
      SitWidget *button;
      SitWidget *label;
      char *name;
      char *dup_uri;

      name = g_bookmark_file_get_title (server_list, uris[i], NULL);
      dup_uri = g_strdup (uris[i]);

      /* add to the recent servers listbox */
      row = sit_list_box_row_new ();

      grid = g_object_new (SIT_TYPE_GRID,
                           "orientation", SIT_ORIENTATION_VERTICAL,
                           NULL);

      /* name of the connected uri, if any */
      label = sit_label_new (name);
      sit_widget_set_hexpand (label, TRUE);
      sit_label_set_xalign (SIT_LABEL (label), 0.0);
      sit_label_set_ellipsize (SIT_LABEL (label), PANGO_ELLIPSIZE_END);
      sit_grid_attach (SIT_GRID (grid), label, 0, 0, 1, 1);

      /* the uri itself */
      label = sit_label_new (uris[i]);
      sit_widget_set_hexpand (label, TRUE);
      sit_label_set_xalign (SIT_LABEL (label), 0.0);
      sit_label_set_ellipsize (SIT_LABEL (label), PANGO_ELLIPSIZE_END);
      sit_widget_add_css_class (label, "dim-label");
      sit_grid_attach (SIT_GRID (grid), label, 0, 1, 1, 1);

      /* remove button */
      button = sit_button_new_from_icon_name ("window-close-symbolic");
      sit_widget_set_halign (button, SIT_ALIGN_END);
      sit_widget_set_valign (button, SIT_ALIGN_CENTER);
      sit_button_set_has_frame (SIT_BUTTON (button), FALSE);
      sit_widget_add_css_class (button, "sidebar-button");
      sit_widget_set_tooltip_text (button, _("Remove server"));
      sit_grid_attach (SIT_GRID (grid), button, 1, 0, 1, 2);

      sit_list_box_row_set_child (SIT_LIST_BOX_ROW (row), grid);
      sit_list_box_insert (SIT_LIST_BOX (view->recent_servers_listbox), row, -1);

      /* custom data */
      data = g_new0 (RemoveServerData, 1);
      data->view = view;
      data->uri = dup_uri;

      g_object_set_data_full (G_OBJECT (row), "uri", dup_uri, g_free);
      g_object_set_data_full (G_OBJECT (row), "remove-server-data", data, g_free);

      g_signal_connect_swapped (button,
                                "clicked",
                                G_CALLBACK (on_remove_server_button_clicked),
                                data);

      g_free (name);
    }

  g_strfreev (uris);
  g_bookmark_file_free (server_list);
}

static void
update_view_mode (SitPlacesView *view)
{
  SitWidget *child;
  gboolean show_listbox;

  show_listbox = FALSE;

  /* drives */
  for (child = sit_widget_get_first_child (SIT_WIDGET (view->listbox));
       child != NULL;
       child = sit_widget_get_next_sibling (child))
    {
      /* SitListBox filter rows by changing their SitWidget::child-visible property */
      if (sit_widget_get_child_visible (child))
        {
          show_listbox = TRUE;
          break;
        }
    }

  if (!show_listbox &&
      view->search_query &&
      view->search_query[0] != '\0')
    {
        sit_stack_set_visible_child_name (SIT_STACK (view->stack), "empty-search");
    }
  else
    {
      sit_stack_set_visible_child_name (SIT_STACK (view->stack), "browse");
    }
}

static void
insert_row (SitPlacesView *view,
            SitWidget     *row,
            gboolean       is_network)
{
  SitEventController *controller;
  SitShortcutTrigger *trigger;
  SitShortcutAction *action;
  SitShortcut *shortcut;
  SitGesture *gesture;

  g_object_set_data (G_OBJECT (row), "is-network", GINT_TO_POINTER (is_network));

  controller = sit_shortcut_controller_new ();
  trigger = sit_alternative_trigger_new (sit_keyval_trigger_new (GDK_KEY_F10, GDK_SHIFT_MASK),
                                         sit_keyval_trigger_new (GDK_KEY_Menu, 0));
  action = sit_callback_action_new (on_row_popup_menu, row, NULL);
  shortcut = sit_shortcut_new (trigger, action);
  sit_shortcut_controller_add_shortcut (SIT_SHORTCUT_CONTROLLER (controller), shortcut);
  sit_widget_add_controller (SIT_WIDGET (row), controller);

  gesture = sit_gesture_click_new ();
  sit_gesture_single_set_button (SIT_GESTURE_SINGLE (gesture), GDK_BUTTON_SECONDARY);
  g_signal_connect (gesture, "pressed", G_CALLBACK (click_cb), row);
  sit_widget_add_controller (row, SIT_EVENT_CONTROLLER (gesture));

  g_signal_connect (sit_places_view_row_get_eject_button (SIT_PLACES_VIEW_ROW (row)),
                    "clicked",
                    G_CALLBACK (on_eject_button_clicked),
                    row);

  sit_places_view_row_set_path_size_group (SIT_PLACES_VIEW_ROW (row), view->path_size_group);
  sit_places_view_row_set_space_size_group (SIT_PLACES_VIEW_ROW (row), view->space_size_group);

  sit_list_box_insert (SIT_LIST_BOX (view->listbox), row, -1);
}

static void
add_volume (SitPlacesView *view,
            GVolume       *volume)
{
  gboolean is_network;
  GMount *mount;
  GFile *root;
  GIcon *icon;
  char *identifier;
  char *name;
  char *path;

  if (is_external_volume (volume))
    return;

  identifier = g_volume_get_identifier (volume, G_VOLUME_IDENTIFIER_KIND_CLASS);
  is_network = g_strcmp0 (identifier, "network") == 0;

  mount = g_volume_get_mount (volume);
  root = mount ? g_mount_get_default_location (mount) : NULL;
  icon = g_volume_get_icon (volume);
  name = g_volume_get_name (volume);
  path = !is_network ? g_volume_get_identifier (volume, G_VOLUME_IDENTIFIER_KIND_UNIX_DEVICE) : NULL;

  if (!mount || !g_mount_is_shadowed (mount))
    {
      SitWidget *row;

      row = g_object_new (SIT_TYPE_PLACES_VIEW_ROW,
                          "icon", icon,
                          "name", name,
                          "path", path ? path : "",
                          "volume", volume,
                          "mount", mount,
                          "file", NULL,
                          "is-network", is_network,
                          NULL);

      insert_row (view, row, is_network);
    }

  g_clear_object (&root);
  g_clear_object (&icon);
  g_clear_object (&mount);
  g_free (identifier);
  g_free (name);
  g_free (path);
}

static void
add_mount (SitPlacesView *view,
           GMount        *mount)
{
  gboolean is_network;
  GFile *root;
  GIcon *icon;
  char *name;
  char *path;
  char *uri;
  char *schema;

  icon = g_mount_get_icon (mount);
  name = g_mount_get_name (mount);
  root = g_mount_get_default_location (mount);
  path = root ? g_file_get_parse_name (root) : NULL;
  uri = g_file_get_uri (root);
  schema = g_uri_parse_scheme (uri);
  is_network = g_strcmp0 (schema, "file") != 0;

  if (is_network)
    g_clear_pointer (&path, g_free);

  if (!g_mount_is_shadowed (mount))
    {
      SitWidget *row;

      row = g_object_new (SIT_TYPE_PLACES_VIEW_ROW,
                          "icon", icon,
                          "name", name,
                          "path", path ? path : "",
                          "volume", NULL,
                          "mount", mount,
                          "file", NULL,
                          "is-network", is_network,
                          NULL);

      insert_row (view, row, is_network);
    }

  g_clear_object (&root);
  g_clear_object (&icon);
  g_free (name);
  g_free (path);
  g_free (uri);
  g_free (schema);
}

static void
add_drive (SitPlacesView *view,
           GDrive        *drive)
{
  GList *volumes;
  GList *l;

  volumes = g_drive_get_volumes (drive);

  for (l = volumes; l != NULL; l = l->next)
    add_volume (view, l->data);

  g_list_free_full (volumes, g_object_unref);
}

static void
add_file (SitPlacesView *view,
          GFile         *file,
          GIcon         *icon,
          const char    *display_name,
          const char    *path,
          gboolean       is_network)
{
  SitWidget *row;
  row = g_object_new (SIT_TYPE_PLACES_VIEW_ROW,
                      "icon", icon,
                      "name", display_name,
                      "path", path,
                      "volume", NULL,
                      "mount", NULL,
                      "file", file,
                      "is_network", is_network,
                      NULL);

  insert_row (view, row, is_network);
}

static gboolean
has_networks (SitPlacesView *view)
{
  SitWidget *child;
  gboolean has_network = FALSE;

  for (child = sit_widget_get_first_child (SIT_WIDGET (view->listbox));
       child != NULL;
       child = sit_widget_get_next_sibling (child))
    {
      if (GPOINTER_TO_INT (g_object_get_data (G_OBJECT (child), "is-network")) &&
          g_object_get_data (G_OBJECT (child), "is-placeholder") == NULL)
      {
        has_network = TRUE;
        break;
      }
    }

  return has_network;
}

static void
update_network_state (SitPlacesView *view)
{
  if (view->network_placeholder == NULL)
    {
      view->network_placeholder = sit_list_box_row_new ();
      view->network_placeholder_label = sit_label_new ("");
      sit_label_set_xalign (SIT_LABEL (view->network_placeholder_label), 0.0);
      sit_widget_set_margin_start (view->network_placeholder_label, 12);
      sit_widget_set_margin_end (view->network_placeholder_label, 12);
      sit_widget_set_margin_top (view->network_placeholder_label, 6);
      sit_widget_set_margin_bottom (view->network_placeholder_label, 6);
      sit_widget_set_hexpand (view->network_placeholder_label, TRUE);
      sit_widget_set_sensitive (view->network_placeholder, FALSE);
      sit_list_box_row_set_child (SIT_LIST_BOX_ROW (view->network_placeholder),
                                  view->network_placeholder_label);
      g_object_set_data (G_OBJECT (view->network_placeholder),
                         "is-network", GINT_TO_POINTER (TRUE));
      /* mark the row as placeholder, so it always goes first */
      g_object_set_data (G_OBJECT (view->network_placeholder),
                         "is-placeholder", GINT_TO_POINTER (TRUE));
      sit_list_box_insert (SIT_LIST_BOX (view->listbox), view->network_placeholder, -1);
    }

  if (sit_places_view_get_fetching_networks (view))
    {
      /* only show a placeholder with a message if the list is empty.
       * otherwise just show the spinner in the header */
      if (!has_networks (view))
        {
          sit_widget_set_visible (view->network_placeholder, TRUE);
          sit_label_set_text (SIT_LABEL (view->network_placeholder_label),
                              _("Searching for network locations"));
        }
    }
  else if (!has_networks (view))
    {
      sit_widget_set_visible (view->network_placeholder, TRUE);
      sit_label_set_text (SIT_LABEL (view->network_placeholder_label),
                          _("No network locations found"));
    }
  else
    {
      sit_widget_set_visible (view->network_placeholder, FALSE);
    }
}

static void
monitor_network (SitPlacesView *view)
{
  GFile *network_file;
  GError *error;

  if (view->network_monitor)
    return;

  error = NULL;
  network_file = g_file_new_for_uri ("network:///");
  view->network_monitor = g_file_monitor (network_file,
                                          G_FILE_MONITOR_NONE,
                                          NULL,
                                          &error);

  g_clear_object (&network_file);

  if (error)
    {
      g_warning ("Error monitoring network: %s", error->message);
      g_clear_error (&error);
      return;
    }

  g_signal_connect_swapped (view->network_monitor,
                            "changed",
                            G_CALLBACK (update_places),
                            view);
}

static void
populate_networks (SitPlacesView   *view,
                   GFileEnumerator *enumerator,
                   GList           *detected_networks)
{
  GList *l;
  GFile *file;
  GFile *activatable_file;
  char *uri;
  GFileType type;
  GIcon *icon;
  char *display_name;

  for (l = detected_networks; l != NULL; l = l->next)
    {
      file = g_file_enumerator_get_child (enumerator, l->data);
      type = g_file_info_get_file_type (l->data);
      if (type == G_FILE_TYPE_SHORTCUT || type == G_FILE_TYPE_MOUNTABLE)
        uri = g_file_info_get_attribute_as_string (l->data, G_FILE_ATTRIBUTE_STANDARD_TARGET_URI);
      else
        uri = g_file_get_uri (file);
      activatable_file = g_file_new_for_uri (uri);
      display_name = g_file_info_get_attribute_as_string (l->data, G_FILE_ATTRIBUTE_STANDARD_DISPLAY_NAME);
      icon = g_file_info_get_icon (l->data);

      add_file (view, activatable_file, icon, display_name, NULL, TRUE);

      g_free (uri);
      g_free (display_name);
      g_clear_object (&file);
      g_clear_object (&activatable_file);
    }
}

static void
network_enumeration_next_files_finished (GObject      *source_object,
                                         GAsyncResult *res,
                                         gpointer      user_data)
{
  SitPlacesView *view;
  GList *detected_networks;
  GError *error;

  view = SIT_PLACES_VIEW (user_data);
  error = NULL;

  detected_networks = g_file_enumerator_next_files_finish (G_FILE_ENUMERATOR (source_object),
                                                           res, &error);

  if (error)
    {
      if (g_error_matches (error, G_IO_ERROR, G_IO_ERROR_CANCELLED))
        {
          g_clear_error (&error);
          g_object_unref (view);
          return;
        }

      g_warning ("Failed to fetch network locations: %s", error->message);
      g_clear_error (&error);
    }
  else
    {
      sit_places_view_set_fetching_networks (view, FALSE);
      populate_networks (view, G_FILE_ENUMERATOR (source_object), detected_networks);

      g_list_free_full (detected_networks, g_object_unref);
    }

  update_network_state (view);
  monitor_network (view);
  update_loading (view);

  g_object_unref (view);
}

static void
network_enumeration_finished (GObject      *source_object,
                              GAsyncResult *res,
                              gpointer      user_data)
{
  SitPlacesView *view = SIT_PLACES_VIEW (user_data);
  GFileEnumerator *enumerator;
  GError *error;

  error = NULL;
  enumerator = g_file_enumerate_children_finish (G_FILE (source_object), res, &error);

  if (error)
    {
      if (!g_error_matches (error, G_IO_ERROR, G_IO_ERROR_CANCELLED) &&
          !g_error_matches (error, G_IO_ERROR, G_IO_ERROR_NOT_SUPPORTED))
        g_warning ("Failed to fetch network locations: %s", error->message);

      g_clear_error (&error);
      g_object_unref (view);
    }
  else
    {
      g_file_enumerator_next_files_async (enumerator,
                                          G_MAXINT32,
                                          G_PRIORITY_DEFAULT,
                                          view->networks_fetching_cancellable,
                                          network_enumeration_next_files_finished,
                                          user_data);
      g_object_unref (enumerator);
    }
}

static void
fetch_networks (SitPlacesView *view)
{
  GFile *network_file;
  const char * const *supported_uris;
  gboolean found;

  supported_uris = g_vfs_get_supported_uri_schemes (g_vfs_get_default ());

  for (found = FALSE; !found && supported_uris && supported_uris[0]; supported_uris++)
    if (g_strcmp0 (supported_uris[0], "network") == 0)
      found = TRUE;

  if (!found)
    return;

  network_file = g_file_new_for_uri ("network:///");

  g_cancellable_cancel (view->networks_fetching_cancellable);
  g_clear_object (&view->networks_fetching_cancellable);
  view->networks_fetching_cancellable = g_cancellable_new ();
  sit_places_view_set_fetching_networks (view, TRUE);
  update_network_state (view);

  g_object_ref (view);
  g_file_enumerate_children_async (network_file,
                                   "standard::type,standard::target-uri,standard::name,standard::display-name,standard::icon",
                                   G_FILE_QUERY_INFO_NONE,
                                   G_PRIORITY_DEFAULT,
                                   view->networks_fetching_cancellable,
                                   network_enumeration_finished,
                                   view);

  g_clear_object (&network_file);
}

static void
update_places (SitPlacesView *view)
{
  GList *mounts;
  GList *volumes;
  GList *drives;
  GList *l;
  GIcon *icon;
  GFile *file;
  SitWidget *child;

  /* Clear all previously added items */
  while ((child = sit_widget_get_first_child (SIT_WIDGET (view->listbox))))
    sit_list_box_remove (SIT_LIST_BOX (view->listbox), child);

  view->network_placeholder = NULL;
  /* Inform clients that we started loading */
  sit_places_view_set_loading (view, TRUE);

  /* Add "Computer" row */
  file = g_file_new_for_path ("/");
  icon = g_themed_icon_new_with_default_fallbacks ("drive-harddisk");

  add_file (view, file, icon, _("Computer"), "/", FALSE);

  g_clear_object (&file);
  g_clear_object (&icon);

  /* Add currently connected drives */
  drives = g_volume_monitor_get_connected_drives (view->volume_monitor);

  for (l = drives; l != NULL; l = l->next)
    add_drive (view, l->data);

  g_list_free_full (drives, g_object_unref);

  /*
   * Since all volumes with an associated GDrive were already added with
   * add_drive before, add all volumes that aren't associated with a
   * drive.
   */
  volumes = g_volume_monitor_get_volumes (view->volume_monitor);

  for (l = volumes; l != NULL; l = l->next)
    {
      GVolume *volume;
      GDrive *drive;

      volume = l->data;
      drive = g_volume_get_drive (volume);

      if (drive)
        {
          g_object_unref (drive);
          continue;
        }

      add_volume (view, volume);
    }

  g_list_free_full (volumes, g_object_unref);

  /*
   * Now that all necessary drives and volumes were already added, add mounts
   * that have no volume, such as /etc/mtab mounts, ftp, sftp, etc.
   */
  mounts = g_volume_monitor_get_mounts (view->volume_monitor);

  for (l = mounts; l != NULL; l = l->next)
    {
      GMount *mount;
      GVolume *volume;

      mount = l->data;
      volume = g_mount_get_volume (mount);

      if (volume)
        {
          g_object_unref (volume);
          continue;
        }

      add_mount (view, mount);
    }

  g_list_free_full (mounts, g_object_unref);

  /* load saved servers */
  populate_servers (view);

  /* fetch networks and add them asynchronously */
  fetch_networks (view);

  update_view_mode (view);
  /* Check whether we still are in a loading state */
  update_loading (view);
}

static void
server_mount_ready_cb (GObject      *source_file,
                       GAsyncResult *res,
                       gpointer      user_data)
{
  SitPlacesView *view = SIT_PLACES_VIEW (user_data);
  gboolean should_show;
  GError *error;
  GFile *location;

  location = G_FILE (source_file);
  should_show = TRUE;
  error = NULL;

  g_file_mount_enclosing_volume_finish (location, res, &error);
  if (error)
    {
      should_show = FALSE;

      if (error->code == G_IO_ERROR_ALREADY_MOUNTED)
        {
          /*
           * Already mounted volume is not a critical error
           * and we can still continue with the operation.
           */
          should_show = TRUE;
        }
      else if (error->domain != G_IO_ERROR ||
               (error->code != G_IO_ERROR_CANCELLED &&
                error->code != G_IO_ERROR_FAILED_HANDLED))
        {
          /* if it wasn't cancelled show a dialog */
          emit_show_error_message (view, _("Unable to access location"), error->message);
        }

      /* The operation got cancelled by the user and or the error
         has been handled already. */
      g_clear_error (&error);
    }

  if (view->destroyed)
    {
      g_object_unref (view);
      return;
    }

  view->should_pulse_entry = FALSE;
  sit_entry_set_progress_fraction (SIT_ENTRY (view->address_entry), 0);

  /* Restore from Cancel to Connect */
  sit_button_set_label (SIT_BUTTON (view->connect_button), _("Con_nect"));
  sit_widget_set_sensitive (view->address_entry, TRUE);
  view->connecting_to_server = FALSE;

  if (should_show)
    {
      server_list_add_server (view, location);

      /*
       * Only clear the entry if it successfully connects to the server.
       * Otherwise, the user would lost the typed address even if it fails
       * to connect.
       */
      sit_editable_set_text (SIT_EDITABLE (view->address_entry), "");

      if (view->should_open_location)
        {
          GMount *mount;
          GFile *root;

          /*
           * If the mount is not found at this point, it is probably user-
           * invisible, which happens e.g for smb-browse, but the location
           * should be opened anyway...
           */
          mount = g_file_find_enclosing_mount (location, view->cancellable, NULL);
          if (mount)
            {
              root = g_mount_get_default_location (mount);

              emit_open_location (view, root, view->open_flags);

              g_object_unref (root);
              g_object_unref (mount);
            }
          else
            {
              emit_open_location (view, location, view->open_flags);
            }
        }
    }

  update_places (view);
  g_object_unref (view);
}

static void
volume_mount_ready_cb (GObject      *source_volume,
                       GAsyncResult *res,
                       gpointer      user_data)
{
  SitPlacesView *view = SIT_PLACES_VIEW (user_data);
  gboolean should_show;
  GVolume *volume;
  GError *error;

  volume = G_VOLUME (source_volume);
  should_show = TRUE;
  error = NULL;

  g_volume_mount_finish (volume, res, &error);

  if (error)
    {
      should_show = FALSE;

      if (error->code == G_IO_ERROR_ALREADY_MOUNTED)
        {
          /*
           * If the volume was already mounted, it's not a hard error
           * and we can still continue with the operation.
           */
          should_show = TRUE;
        }
      else if (error->domain != G_IO_ERROR ||
               (error->code != G_IO_ERROR_CANCELLED &&
                error->code != G_IO_ERROR_FAILED_HANDLED))
        {
          /* if it wasn't cancelled show a dialog */
          emit_show_error_message (SIT_PLACES_VIEW (user_data), _("Unable to access location"), error->message);
          should_show = FALSE;
        }

      /* The operation got cancelled by the user and or the error
         has been handled already. */
      g_clear_error (&error);
    }

  if (view->destroyed)
    {
      g_object_unref(view);
      return;
    }

  view->row_for_action = NULL;
  view->mounting_volume = FALSE;
  update_loading (view);

  if (should_show)
    {
      GMount *mount;
      GFile *root;

      mount = g_volume_get_mount (volume);
      root = g_mount_get_default_location (mount);

      if (view->should_open_location)
        emit_open_location (SIT_PLACES_VIEW (user_data), root, view->open_flags);

      g_object_unref (mount);
      g_object_unref (root);
    }

  update_places (view);
  g_object_unref (view);
}

static void
unmount_ready_cb (GObject      *source_mount,
                  GAsyncResult *res,
                  gpointer      user_data)
{
  SitPlacesView *view;
  GMount *mount;
  GError *error;

  view = SIT_PLACES_VIEW (user_data);
  mount = G_MOUNT (source_mount);
  error = NULL;

  g_mount_unmount_with_operation_finish (mount, res, &error);

  if (error)
    {
      if (error->domain != G_IO_ERROR ||
          (error->code != G_IO_ERROR_CANCELLED &&
           error->code != G_IO_ERROR_FAILED_HANDLED))
        {
          /* if it wasn't cancelled show a dialog */
          emit_show_error_message (view, _("Unable to unmount volume"), error->message);
        }

      g_clear_error (&error);
    }

  if (view->destroyed) {
    g_object_unref (view);
    return;
  }

  view->unmounting_mount = FALSE;
  update_loading (view);

  g_object_unref (view);
}

static gboolean
pulse_entry_cb (gpointer user_data)
{
  SitPlacesView *view = SIT_PLACES_VIEW (user_data);

  if (view->destroyed)
    {
      view->entry_pulse_timeout_id = 0;

      return G_SOURCE_REMOVE;
    }
  else if (view->should_pulse_entry)
    {
      sit_entry_progress_pulse (SIT_ENTRY (view->address_entry));

      return G_SOURCE_CONTINUE;
    }
  else
    {
      sit_entry_set_progress_fraction (SIT_ENTRY (view->address_entry), 0);
      view->entry_pulse_timeout_id = 0;

      return G_SOURCE_REMOVE;
    }
}

static void
unmount_mount (SitPlacesView *view,
               GMount        *mount)
{
  GMountOperation *operation;
  SitWidget *toplevel;

  toplevel = SIT_WIDGET (sit_widget_get_root (SIT_WIDGET (view)));

  g_cancellable_cancel (view->cancellable);
  g_clear_object (&view->cancellable);
  view->cancellable = g_cancellable_new ();

  view->unmounting_mount = TRUE;
  update_loading (view);

  g_object_ref (view);

  operation = sit_mount_operation_new (SIT_WINDOW (toplevel));
  g_mount_unmount_with_operation (mount,
                                  0,
                                  operation,
                                  view->cancellable,
                                  unmount_ready_cb,
                                  view);
  g_object_unref (operation);
}

static void
mount_server (SitPlacesView *view,
              GFile         *location)
{
  GMountOperation *operation;
  SitWidget *toplevel;

  g_cancellable_cancel (view->cancellable);
  g_clear_object (&view->cancellable);
  /* User cliked when the operation was ongoing, so wanted to cancel it */
  if (view->connecting_to_server)
    return;

  view->cancellable = g_cancellable_new ();
  toplevel = SIT_WIDGET (sit_widget_get_root (SIT_WIDGET (view)));
  operation = sit_mount_operation_new (SIT_WINDOW (toplevel));

  view->should_pulse_entry = TRUE;
  sit_entry_set_progress_pulse_step (SIT_ENTRY (view->address_entry), 0.1);
  sit_entry_set_progress_fraction (SIT_ENTRY (view->address_entry), 0.1);
  /* Allow to cancel the operation */
  sit_button_set_label (SIT_BUTTON (view->connect_button), _("Cance_l"));
  sit_widget_set_sensitive (view->address_entry, FALSE);
  view->connecting_to_server = TRUE;
  update_loading (view);

  if (view->entry_pulse_timeout_id == 0)
    view->entry_pulse_timeout_id = g_timeout_add (100, (GSourceFunc) pulse_entry_cb, view);

  g_mount_operation_set_password_save (operation, G_PASSWORD_SAVE_FOR_SESSION);

  /* make sure we keep the view around for as long as we are running */
  g_object_ref (view);

  g_file_mount_enclosing_volume (location,
                                 0,
                                 operation,
                                 view->cancellable,
                                 server_mount_ready_cb,
                                 view);

  /* unref operation here - g_file_mount_enclosing_volume() does ref for itself */
  g_object_unref (operation);
}

static void
mount_volume (SitPlacesView *view,
              GVolume       *volume)
{
  GMountOperation *operation;
  SitWidget *toplevel;

  toplevel = SIT_WIDGET (sit_widget_get_root (SIT_WIDGET (view)));
  operation = sit_mount_operation_new (SIT_WINDOW (toplevel));

  g_cancellable_cancel (view->cancellable);
  g_clear_object (&view->cancellable);
  view->cancellable = g_cancellable_new ();

  view->mounting_volume = TRUE;
  update_loading (view);

  g_mount_operation_set_password_save (operation, G_PASSWORD_SAVE_FOR_SESSION);

  /* make sure we keep the view around for as long as we are running */
  g_object_ref (view);

  g_volume_mount (volume,
                  0,
                  operation,
                  view->cancellable,
                  volume_mount_ready_cb,
                  view);

  /* unref operation here - g_file_mount_enclosing_volume() does ref for itself */
  g_object_unref (operation);
}

static void
open_cb (SitWidget  *widget,
         const char *action_name,
         GVariant   *parameter)
{
  SitPlacesView *view = SIT_PLACES_VIEW (widget);
  SitPlacesOpenFlags flags = SIT_PLACES_OPEN_NORMAL;

  if (view->row_for_action == NULL)
    return;

  if (strcmp (action_name, "location.open") == 0)
    flags = SIT_PLACES_OPEN_NORMAL;
  else if (strcmp (action_name, "location.open-tab") == 0)
    flags = SIT_PLACES_OPEN_NEW_TAB;
  else if (strcmp (action_name, "location.open-window") == 0)
    flags = SIT_PLACES_OPEN_NEW_WINDOW;

  activate_row (view, view->row_for_action, flags);
}

static void
mount_cb (SitWidget  *widget,
          const char *action_name,
          GVariant   *parameter)
{
  SitPlacesView *view = SIT_PLACES_VIEW (widget);
  GVolume *volume;

  if (view->row_for_action == NULL)
    return;

  volume = sit_places_view_row_get_volume (view->row_for_action);

  /*
   * When the mount item is activated, it's expected that
   * the volume only gets mounted, without opening it after
   * the operation is complete.
   */
  view->should_open_location = FALSE;

  sit_places_view_row_set_busy (view->row_for_action, TRUE);
  mount_volume (view, volume);
}

static void
unmount_cb (SitWidget  *widget,
            const char *action_name,
            GVariant   *parameter)
{
  SitPlacesView *view = SIT_PLACES_VIEW (widget);
  GMount *mount;

  if (view->row_for_action == NULL)
    return;

  mount = sit_places_view_row_get_mount (view->row_for_action);

  sit_places_view_row_set_busy (view->row_for_action, TRUE);

  unmount_mount (view, mount);
}

static void
attach_protocol_row_to_grid (SitGrid     *grid,
                             const char *protocol_name,
                             const char *protocol_prefix)
{
  SitWidget *name_label;
  SitWidget *prefix_label;

  name_label = sit_label_new (protocol_name);
  sit_widget_set_halign (name_label, SIT_ALIGN_START);
  sit_grid_attach_next_to (grid, name_label, NULL, SIT_POS_BOTTOM, 1, 1);

  prefix_label = sit_label_new (protocol_prefix);
  sit_widget_set_halign (prefix_label, SIT_ALIGN_START);
  sit_grid_attach_next_to (grid, prefix_label, name_label, SIT_POS_RIGHT, 1, 1);
}

static void
populate_available_protocols_grid (SitGrid *grid)
{
  const char * const *supported_protocols;
  gboolean has_any = FALSE;

  supported_protocols = g_vfs_get_supported_uri_schemes (g_vfs_get_default ());

  if (g_strv_contains (supported_protocols, "afp"))
    {
      attach_protocol_row_to_grid (grid, _("AppleTalk"), "afp://");
      has_any = TRUE;
    }

  if (g_strv_contains (supported_protocols, "ftp"))
    {
      attach_protocol_row_to_grid (grid, _("File Transfer Protocol"),
                                   /* Translators: do not translate ftp:// and ftps:// */
                                   _("ftp:// or ftps://"));
      has_any = TRUE;
    }

  if (g_strv_contains (supported_protocols, "nfs"))
    {
      attach_protocol_row_to_grid (grid, _("Network File System"), "nfs://");
      has_any = TRUE;
    }

  if (g_strv_contains (supported_protocols, "smb"))
    {
      attach_protocol_row_to_grid (grid, _("Samba"), "smb://");
      has_any = TRUE;
    }

  if (g_strv_contains (supported_protocols, "ssh"))
    {
      attach_protocol_row_to_grid (grid, _("SSH File Transfer Protocol"),
                                   /* Translators: do not translate sftp:// and ssh:// */
                                   _("sftp:// or ssh://"));
      has_any = TRUE;
    }

  if (g_strv_contains (supported_protocols, "dav"))
    {
      attach_protocol_row_to_grid (grid, _("WebDAV"),
                                   /* Translators: do not translate dav:// and davs:// */
                                   _("dav:// or davs://"));
      has_any = TRUE;
    }

  if (!has_any)
    sit_widget_set_visible (SIT_WIDGET (grid), FALSE);
}

static GMenuModel *
get_menu_model (void)
{
  GMenu *menu;
  GMenu *section;
  GMenuItem *item;

  menu = g_menu_new ();
  section = g_menu_new ();
  item = g_menu_item_new (_("_Open"), "location.open");
  g_menu_append_item (section, item);
  g_object_unref (item);

  item = g_menu_item_new (_("Open in New _Tab"), "location.open-tab");
  g_menu_item_set_attribute (item, "hidden-when", "s", "action-disabled");
  g_menu_append_item (section, item);
  g_object_unref (item);

  item = g_menu_item_new (_("Open in New _Window"), "location.open-window");
  g_menu_item_set_attribute (item, "hidden-when", "s", "action-disabled");
  g_menu_append_item (section, item);
  g_object_unref (item);

  g_menu_append_section (menu, NULL, G_MENU_MODEL (section));
  g_object_unref (section);

  section = g_menu_new ();
  item = g_menu_item_new (_("_Disconnect"), "location.disconnect");
  g_menu_item_set_attribute (item, "hidden-when", "s", "action-disabled");
  g_menu_append_item (section, item);
  g_object_unref (item);

  item = g_menu_item_new (_("_Unmount"), "location.unmount");
  g_menu_item_set_attribute (item, "hidden-when", "s", "action-disabled");
  g_menu_append_item (section, item);
  g_object_unref (item);


  item = g_menu_item_new (_("_Connect"), "location.connect");
  g_menu_item_set_attribute (item, "hidden-when", "s", "action-disabled");
  g_menu_append_item (section, item);
  g_object_unref (item);

  item = g_menu_item_new (_("_Mount"), "location.mount");
  g_menu_item_set_attribute (item, "hidden-when", "s", "action-disabled");
  g_menu_append_item (section, item);
  g_object_unref (item);

  g_menu_append_section (menu, NULL, G_MENU_MODEL (section));
  g_object_unref (section);

  return G_MENU_MODEL (menu);
}

static void
_popover_set_pointing_to_widget (SitPopover *popover,
                                 SitWidget  *target)
{
  SitWidget *parent;
  graphene_point_t p;
  double w, h;

  parent = sit_widget_get_parent (SIT_WIDGET (popover));

  if (!sit_widget_compute_point (target, parent, &GRAPHENE_POINT_INIT (0, 0), &p))
    return;

  w = sit_widget_get_width (target);
  h = sit_widget_get_height (target);

  sit_popover_set_pointing_to (popover, &(GdkRectangle){p.x, p.y, w, h});
}

static gboolean
real_popup_menu (SitWidget *widget,
                 double x,
                 double y)
{
  SitPlacesViewRow *row = SIT_PLACES_VIEW_ROW (widget);
  SitPlacesView *view;
  GMount *mount;
  GFile *file;
  gboolean is_network;

  view = SIT_PLACES_VIEW (sit_widget_get_ancestor (SIT_WIDGET (row), SIT_TYPE_PLACES_VIEW));

  mount = sit_places_view_row_get_mount (row);
  file = sit_places_view_row_get_file (row);
  is_network = sit_places_view_row_get_is_network (row);

  sit_widget_action_set_enabled (SIT_WIDGET (view), "location.disconnect",
                                 !file && mount && is_network);
  sit_widget_action_set_enabled (SIT_WIDGET (view), "location.unmount",
                                 !file && mount && !is_network);
  sit_widget_action_set_enabled (SIT_WIDGET (view), "location.connect",
                                 !file && !mount && is_network);
  sit_widget_action_set_enabled (SIT_WIDGET (view), "location.mount",
                                 !file && !mount && !is_network);

  if (!view->popup_menu)
    {
      GMenuModel *model = get_menu_model ();

      view->popup_menu = sit_popover_menu_new_from_model (model);
      sit_popover_set_position (SIT_POPOVER (view->popup_menu), SIT_POS_BOTTOM);

      sit_popover_set_has_arrow (SIT_POPOVER (view->popup_menu), FALSE);
      sit_widget_set_halign (view->popup_menu, SIT_ALIGN_START);
      sit_widget_set_parent (view->popup_menu, SIT_WIDGET (view));

      g_object_unref (model);
    }

  if (view->row_for_action)
    g_object_set_data (G_OBJECT (view->row_for_action), "menu", NULL);

  if (x == -1 && y == -1)
    _popover_set_pointing_to_widget (SIT_POPOVER (view->popup_menu), SIT_WIDGET (row));
  else
    {
      graphene_point_t p;
      if (!sit_widget_compute_point (widget, SIT_WIDGET (view),
                                     &GRAPHENE_POINT_INIT (x, y),
                                     &p))
        graphene_point_init (&p, x, y);
      sit_popover_set_pointing_to (SIT_POPOVER (view->popup_menu),
                                   &(GdkRectangle){p.x, p.y, 0, 0});
    }

  view->row_for_action = row;
  if (view->row_for_action)
    g_object_set_data (G_OBJECT (view->row_for_action), "menu", view->popup_menu);

  sit_popover_popup (SIT_POPOVER (view->popup_menu));

  return TRUE;
}

static gboolean
on_row_popup_menu (SitWidget *widget,
                   GVariant *args,
                   gpointer user_data)
{
  return real_popup_menu (widget, -1, -1);
}

static void
click_cb (SitGesture *gesture,
          int         n_press,
          double      x,
          double      y,
          gpointer    user_data)
{
  real_popup_menu (SIT_WIDGET (user_data), x, y);
}

static gboolean
on_key_press_event (SitEventController *controller,
                    guint               keyval,
                    guint               keycode,
                    GdkModifierType     state,
                    SitPlacesView      *view)
{
  GdkModifierType modifiers;

  modifiers = sit_accelerator_get_default_mod_mask ();

  if (keyval == GDK_KEY_Return ||
      keyval == GDK_KEY_KP_Enter ||
      keyval == GDK_KEY_ISO_Enter ||
      keyval == GDK_KEY_space)
    {
      SitWidget *focus_widget;
      SitWindow *toplevel;

      view->current_open_flags = SIT_PLACES_OPEN_NORMAL;
      toplevel = get_toplevel (SIT_WIDGET (view));

      if (!toplevel)
        return FALSE;

      focus_widget = sit_root_get_focus (SIT_ROOT (toplevel));

      if (!SIT_IS_PLACES_VIEW_ROW (focus_widget))
        return FALSE;

      if ((state & modifiers) == GDK_SHIFT_MASK)
        view->current_open_flags = SIT_PLACES_OPEN_NEW_TAB;
      else if ((state & modifiers) == GDK_CONTROL_MASK)
        view->current_open_flags = SIT_PLACES_OPEN_NEW_WINDOW;

      activate_row (view, SIT_PLACES_VIEW_ROW (focus_widget), view->current_open_flags);

      return TRUE;
    }

  return FALSE;
}

static void
on_middle_click_row_event (SitGestureClick *gesture,
                           guint            n_press,
                           double           x,
                           double           y,
                           SitPlacesView   *view)
{
  SitListBoxRow *row;

  if (n_press != 1)
    return;

  row = sit_list_box_get_row_at_y (SIT_LIST_BOX (view->listbox), y);
  if (row != NULL && sit_widget_is_sensitive (SIT_WIDGET (row)))
    activate_row (view, SIT_PLACES_VIEW_ROW (row), SIT_PLACES_OPEN_NEW_TAB);
}


static void
on_eject_button_clicked (SitWidget        *widget,
                         SitPlacesViewRow *row)
{
  if (row)
    {
      SitWidget *view = sit_widget_get_ancestor (SIT_WIDGET (row), SIT_TYPE_PLACES_VIEW);

      unmount_mount (SIT_PLACES_VIEW (view), sit_places_view_row_get_mount (row));
    }
}

static void
on_connect_button_clicked (SitPlacesView *view)
{
  const char *uri;
  GFile *file;

  file = NULL;

  /*
   * Since the 'Connect' button is updated whenever the typed
   * address changes, it is sufficient to check if it's sensitive
   * or not, in order to determine if the given address is valid.
   */
  if (!sit_widget_get_sensitive (view->connect_button))
    return;

  uri = sit_editable_get_text (SIT_EDITABLE (view->address_entry));

  if (uri != NULL && uri[0] != '\0')
    file = g_file_new_for_commandline_arg (uri);

  if (file)
    {
      view->should_open_location = TRUE;

      mount_server (view, file);
    }
  else
    {
      emit_show_error_message (view, _("Unable to get remote server location"), NULL);
    }
}

static void
on_address_entry_text_changed (SitPlacesView *view)
{
  const char * const *supported_protocols;
  char *address, *scheme;
  gboolean supported;

  supported = FALSE;
  supported_protocols = g_vfs_get_supported_uri_schemes (g_vfs_get_default ());
  address = g_strdup (sit_editable_get_text (SIT_EDITABLE (view->address_entry)));
  scheme = g_uri_parse_scheme (address);

  if (!supported_protocols)
    goto out;

  if (!scheme)
    goto out;

  supported = g_strv_contains (supported_protocols, scheme) &&
              !g_strv_contains (unsupported_protocols, scheme);

out:
  sit_widget_set_sensitive (view->connect_button, supported);
  if (scheme && !supported)
    sit_widget_add_css_class (view->address_entry, "error");
  else
    sit_widget_remove_css_class (view->address_entry, "error");

  g_free (address);
  g_free (scheme);
}

static void
on_address_entry_show_help_pressed (SitPlacesView        *view,
                                    SitEntryIconPosition  icon_pos,
                                    SitEntry             *entry)
{
  GdkRectangle rect;
  graphene_point_t p;

  /* Setup the auxiliary popover's rectangle */
  sit_entry_get_icon_area (SIT_ENTRY (view->address_entry),
                           SIT_ENTRY_ICON_SECONDARY,
                           &rect);
  if (!sit_widget_compute_point (view->address_entry, SIT_WIDGET (view),
                                 &GRAPHENE_POINT_INIT (rect.x, rect.y), &p))
    graphene_point_init (&p, rect.x, rect.y);

  rect.x = p.x;
  rect.y = p.y;
  sit_popover_set_pointing_to (SIT_POPOVER (view->server_adresses_popover), &rect);
  sit_widget_set_visible (view->server_adresses_popover, TRUE);
}

static void
on_recent_servers_listbox_row_activated (SitPlacesView    *view,
                                         SitPlacesViewRow *row,
                                         SitWidget        *listbox)
{
  char *uri;

  uri = g_object_get_data (G_OBJECT (row), "uri");

  sit_editable_set_text (SIT_EDITABLE (view->address_entry), uri);

  sit_widget_set_visible (view->recent_servers_popover, FALSE);
}

static void
on_listbox_row_activated (SitPlacesView    *view,
                          SitPlacesViewRow *row,
                          SitWidget        *listbox)
{
  activate_row (view, row, view->current_open_flags);
}

static gboolean
listbox_filter_func (SitListBoxRow *row,
                     gpointer       user_data)
{
  SitPlacesView *view = SIT_PLACES_VIEW (user_data);
  gboolean is_placeholder;
  gboolean retval;
  gboolean searching;
  char *name;
  char *path;

  retval = FALSE;
  searching = view->search_query && view->search_query[0] != '\0';

  is_placeholder = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (row), "is-placeholder"));

  if (is_placeholder && searching)
    return FALSE;

  if (!searching)
    return TRUE;

  g_object_get (row,
                "name", &name,
                "path", &path,
                NULL);

  if (name)
    {
      char *lowercase_name = g_utf8_strdown (name, -1);

      retval |= strstr (lowercase_name, view->search_query) != NULL;

      g_free (lowercase_name);
    }

  if (path)
    {
      char *lowercase_path = g_utf8_strdown (path, -1);

      retval |= strstr (lowercase_path, view->search_query) != NULL;

      g_free (lowercase_path);
    }

  g_free (name);
  g_free (path);

  return retval;
}

static void
listbox_header_func (SitListBoxRow *row,
                     SitListBoxRow *before,
                     gpointer       user_data)
{
  gboolean row_is_network;
  char *text;

  text = NULL;
  row_is_network = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (row), "is-network"));

  if (!before)
    {
      text = g_strdup_printf ("<b>%s</b>", row_is_network ? _("Networks") : _("On This Computer"));
    }
  else
    {
      gboolean before_is_network;

      before_is_network = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (before), "is-network"));

      if (before_is_network != row_is_network)
        text = g_strdup_printf ("<b>%s</b>", row_is_network ? _("Networks") : _("On This Computer"));
    }

  if (text)
    {
      SitWidget *header;
      SitWidget *label;
      SitWidget *separator;

      header = sit_box_new (SIT_ORIENTATION_VERTICAL, 6);
      sit_widget_set_margin_top (header, 6);

      separator = sit_separator_new (SIT_ORIENTATION_HORIZONTAL);

      label = g_object_new (SIT_TYPE_LABEL,
                            "use_markup", TRUE,
                            "margin-start", 12,
                            "label", text,
                            "xalign", 0.0f,
                            NULL);
      if (row_is_network)
        {
          SitWidget *header_name;
          SitWidget *network_header_spinner;

          sit_widget_set_margin_end (label, 6);

          header_name = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
          network_header_spinner = sit_spinner_new ();
          sit_widget_set_margin_end (network_header_spinner, 12);
          g_object_bind_property (SIT_PLACES_VIEW (user_data),
                                  "fetching-networks",
                                  network_header_spinner,
                                  "spinning",
                                  G_BINDING_SYNC_CREATE);

          sit_box_append (SIT_BOX (header_name), label);
          sit_box_append (SIT_BOX (header_name), network_header_spinner);
          sit_box_append (SIT_BOX (header), header_name);
        }
      else
        {
          sit_widget_set_hexpand (label, TRUE);
          sit_widget_set_margin_end (label, 12);
          sit_box_append (SIT_BOX (header), label);
        }

      sit_box_append (SIT_BOX (header), separator);

      sit_list_box_row_set_header (row, header);

      g_free (text);
    }
  else
    {
      sit_list_box_row_set_header (row, NULL);
    }
}

static int
listbox_sort_func (SitListBoxRow *row1,
                   SitListBoxRow *row2,
                   gpointer       user_data)
{
  gboolean row1_is_network;
  gboolean row2_is_network;
  char *path1;
  char *path2;
  gboolean *is_placeholder1;
  gboolean *is_placeholder2;
  int retval;

  row1_is_network = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (row1), "is-network"));
  row2_is_network = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (row2), "is-network"));

  retval = row1_is_network - row2_is_network;

  if (retval != 0)
    return retval;

  is_placeholder1 = g_object_get_data (G_OBJECT (row1), "is-placeholder");
  is_placeholder2 = g_object_get_data (G_OBJECT (row2), "is-placeholder");

  /* we can't have two placeholders for the same section */
  g_assert (!(is_placeholder1 != NULL && is_placeholder2 != NULL));

  if (is_placeholder1)
    return -1;
  if (is_placeholder2)
    return 1;

  g_object_get (row1, "path", &path1, NULL);
  g_object_get (row2, "path", &path2, NULL);

  retval = g_utf8_collate (path1, path2);

  g_free (path1);
  g_free (path2);

  return retval;
}

static void
sit_places_view_constructed (GObject *object)
{
  SitPlacesView *view = SIT_PLACES_VIEW (object);

  G_OBJECT_CLASS (sit_places_view_parent_class)->constructed (object);

  sit_list_box_set_sort_func (SIT_LIST_BOX (view->listbox),
                              listbox_sort_func,
                              object,
                              NULL);
  sit_list_box_set_filter_func (SIT_LIST_BOX (view->listbox),
                                listbox_filter_func,
                                object,
                                NULL);
  sit_list_box_set_header_func (SIT_LIST_BOX (view->listbox),
                                listbox_header_func,
                                object,
                                NULL);

  /* load drives */
  update_places (view);

  g_signal_connect_swapped (view->volume_monitor,
                            "mount-added",
                            G_CALLBACK (update_places),
                            object);
  g_signal_connect_swapped (view->volume_monitor,
                            "mount-changed",
                            G_CALLBACK (update_places),
                            object);
  g_signal_connect_swapped (view->volume_monitor,
                            "mount-removed",
                            G_CALLBACK (update_places),
                            object);
  g_signal_connect_swapped (view->volume_monitor,
                            "volume-added",
                            G_CALLBACK (update_places),
                            object);
  g_signal_connect_swapped (view->volume_monitor,
                            "volume-changed",
                            G_CALLBACK (update_places),
                            object);
  g_signal_connect_swapped (view->volume_monitor,
                            "volume-removed",
                            G_CALLBACK (update_places),
                            object);
}

static void
sit_places_view_map (SitWidget *widget)
{
  SitPlacesView *view = SIT_PLACES_VIEW (widget);

  sit_editable_set_text (SIT_EDITABLE (view->address_entry), "");

  SIT_WIDGET_CLASS (sit_places_view_parent_class)->map (widget);
}

static void
sit_places_view_class_init (SitPlacesViewClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->finalize = sit_places_view_finalize;
  object_class->dispose = sit_places_view_dispose;
  object_class->constructed = sit_places_view_constructed;
  object_class->get_property = sit_places_view_get_property;
  object_class->set_property = sit_places_view_set_property;

  widget_class->map = sit_places_view_map;

  /*
   * SitPlacesView::open-location:
   * @view: the object which received the signal.
   * @location: (type Gio.File): GFile to which the caller should switch.
   * @open_flags: a single value from SitPlacesOpenFlags specifying how the @location
   * should be opened.
   *
   * The places view emits this signal when the user selects a location
   * in it. The calling application should display the contents of that
   * location; for example, a file manager should show a list of files in
   * the specified location.
   */
  places_view_signals [OPEN_LOCATION] =
          g_signal_new (I_("open-location"),
                        G_OBJECT_CLASS_TYPE (object_class),
                        G_SIGNAL_RUN_FIRST,
                        G_STRUCT_OFFSET (SitPlacesViewClass, open_location),
                        NULL, NULL,
                        _sit_marshal_VOID__OBJECT_FLAGS,
                        G_TYPE_NONE, 2,
                        G_TYPE_OBJECT,
                        SIT_TYPE_PLACES_OPEN_FLAGS);
  g_signal_set_va_marshaller (places_view_signals [OPEN_LOCATION],
                              G_TYPE_FROM_CLASS (object_class),
                              _sit_marshal_VOID__OBJECT_FLAGSv);

  /*
   * SitPlacesView::show-error-message:
   * @view: the object which received the signal.
   * @primary: primary message with a summary of the error to show.
   * @secondary: secondary message with details of the error to show.
   *
   * The places view emits this signal when it needs the calling
   * application to present an error message.  Most of these messages
   * refer to mounting or unmounting media, for example, when a drive
   * cannot be started for some reason.
   */
  places_view_signals [SHOW_ERROR_MESSAGE] =
          g_signal_new (I_("show-error-message"),
                        G_OBJECT_CLASS_TYPE (object_class),
                        G_SIGNAL_RUN_FIRST,
                        G_STRUCT_OFFSET (SitPlacesViewClass, show_error_message),
                        NULL, NULL,
                        _sit_marshal_VOID__STRING_STRING,
                        G_TYPE_NONE, 2,
                        G_TYPE_STRING,
                        G_TYPE_STRING);
  g_signal_set_va_marshaller (places_view_signals [SHOW_ERROR_MESSAGE],
                              G_TYPE_FROM_CLASS (object_class),
                              _sit_marshal_VOID__STRING_STRINGv);

  properties[PROP_LOADING] =
          g_param_spec_boolean ("loading", NULL, NULL,
                                FALSE,
                                SIT_PARAM_READABLE);

  properties[PROP_FETCHING_NETWORKS] =
          g_param_spec_boolean ("fetching-networks", NULL, NULL,
                                FALSE,
                                SIT_PARAM_READABLE);

  properties[PROP_OPEN_FLAGS] =
          g_param_spec_flags ("open-flags", NULL, NULL,
                              SIT_TYPE_PLACES_OPEN_FLAGS,
                              SIT_PLACES_OPEN_NORMAL,
                              SIT_PARAM_READWRITE);

  g_object_class_install_properties (object_class, LAST_PROP, properties);

  /* Bind class to template */
  sit_widget_class_set_template_from_resource (widget_class, "/org/gtk/libgtk/ui/sitplacesview.ui");

  sit_widget_class_bind_template_child (widget_class, SitPlacesView, actionbar);
  sit_widget_class_bind_template_child (widget_class, SitPlacesView, address_entry);
  sit_widget_class_bind_template_child (widget_class, SitPlacesView, connect_button);
  sit_widget_class_bind_template_child (widget_class, SitPlacesView, listbox);
  sit_widget_class_bind_template_child (widget_class, SitPlacesView, recent_servers_listbox);
  sit_widget_class_bind_template_child (widget_class, SitPlacesView, recent_servers_popover);
  sit_widget_class_bind_template_child (widget_class, SitPlacesView, recent_servers_stack);
  sit_widget_class_bind_template_child (widget_class, SitPlacesView, stack);
  sit_widget_class_bind_template_child (widget_class, SitPlacesView, server_adresses_popover);
  sit_widget_class_bind_template_child (widget_class, SitPlacesView, available_protocols_grid);

  sit_widget_class_bind_template_callback (widget_class, on_address_entry_text_changed);
  sit_widget_class_bind_template_callback (widget_class, on_address_entry_show_help_pressed);
  sit_widget_class_bind_template_callback (widget_class, on_connect_button_clicked);
  sit_widget_class_bind_template_callback (widget_class, on_listbox_row_activated);
  sit_widget_class_bind_template_callback (widget_class, on_recent_servers_listbox_row_activated);

  /**
   * SitPlacesView|location.open:
   *
   * Opens the location in the current window.
   */
  sit_widget_class_install_action (widget_class, "location.open", NULL, open_cb);

  /**
   * SitPlacesView|location.open-tab:
   *
   * Opens the location in a new tab.
   */
  sit_widget_class_install_action (widget_class, "location.open-tab", NULL, open_cb);

  /**
   * SitPlacesView|location.open-window:
   *
   * Opens the location in a new window.
   */
  sit_widget_class_install_action (widget_class, "location.open-window", NULL, open_cb);

  /**
   * SitPlacesView|location.mount:
   *
   * Mount the location.
   */
  sit_widget_class_install_action (widget_class, "location.mount", NULL, mount_cb);

  /**
   * SitPlacesView|location.connect:
   *
   * Connect the location.
   */
  sit_widget_class_install_action (widget_class, "location.connect", NULL, mount_cb);

  /**
   * SitPlacesView|location.unmount:
   *
   * Unmount the location.
   */
  sit_widget_class_install_action (widget_class, "location.unmount", NULL, unmount_cb);

  /**
   * SitPlacesView|location.disconnect:
   *
   * Disconnect the location.
   */
  sit_widget_class_install_action (widget_class, "location.disconnect", NULL, unmount_cb);

  sit_widget_class_set_css_name (widget_class, I_("placesview"));
}

static void
sit_places_view_init (SitPlacesView *self)
{
  SitEventController *controller;

  self->volume_monitor = g_volume_monitor_get ();
  self->open_flags = SIT_PLACES_OPEN_NORMAL;
  self->path_size_group = sit_size_group_new (SIT_SIZE_GROUP_HORIZONTAL);
  self->space_size_group = sit_size_group_new (SIT_SIZE_GROUP_HORIZONTAL);

  sit_widget_action_set_enabled (SIT_WIDGET (self), "location.open-tab", FALSE);
  sit_widget_action_set_enabled (SIT_WIDGET (self), "location.open-window", FALSE);

  sit_widget_init_template (SIT_WIDGET (self));

  sit_widget_set_parent (self->server_adresses_popover, SIT_WIDGET (self));
  controller = sit_event_controller_key_new ();
  g_signal_connect (controller, "key-pressed", G_CALLBACK (on_key_press_event), self);
  sit_widget_add_controller (SIT_WIDGET (self), controller);

  /* We need an additional controller because SitListBox only
   * activates rows for GDK_BUTTON_PRIMARY clicks
   */
  controller = (SitEventController *) sit_gesture_click_new ();
  sit_event_controller_set_propagation_phase (controller, SIT_PHASE_BUBBLE);
  sit_gesture_single_set_button (SIT_GESTURE_SINGLE (controller), GDK_BUTTON_MIDDLE);
  g_signal_connect (controller, "released",
                    G_CALLBACK (on_middle_click_row_event), self);
  sit_widget_add_controller (self->listbox, controller);

  populate_available_protocols_grid (SIT_GRID (self->available_protocols_grid));
}

/*
 * sit_places_view_new:
 *
 * Creates a new SitPlacesView widget.
 *
 * The application should connect to at least the
 * SitPlacesView::open-location signal to be notified
 * when the user makes a selection in the view.
 *
 * Returns: a newly created SitPlacesView
 */
SitWidget *
sit_places_view_new (void)
{
  return g_object_new (SIT_TYPE_PLACES_VIEW, NULL);
}

/*
 * sit_places_view_set_open_flags:
 * @view: a SitPlacesView
 * @flags: Bitmask of modes in which the calling application can open locations
 *
 * Sets the way in which the calling application can open new locations from
 * the places view.  For example, some applications only open locations
 * “directly” into their main view, while others may support opening locations
 * in a new notebook tab or a new window.
 *
 * This function is used to tell the places @view about the ways in which the
 * application can open new locations, so that the view can display (or not)
 * the “Open in new tab” and “Open in new window” menu items as appropriate.
 *
 * When the SitPlacesView::open-location signal is emitted, its flags
 * argument will be set to one of the @flags that was passed in
 * sit_places_view_set_open_flags().
 *
 * Passing 0 for @flags will cause SIT_PLACES_OPEN_NORMAL to always be sent
 * to callbacks for the “open-location” signal.
 */
void
sit_places_view_set_open_flags (SitPlacesView      *view,
                                SitPlacesOpenFlags  flags)
{
  g_return_if_fail (SIT_IS_PLACES_VIEW (view));

  if (view->open_flags == flags)
    return;

  view->open_flags = flags;

  sit_widget_action_set_enabled (SIT_WIDGET (view), "location.open-tab",
                                 (flags & SIT_PLACES_OPEN_NEW_TAB) != 0);
  sit_widget_action_set_enabled (SIT_WIDGET (view), "location.open-window",
                                 (flags & SIT_PLACES_OPEN_NEW_WINDOW) != 0);

  g_object_notify_by_pspec (G_OBJECT (view), properties[PROP_OPEN_FLAGS]);
}

/*
 * sit_places_view_get_open_flags:
 * @view: a SitPlacesSidebar
 *
 * Gets the open flags.
 *
 * Returns: the SitPlacesOpenFlags of @view
 */
SitPlacesOpenFlags
sit_places_view_get_open_flags (SitPlacesView *view)
{
  g_return_val_if_fail (SIT_IS_PLACES_VIEW (view), 0);

  return view->open_flags;
}

/*
 * sit_places_view_get_search_query:
 * @view: a SitPlacesView
 *
 * Retrieves the current search query from @view.
 *
 * Returns: (transfer none): the current search query.
 */
const char *
sit_places_view_get_search_query (SitPlacesView *view)
{
  g_return_val_if_fail (SIT_IS_PLACES_VIEW (view), NULL);

  return view->search_query;
}

/*
 * sit_places_view_set_search_query:
 * @view: a SitPlacesView
 * @query_text: the query, or NULL.
 *
 * Sets the search query of @view. The search is immediately performed
 * once the query is set.
 */
void
sit_places_view_set_search_query (SitPlacesView *view,
                                  const char    *query_text)
{
  g_return_if_fail (SIT_IS_PLACES_VIEW (view));

  if (g_strcmp0 (view->search_query, query_text) != 0)
    {
      g_clear_pointer (&view->search_query, g_free);
      view->search_query = g_utf8_strdown (query_text, -1);

      sit_list_box_invalidate_filter (SIT_LIST_BOX (view->listbox));
      sit_list_box_invalidate_headers (SIT_LIST_BOX (view->listbox));

      update_view_mode (view);
    }
}

/*
 * sit_places_view_get_loading:
 * @view: a SitPlacesView
 *
 * Returns %TRUE if the view is loading locations.
 */
gboolean
sit_places_view_get_loading (SitPlacesView *view)
{
  g_return_val_if_fail (SIT_IS_PLACES_VIEW (view), FALSE);

  return view->loading;
}

static void
update_loading (SitPlacesView *view)
{
  gboolean loading;

  g_return_if_fail (SIT_IS_PLACES_VIEW (view));

  loading = view->fetching_networks || view->connecting_to_server ||
            view->mounting_volume || view->unmounting_mount;

  set_busy_cursor (view, loading);
  sit_places_view_set_loading (view, loading);
}

static void
sit_places_view_set_loading (SitPlacesView *view,
                             gboolean       loading)
{
  g_return_if_fail (SIT_IS_PLACES_VIEW (view));

  if (view->loading != loading)
    {
      view->loading = loading;
      g_object_notify_by_pspec (G_OBJECT (view), properties [PROP_LOADING]);
    }
}

static gboolean
sit_places_view_get_fetching_networks (SitPlacesView *view)
{
  g_return_val_if_fail (SIT_IS_PLACES_VIEW (view), FALSE);

  return view->fetching_networks;
}

static void
sit_places_view_set_fetching_networks (SitPlacesView *view,
                                       gboolean       fetching_networks)
{
  g_return_if_fail (SIT_IS_PLACES_VIEW (view));

  if (view->fetching_networks != fetching_networks)
    {
      view->fetching_networks = fetching_networks;
      g_object_notify_by_pspec (G_OBJECT (view), properties [PROP_FETCHING_NETWORKS]);
    }
}
