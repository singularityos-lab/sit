/*
 * Copyright (c) 2014 Red Hat, Inc.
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
#include <glib/gi18n-lib.h>

#include "visual.h"

#include "fpsoverlay.h"
#include "a11yoverlay.h"
#include "updatesoverlay.h"
#include "layoutoverlay.h"
#include "focusoverlay.h"
#include "baselineoverlay.h"
#include "subsurfaceoverlay.h"
#include "window.h"

#include "sitadjustment.h"
#include "sitbox.h"
#include "sitbutton.h"
#include "sitdropdown.h"
#include "sitcssproviderprivate.h"
#include "sitdebug.h"
#include "sitprivate.h"
#include "sitsettingsprivate.h"
#include "sitswitch.h"
#include "sitscale.h"
#include "sitwindow.h"
#include "sitlistbox.h"
#include "gskdebugprivate.h"
#include "gskrendererprivate.h"
#include "sitnative.h"
#include "sitbinlayout.h"
#include "siteditable.h"
#include "sitentry.h"
#include "sitstringlist.h"
#include "sitlabel.h"
#include "sittypebuiltins.h"

#ifdef GDK_WINDOWING_X11
#include "x11/gdkx.h"
#endif
#ifdef GDK_WINDOWING_WAYLAND
#include "wayland/gdkwayland.h"
#include "wayland/gdkdisplay-wayland.h"
#endif
#ifdef GDK_WINDOWING_MACOS
#include "macos/gdkmacos.h"
#endif
#ifdef GDK_WINDOWING_BROADWAY
#include "broadway/gdkbroadway.h"
#endif

#include "gdk/gdkdebugprivate.h"

#define EPSILON               1e-10

struct _SitInspectorVisual
{
  SitWidget widget;

  SitWidget *swin;
  SitWidget *box;

  SitWidget *visual_box;
  SitWidget *theme_combo;
  SitWidget *color_scheme_combo;
  SitWidget *contrast_combo;
  SitWidget *motion_combo;
  SitWidget *icon_combo;
  SitWidget *cursor_combo;
  SitWidget *cursor_size_spin;
  SitWidget *direction_combo;
  SitWidget *font_button;
  SitWidget *font_rendering_combo;
  SitWidget *animation_switch;
  SitWidget *font_scale_entry;
  SitAdjustment *font_scale_adjustment;
  SitAdjustment *slowdown_adjustment;
  SitWidget *slowdown_entry;
  SitAdjustment *cursor_size_adjustment;

  SitWidget *debug_box;
  SitWidget *fps_switch;
  SitWidget *updates_switch;
  SitWidget *cairo_switch;
  SitWidget *baselines_switch;
  SitWidget *layout_switch;
  SitWidget *focus_switch;
  SitWidget *a11y_switch;
  SitWidget *subsurface_switch;

  SitWidget *misc_box;
  SitWidget *touchscreen_switch;

  SitInspectorOverlay *fps_overlay;
  SitInspectorOverlay *updates_overlay;
  SitInspectorOverlay *layout_overlay;
  SitInspectorOverlay *focus_overlay;
  SitInspectorOverlay *baseline_overlay;
  SitInspectorOverlay *a11y_overlay;
  SitInspectorOverlay *subsurface_overlay;

  GdkDisplay *display;
  SitSettings *settings;
};

typedef struct _SitInspectorVisualClass
{
  SitWidgetClass parent_class;
} SitInspectorVisualClass;

G_DEFINE_TYPE (SitInspectorVisual, sit_inspector_visual, SIT_TYPE_WIDGET)

static void
fix_direction_recurse (SitWidget        *widget,
                       SitTextDirection  dir)
{
  SitWidget *child;

  g_object_ref (widget);

  sit_widget_set_direction (widget, dir);
  for (child = sit_widget_get_first_child (widget);
       child != NULL;
       child = sit_widget_get_next_sibling (child))
     {
        fix_direction_recurse (child, dir);
     }

  g_object_unref (widget);
}

static SitTextDirection initial_direction;

static void
fix_direction (SitWidget *iw)
{
  fix_direction_recurse (iw, initial_direction);
}

static void
direction_changed (SitDropDown *combo)
{
  SitWidget *iw;
  guint selected;

  iw = SIT_WIDGET (sit_widget_get_root (SIT_WIDGET (combo)));
  if (iw)
    fix_direction (iw);

  selected = sit_drop_down_get_selected (combo);

  if (selected == 0)
    sit_widget_set_default_direction (SIT_TEXT_DIR_LTR);
  else
    sit_widget_set_default_direction (SIT_TEXT_DIR_RTL);
}

static void
init_direction (SitInspectorVisual *vis)
{
  initial_direction = sit_widget_get_default_direction ();
  if (initial_direction == SIT_TEXT_DIR_LTR)
    sit_drop_down_set_selected (SIT_DROP_DOWN (vis->direction_combo), 0);
  else
    sit_drop_down_set_selected (SIT_DROP_DOWN (vis->direction_combo), 1);
}

static void
redraw_everything (void)
{
  GList *toplevels;
  toplevels = sit_window_list_toplevels ();
  g_list_foreach (toplevels, (GFunc) sit_widget_queue_draw, NULL);
  g_list_free (toplevels);
}

static double
get_dpi_ratio (SitInspectorVisual *vis)
{
#ifdef GDK_WINDOWING_MACOS
  if (GDK_IS_MACOS_DISPLAY (vis->display))
    return 72.0 * 1024.0;
#endif

  return 96.0 * 1024.0;
}

static double
get_font_scale (SitInspectorVisual *vis)
{
  int dpi_int;

  g_object_get (vis->settings, "gtk-xft-dpi", &dpi_int, NULL);

  return dpi_int / get_dpi_ratio (vis);
}

static void
update_font_scale (SitInspectorVisual *vis,
                   double              factor,
                   gboolean            update_adjustment,
                   gboolean            update_entry,
                   gboolean            write_back)
{
  if (write_back)
    g_object_set (vis->settings, "gtk-xft-dpi", (int)(factor * get_dpi_ratio (vis)), NULL);

  if (update_adjustment)
    sit_adjustment_set_value (vis->font_scale_adjustment, factor);

  if (update_entry)
    {
      char *str = g_strdup_printf ("%0.2f", factor);

      sit_editable_set_text (SIT_EDITABLE (vis->font_scale_entry), str);
      g_free (str);
    }
}

static void
font_scale_adjustment_changed (SitAdjustment      *adjustment,
                               SitInspectorVisual *vis)
{
  double factor;

  factor = sit_adjustment_get_value (adjustment);
  update_font_scale (vis, factor, FALSE, TRUE, TRUE);
}

static SitFontRendering
get_font_rendering (SitInspectorVisual *vis)
{
  SitFontRendering font_rendering;

  g_object_get (vis->settings, "gtk-font-rendering", &font_rendering, NULL);

  return font_rendering;
}

static void
update_font_rendering (SitInspectorVisual *vis,
                       SitFontRendering    font_rendering)
{
  if (get_font_rendering (vis) == font_rendering)
    return;

  g_object_set (vis->settings, "gtk-font-rendering", font_rendering, NULL);
}

static void
font_scale_entry_activated (SitEntry           *entry,
                            SitInspectorVisual *vis)
{
  double factor;
  char *err = NULL;

  factor = g_strtod (sit_editable_get_text (SIT_EDITABLE (entry)), &err);
  if (err != NULL)
    update_font_scale (vis, factor, TRUE, FALSE, TRUE);
}

static void
fps_activate (SitSwitch          *sw,
              GParamSpec         *pspec,
              SitInspectorVisual *vis)
{
  SitInspectorWindow *iw;
  gboolean fps;

  fps = sit_switch_get_active (sw);
  iw = SIT_INSPECTOR_WINDOW (sit_widget_get_root (SIT_WIDGET (vis)));
  if (iw == NULL)
    return;

  if (fps)
    {
      if (vis->fps_overlay == NULL)
        {
          vis->fps_overlay = sit_fps_overlay_new ();
          sit_inspector_window_add_overlay (iw, vis->fps_overlay);
          g_object_unref (vis->fps_overlay);
        }
    }
  else
    {
      if (vis->fps_overlay != NULL)
        {
          sit_inspector_window_remove_overlay (iw, vis->fps_overlay);
          vis->fps_overlay = NULL;
        }
    }

  redraw_everything ();
}

static void
a11y_activate (SitSwitch          *sw,
               GParamSpec         *pspec,
               SitInspectorVisual *vis)
{
  SitInspectorWindow *iw;
  gboolean a11y;

  a11y = sit_switch_get_active (sw);
  iw = SIT_INSPECTOR_WINDOW (sit_widget_get_root (SIT_WIDGET (vis)));
  if (iw == NULL)
    return;

  if (a11y)
    {
      if (vis->a11y_overlay == NULL)
        {
          vis->a11y_overlay = sit_a11y_overlay_new ();
          sit_inspector_window_add_overlay (iw, vis->a11y_overlay);
          g_object_unref (vis->a11y_overlay);
        }
    }
  else
    {
      if (vis->a11y_overlay != NULL)
        {
          sit_inspector_window_remove_overlay (iw, vis->a11y_overlay);
          vis->a11y_overlay = NULL;
        }
    }

  redraw_everything ();
}

static void
subsurface_activate (SitSwitch          *sw,
                     GParamSpec         *pspec,
                     SitInspectorVisual *vis)
{
  SitInspectorWindow *iw;
  gboolean subsurface;

  subsurface = sit_switch_get_active (sw);
  iw = SIT_INSPECTOR_WINDOW (sit_widget_get_root (SIT_WIDGET (vis)));
  if (iw == NULL)
    return;

  if (subsurface)
    {
      if (vis->subsurface_overlay == NULL)
        {
          vis->subsurface_overlay = sit_subsurface_overlay_new ();
          sit_inspector_window_add_overlay (iw, vis->subsurface_overlay);
          g_object_unref (vis->subsurface_overlay);
        }
    }
  else
    {
      if (vis->subsurface_overlay != NULL)
        {
          sit_inspector_window_remove_overlay (iw, vis->subsurface_overlay);
          vis->subsurface_overlay = NULL;
        }
    }

  redraw_everything ();
}

static void
updates_activate (SitSwitch          *sw,
                  GParamSpec         *pspec,
                  SitInspectorVisual *vis)
{
  SitInspectorWindow *iw;
  gboolean updates;

  updates = sit_switch_get_active (sw);
  iw = SIT_INSPECTOR_WINDOW (sit_widget_get_root (SIT_WIDGET (vis)));
  if (iw == NULL)
    return;

  if (updates)
    {
      if (vis->updates_overlay == NULL)
        {
          vis->updates_overlay = sit_updates_overlay_new ();
          sit_inspector_window_add_overlay (iw, vis->updates_overlay);
          g_object_unref (vis->updates_overlay);
        }
    }
  else
    {
      if (vis->updates_overlay != NULL)
        {
          sit_inspector_window_remove_overlay (iw, vis->updates_overlay);
          vis->updates_overlay = NULL;
        }
    }

  redraw_everything ();
}

static void
cairo_activate (SitSwitch          *sw,
                GParamSpec         *pspec,
                SitInspectorVisual *vis)
{
  SitInspectorWindow *iw;
  gboolean active;
  guint flags;
  GList *toplevels, *l;

  active = sit_switch_get_active (sw);
  iw = SIT_INSPECTOR_WINDOW (sit_widget_get_root (SIT_WIDGET (vis)));
  if (iw == NULL)
    return;

  flags = gsk_get_debug_flags ();
  if (active)
    flags = flags | GSK_DEBUG_CAIRO;
  else
    flags = flags & ~GSK_DEBUG_CAIRO;
  gsk_set_debug_flags (flags);

  toplevels = sit_window_list_toplevels ();
  for (l = toplevels; l; l = l->next)
    {
      SitWidget *toplevel = l->data;
      GskRenderer *renderer;

      if ((SitRoot *)toplevel == sit_widget_get_root (SIT_WIDGET (sw))) /* skip the inspector */
        continue;

      renderer = sit_native_get_renderer (SIT_NATIVE (toplevel));
      if (!renderer)
        continue;

      gsk_renderer_set_debug_flags (renderer, flags);
    }
  g_list_free (toplevels);

  redraw_everything ();
}

static void
baselines_activate (SitSwitch          *sw,
                    GParamSpec         *pspec,
                    SitInspectorVisual *vis)
{
  SitInspectorWindow *iw;
  gboolean baselines;

  baselines = sit_switch_get_active (sw);
  iw = SIT_INSPECTOR_WINDOW (sit_widget_get_root (SIT_WIDGET (vis)));
  if (iw == NULL)
    return;

  if (baselines)
    {
      if (vis->baseline_overlay == NULL)
        {
          vis->baseline_overlay = sit_baseline_overlay_new ();
          sit_inspector_window_add_overlay (iw, vis->baseline_overlay);
          g_object_unref (vis->baseline_overlay);
        }
    }
  else
    {
      if (vis->baseline_overlay != NULL)
        {
          sit_inspector_window_remove_overlay (iw, vis->baseline_overlay);
          vis->baseline_overlay = NULL;
        }
    }

  redraw_everything ();
}

static void
layout_activate (SitSwitch          *sw,
                 GParamSpec         *pspec,
                 SitInspectorVisual *vis)
{
  SitInspectorWindow *iw;
  gboolean draw_layout;

  draw_layout = sit_switch_get_active (sw);
  iw = SIT_INSPECTOR_WINDOW (sit_widget_get_root (SIT_WIDGET (vis)));
  if (iw == NULL)
    return;

  if (draw_layout)
    {
      if (vis->layout_overlay == NULL)
        {
          vis->layout_overlay = sit_layout_overlay_new ();
          sit_inspector_window_add_overlay (iw, vis->layout_overlay);
          g_object_unref (vis->layout_overlay);
        }
    }
  else
    {
      if (vis->layout_overlay != NULL)
        {
          sit_inspector_window_remove_overlay (iw, vis->layout_overlay);
          vis->layout_overlay = NULL;
        }
    }

  redraw_everything ();
}

static void
focus_activate (SitSwitch          *sw,
                GParamSpec         *pspec,
                SitInspectorVisual *vis)
{
  SitInspectorWindow *iw;
  gboolean focus;

  focus = sit_switch_get_active (sw);
  iw = SIT_INSPECTOR_WINDOW (sit_widget_get_root (SIT_WIDGET (vis)));
  if (iw == NULL)
    return;

  if (focus)
    {
      if (vis->focus_overlay == NULL)
        {
          vis->focus_overlay = sit_focus_overlay_new ();
          sit_inspector_window_add_overlay (iw, vis->focus_overlay);
          g_object_unref (vis->focus_overlay);
        }
    }
  else
    {
      if (vis->focus_overlay != NULL)
        {
          sit_inspector_window_remove_overlay (iw, vis->focus_overlay);
          vis->focus_overlay = NULL;
        }
    }

  redraw_everything ();
}

static void
fill_gtk (const char *path,
          GHashTable  *t)
{
  const char *dir_entry;
  GDir *dir = g_dir_open (path, 0, NULL);

  if (!dir)
    return;

  while ((dir_entry = g_dir_read_name (dir)))
    {
      char *filename = g_build_filename (path, dir_entry, "gtk-4.0", "gtk.css", NULL);

      if (g_file_test (filename, G_FILE_TEST_IS_REGULAR) &&
          !g_hash_table_contains (t, dir_entry))
        g_hash_table_add (t, g_strdup (dir_entry));

      g_free (filename);
    }

  g_dir_close (dir);
}

static char *
get_data_path (const char *subdir)
{
  char *base_datadir, *full_datadir;
#if defined (GDK_WINDOWING_WIN32) || defined (GDK_WINDOWING_MACOS)
  base_datadir = g_strdup (_sit_get_datadir ());
#else
  base_datadir = g_strdup (SIT_DATADIR);
#endif
  full_datadir = g_build_filename (base_datadir, subdir, NULL);
  g_free (base_datadir);
  return full_datadir;
}

static gboolean
theme_to_pos (GBinding *binding,
              const GValue *from,
              GValue *to,
              gpointer user_data)
{
  SitStringList *names = user_data;
  const char *theme = g_value_get_string (from);
  guint i, n;

  for (i = 0, n = g_list_model_get_n_items (G_LIST_MODEL (names)); i < n; i++)
    {
      const char *name = sit_string_list_get_string (names, i);
      if (g_strcmp0 (name, theme) == 0)
        {
          g_value_set_uint (to, i);
          return TRUE;
        }
    }
  return FALSE;
}

static gboolean
pos_to_theme (GBinding *binding,
              const GValue *from,
              GValue *to,
              gpointer user_data)
{
  SitStringList *names = user_data;
  int pos = g_value_get_uint (from);
  g_value_set_string (to, sit_string_list_get_string (names, pos));
  return TRUE;
}

static void
init_theme (SitInspectorVisual *vis)
{
  GHashTable *t;
  GHashTableIter iter;
  char *theme, *path;
  char **builtin_themes;
  GList *list, *l;
  SitStringList *names;
  guint i;
  const char * const *dirs;

  t = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, NULL);
  /* Builtin themes */
  builtin_themes = g_resources_enumerate_children ("/org/gtk/libgtk/theme", 0, NULL);
  for (i = 0; builtin_themes[i] != NULL; i++)
    {
      if (g_str_has_suffix (builtin_themes[i], "/"))
        g_hash_table_add (t, g_strndup (builtin_themes[i], strlen (builtin_themes[i]) - 1));
    }
  g_strfreev (builtin_themes);

  path = _sit_get_theme_dir ();
  fill_gtk (path, t);
  g_free (path);

  path = g_build_filename (g_get_user_data_dir (), "themes", NULL);
  fill_gtk (path, t);
  g_free (path);

  path = g_build_filename (g_get_home_dir (), ".themes", NULL);
  fill_gtk (path, t);
  g_free (path);

  dirs = g_get_system_data_dirs ();
  for (i = 0; dirs[i]; i++)
    {
      path = g_build_filename (dirs[i], "themes", NULL);
      fill_gtk (path, t);
      g_free (path);
    }

  list = NULL;
  g_hash_table_iter_init (&iter, t);
  while (g_hash_table_iter_next (&iter, (gpointer *)&theme, NULL))
    list = g_list_insert_sorted (list, theme, (GCompareFunc)strcmp);

  names = sit_string_list_new (NULL);
  for (l = list, i = 0; l; l = l->next, i++)
    sit_string_list_append (names, (const char *)l->data);

  g_list_free (list);
  g_hash_table_destroy (t);

  sit_drop_down_set_model (SIT_DROP_DOWN (vis->theme_combo), G_LIST_MODEL (names));

  g_object_bind_property_full (vis->settings, "gtk-theme-name",
                               vis->theme_combo, "selected",
                               G_BINDING_BIDIRECTIONAL | G_BINDING_SYNC_CREATE,
                               theme_to_pos, pos_to_theme, names, (GDestroyNotify)g_object_unref);

  if (g_getenv ("SIT_THEME") != NULL)
    {
      SitWidget *row;

      /* theme is hardcoded, nothing we can do */
      row = sit_widget_get_parent (vis->theme_combo);
      sit_widget_unparent (vis->theme_combo);
      vis->theme_combo = sit_label_new ("Set via SIT_THEME");
      sit_widget_add_css_class (vis->theme_combo, "dim-label");
      sit_box_append (SIT_BOX (row), vis->theme_combo);
    }
}

static void
init_colorscheme (SitInspectorVisual *vis)
{
  g_object_bind_property (vis->settings, "gtk-interface-color-scheme",
                          vis->color_scheme_combo, "selected",
                          G_BINDING_BIDIRECTIONAL | G_BINDING_SYNC_CREATE);
}

static void
init_contrast (SitInspectorVisual *vis)
{
  g_object_bind_property (vis->settings, "gtk-interface-contrast",
                          vis->contrast_combo, "selected",
                          G_BINDING_BIDIRECTIONAL | G_BINDING_SYNC_CREATE);
}

static void
init_reduced_motion (SitInspectorVisual *vis)
{
  g_object_bind_property (vis->settings, "gtk-interface-reduced-motion",
                          vis->motion_combo, "selected",
                          G_BINDING_BIDIRECTIONAL | G_BINDING_SYNC_CREATE);
}

static void
fill_icons (const char *path,
            GHashTable  *t)
{
  const char *dir_entry;
  GDir *dir;

  dir = g_dir_open (path, 0, NULL);
  if (!dir)
    return;

  while ((dir_entry = g_dir_read_name (dir)))
    {
      char *filename = g_build_filename (path, dir_entry, "index.theme", NULL);

      if (g_file_test (filename, G_FILE_TEST_IS_REGULAR) &&
          g_strcmp0 (dir_entry, "hicolor") != 0 &&
          !g_hash_table_contains (t, dir_entry))
        g_hash_table_add (t, g_strdup (dir_entry));

      g_free (filename);
    }

  g_dir_close (dir);
}

static void
init_icons (SitInspectorVisual *vis)
{
  GHashTable *t;
  GHashTableIter iter;
  char *theme, *path;
  GList *list, *l;
  int i;
  SitStringList *names;
  const char * const *dirs;

  t = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, NULL);

  path = get_data_path ("icons");
  fill_icons (path, t);
  g_free (path);

  path = g_build_filename (g_get_user_data_dir (), "icons", NULL);
  fill_icons (path, t);
  g_free (path);

  dirs = g_get_system_data_dirs ();
  for (i = 0; dirs[i]; i++)
    {
      path = g_build_filename (dirs[i], "icons", NULL);
      fill_icons (path, t);
      g_free (path);
    }

  list = NULL;
  g_hash_table_iter_init (&iter, t);
  while (g_hash_table_iter_next (&iter, (gpointer *)&theme, NULL))
    list = g_list_insert_sorted (list, theme, (GCompareFunc)strcmp);

  names = sit_string_list_new (NULL);
  for (l = list, i = 0; l; l = l->next, i++)
    sit_string_list_append (names, (const char *)l->data);

  g_hash_table_destroy (t);
  g_list_free (list);

  sit_drop_down_set_model (SIT_DROP_DOWN (vis->icon_combo), G_LIST_MODEL (names));

  g_object_bind_property_full (vis->settings, "gtk-icon-theme-name",
                               vis->icon_combo, "selected",
                               G_BINDING_BIDIRECTIONAL | G_BINDING_SYNC_CREATE,
                               theme_to_pos, pos_to_theme, names, (GDestroyNotify)g_object_unref);
}

static void
fill_cursors (const char *path,
              GHashTable  *t)
{
  const char *dir_entry;
  GDir *dir;

  dir = g_dir_open (path, 0, NULL);
  if (!dir)
    return;

  while ((dir_entry = g_dir_read_name (dir)))
    {
      char *filename = g_build_filename (path, dir_entry, "cursors", NULL);

      if (g_file_test (filename, G_FILE_TEST_IS_DIR) &&
          !g_hash_table_contains (t, dir_entry))
        g_hash_table_add (t, g_strdup (dir_entry));

      g_free (filename);
    }

  g_dir_close (dir);
}

static void
init_cursors (SitInspectorVisual *vis)
{
  GHashTable *t;
  GHashTableIter iter;
  char *theme, *path;
  GList *list, *l;
  SitStringList *names;
  int i;
  const char * const *dirs;

  t = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, NULL);

  path = get_data_path ("icons");
  fill_cursors (path, t);
  g_free (path);

  path = g_build_filename (g_get_user_data_dir (), "icons", NULL);
  fill_cursors (path, t);
  g_free (path);

  dirs = g_get_system_data_dirs ();
  for (i = 0; dirs[i]; i++)
    {
      path = g_build_filename (dirs[i], "icons", NULL);
      fill_cursors (path, t);
      g_free (path);
    }

  list = NULL;
  g_hash_table_iter_init (&iter, t);
  while (g_hash_table_iter_next (&iter, (gpointer *)&theme, NULL))
    list = g_list_insert_sorted (list, theme, (GCompareFunc)strcmp);

  names = sit_string_list_new (NULL);
  for (l = list, i = 0; l; l = l->next, i++)
    sit_string_list_append (names, (const char *)l->data);

  g_hash_table_destroy (t);
  g_list_free (list);

  sit_drop_down_set_model (SIT_DROP_DOWN (vis->cursor_combo), G_LIST_MODEL (names));

  g_object_bind_property_full (vis->settings, "gtk-cursor-theme-name",
                               vis->cursor_combo, "selected",
                               G_BINDING_BIDIRECTIONAL | G_BINDING_SYNC_CREATE,
                               theme_to_pos, pos_to_theme, names, (GDestroyNotify)g_object_unref);

#ifdef GDK_WINDOWING_WAYLAND
  if (GDK_IS_WAYLAND_DISPLAY (vis->display) &&
      GDK_WAYLAND_DISPLAY (vis->display)->cursor_shape != NULL)
    {
      SitWidget *row;

      row = sit_widget_get_parent (vis->cursor_combo);
      sit_widget_unparent (vis->cursor_combo);
      vis->cursor_combo = sit_label_new ("Set by Compositor");
      sit_widget_add_css_class (vis->cursor_combo, "dim-label");
      sit_box_append (SIT_BOX (row), vis->cursor_combo);
    }
#endif
}

static void
cursor_size_changed (SitAdjustment *adjustment, SitInspectorVisual *vis)
{
  int size;

  size = sit_adjustment_get_value (adjustment);
  g_object_set (vis->settings, "gtk-cursor-theme-size", size, NULL);
}

static void
init_cursor_size (SitInspectorVisual *vis)
{
  int size;

  g_object_get (vis->settings, "gtk-cursor-theme-size", &size, NULL);
  if (size == 0)
    size = 32;

  sit_adjustment_set_value (vis->cursor_size_adjustment, (double)size);
  g_signal_connect (vis->cursor_size_adjustment, "value-changed",
                    G_CALLBACK (cursor_size_changed), vis);

#ifdef GDK_WINDOWING_WAYLAND
  if (GDK_IS_WAYLAND_DISPLAY (vis->display) &&
      GDK_WAYLAND_DISPLAY (vis->display)->cursor_shape != NULL)
    {
      SitWidget *row;

      row = sit_widget_get_parent (vis->cursor_size_spin);
      sit_widget_unparent (vis->cursor_size_spin);
      vis->cursor_size_spin = sit_label_new ("Set by Compositor");
      sit_widget_add_css_class (vis->cursor_size_spin, "dim-label");
      sit_box_append (SIT_BOX (row), vis->cursor_size_spin);
    }
#endif
}

static gboolean
name_to_desc (GBinding     *binding,
              const GValue *from_value,
              GValue       *to_value,
              gpointer      user_data)
{
  const char *name;
  PangoFontDescription *desc;

  name = g_value_get_string (from_value);
  desc = pango_font_description_from_string (name);

  g_value_take_boxed (to_value, desc);

  return TRUE;
}

static gboolean
name_from_desc (GBinding     *binding,
                const GValue *from_value,
                GValue       *to_value,
                gpointer      user_data)
{
  const char *name;
  PangoFontDescription *desc;

  desc = g_value_get_boxed (from_value);
  name = pango_font_description_get_family (desc);

  g_value_set_string (to_value, name);

  return TRUE;
}

static void
init_font (SitInspectorVisual *vis)
{
  g_object_bind_property_full (vis->settings, "gtk-font-name",
                               vis->font_button, "font-desc",
                               G_BINDING_BIDIRECTIONAL|G_BINDING_SYNC_CREATE,
                               name_to_desc,
                               name_from_desc,
                               NULL, NULL);
}

static void
init_font_scale (SitInspectorVisual *vis)
{
  double scale;

  scale = get_font_scale (vis);
  update_font_scale (vis, scale, TRUE, TRUE, FALSE);
  g_signal_connect (vis->font_scale_adjustment, "value-changed",
                    G_CALLBACK (font_scale_adjustment_changed), vis);
  g_signal_connect (vis->font_scale_entry, "activate",
                    G_CALLBACK (font_scale_entry_activated), vis);
}

static void
font_rendering_changed (SitDropDown        *combo,
                        GParamSpec         *pspec,
                        SitInspectorVisual *vis)
{
  update_font_rendering (vis, sit_drop_down_get_selected (combo));
}

static void
init_font_rendering (SitInspectorVisual *vis)
{
  sit_drop_down_set_selected (SIT_DROP_DOWN (vis->font_rendering_combo), get_font_rendering (vis));
}

static void
init_animation (SitInspectorVisual *vis)
{
  g_object_bind_property (vis->settings, "gtk-enable-animations",
                          vis->animation_switch, "active",
                          G_BINDING_BIDIRECTIONAL|G_BINDING_SYNC_CREATE);
}

static void
update_slowdown (SitInspectorVisual *vis,
                 double slowdown,
                 gboolean update_adjustment,
                 gboolean update_entry)
{
  _sit_set_slowdown (slowdown);

  if (update_adjustment)
    sit_adjustment_set_value (vis->slowdown_adjustment,
                              log2 (slowdown));

  if (update_entry)
    {
      char *str = g_strdup_printf ("%0.*f", 2, slowdown);

      sit_editable_set_text (SIT_EDITABLE (vis->slowdown_entry), str);
      g_free (str);
    }
}

static void
slowdown_adjustment_changed (SitAdjustment *adjustment,
                             SitInspectorVisual *vis)
{
  double value = sit_adjustment_get_value (adjustment);
  double previous = CLAMP (log2 (_sit_get_slowdown ()),
                            sit_adjustment_get_lower (adjustment),
                            sit_adjustment_get_upper (adjustment));

  if (fabs (value - previous) > EPSILON)
    update_slowdown (vis, exp2 (value), FALSE, TRUE);
}

static void
slowdown_entry_activated (SitEntry *entry,
                          SitInspectorVisual *vis)
{
  double slowdown;
  char *err = NULL;

  slowdown = g_strtod (sit_editable_get_text (SIT_EDITABLE (entry)), &err);
  if (err != NULL)
    update_slowdown (vis, slowdown, TRUE, FALSE);
}

static void
init_slowdown (SitInspectorVisual *vis)
{
  update_slowdown (vis, _sit_get_slowdown (), TRUE, TRUE);
  g_signal_connect (vis->slowdown_adjustment, "value-changed",
                    G_CALLBACK (slowdown_adjustment_changed), vis);
  g_signal_connect (vis->slowdown_entry, "activate",
                    G_CALLBACK (slowdown_entry_activated), vis);
}

static void
update_touchscreen (SitSwitch *sw)
{
  SitDebugFlags flags;

  flags = sit_get_debug_flags ();

  if (sit_switch_get_active (sw))
    flags |= SIT_DEBUG_TOUCHSCREEN;
  else
    flags &= ~SIT_DEBUG_TOUCHSCREEN;

  sit_set_debug_flags (flags);
}

static void
init_touchscreen (SitInspectorVisual *vis)
{
  sit_switch_set_active (SIT_SWITCH (vis->touchscreen_switch), (sit_get_debug_flags () & SIT_DEBUG_TOUCHSCREEN) != 0);
  g_signal_connect (vis->touchscreen_switch, "notify::active",
                    G_CALLBACK (update_touchscreen), NULL);
}

static gboolean
keynav_failed (SitWidget *widget, SitDirectionType direction, SitInspectorVisual *vis)
{
  SitWidget *next;

  if (direction == SIT_DIR_DOWN &&
      widget == vis->visual_box)
    next = vis->debug_box;
  else if (direction == SIT_DIR_DOWN &&
      widget == vis->debug_box)
    next = vis->misc_box;
  else if (direction == SIT_DIR_UP &&
           widget == vis->debug_box)
    next = vis->visual_box;
  else if (direction == SIT_DIR_UP &&
           widget == vis->misc_box)
    next = vis->debug_box;
  else
    next = NULL;

  if (next)
    {
      sit_widget_child_focus (next, direction);
      return TRUE;
    }

  return FALSE;
}

static void
row_activated (SitListBox         *box,
               SitListBoxRow      *row,
               SitInspectorVisual *vis)
{
  if (sit_widget_is_ancestor (vis->animation_switch, SIT_WIDGET (row)))
    {
      SitSwitch *sw = SIT_SWITCH (vis->animation_switch);
      sit_switch_set_active (sw, !sit_switch_get_active (sw));
    }
  else if (sit_widget_is_ancestor (vis->fps_switch, SIT_WIDGET (row)))
    {
      SitSwitch *sw = SIT_SWITCH (vis->fps_switch);
      sit_switch_set_active (sw, !sit_switch_get_active (sw));
    }
  else if (sit_widget_is_ancestor (vis->updates_switch, SIT_WIDGET (row)))
    {
      SitSwitch *sw = SIT_SWITCH (vis->updates_switch);
      sit_switch_set_active (sw, !sit_switch_get_active (sw));
    }
  else if (sit_widget_is_ancestor (vis->cairo_switch, SIT_WIDGET (row)))
    {
      SitSwitch *sw = SIT_SWITCH (vis->cairo_switch);
      sit_switch_set_active (sw, !sit_switch_get_active (sw));
    }
  else if (sit_widget_is_ancestor (vis->baselines_switch, SIT_WIDGET (row)))
    {
      SitSwitch *sw = SIT_SWITCH (vis->baselines_switch);
      sit_switch_set_active (sw, !sit_switch_get_active (sw));
    }
  else if (sit_widget_is_ancestor (vis->layout_switch, SIT_WIDGET (row)))
    {
      SitSwitch *sw = SIT_SWITCH (vis->layout_switch);
      sit_switch_set_active (sw, !sit_switch_get_active (sw));
    }
  else if (sit_widget_is_ancestor (vis->focus_switch, SIT_WIDGET (row)))
    {
      SitSwitch *sw = SIT_SWITCH (vis->focus_switch);
      sit_switch_set_active (sw, !sit_switch_get_active (sw));
    }
  else if (sit_widget_is_ancestor (vis->touchscreen_switch, SIT_WIDGET (row)))
    {
      SitSwitch *sw = SIT_SWITCH (vis->touchscreen_switch);
      sit_switch_set_active (sw, !sit_switch_get_active (sw));
    }
  else if (sit_widget_is_ancestor (vis->a11y_switch, SIT_WIDGET (row)))
    {
      SitSwitch *sw = SIT_SWITCH (vis->a11y_switch);
      sit_switch_set_active (sw, !sit_switch_get_active (sw));
    }
  else if (sit_widget_is_ancestor (vis->subsurface_switch, SIT_WIDGET (row)))
    {
      SitSwitch *sw = SIT_SWITCH (vis->subsurface_switch);
      sit_switch_set_active (sw, !sit_switch_get_active (sw));
    }
}

static void
init_gl (SitInspectorVisual *vis)
{
}

static void
inspect_inspector (SitButton          *button,
                   SitInspectorVisual *vis)
{
  SitWidget *inspector_window;

  inspector_window = sit_inspector_window_get (sit_widget_get_display (SIT_WIDGET (button)));
  sit_window_present (SIT_WINDOW (inspector_window));
}

static void
sit_inspector_visual_init (SitInspectorVisual *vis)
{
  sit_widget_init_template (SIT_WIDGET (vis));
}

static void
sit_inspector_visual_constructed (GObject *object)
{
  SitInspectorVisual *vis = SIT_INSPECTOR_VISUAL (object);

  G_OBJECT_CLASS (sit_inspector_visual_parent_class)->constructed (object);

  g_signal_connect (vis->visual_box, "keynav-failed", G_CALLBACK (keynav_failed), vis);
  g_signal_connect (vis->debug_box, "keynav-failed", G_CALLBACK (keynav_failed), vis);
  g_signal_connect (vis->misc_box, "keynav-failed", G_CALLBACK (keynav_failed), vis);
  g_signal_connect (vis->visual_box, "row-activated", G_CALLBACK (row_activated), vis);
  g_signal_connect (vis->debug_box, "row-activated", G_CALLBACK (row_activated), vis);
  g_signal_connect (vis->misc_box, "row-activated", G_CALLBACK (row_activated), vis);
}

static void
sit_inspector_visual_unroot (SitWidget *widget)
{
  SitInspectorVisual *vis = SIT_INSPECTOR_VISUAL (widget);
  SitInspectorWindow *iw = SIT_INSPECTOR_WINDOW (sit_widget_get_root (SIT_WIDGET (vis)));

  if (vis->layout_overlay)
    {
      sit_inspector_window_remove_overlay (iw, vis->layout_overlay);
      vis->layout_overlay = NULL;
    }
  if (vis->updates_overlay)
    {
      sit_inspector_window_remove_overlay (iw, vis->updates_overlay);
      vis->updates_overlay = NULL;
    }
  if (vis->fps_overlay)
    {
      sit_inspector_window_remove_overlay (iw, vis->fps_overlay);
      vis->fps_overlay = NULL;
    }
  if (vis->focus_overlay)
    {
      sit_inspector_window_remove_overlay (iw, vis->focus_overlay);
      vis->focus_overlay = NULL;
    }
  if (vis->a11y_overlay)
    {
      sit_inspector_window_remove_overlay (iw, vis->a11y_overlay);
      vis->a11y_overlay = NULL;
    }

  SIT_WIDGET_CLASS (sit_inspector_visual_parent_class)->unroot (widget);
}

static void
sit_inspector_visual_dispose (GObject *object)
{
  SitInspectorVisual *vis = SIT_INSPECTOR_VISUAL (object);

  sit_widget_dispose_template (SIT_WIDGET (vis), SIT_TYPE_INSPECTOR_VISUAL);

  G_OBJECT_CLASS (sit_inspector_visual_parent_class)->dispose (object);
}

static void
sit_inspector_visual_class_init (SitInspectorVisualClass *klass)
{
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->constructed = sit_inspector_visual_constructed;
  object_class->dispose = sit_inspector_visual_dispose;

  widget_class->unroot = sit_inspector_visual_unroot;

  sit_widget_class_set_template_from_resource (widget_class, "/org/gtk/libgtk/inspector/visual.ui");
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, swin);
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, box);
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, direction_combo);
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, theme_combo);
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, color_scheme_combo);
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, contrast_combo);
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, motion_combo);
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, cursor_combo);
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, cursor_size_spin);
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, cursor_size_adjustment);
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, icon_combo);
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, animation_switch);
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, slowdown_adjustment);
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, slowdown_entry);
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, touchscreen_switch);
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, visual_box);
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, font_rendering_combo);
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, debug_box);
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, font_button);
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, misc_box);
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, font_scale_entry);
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, font_scale_adjustment);
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, fps_switch);
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, updates_switch);
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, cairo_switch);
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, baselines_switch);
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, layout_switch);
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, focus_switch);
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, a11y_switch);
  sit_widget_class_bind_template_child (widget_class, SitInspectorVisual, subsurface_switch);

  sit_widget_class_bind_template_callback (widget_class, fps_activate);
  sit_widget_class_bind_template_callback (widget_class, updates_activate);
  sit_widget_class_bind_template_callback (widget_class, cairo_activate);
  sit_widget_class_bind_template_callback (widget_class, direction_changed);
  sit_widget_class_bind_template_callback (widget_class, font_rendering_changed);
  sit_widget_class_bind_template_callback (widget_class, baselines_activate);
  sit_widget_class_bind_template_callback (widget_class, layout_activate);
  sit_widget_class_bind_template_callback (widget_class, focus_activate);
  sit_widget_class_bind_template_callback (widget_class, a11y_activate);
  sit_widget_class_bind_template_callback (widget_class, subsurface_activate);
  sit_widget_class_bind_template_callback (widget_class, inspect_inspector);

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);
}

void
sit_inspector_visual_set_display (SitInspectorVisual *vis,
                                  GdkDisplay         *display)
{
  vis->display = display;
  vis->settings = sit_settings_get_for_display (display);

  init_direction (vis);
  init_theme (vis);
  init_colorscheme (vis);
  init_contrast (vis);
  init_reduced_motion (vis);
  init_icons (vis);
  init_cursors (vis);
  init_cursor_size (vis);
  init_font (vis);
  init_font_scale (vis);
  init_font_rendering (vis);
  init_animation (vis);
  init_slowdown (vis);
  init_touchscreen (vis);
  init_gl (vis);
}

// vim: set et sw=2 ts=2:
