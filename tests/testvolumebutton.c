/* testvolumebutton.c
 * Copyright (C) 2007  Red Hat, Inc.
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

#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static void
value_changed (SitWidget *button,
               double volume,
               gpointer user_data)
{
  g_message ("volume changed to %f", volume);
}

static void
response_cb (SitDialog *dialog,
             int        arg1,
             gpointer   user_data)
{
  sit_window_destroy (SIT_WINDOW (dialog));
}

static gboolean
show_error (gpointer data)
{
  SitWindow *window = (SitWindow *) data;
  SitWidget *dialog;

  g_message ("showing error");

  dialog = sit_message_dialog_new (window,
                                   SIT_DIALOG_MODAL,
                                   SIT_MESSAGE_INFO,
                                   SIT_BUTTONS_CLOSE,
                                   "This should have unbroken the grab");
  g_signal_connect_object (G_OBJECT (dialog),
                           "response",
                           G_CALLBACK (response_cb), NULL, 0);
  sit_window_present (SIT_WINDOW (dialog));

  return G_SOURCE_REMOVE;
}

int
main (int    argc,
      char **argv)
{
  SitWidget *window;
  SitWidget *button;
  SitWidget *button2;
  SitWidget *box;
  SitWidget *vbox;

  sit_init ();

  window = sit_window_new ();
  sit_window_set_default_size (SIT_WINDOW (window), 400, 300);
  button = sit_volume_button_new ();
  button2 = sit_volume_button_new ();
  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);

  g_signal_connect (G_OBJECT (button), "value-changed",
                    G_CALLBACK (value_changed),
                    NULL);

  sit_window_set_child (SIT_WINDOW (window), vbox);
  sit_box_append (SIT_BOX (vbox), box);
  sit_box_append (SIT_BOX (box), button);
  sit_box_append (SIT_BOX (box), button2);

  sit_window_present (SIT_WINDOW (window));
  g_timeout_add (4000, (GSourceFunc) show_error, window);

  while (TRUE)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
