/* testscrolledge.c
 *
 * Copyright (C) 2014 Matthias Clasen <mclasen@redhat.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <sit/sit.h>

static guint add_rows_id = 0;

static void
populate_list (SitListBox *list)
{
  int i;
  char *text;
  SitWidget *row, *label;
  int n;
  SitWidget *child;

  for (child = sit_widget_get_first_child (SIT_WIDGET (list)), n = 0;
       child != NULL;
       child = sit_widget_get_next_sibling (child), n++) ;

  for (i = 1; i <= 50; i++)
    {
      row = sit_list_box_row_new ();
      text = g_strdup_printf ("List row %d", i + n);
      label = sit_label_new (text);
      g_free (text);

      sit_widget_set_margin_start (label, 10);
      sit_widget_set_margin_end (label, 10);
      sit_widget_set_margin_top (label, 10);
      sit_widget_set_margin_bottom (label, 10);
      sit_widget_set_halign (label, SIT_ALIGN_START);
      sit_list_box_row_set_child (SIT_LIST_BOX_ROW (row), label);
      sit_list_box_insert (SIT_LIST_BOX (list), row, -1);
    }
}

static SitWidget *popup;
static SitWidget *spinner;

static gboolean
add_rows (gpointer data)
{
  SitListBox *list = data;

  sit_widget_set_visible (popup, FALSE);
  sit_spinner_stop (SIT_SPINNER (spinner));

  populate_list (list);
  add_rows_id = 0;

  return G_SOURCE_REMOVE;
}

static void
edge_overshot (SitScrolledWindow *sw,
               SitPositionType    pos,
               SitListBox        *list)
{
  if (pos == SIT_POS_BOTTOM)
    {
      sit_spinner_start (SIT_SPINNER (spinner));
      sit_widget_set_visible (popup, TRUE);

      if (add_rows_id == 0)
        add_rows_id = g_timeout_add (2000, add_rows, list);
    }
}

static void
edge_reached (SitScrolledWindow *sw,
	      SitPositionType    pos,
	      SitListBox        *list)
{
  g_print ("Reached the edge at pos %d!\n", pos);
}

int
main (int argc, char *argv[])
{
  SitWidget *win;
  SitWidget *sw;
  SitWidget *list;
  SitWidget *overlay;
  SitWidget *label;

  sit_init ();

  win = sit_window_new ();
  sit_window_set_default_size (SIT_WINDOW (win), 600, 400);

  overlay = sit_overlay_new ();
  popup = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
  sit_widget_set_halign (popup, SIT_ALIGN_CENTER);
  sit_widget_set_valign (popup, SIT_ALIGN_END);
  sit_widget_set_margin_start (popup, 40);
  sit_widget_set_margin_end (popup, 40);
  sit_widget_set_margin_top (popup, 40);
  sit_widget_set_margin_bottom (popup, 40);
  label = sit_label_new ("Getting more rows...");
  spinner = sit_spinner_new ();
  sit_box_append (SIT_BOX (popup), label);
  sit_box_append (SIT_BOX (popup), spinner);

  sit_overlay_add_overlay (SIT_OVERLAY (overlay), popup);
  sit_widget_set_visible (popup, FALSE);

  sw = sit_scrolled_window_new ();
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (sw), SIT_POLICY_NEVER, SIT_POLICY_AUTOMATIC);
  list = sit_list_box_new ();
  sit_list_box_set_selection_mode (SIT_LIST_BOX (list), SIT_SELECTION_NONE);

  sit_window_set_child (SIT_WINDOW (win), overlay);
  sit_overlay_set_child (SIT_OVERLAY (overlay), sw);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), list);
  populate_list (SIT_LIST_BOX (list));

  g_signal_connect (sw, "edge-overshot", G_CALLBACK (edge_overshot), list);
  g_signal_connect (sw, "edge-reached", G_CALLBACK (edge_reached), list);

  sit_window_present (SIT_WINDOW (win));

  while (TRUE)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
