/* testexpand.c
 * Copyright (C) 2010 Havoc Pennington
 *
 * Author:
 *      Havoc Pennington <hp@pobox.com>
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

static void
on_toggle_hexpand (SitToggleButton *toggle,
                   void            *data)
{
  g_object_set (toggle,
                "hexpand", sit_toggle_button_get_active (toggle),
                NULL);
}

static void
on_toggle_vexpand (SitToggleButton *toggle,
                   void            *data)
{
  g_object_set (toggle,
                "vexpand", sit_toggle_button_get_active (toggle),
                NULL);
}

static void
create_box_window (void)
{
  SitWidget *window;
  SitWidget *box1, *box2, *box3;
  SitWidget *toggle;
  SitWidget *colorbox;

  window = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (window), "Boxes");

  box1 = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  box2 = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  box3 = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);

  sit_box_append (SIT_BOX (box1),
                      sit_label_new ("VBox 1 Top"));
  sit_box_append (SIT_BOX (box1),
                      box2);
  sit_box_append (SIT_BOX(box1),
                     sit_label_new ("VBox 1 Bottom"));

  sit_box_append (SIT_BOX (box2),
                      sit_label_new ("HBox 2 Left"));
  sit_box_append (SIT_BOX (box2),
                      box3);
  sit_box_append (SIT_BOX(box2),
                     sit_label_new ("HBox 2 Right"));

  sit_box_append (SIT_BOX (box3),
                      sit_label_new ("VBox 3 Top"));

  colorbox = sit_frame_new (NULL);

  toggle = sit_toggle_button_new_with_label ("H Expand");
  sit_widget_set_halign (toggle, SIT_ALIGN_CENTER);
  sit_widget_set_valign (toggle, SIT_ALIGN_CENTER);
  sit_widget_set_margin_start (toggle, 5);
  sit_widget_set_margin_end (toggle, 5);
  sit_widget_set_margin_top (toggle, 5);
  sit_widget_set_margin_bottom (toggle, 5);
  g_signal_connect (G_OBJECT (toggle), "toggled",
                    G_CALLBACK (on_toggle_hexpand), NULL);
  sit_frame_set_child (SIT_FRAME (colorbox), toggle);

  sit_box_append (SIT_BOX (box3), colorbox);

  colorbox = sit_frame_new (NULL);

  toggle = sit_toggle_button_new_with_label ("V Expand");
  sit_widget_set_halign (toggle, SIT_ALIGN_CENTER);
  sit_widget_set_valign (toggle, SIT_ALIGN_CENTER);
  sit_widget_set_margin_start (toggle, 5);
  sit_widget_set_margin_end (toggle, 5);
  sit_widget_set_margin_top (toggle, 5);
  sit_widget_set_margin_bottom (toggle, 5);
  g_signal_connect (G_OBJECT (toggle), "toggled",
                    G_CALLBACK (on_toggle_vexpand), NULL);
  sit_frame_set_child (SIT_FRAME (colorbox), toggle);
  sit_box_append (SIT_BOX (box3), colorbox);
  sit_box_append (SIT_BOX (box3),
                     sit_label_new ("VBox 3 Bottom"));

  sit_window_set_child (SIT_WINDOW (window), box1);
  sit_window_present (SIT_WINDOW (window));
}

static void
create_grid_window (void)
{
  SitWidget *window;
  SitWidget *grid;
  SitWidget *toggle;
  SitWidget *colorbox;

  window = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (window), "Grid");

  grid = sit_grid_new ();

  sit_grid_attach (SIT_GRID (grid), sit_label_new ("Top"), 1, 0, 1, 1);
  sit_grid_attach (SIT_GRID (grid), sit_label_new ("Bottom"), 1, 3, 1, 1);
  sit_grid_attach (SIT_GRID (grid), sit_label_new ("Left"), 0, 1, 1, 2);
  sit_grid_attach (SIT_GRID (grid), sit_label_new ("Right"), 2, 1, 1, 2);

  colorbox = sit_frame_new (NULL);

  toggle = sit_toggle_button_new_with_label ("H Expand");
  sit_widget_set_halign (toggle, SIT_ALIGN_CENTER);
  sit_widget_set_valign (toggle, SIT_ALIGN_CENTER);
  sit_widget_set_margin_start (toggle, 5);
  sit_widget_set_margin_end (toggle, 5);
  sit_widget_set_margin_top (toggle, 5);
  sit_widget_set_margin_bottom (toggle, 5);
  g_signal_connect (G_OBJECT (toggle), "toggled",
                    G_CALLBACK (on_toggle_hexpand), NULL);
  sit_frame_set_child (SIT_FRAME (colorbox), toggle);

  sit_grid_attach (SIT_GRID (grid), colorbox, 1, 1, 1, 1);

  colorbox = sit_frame_new (NULL);

  toggle = sit_toggle_button_new_with_label ("V Expand");
  sit_widget_set_halign (toggle, SIT_ALIGN_CENTER);
  sit_widget_set_valign (toggle, SIT_ALIGN_CENTER);
  sit_widget_set_margin_start (toggle, 5);
  sit_widget_set_margin_end (toggle, 5);
  sit_widget_set_margin_top (toggle, 5);
  sit_widget_set_margin_bottom (toggle, 5);
  g_signal_connect (G_OBJECT (toggle), "toggled",
                    G_CALLBACK (on_toggle_vexpand), NULL);
  sit_frame_set_child (SIT_FRAME (colorbox), toggle);

  sit_grid_attach (SIT_GRID (grid), colorbox, 1, 2, 1, 1); 

  sit_window_set_child (SIT_WINDOW (window), grid);
  sit_window_present (SIT_WINDOW (window));
}

int
main (int argc, char *argv[])
{
  sit_init ();

  if (g_getenv ("RTL"))
    sit_widget_set_default_direction (SIT_TEXT_DIR_RTL);

  create_box_window ();
  create_grid_window ();

  while (TRUE)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
