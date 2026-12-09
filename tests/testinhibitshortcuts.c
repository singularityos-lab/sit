/* testinhibitshortcuts.c

   Copyright (C) 2017 Red Hat
   Author: Olivier Fourdan <ofourdan@redhat.com>

   This library is free software; you can redistribute it and/or
   modify it under the terms of the GNU Library General Public License as
   published by the Free Software Foundation; either version 2 of the
   License, or (at your option) any later version.

   This library is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
   Library General Public License for more details.

   You should have received a copy of the GNU Library General Public
   License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include <sit/sit.h>

static void
on_shortcuts_inhibit_change (SitSurface *surface, GParamSpec *pspec, gpointer data)
{
  SitWidget *button = SIT_WIDGET (data);
  gboolean button_active;
  gboolean shortcuts_inhibited;

  g_object_get (SIT_TOPLEVEL (surface), "shortcuts-inhibited", &shortcuts_inhibited, NULL);

  sit_check_button_set_inconsistent (SIT_CHECK_BUTTON (button), FALSE);

  button_active = sit_check_button_get_active (SIT_CHECK_BUTTON (button));

  if (button_active != shortcuts_inhibited)
    sit_check_button_set_active (SIT_CHECK_BUTTON (button), shortcuts_inhibited);
}

static void
on_button_toggle (SitWidget *button, gpointer data)
{
  SitSurface *surface = SIT_SURFACE (data);

  if (!sit_check_button_get_active (SIT_CHECK_BUTTON (button)))
    {
      sit_toplevel_restore_system_shortcuts (SIT_TOPLEVEL (surface));
      return;
    }

  sit_check_button_set_inconsistent (SIT_CHECK_BUTTON (button), TRUE);
  sit_toplevel_inhibit_system_shortcuts (SIT_TOPLEVEL (surface), NULL);
}

static void
quit_cb (SitWidget *widget,
         gpointer   user_data)
{
  gboolean *done = user_data;

  *done = TRUE;

  g_main_context_wakeup (NULL);
}

int
main (int argc, char *argv[])
{
  SitSurface *surface;
  SitWidget *window;
  SitWidget *button;
  SitWidget *vbox;
  SitWidget *text_view;
  gboolean done = FALSE;

  sit_init ();

  window = sit_window_new ();
  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);
  sit_widget_realize (window);
  surface = sit_native_get_surface (sit_widget_get_native (window));

  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 2);
  sit_window_set_child (SIT_WINDOW (window), vbox);

  text_view = sit_text_view_new ();
  sit_widget_set_hexpand (text_view, TRUE);
  sit_widget_set_vexpand (text_view, TRUE);
  sit_box_append (SIT_BOX (vbox), text_view);

  button = sit_check_button_new_with_label ("Inhibit system keyboard shortcuts");

  sit_box_append (SIT_BOX (vbox), button);
  g_signal_connect (G_OBJECT (button), "toggled",
                    G_CALLBACK (on_button_toggle), surface);

  g_signal_connect (G_OBJECT (surface), "notify::shortcuts-inhibited",
                    G_CALLBACK (on_shortcuts_inhibit_change), button);

  sit_window_present (SIT_WINDOW (window));

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
