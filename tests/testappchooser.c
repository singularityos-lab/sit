/* testappchooser.c
 * Copyright (C) 2010 Red Hat, Inc.
 * Authors: Cosimo Cecchi
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include "config.h"

#include <stdlib.h>
#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static SitWidget *toplevel;
static GFile *file;
static SitWidget *grid, *file_l, *open;
static SitWidget *radio_file, *radio_content, *dialog;
static SitWidget *app_chooser_widget;
static SitWidget *def, *recommended, *fallback, *other, *all;

static void
dialog_response (SitDialog *d,
                 int        response_id,
                 gpointer   user_data)
{
  GAppInfo *app_info;
  const char *name;

  g_print ("Response: %d\n", response_id);

  if (response_id == SIT_RESPONSE_OK)
    {
      app_info = sit_app_chooser_get_app_info (SIT_APP_CHOOSER (d));
      if (app_info)
        {
          name = g_app_info_get_name (app_info);
          g_print ("Application selected: %s\n", name);
          g_object_unref (app_info);
        }
      else
        g_print ("No application selected\n");
    }

  sit_window_destroy (SIT_WINDOW (d));
  dialog = NULL;
}

static void
bind_props (void)
{
  g_object_bind_property (def, "active",
                          app_chooser_widget, "show-default",
                          G_BINDING_SYNC_CREATE);
  g_object_bind_property (recommended, "active",
                          app_chooser_widget, "show-recommended",
                          G_BINDING_SYNC_CREATE);
  g_object_bind_property (fallback, "active",
                          app_chooser_widget, "show-fallback",
                          G_BINDING_SYNC_CREATE);
  g_object_bind_property (other, "active",
                          app_chooser_widget, "show-other",
                          G_BINDING_SYNC_CREATE);
  g_object_bind_property (all, "active",
                          app_chooser_widget, "show-all",
                          G_BINDING_SYNC_CREATE);
}

static void
prepare_dialog (void)
{
  gboolean use_file = FALSE;
  char *content_type = NULL;

  if (sit_check_button_get_active (SIT_CHECK_BUTTON (radio_file)))
    use_file = TRUE;
  else if (sit_check_button_get_active (SIT_CHECK_BUTTON (radio_content)))
    use_file = FALSE;

  if (use_file)
    {
      dialog = sit_app_chooser_dialog_new (SIT_WINDOW (toplevel), 0, file);
    }
  else
    {
      GFileInfo *info;

      info = g_file_query_info (file,
                                G_FILE_ATTRIBUTE_STANDARD_CONTENT_TYPE,
                                0, NULL, NULL);
      content_type = g_strdup (g_file_info_get_content_type (info));

      g_object_unref (info);

      dialog = sit_app_chooser_dialog_new_for_content_type (SIT_WINDOW (toplevel),
                                                            0, content_type);
    }

  sit_app_chooser_dialog_set_heading (SIT_APP_CHOOSER_DIALOG (dialog), "Select one already, you <i>fool</i>");

  g_signal_connect (dialog, "response",
                    G_CALLBACK (dialog_response), NULL);

  g_free (content_type);

  app_chooser_widget = sit_app_chooser_dialog_get_widget (SIT_APP_CHOOSER_DIALOG (dialog));
  bind_props ();
}

static void
display_dialog (void)
{
  if (dialog == NULL)
    prepare_dialog ();

  sit_window_present (SIT_WINDOW (dialog));
}

static void
on_open_response (SitWidget *file_chooser,
                  int        response)
{
  if (response == SIT_RESPONSE_ACCEPT)
    {
      char *path;

      file = sit_file_chooser_get_file (SIT_FILE_CHOOSER (file_chooser));
      path = g_file_get_path (file);

      sit_button_set_label (SIT_BUTTON (file_l), path);

      g_free (path);
    }

  sit_window_destroy (SIT_WINDOW (file_chooser));

  sit_widget_set_sensitive (open, TRUE);
}

static void
button_clicked (SitButton *b,
                gpointer   user_data)
{
  SitWidget *w;

  w = sit_file_chooser_dialog_new ("Select file",
                                   SIT_WINDOW (toplevel),
                                   SIT_FILE_CHOOSER_ACTION_OPEN,
                                   "_Cancel", SIT_RESPONSE_CANCEL,
                                   "_Open", SIT_RESPONSE_ACCEPT,
                                   NULL);

  sit_window_set_modal (SIT_WINDOW (w), TRUE);

  g_signal_connect (w, "response",
                    G_CALLBACK (on_open_response),
                    NULL);

  sit_window_present (SIT_WINDOW (w));
}

static void
quit_cb (SitWidget *widget,
         gpointer   data)
{
  gboolean *done = data;

  *done = TRUE;

  g_main_context_wakeup (NULL);
}

int
main (int argc, char **argv)
{
  SitWidget *w1;
  char *path;
  gboolean done = FALSE;

  sit_init ();

  toplevel = sit_window_new ();
  grid = sit_grid_new ();

  w1 = sit_label_new ("File:");
  sit_widget_set_halign (w1, SIT_ALIGN_START);
  sit_grid_attach (SIT_GRID (grid),
                   w1, 0, 0, 1, 1);

  file_l = sit_button_new ();
  path = g_build_filename (SIT_SRCDIR, "apple-red.png", NULL);
  file = g_file_new_for_path (path);
  sit_button_set_label (SIT_BUTTON (file_l), path);
  g_free (path);

  sit_widget_set_halign (file_l, SIT_ALIGN_START);
  sit_grid_attach_next_to (SIT_GRID (grid), file_l,
                           w1, SIT_POS_RIGHT, 3, 1);
  g_signal_connect (file_l, "clicked",
                    G_CALLBACK (button_clicked), NULL);

  radio_file = sit_check_button_new_with_label ("Use GFile");
  radio_content = sit_check_button_new_with_label ("Use content type");
  sit_check_button_set_group (SIT_CHECK_BUTTON (radio_content), SIT_CHECK_BUTTON (radio_file));
  sit_check_button_set_active (SIT_CHECK_BUTTON (radio_file), TRUE);

  sit_grid_attach (SIT_GRID (grid), radio_file,
                   0, 1, 1, 1);
  sit_grid_attach_next_to (SIT_GRID (grid), radio_content,
                           radio_file, SIT_POS_BOTTOM, 1, 1);

  open = sit_button_new_with_label ("Trigger App Chooser dialog");
  sit_grid_attach_next_to (SIT_GRID (grid), open,
                           radio_content, SIT_POS_BOTTOM, 1, 1);

  recommended = sit_check_button_new_with_label ("Show recommended");
  sit_grid_attach_next_to (SIT_GRID (grid), recommended,
                           open, SIT_POS_BOTTOM, 1, 1);
  g_object_set (recommended, "active", TRUE, NULL);

  fallback = sit_check_button_new_with_label ("Show fallback");
  sit_grid_attach_next_to (SIT_GRID (grid), fallback,
                           recommended, SIT_POS_RIGHT, 1, 1);

  other = sit_check_button_new_with_label ("Show other");
  sit_grid_attach_next_to (SIT_GRID (grid), other,
                           fallback, SIT_POS_RIGHT, 1, 1);

  all = sit_check_button_new_with_label ("Show all");
  sit_grid_attach_next_to (SIT_GRID (grid), all,
                           other, SIT_POS_RIGHT, 1, 1);

  def = sit_check_button_new_with_label ("Show default");
  sit_grid_attach_next_to (SIT_GRID (grid), def,
                           all, SIT_POS_RIGHT, 1, 1);

  g_object_set (recommended, "active", TRUE, NULL);
  prepare_dialog ();
  g_signal_connect (open, "clicked",
                    G_CALLBACK (display_dialog), NULL);

  sit_window_set_child (SIT_WINDOW (toplevel), grid);

  sit_window_present (SIT_WINDOW (toplevel));
  g_signal_connect (toplevel, "destroy", G_CALLBACK (quit_cb), &done);

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return EXIT_SUCCESS;
}
