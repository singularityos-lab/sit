/* simple.c
 * Copyright (C) 1997  Red Hat, Inc
 * Author: Elliot Lee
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
#include <string.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static char *
get_content (void)
{
  GString *s;
  int i;

  s = g_string_new ("");
  for (i = 1; i <= 150; i++)
    g_string_append_printf (s, "Line %d\n", i);

  return g_string_free (s, FALSE);
}

static void
mode_changed (SitComboBox *combo, SitScrolledWindow *sw)
{
  int active = sit_combo_box_get_active (combo);

  sit_scrolled_window_set_overlay_scrolling (sw, active == 1);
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
main (int argc, char *argv[])
{
  SitWidget *window;
  char *content;
  SitWidget *box;
  SitWidget *sw;
  SitWidget *tv;
  SitWidget *sb2;
  SitWidget *combo;
  SitAdjustment *adj;
  gboolean done = FALSE;

  sit_init ();

  window = sit_window_new ();
  sit_window_set_default_size (SIT_WINDOW (window), 640, 480);
  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 20);
  sit_window_set_child (SIT_WINDOW (window), box);

  sw = sit_scrolled_window_new ();
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (sw),
                                  SIT_POLICY_NEVER,
                                  SIT_POLICY_AUTOMATIC);

  sit_widget_set_hexpand (sw, TRUE);
  sit_box_append (SIT_BOX (box), sw);

  content = get_content ();

  tv = sit_text_view_new ();
  sit_text_view_set_wrap_mode (SIT_TEXT_VIEW (tv), SIT_WRAP_WORD);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), tv);
  sit_text_buffer_set_text (sit_text_view_get_buffer (SIT_TEXT_VIEW (tv)),
                            content, -1);
  g_free (content);

  adj = sit_scrollable_get_vadjustment (SIT_SCROLLABLE (tv));

  combo = sit_combo_box_text_new ();
  sit_widget_set_valign (combo, SIT_ALIGN_START);
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "Traditional");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "Overlay");
  g_signal_connect (combo, "changed", G_CALLBACK (mode_changed), sw);
  sit_combo_box_set_active (SIT_COMBO_BOX (combo), 1);

  sit_box_append (SIT_BOX (box), combo);

  sb2 = sit_scrollbar_new (SIT_ORIENTATION_VERTICAL, adj);
  sit_box_append (SIT_BOX (box), sb2);

  sit_window_present (SIT_WINDOW (window));

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
