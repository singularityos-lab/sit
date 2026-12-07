/*  Copyright 2025 Red Hat, Inc.
 *
 * GTK is free software; you can redistribute it and/or modify it
 * under the terms of the GNU Lesser General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 *
 * GTK is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with GTK; see the file COPYING.  If not,
 * see <http://www.gnu.org/licenses/>.
 *
 * Author: Matthias Clasen
 */

#include "config.h"

#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include <glib/gi18n-lib.h>
#include <glib/gprintf.h>
#include <glib/gstdio.h>
#include <sit/sit.h>
#include "gtk-image-tool.h"

static void
quit_cb (SitWidget *widget,
         gpointer   user_data)
{
  gboolean *is_done = user_data;

  *is_done = TRUE;

  g_main_context_wakeup (NULL);
}

static void
update_tooltip (SitWidget    *widget,
                unsigned int  state)
{
  char *text = g_strdup_printf ("State: %u", state);
  sit_widget_set_tooltip_text (widget, text);
  g_free (text);
}

static void
clicked (SitGestureClick *click,
         int              n_press,
         double           x,
         double           y,
         SitSvg          *svg)
{
  unsigned int state;
  SitWidget *widget;

  widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (click));

  state = sit_svg_get_state (svg);

  if (sit_gesture_single_get_current_button (SIT_GESTURE_SINGLE (click)) == 1)
    {
      if (state == 63)
        state = 0;
      else
        state++;
    }
  else
    {
      if (state == 0)
        state = 63;
      else
        state--;
    }

  sit_svg_set_state (svg, state);
  update_tooltip (widget, state);
}

static gboolean
toggle_playing (SitWidget *widget,
                GVariant  *args,
                gpointer   user_data)
{
  SitSvg *svg;
  gboolean playing;

  svg = SIT_SVG (sit_picture_get_paintable (SIT_PICTURE (widget)));
  g_object_get (svg, "playing", &playing, NULL);
  g_object_set (svg, "playing", !playing, NULL);
  return TRUE;
}

static SitSvg * load_animation_file (const char     *filename,
                                     SitSvgFeatures  features);

static gboolean
restart (SitWidget *widget,
         GVariant  *args,
         gpointer   user_data)
{
  SitSvg *svg;
  const char *filename;
  SitSvgFeatures features;

  svg = SIT_SVG (sit_picture_get_paintable (SIT_PICTURE (widget)));
  features = sit_svg_get_features (svg);

  filename = (const char *) g_object_get_data (G_OBJECT (widget), "filename");

  svg = load_animation_file (filename, features);

  sit_svg_set_frame_clock (svg, sit_widget_get_frame_clock (widget));

  sit_svg_play (svg);
  sit_picture_set_paintable (SIT_PICTURE (widget), GDK_PAINTABLE (svg));
  g_object_unref (svg);

  return TRUE;
}

static void
error_cb (SitSvg *svg, GError *error)
{
  if (error->domain == SIT_SVG_ERROR)
    {
      const SitSvgLocation *start = sit_svg_error_get_start (error);
      const SitSvgLocation *end = sit_svg_error_get_end (error);
      const char *element = sit_svg_error_get_element (error);
      const char *attribute = sit_svg_error_get_attribute (error);

      if (start)
        {
          if (end->lines != start->lines || end->line_chars != start->line_chars)
            g_print ("%" G_GSIZE_FORMAT ".%" G_GSIZE_FORMAT " - %" G_GSIZE_FORMAT ".%" G_GSIZE_FORMAT ": ",
                     start->lines, start->line_chars,
                     end->lines, end->line_chars);
          else
            g_print ("%" G_GSIZE_FORMAT ".%" G_GSIZE_FORMAT ": ", start->lines, start->line_chars);
        }

      if (element && attribute)
        g_print ("(%s / %s) ", element, attribute);
      else if (element)
        g_print ("(%s) ", element);
    }

  g_print ("%s\n", error->message);
}

static SitSvg *
load_animation_file (const char     *filename,
                     SitSvgFeatures  features)
{
  char *contents;
  size_t length;
  GBytes *bytes;
  GError *error = NULL;
  SitSvg *svg;

  if (!g_file_get_contents (filename, &contents, &length, &error))
    {
      g_printerr ("%s\n", error->message);
      exit (1);
    }

  bytes = g_bytes_new_take (contents, length);

  svg = sit_svg_new ();
  sit_svg_set_features (svg, features);
  g_signal_connect (svg, "error", G_CALLBACK (error_cb), NULL);
  sit_svg_load_from_bytes (svg, bytes);

  g_bytes_unref (bytes);

  return svg;
}

static void
show_files (char           **filenames,
            gboolean         decorated,
            int              size,
            SitSvgFeatures   features)
{
  SitWidget *sw;
  SitWidget *window;
  gboolean done = FALSE;
  GString *title;
  SitWidget *box;

  window = sit_window_new ();
  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);

  sit_widget_realize (window);

  title = g_string_new ("");
  for (int i = 0; i < g_strv_length (filenames); i++)
    {
      char *name = g_path_get_basename (filenames[i]);

      if (title->len > 0)
        g_string_append (title, " / ");
      g_string_append (title, name);

      g_free (name);
    }

  sit_window_set_decorated (SIT_WINDOW (window), decorated);
  sit_window_set_resizable (SIT_WINDOW (window), decorated);

  sit_window_set_title (SIT_WINDOW (window), title->str);
  g_string_free (title, TRUE);

  sw = sit_scrolled_window_new ();
  sit_scrolled_window_set_propagate_natural_width (SIT_SCROLLED_WINDOW (sw), TRUE);
  sit_scrolled_window_set_propagate_natural_height (SIT_SCROLLED_WINDOW (sw), TRUE);

  sit_window_set_child (SIT_WINDOW (window), sw);

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);

  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), box);

  for (int i = 0; i < g_strv_length (filenames); i++)
    {
      SitSvg *svg;
      SitWidget *picture;
      SitEventController *click;
      SitEventController *shortcuts;
      SitShortcutTrigger *trigger;
      SitShortcutAction *action;

      svg = load_animation_file (filenames[i], features);

      sit_svg_set_frame_clock (svg, sit_widget_get_frame_clock (window));

      sit_svg_play (svg);

      if (size == 0)
        {
          picture = sit_picture_new_for_paintable (GDK_PAINTABLE (svg));
          sit_picture_set_can_shrink (SIT_PICTURE (picture), FALSE);
          sit_picture_set_content_fit (SIT_PICTURE (picture), SIT_CONTENT_FIT_CONTAIN);
          sit_widget_set_hexpand (picture, TRUE);
          sit_widget_set_vexpand (picture, TRUE);
        }
      else
        {
          picture = sit_image_new_from_paintable (GDK_PAINTABLE (svg));
          sit_image_set_pixel_size (SIT_IMAGE (picture), size);
        }

      g_object_set_data_full (G_OBJECT (picture), "filename", g_strdup (filenames[i]), g_free);

      click = SIT_EVENT_CONTROLLER (sit_gesture_click_new ());
      sit_gesture_single_set_button (SIT_GESTURE_SINGLE (click), 0);
      g_signal_connect (click, "pressed", G_CALLBACK (clicked), svg);
      sit_widget_add_controller (picture, click);

      shortcuts = sit_shortcut_controller_new ();
      sit_shortcut_controller_set_scope (SIT_SHORTCUT_CONTROLLER (shortcuts), SIT_SHORTCUT_SCOPE_GLOBAL);

      trigger = sit_alternative_trigger_new (
                  sit_keyval_trigger_new (GDK_KEY_AudioPlay, 0),
                  sit_keyval_trigger_new (GDK_KEY_P, GDK_CONTROL_MASK));
      action = sit_callback_action_new (toggle_playing, NULL, NULL);
      sit_shortcut_controller_add_shortcut (SIT_SHORTCUT_CONTROLLER (shortcuts), sit_shortcut_new (trigger, action));
      trigger = sit_alternative_trigger_new (
                  sit_keyval_trigger_new (GDK_KEY_AudioRewind, 0),
                  sit_keyval_trigger_new (GDK_KEY_R, GDK_CONTROL_MASK));
      action = sit_callback_action_new (restart, NULL, NULL);
      sit_shortcut_controller_add_shortcut (SIT_SHORTCUT_CONTROLLER (shortcuts), sit_shortcut_new (trigger, action));
      sit_widget_add_controller (picture, shortcuts);

      if (i > 0)
        sit_box_append (SIT_BOX (box), sit_separator_new (SIT_ORIENTATION_VERTICAL));
      sit_box_append (SIT_BOX (box), picture);

      update_tooltip (picture, sit_svg_get_state (svg));

      g_object_unref (svg);
    }

  sit_window_present (SIT_WINDOW (window));

  while (!done)
    g_main_context_iteration (NULL, TRUE);
}

void
do_play (int          *argc,
         const char ***argv)
{
  GOptionContext *context;
  char **filenames = NULL;
  gboolean decorated = TRUE;
  int size = 0;
  gboolean allow_animations = TRUE;
  gboolean allow_system = TRUE;
  gboolean allow_external = TRUE;
  gboolean allow_extensions = TRUE;
  const GOptionEntry entries[] = {
    { "undecorated", 0, G_OPTION_FLAG_REVERSE, G_OPTION_ARG_NONE, &decorated, N_("Don't add a titlebar"), NULL },
    { "size", 0, 0, G_OPTION_ARG_INT, &size, N_("SIZE") },
    { "no-animations", 0, G_OPTION_FLAG_REVERSE, G_OPTION_ARG_NONE, &allow_animations, N_("Don't run animations"), NULL },
    { "no-system-resources", 0, G_OPTION_FLAG_REVERSE, G_OPTION_ARG_NONE, &allow_system, N_("Don't use system resources"), NULL },
    { "no-external-resources", 0, G_OPTION_FLAG_REVERSE, G_OPTION_ARG_NONE, &allow_external, N_("Don't load external resources"), NULL },
    { "no-extensions", 0, G_OPTION_FLAG_REVERSE, G_OPTION_ARG_NONE, &allow_extensions, N_("Don't allow gpa extensions"), NULL },
    { G_OPTION_REMAINING, 0, 0, G_OPTION_ARG_FILENAME_ARRAY, &filenames, NULL, N_("FILE…") },
    { NULL, }
  };
  GError *error = NULL;
  SitSvgFeatures features;

  g_set_prgname ("gtk4-image-tool play");
  context = g_option_context_new (NULL);
  g_option_context_set_translation_domain (context, GETTEXT_PACKAGE);
  g_option_context_add_main_entries (context, entries, NULL);
  g_option_context_set_summary (context, _("Show one or more animations."));

  if (!g_option_context_parse (context, argc, (char ***)argv, &error))
    {
      g_printerr ("%s\n", error->message);
      g_error_free (error);
      exit (1);
    }

  g_option_context_free (context);

  if (filenames == NULL)
    {
      g_printerr (_("No animation file specified\n"));
      exit (1);
    }

  features = (allow_animations ? SIT_SVG_ANIMATIONS : 0) |
             (allow_system ? SIT_SVG_SYSTEM_RESOURCES : 0) |
             (allow_external ? SIT_SVG_EXTERNAL_RESOURCES : 0) |
             (allow_extensions ? SIT_SVG_EXTENSIONS : 0);

  show_files (filenames, decorated, size, features);

  g_strfreev (filenames);
}
