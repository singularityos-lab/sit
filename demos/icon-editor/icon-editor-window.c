/*
 * Copyright © 2025 Red Hat, Inc
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
 *
 * Authors: Matthias Clasen <mclasen@redhat.com>
 */

#include "icon-editor-window.h"

#include "paintable-editor.h"
#include "path-paintable.h"
#include "border-paintable.h"
#include "state-editor.h"

#include <glib/gstdio.h>


struct _IconEditorWindow
{
  SitApplicationWindow parent;

  GFile *file;
  PathPaintable *paintable;
  PathPaintable *orig_paintable;
  GBinding *playing_binding;
  gboolean changed;
  gboolean show_controls;
  gboolean show_thumbnails;
  gboolean show_bounds;
  gboolean show_spines;
  gboolean show_grid;
  gboolean invert_colors;
  gboolean playing;
  float weight;
  unsigned int state;
  unsigned int initial_state;
  SitStack *main_stack;
  SitImage *empty_logo;
  union {
    SitImage *images[24];
    struct {
      SitImage *image48_0, *image48_1, *image48_2, *image48_3;
      SitImage *image48_4, *image48_5, *image48_6, *image48_7;
      SitImage *image24_0, *image24_1, *image24_2, *image24_3;
      SitImage *image24_4, *image24_5, *image24_6, *image24_7;
      SitImage *image24_8, *image24_9, *image24_10, *image24_11;
      SitImage *image24_12, *image24_13, *image24_14, *image24_15;
    };
  };
  union {
    SitImage *examples[6];
    struct {
      SitImage *example1, *example2, *example3;
      SitImage *example4, *example5, *example6;
    };
  };
  PaintableEditor *paintable_editor;
  SitCssProvider *paintable_style;
};

struct _IconEditorWindowClass
{
  SitApplicationWindowClass parent_class;
};

enum
{
  PROP_PAINTABLE = 1,
  PROP_CHANGED,
  PROP_SHOW_CONTROLS,
  PROP_SHOW_BOUNDS,
  PROP_SHOW_SPINES,
  PROP_SHOW_GRID,
  PROP_INVERT_COLORS,
  PROP_WEIGHT,
  PROP_STATE,
  PROP_INITIAL_STATE,
  PROP_PLAYING,
  NUM_PROPERTIES,
};

static GParamSpec *properties[NUM_PROPERTIES];

G_DEFINE_TYPE(IconEditorWindow, icon_editor_window, SIT_TYPE_APPLICATION_WINDOW);

/* {{{ Setters */

static void
icon_editor_window_set_show_controls (IconEditorWindow *self,
                                      gboolean          show_controls)
{
  if (self->show_controls == show_controls)
    return;

  if (show_controls)
    {
      GAction *action;

      action = g_action_map_lookup_action (G_ACTION_MAP (self), "close");
      g_simple_action_set_enabled (G_SIMPLE_ACTION (action), TRUE);
      sit_stack_set_visible_child_name (self->main_stack, "content");
    }

  self->show_controls = show_controls;

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_SHOW_CONTROLS]);
}

static void
icon_editor_window_set_show_bounds (IconEditorWindow *self,
                                    gboolean          show_bounds)
{
  if (self->show_bounds == show_bounds)
    return;

  self->show_bounds = show_bounds;
  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_SHOW_BOUNDS]);
}

static void
icon_editor_window_set_show_spines (IconEditorWindow *self,
                                    gboolean          show_spines)
{
  if (self->show_spines == show_spines)
    return;

  self->show_spines = show_spines;
  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_SHOW_SPINES]);
}

static void
icon_editor_window_set_show_grid (IconEditorWindow *self,
                                  gboolean          show_grid)
{
  if (self->show_grid == show_grid)
    return;

  self->show_grid = show_grid;
  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_SHOW_GRID]);
}

static void
icon_editor_window_set_invert_colors (IconEditorWindow *self,
                                      gboolean          invert_colors)
{
  SitSettings *settings;

  if (self->invert_colors == invert_colors)
    return;

  self->invert_colors = invert_colors;

  settings = sit_widget_get_settings (SIT_WIDGET (self));

  if (invert_colors)
    {
      SitInterfaceColorScheme color_scheme;

      g_object_get (settings, "sit-interface-color-scheme", &color_scheme, NULL);
      if (color_scheme == SIT_INTERFACE_COLOR_SCHEME_DARK)
        color_scheme = SIT_INTERFACE_COLOR_SCHEME_LIGHT;
      else
        color_scheme = SIT_INTERFACE_COLOR_SCHEME_DARK;
      g_object_set (settings, "sit-interface-color-scheme", color_scheme, NULL);
    }
  else
    sit_settings_reset_property (settings, "sit-interface-color-scheme");

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_INVERT_COLORS]);
}

static void
update_icon_paintable_style (IconEditorWindow *self,
                             float             weight)
{
  char *css;

  css = g_strdup_printf ("image.icon-paintable-preview { -sit-icon-weight: %f; }", weight);

  if (!self->paintable_style)
    {
      self->paintable_style = sit_css_provider_new ();
      sit_style_context_add_provider_for_display (sit_widget_get_display (SIT_WIDGET (self)),
                                                  SIT_STYLE_PROVIDER (self->paintable_style),
                                                  SIT_STYLE_PROVIDER_PRIORITY_APPLICATION);
    }

  sit_css_provider_load_from_string (self->paintable_style, css);

  g_free (css);
}

static void
icon_editor_window_set_weight (IconEditorWindow *self,
                               float             weight)
{
  if (self->weight == weight)
    return;

  self->weight = weight;

  path_paintable_set_weight (self->paintable, weight);

  update_icon_paintable_style (self, weight);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_WEIGHT]);
}

static void
icon_editor_window_set_state (IconEditorWindow *self,
                              unsigned int      state)
{
  if (self->state == state)
    return;

  self->state = state;

  path_paintable_set_state (self->paintable, state);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_STATE]);
}

static void
icon_editor_window_set_changed (IconEditorWindow *self,
                                gboolean          changed)
{
  GAction *action;

  if (self->changed == changed)
    return;

  self->changed = changed;
  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_CHANGED]);

  action = g_action_map_lookup_action (G_ACTION_MAP (self), "save");
  g_simple_action_set_enabled (G_SIMPLE_ACTION (action), changed);
  action = g_action_map_lookup_action (G_ACTION_MAP (self), "revert");
  g_simple_action_set_enabled (G_SIMPLE_ACTION (action), changed);
}

static void
icon_editor_window_set_initial_state (IconEditorWindow *self,
                                      unsigned int      initial_state)
{
  if (self->initial_state == initial_state)
    return;

  self->initial_state = initial_state;

  icon_editor_window_set_changed (self, TRUE);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_INITIAL_STATE]);
}

static void
icon_editor_window_set_playing (IconEditorWindow *self,
                                gboolean          playing)
{
  if (self->playing == playing)
    return;

  self->playing = playing;

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_PLAYING]);
}

/* }}} */
/* {{{ Callbacks, utilities */

static void
toggle_controls (IconEditorWindow *self)
{
  icon_editor_window_set_show_controls (self, !self->show_controls);
}

static void
paintable_changed (IconEditorWindow *self)
{
  gboolean changed;

  changed = !path_paintable_equal (self->paintable, self->orig_paintable);

  icon_editor_window_set_changed (self, changed);
}

static void
show_error (IconEditorWindow *self,
            const char       *title,
            const char       *detail)
{
  g_autoptr (SitAlertDialog) alert = NULL;

  alert = sit_alert_dialog_new ("%s", title);
  sit_alert_dialog_set_detail (alert, detail);
  sit_alert_dialog_show (alert, SIT_WINDOW (self));
}

/* }}} */
/* {{{ Opening/Importing */

static void
load_error (IconEditorWindow *self,
            const char       *message)
{
  show_error (self, "Loading failed", message);
}

static void
set_random_icons (IconEditorWindow *self)
{
  const char *names[] = {
    "bookmark-new-symbolic",
    "color-select-symbolic",
    "document-open-recent-symbolic",
    "document-open-symbolic",
    "document-save-as-symbolic",
    "document-save-symbolic",
    "edit-clear-all-symbolic",
    "edit-clear-symbolic-rtl",
    "edit-clear-symbolic",
    "edit-copy-symbolic",
    "edit-cut-symbolic",
    "edit-delete-symbolic",
    "edit-find-symbolic",
    "edit-paste-symbolic",
    "edit-select-all-symbolic",
    "find-location-symbolic",
    "folder-new-symbolic",
    "function-linear-symbolic",
    "go-down-symbolic",
    "go-next-symbolic-rtl",
    "go-next-symbolic",
    "go-previous-symbolic-rtl",
    "go-previous-symbolic",
    "go-up-symbolic",
    "info-outline-symbolic",
    "insert-image-symbolic",
    "insert-object-symbolic",
    "list-add-symbolic",
    "list-remove-all-symbolic",
    "list-remove-symbolic",
    "media-eject-symbolic",
    "media-playback-pause-symbolic",
    "media-playback-start-symbolic",
    "media-playback-stop-symbolic",
    "media-record-symbolic",
    "object-select-symbolic",
    "open-menu-symbolic",
    "pan-down-symbolic",
    "pan-end-symbolic-rtl",
    "pan-end-symbolic",
    "pan-start-symbolic-rtl",
    "pan-start-symbolic",
    "pan-up-symbolic",
    "system-run-symbolic",
    "system-search-symbolic",
    "value-decrease-symbolic",
    "value-increase-symbolic",
    "view-conceal-symbolic",
    "view-grid-symbolic",
    "view-list-symbolic",
    "view-more-symbolic",
    "view-refresh-symbolic",
    "view-reveal-symbolic",
    "window-close-symbolic",
    "window-maximize-symbolic",
    "window-minimize-symbolic",
    "window-restore-symbolic",
    "zoom-in-symbolic",
    "zoom-original-symbolic",
    "zoom-out-symbolic",
    "emoji-activities-symbolic",
    "emoji-body-symbolic",
    "emoji-flags-symbolic",
    "emoji-food-symbolic",
    "emoji-nature-symbolic",
    "emoji-objects-symbolic",
    "emoji-people-symbolic",
    "emoji-recent-symbolic",
    "emoji-symbols-symbolic",
    "emoji-travel-symbolic",
    "audio-volume-high-symbolic",
    "audio-volume-low-symbolic",
    "audio-volume-medium-symbolic",
    "audio-volume-muted-symbolic",
    "caps-lock-symbolic",
    "changes-allow-symbolic",
    "changes-prevent-symbolic",
    "dialog-error-symbolic",
    "dialog-information-symbolic",
    "dialog-password-symbolic",
    "dialog-question-symbolic",
    "dialog-warning-symbolic",
    "display-brightness-symbolic",
    "media-playlist-repeat-symbolic",
    "orientation-landscape-inverse-symbolic",
    "orientation-landscape-symbolic",
    "orientation-portrait-inverse-symbolic",
    "orientation-portrait-symbolic",
    "process-working-symbolic",
    "switch-off-symbolic",
    "switch-on-symbolic",
  };
  g_autoptr (SitBitset) used = sit_bitset_new_empty ();

  for (unsigned int i = 0; i < 24; i++)
    {
      uint32_t r;
      g_autofree char *path;
      g_autoptr (SitSvg) paintable = NULL;

      do {
        r = g_random_int_range (0, (uint32_t) G_N_ELEMENTS (names));
      } while (sit_bitset_contains (used, r));

      path = g_strconcat ("/org/sinty/sit/icons/", names[r], ".svg", NULL);
      paintable = sit_svg_new_from_resource (path);
      sit_svg_set_state (paintable, 0);
      sit_svg_play (paintable);
      g_object_bind_property (self, "weight",
                              paintable, "weight",
                              G_BINDING_SYNC_CREATE);
      sit_image_set_from_paintable (self->images[i], SIT_PAINTABLE (paintable));
      sit_widget_set_tooltip_text (SIT_WIDGET (self->images[i]), names[r]);
      sit_bitset_add (used, r);
    }

  sit_image_set_from_paintable (self->images[g_random_int_range (0, 3)], SIT_PAINTABLE (self->paintable));
  sit_image_set_from_paintable (self->images[g_random_int_range (4, 7)], SIT_PAINTABLE (self->paintable));
  sit_image_set_from_paintable (self->images[g_random_int_range (8, 15)], SIT_PAINTABLE (self->paintable));
  sit_image_set_from_paintable (self->images[g_random_int_range (16, 23)], SIT_PAINTABLE (self->paintable));
}

static void
icon_editor_window_set_paintable (IconEditorWindow *self,
                                  PathPaintable    *paintable)
{
  if (self->paintable == paintable)
    return;

  if (self->paintable)
    {
      g_signal_handlers_disconnect_by_func (self->paintable, paintable_changed, self);
      g_clear_object (&self->playing_binding);
    }

  g_set_object (&self->paintable, paintable);

  if (self->paintable)
    {
      path_paintable_set_frame_clock (self->paintable, sit_widget_get_frame_clock (SIT_WIDGET (self)));
      icon_editor_window_set_state (self, path_paintable_get_state (paintable));
      icon_editor_window_set_initial_state (self, path_paintable_get_state (paintable));

      g_signal_connect_swapped (self->paintable, "changed",
                                G_CALLBACK (paintable_changed), self);

      self->playing_binding = g_object_bind_property (self, "playing",
                                                      self->paintable, "playing",
                                                      G_BINDING_SYNC_CREATE);

      set_random_icons (self);

      if (path_paintable_get_n_paths (self->paintable) > 0)
        icon_editor_window_set_show_controls (self, TRUE);
    }

  g_clear_object (&self->orig_paintable);
  if (paintable)
    self->orig_paintable = path_paintable_copy (paintable);

  icon_editor_window_set_changed (self, FALSE);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_PAINTABLE]);
  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_CHANGED]);
}

static gboolean
load_bytes (IconEditorWindow *self,
            GBytes           *bytes)
{
  g_autoptr (GError) error = NULL;
  g_autoptr (PathPaintable) paintable = NULL;

  if (!g_utf8_validate (g_bytes_get_data (bytes, NULL), g_bytes_get_size (bytes), NULL))
    {
      load_error (self, "Invalid UTF-8");
      return FALSE;
    }

  paintable = path_paintable_new_from_bytes (bytes, &error);
  if (!paintable)
    {
      load_error (self, error->message);
      return FALSE;
    }

  icon_editor_window_set_paintable (self, paintable);

  return TRUE;
}

static gboolean
load_file_contents (IconEditorWindow *self,
                    GFile            *file)
{
  g_autoptr (GBytes) bytes = NULL;
  g_autoptr (GError) error = NULL;

  bytes = g_file_load_bytes (file, NULL, NULL, &error);
  if (!bytes)
    {
      load_error (self, error->message);
      return FALSE;
    }

  return load_bytes (self, bytes);
}

static gboolean
file_drop (SitDropTarget *target,
           const GValue  *value,
           double         x,
           double         y,
           gpointer       user_data)
{
  if (G_VALUE_HOLDS (value, G_TYPE_FILE))
    {
      SitWidget *self = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (target));
      GFile *file = g_value_get_object (value);

      icon_editor_window_load (ICON_EDITOR_WINDOW (self), file);
      return TRUE;
    }

  return FALSE;
}

static void
open_response_cb (GObject      *source,
                  GAsyncResult *result,
                  void         *user_data)
{
  SitFileDialog *dialog = SIT_FILE_DIALOG (source);
  IconEditorWindow *self = user_data;
  g_autoptr (GFile) file = NULL;
  g_autoptr (GError) error = NULL;

  file = sit_file_dialog_open_finish (dialog, result, &error);
  if (!file)
    {
      if (!g_error_matches (error, SIT_DIALOG_ERROR, SIT_DIALOG_ERROR_DISMISSED))
        load_error (self, error->message);
      return;
    }

  icon_editor_window_load (self, file);
}

static void
show_open_filechooser (IconEditorWindow *self)
{
  g_autoptr (SitFileDialog) dialog = NULL;
  g_autoptr (GListStore) filters = NULL;
  SitFileFilter *filter;

  filters = g_list_store_new (SIT_TYPE_FILE_FILTER);
  filter = sit_file_filter_new ();
  sit_file_filter_set_name (filter, "All files");
  sit_file_filter_add_pattern (filter, "*");
  g_list_store_append (filters, filter);
  g_object_unref (filter);
  filter = sit_file_filter_new ();
  sit_file_filter_set_name (filter, "SVG files");
  sit_file_filter_add_mime_type (filter, "image/svg+xml");
  g_list_store_append (filters, filter);
  g_object_unref (filter);
  filter = sit_file_filter_new ();
  sit_file_filter_set_name (filter, "SIT icons");
  sit_file_filter_add_mime_type (filter, "image/x-sit-path-animation");
  sit_file_filter_add_pattern (filter, "*.gpa");
  g_list_store_append (filters, filter);
  g_object_unref (filter);

  dialog = sit_file_dialog_new ();
  sit_file_dialog_set_title (dialog, "Open icon file");

  sit_file_dialog_set_filters (dialog, G_LIST_MODEL (filters));

  if (self->file)
    {
      sit_file_dialog_set_initial_file (dialog, self->file);
    }
  else
    {
      g_autoptr (GFile) cwd = g_file_new_for_path (".");
      sit_file_dialog_set_initial_folder (dialog, cwd);
    }


  sit_file_dialog_open (dialog, SIT_WINDOW (self),
                        NULL, open_response_cb, self);
}

/* }}} */
/* {{{ Saving/Exporting */

static void
save_error (IconEditorWindow *self,
            const char       *message)
{
  show_error (self, "Saving failed", message);
}

static void
save_to_file (IconEditorWindow *self,
              GFile            *file)
{
  g_autoptr (GBytes) bytes = NULL;
  g_autoptr (GError) error = NULL;

  bytes = path_paintable_serialize (self->paintable, self->initial_state);
  if (!g_file_replace_contents (file,
                                g_bytes_get_data (bytes, NULL),
                                g_bytes_get_size (bytes),
                                NULL, FALSE,
                                G_FILE_CREATE_NONE,
                                NULL,
                                NULL,
                                &error))
    {
      save_error (self, error->message);
      return;
    }

  g_set_object (&self->file, file);
  g_set_object (&self->orig_paintable, path_paintable_copy (self->paintable));
  icon_editor_window_set_changed (self, FALSE);
}

static void
save_response_cb (GObject      *source,
                  GAsyncResult *result,
                  void         *user_data)
{
  SitFileDialog *dialog = SIT_FILE_DIALOG (source);
  IconEditorWindow *self = user_data;
  g_autoptr (GFile) file = NULL;
  g_autoptr (GError) error = NULL;

  file = sit_file_dialog_save_finish (dialog, result, &error);
  if (!file)
    {
      if (!g_error_matches (error, SIT_DIALOG_ERROR, SIT_DIALOG_ERROR_DISMISSED))
        save_error (self, error->message);
      return;
    }

  save_to_file (self, file);
}

static void
show_save_filechooser (IconEditorWindow *self)
{
  g_autoptr (SitFileDialog) dialog = NULL;

  dialog = sit_file_dialog_new ();
  sit_file_dialog_set_title (dialog, "Save icon");
  if (self->file)
    {
      sit_file_dialog_set_initial_file (dialog, self->file);
    }
  else
    {
      g_autoptr (GFile) cwd = g_file_new_for_path (".");
      sit_file_dialog_set_initial_folder (dialog, cwd);
      sit_file_dialog_set_initial_name (dialog, "demo.gpa");
    }

  sit_file_dialog_save (dialog,
                        SIT_WINDOW (self),
                        NULL,
                        save_response_cb, self);
}

static void
export_to_file (IconEditorWindow *self,
                GFile            *file)
{
  g_autoptr (GBytes) bytes = NULL;
  g_autoptr (GError) error = NULL;

  bytes = path_paintable_serialize_as_svg (self->paintable);
  if (!g_file_replace_contents (file,
                                g_bytes_get_data (bytes, NULL),
                                g_bytes_get_size (bytes),
                                NULL, FALSE,
                                G_FILE_CREATE_NONE,
                                NULL,
                                NULL,
                                &error))
    {
      save_error (self, error->message);
      return;
    }
}

static void
export_response_cb (GObject      *source,
                    GAsyncResult *result,
                    void         *user_data)
{
  SitFileDialog *dialog = SIT_FILE_DIALOG (source);
  IconEditorWindow *self = user_data;
  g_autoptr (GFile) file = NULL;
  g_autoptr (GError) error = NULL;

  file = sit_file_dialog_save_finish (dialog, result, &error);
  if (!file)
    {
      if (!g_error_matches (error, SIT_DIALOG_ERROR, SIT_DIALOG_ERROR_DISMISSED))
        save_error (self, error->message);
      return;
    }

  export_to_file (self, file);
}

static void
show_export_filechooser (IconEditorWindow *self)
{
  g_autoptr (SitFileDialog) dialog = NULL;
  g_autoptr (GFile) cwd = g_file_new_for_path (".");

  dialog = sit_file_dialog_new ();
  sit_file_dialog_set_title (dialog, "Export as SVG");
  sit_file_dialog_set_initial_folder (dialog, cwd);
  sit_file_dialog_set_initial_name (dialog, "demo.svg");

  sit_file_dialog_save (dialog,
                        SIT_WINDOW (self),
                        NULL,
                        export_response_cb, self);
}

/* }}} */
/* {{{ SitWindow implementation */

static void
quit_alert_done (GObject      *source,
                 GAsyncResult *result,
                 gpointer      data)
{
  SitAlertDialog *alert = SIT_ALERT_DIALOG (source);
  IconEditorWindow *self = ICON_EDITOR_WINDOW (data);
  g_autoptr (GError) error = NULL;
  int res;

  res = sit_alert_dialog_choose_finish (alert, result, &error);
  if (res == -1)
    return;

  if (res == 0)
    {
      if (self->file)
        save_to_file (self, self->file);
      else
        show_save_filechooser (self);
    }
  else if (res == 1)
    {
      self->changed = FALSE;
      sit_window_close (SIT_WINDOW (self));
    }
}


static gboolean
icon_editor_window_close_request (SitWindow *window)
{
  IconEditorWindow *self = ICON_EDITOR_WINDOW (window);

  if (self->changed)
    {
      g_autoptr (SitAlertDialog) alert = NULL;
      const char *buttons[] = { "Save", "Quit", NULL };

      alert = sit_alert_dialog_new ("Unsaved changes");
      sit_alert_dialog_set_detail (alert, "The icon contains unsaved changes.");
      sit_alert_dialog_set_modal (alert, TRUE);
      sit_alert_dialog_set_buttons (alert, buttons);
      sit_alert_dialog_set_default_button (alert, 0);
      sit_alert_dialog_choose (alert, window, NULL, quit_alert_done, self);

      return TRUE;
    }

  return FALSE;
}

/* }}} */
/* {{{ Actions */

static void
file_open (GSimpleAction *action,
           GVariant      *parameter,
           gpointer       user_data)
{
  IconEditorWindow *self = user_data;

  show_open_filechooser (self);
}

static void
file_save (GSimpleAction *action,
           GVariant      *parameter,
           gpointer       user_data)
{
  IconEditorWindow *self = user_data;

  if (self->file)
    save_to_file (self, self->file);
  else
    show_save_filechooser (self);
}

static void
file_save_as (GSimpleAction *action,
              GVariant      *parameter,
              gpointer       user_data)
{
  IconEditorWindow *self = user_data;

  show_save_filechooser (self);
}

static void
file_export (GSimpleAction *action,
             GVariant      *parameter,
             gpointer       user_data)
{
  IconEditorWindow *self = user_data;

  show_export_filechooser (self);
}

static void
back_to_empty (IconEditorWindow *self)
{
  g_autoptr (PathPaintable) paintable = path_paintable_new ();
  GAction *action;

  icon_editor_window_set_paintable (self, paintable);
  icon_editor_window_set_show_controls (self, FALSE);

  sit_stack_set_visible_child_name (self->main_stack, "empty");
  action = g_action_map_lookup_action (G_ACTION_MAP (self), "close");
  g_simple_action_set_enabled (G_SIMPLE_ACTION (action), FALSE);
}

static void
close_alert_done (GObject      *source,
                  GAsyncResult *result,
                  gpointer      data)
{
  SitAlertDialog *alert = SIT_ALERT_DIALOG (source);
  IconEditorWindow *self = ICON_EDITOR_WINDOW (data);
  g_autoptr (GError) error = NULL;
  int res;

  res = sit_alert_dialog_choose_finish (alert, result, &error);
  if (res == -1)
    return;

  if (res == 0)
    {
      if (self->file)
        save_to_file (self, self->file);
      else
        show_save_filechooser (self);
    }
  else if (res == 1)
    {
      back_to_empty (self);
    }
}

static void
file_close (GSimpleAction *action,
            GVariant      *parameter,
            gpointer       user_data)
{
  IconEditorWindow *self = user_data;

  if (self->changed)
    {
      g_autoptr (SitAlertDialog) alert = NULL;
      const char *buttons[] = { "Save", "Close", NULL };

      alert = sit_alert_dialog_new ("Unsaved changes");
      sit_alert_dialog_set_detail (alert, "The icon contains unsaved changes.");
      sit_alert_dialog_set_modal (alert, TRUE);
      sit_alert_dialog_set_buttons (alert, buttons);
      sit_alert_dialog_set_default_button (alert, 0);
      sit_alert_dialog_choose (alert, SIT_WINDOW (self), NULL, close_alert_done, self);
    }
  else
    {
      back_to_empty (self);
    }
}

static void
revert_changes (GSimpleAction *action,
                GVariant      *parameter,
                gpointer       user_data)
{
  IconEditorWindow *self = user_data;

  if (!self->paintable)
    return;

  path_paintable_set_state (self->orig_paintable, path_paintable_get_state (self->paintable));
  icon_editor_window_set_paintable (self, self->orig_paintable);
}

static void
add_path (GSimpleAction *action,
          GVariant      *parameter,
          gpointer       user_data)
{
  IconEditorWindow *self = user_data;

  paintable_editor_add_path (self->paintable_editor);
}

static void
edit_states (GSimpleAction *action,
             GVariant      *parameter,
             gpointer       user_data)
{
  IconEditorWindow *self = user_data;
  StateEditor *editor;

  editor = state_editor_new ();
  sit_window_set_transient_for (SIT_WINDOW (editor), SIT_WINDOW (self));

  state_editor_set_paintable (editor, self->paintable);

  sit_window_present (SIT_WINDOW (editor));
}

static void
show_controls (GSimpleAction *action,
               GVariant      *parameter,
               gpointer       user_data)
{
  IconEditorWindow *self = user_data;

  icon_editor_window_set_show_controls (self, TRUE);
}

static void
open_example (GSimpleAction *action,
              GVariant      *parameter,
              gpointer       user_data)
{
  IconEditorWindow *self = user_data;
  g_autofree char *path = NULL;
  g_autoptr (PathPaintable) paintable = NULL;

  path = g_strconcat ("/org/sinty/sit/Shaper/",
                      g_variant_get_string (parameter, NULL),
                      NULL);

  paintable = path_paintable_new_from_resource (path);

  icon_editor_window_set_paintable (self, paintable);
}

static void
reshuffle (GSimpleAction *action,
           GVariant      *parameter,
           gpointer       user_data)
{
  IconEditorWindow *self = user_data;

  set_random_icons (self);
}

static GActionEntry win_entries[] = {
  { "open", file_open, NULL, NULL, NULL },
  { "save", file_save, NULL, NULL, NULL },
  { "save-as", file_save_as, NULL, NULL, NULL },
  { "export", file_export, NULL, NULL, NULL },
  { "revert", revert_changes, NULL, NULL, NULL },
  { "close", file_close, NULL, NULL, NULL },
  { "add-path", add_path, NULL, NULL, NULL },
  { "edit-states", edit_states, NULL, NULL, NULL },
  { "show-controls", show_controls, NULL, NULL, NULL },
  { "open-example", open_example, "s", NULL, NULL },
  { "reshuffle", reshuffle, NULL, NULL, NULL },
};

/* }}} */
/* {{{ GObject boilerplate */

static void
icon_editor_window_init (IconEditorWindow *self)
{
  g_autoptr (GPropertyAction) action = NULL;
  g_autoptr (PathPaintable) paintable = path_paintable_new ();

  self->weight = 400;
  self->state = 0;
  self->playing = TRUE;

  sit_widget_init_template (SIT_WIDGET (self));

  g_action_map_add_action_entries (G_ACTION_MAP (self),
                                   win_entries, G_N_ELEMENTS (win_entries),
                                   self);

  g_set_object (&action, g_property_action_new ("invert-colors", self, "invert-colors"));
  g_action_map_add_action (G_ACTION_MAP (self), G_ACTION (action));

  g_set_object (&action, g_property_action_new ("show-bounds", self, "show-bounds"));
  g_action_map_add_action (G_ACTION_MAP (self), G_ACTION (action));

  g_set_object (&action, g_property_action_new ("show-spines", self, "show-spines"));
  g_action_map_add_action (G_ACTION_MAP (self), G_ACTION (action));

  g_set_object (&action, g_property_action_new ("show-grid", self, "show-grid"));
  g_action_map_add_action (G_ACTION_MAP (self), G_ACTION (action));

  g_set_object (&action, g_property_action_new ("set-playing", self, "playing"));
  g_action_map_add_action (G_ACTION_MAP (self), G_ACTION (action));

  g_simple_action_set_enabled (G_SIMPLE_ACTION (g_action_map_lookup_action (G_ACTION_MAP (self), "save")), FALSE);

  g_simple_action_set_enabled (G_SIMPLE_ACTION (g_action_map_lookup_action (G_ACTION_MAP (self), "revert")), FALSE);

  g_simple_action_set_enabled (G_SIMPLE_ACTION (g_action_map_lookup_action (G_ACTION_MAP (self), "close")), FALSE);

  icon_editor_window_set_paintable (self, paintable);
}

static void
icon_editor_window_set_property (GObject      *object,
                                 unsigned int  prop_id,
                                 const GValue *value,
                                 GParamSpec   *pspec)
{
  IconEditorWindow *self = ICON_EDITOR_WINDOW (object);

  switch (prop_id)
    {
    case PROP_PAINTABLE:
      icon_editor_window_set_paintable (self, g_value_get_object (value));
      break;

    case PROP_SHOW_CONTROLS:
      icon_editor_window_set_show_controls (self, g_value_get_boolean (value));
      break;

    case PROP_SHOW_BOUNDS:
      icon_editor_window_set_show_bounds (self, g_value_get_boolean (value));
      break;

    case PROP_SHOW_SPINES:
      icon_editor_window_set_show_spines (self, g_value_get_boolean (value));
      break;

    case PROP_SHOW_GRID:
      icon_editor_window_set_show_grid (self, g_value_get_boolean (value));
      break;

    case PROP_INVERT_COLORS:
      icon_editor_window_set_invert_colors (self, g_value_get_boolean (value));
      break;

    case PROP_WEIGHT:
      icon_editor_window_set_weight (self, g_value_get_float (value));
      break;

    case PROP_STATE:
      icon_editor_window_set_state (self, g_value_get_uint (value));
      break;

    case PROP_INITIAL_STATE:
      icon_editor_window_set_initial_state (self, g_value_get_uint (value));
      break;

    case PROP_PLAYING:
      icon_editor_window_set_playing (self, g_value_get_boolean (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
icon_editor_window_get_property (GObject      *object,
                                 unsigned int  prop_id,
                                 GValue       *value,
                                 GParamSpec   *pspec)
{
  IconEditorWindow *self = ICON_EDITOR_WINDOW (object);

  switch (prop_id)
    {
    case PROP_PAINTABLE:
      g_value_set_object (value, self->paintable);
      break;

    case PROP_CHANGED:
      g_value_set_boolean (value, self->changed);
      break;

    case PROP_SHOW_CONTROLS:
      g_value_set_boolean (value, self->show_controls);
      break;

    case PROP_SHOW_BOUNDS:
      g_value_set_boolean (value, self->show_bounds);
      break;

    case PROP_SHOW_SPINES:
      g_value_set_boolean (value, self->show_spines);
      break;

    case PROP_SHOW_GRID:
      g_value_set_boolean (value, self->show_grid);
      break;

    case PROP_INVERT_COLORS:
      g_value_set_boolean (value, self->invert_colors);
      break;

    case PROP_WEIGHT:
      g_value_set_float (value, self->weight);
      break;

    case PROP_STATE:
      g_value_set_uint (value, self->state);
      break;

    case PROP_INITIAL_STATE:
      g_value_set_uint (value, self->initial_state);
      break;

    case PROP_PLAYING:
      g_value_set_boolean (value, self->playing);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
icon_editor_window_dispose (GObject *object)
{
  sit_widget_dispose_template (SIT_WIDGET (object), ICON_EDITOR_WINDOW_TYPE);

  G_OBJECT_CLASS (icon_editor_window_parent_class)->dispose (object);
}

static void
icon_editor_window_finalize (GObject *object)
{
  IconEditorWindow *self = ICON_EDITOR_WINDOW (object);

  if (self->paintable)
    g_signal_handlers_disconnect_by_func (self->paintable, paintable_changed, self);

  g_clear_object (&self->paintable);
  g_clear_object (&self->orig_paintable);
  g_clear_object (&self->file);
  g_clear_object (&self->paintable_style);

  G_OBJECT_CLASS (icon_editor_window_parent_class)->finalize (object);
}

static void
icon_editor_window_realize (SitWidget *widget)
{
  IconEditorWindow *self = ICON_EDITOR_WINDOW (widget);
  SitApplication *app = sit_window_get_application (SIT_WINDOW (self));
  g_autofree char *path = NULL;
  g_autoptr (GFile) file = NULL;
  g_autoptr (SitIconPaintable) logo = NULL;
  SitFrameClock *clock;

  SIT_WIDGET_CLASS (icon_editor_window_parent_class)->realize (widget);

  path = g_strconcat ("resource:///org/sinty/sit/Shaper/",
                      g_application_get_application_id (G_APPLICATION (app)),
                      ".svg",
                      NULL);
  file = g_file_new_for_uri (path);
  logo = sit_icon_paintable_new_for_file (file, 128, 1);
  sit_image_set_from_paintable (self->empty_logo, SIT_PAINTABLE (logo));

  clock = sit_widget_get_frame_clock (SIT_WIDGET (self));
  for (unsigned int i = 0; i < 6; i++)
    sit_svg_set_frame_clock (SIT_SVG (sit_image_get_paintable (SIT_IMAGE (self->examples[i]))), clock);

  if (self->paintable)
    path_paintable_set_frame_clock (self->paintable, clock);
}

static void
icon_editor_window_class_init (IconEditorWindowClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);
  SitWindowClass *window_class = SIT_WINDOW_CLASS (class);

  g_type_ensure (PAINTABLE_EDITOR_TYPE);
  g_type_ensure (BORDER_PAINTABLE_TYPE);

  object_class->set_property = icon_editor_window_set_property;
  object_class->get_property = icon_editor_window_get_property;
  object_class->dispose = icon_editor_window_dispose;
  object_class->finalize = icon_editor_window_finalize;

  widget_class->realize = icon_editor_window_realize;
  window_class->close_request = icon_editor_window_close_request;

  properties[PROP_PAINTABLE] =
    g_param_spec_object ("paintable", NULL, NULL,
                         PATH_PAINTABLE_TYPE,
                         G_PARAM_READWRITE | G_PARAM_STATIC_NAME);

  properties[PROP_CHANGED] =
    g_param_spec_boolean ("changed", NULL, NULL,
                          FALSE,
                          G_PARAM_READABLE | G_PARAM_STATIC_NAME);

  properties[PROP_SHOW_CONTROLS] =
    g_param_spec_boolean ("show-controls", NULL, NULL,
                          FALSE,
                          G_PARAM_READWRITE | G_PARAM_STATIC_NAME);

  properties[PROP_SHOW_BOUNDS] =
    g_param_spec_boolean ("show-bounds", NULL, NULL,
                          FALSE,
                          G_PARAM_READWRITE | G_PARAM_STATIC_NAME);

  properties[PROP_SHOW_SPINES] =
    g_param_spec_boolean ("show-spines", NULL, NULL,
                          FALSE,
                          G_PARAM_READWRITE | G_PARAM_STATIC_NAME);

  properties[PROP_SHOW_GRID] =
    g_param_spec_boolean ("show-grid", NULL, NULL,
                          FALSE,
                          G_PARAM_READWRITE | G_PARAM_STATIC_NAME);

  properties[PROP_INVERT_COLORS] =
    g_param_spec_boolean ("invert-colors", NULL, NULL,
                          FALSE,
                          G_PARAM_READWRITE | G_PARAM_STATIC_NAME);

  properties[PROP_WEIGHT] =
    g_param_spec_float ("weight", NULL, NULL,
                        1.f, 1000.f, 400.f,
                        G_PARAM_READWRITE | G_PARAM_STATIC_NAME);

  properties[PROP_STATE] =
    g_param_spec_uint ("state", NULL, NULL,
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_STATIC_NAME);

  properties[PROP_INITIAL_STATE] =
    g_param_spec_uint ("initial-state", NULL, NULL,
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_STATIC_NAME);

  properties[PROP_PLAYING] =
    g_param_spec_boolean ("playing", NULL, NULL,
                          TRUE,
                          G_PARAM_READWRITE | G_PARAM_STATIC_NAME);

  g_object_class_install_properties (object_class, NUM_PROPERTIES, properties);

  sit_widget_class_set_template_from_resource (widget_class, "/org/sinty/sit/Shaper/icon-editor-window.ui");

  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, main_stack);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, empty_logo);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, image48_0);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, image48_1);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, image48_2);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, image48_3);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, image48_4);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, image48_5);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, image48_6);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, image48_7);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, image24_0);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, image24_1);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, image24_2);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, image24_3);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, image24_4);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, image24_5);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, image24_6);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, image24_7);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, image24_8);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, image24_9);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, image24_10);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, image24_11);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, image24_12);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, image24_13);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, image24_14);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, image24_15);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, paintable_editor);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, example1);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, example2);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, example3);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, example4);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, example5);
  sit_widget_class_bind_template_child (widget_class, IconEditorWindow, example6);

  sit_widget_class_bind_template_callback (widget_class, show_open_filechooser);
  sit_widget_class_bind_template_callback (widget_class, toggle_controls);
  sit_widget_class_bind_template_callback (widget_class, file_drop);
}

/* }}} */
/* {{{ Public API */

IconEditorWindow *
icon_editor_window_new (IconEditorApplication *application)
{
  return g_object_new (ICON_EDITOR_WINDOW_TYPE,
                       "application", application,
                       NULL);
}

gboolean
icon_editor_window_load (IconEditorWindow *self,
                         GFile            *file)
{
  g_autofree char *basename = NULL;

  if (!load_file_contents (self, file))
    return FALSE;

  g_set_object (&self->file, file);

  basename = g_file_get_basename (file);
  sit_window_set_title (SIT_WINDOW (self), basename);

  return TRUE;
}

/* }}} */

/* vim:set foldmethod=marker: */

