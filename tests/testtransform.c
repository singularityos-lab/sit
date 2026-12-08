
/* This library is free software; you can redistribute it and/or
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
#include <sit/sit.h>

static void
hello (SitButton *button)
{
  g_print ("Hello!\n");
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
  SitWidget *window, *fixed, *button;
  SitWidget *fixed2, *frame;
  gboolean done = FALSE;
  GskTransform *transform;

  sit_init ();

  window = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (window), "hello world");
  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);

  fixed = sit_fixed_new ();
  sit_widget_set_halign (fixed, SIT_ALIGN_FILL);
  sit_widget_set_valign (fixed, SIT_ALIGN_FILL);
  sit_widget_set_hexpand (fixed, TRUE);
  sit_widget_set_vexpand (fixed, TRUE);

  button = sit_button_new ();
  sit_button_set_label (SIT_BUTTON (button), "Button");
  g_signal_connect (button, "clicked", G_CALLBACK (hello), NULL);

  sit_fixed_put (SIT_FIXED (fixed), button, 0, 0);

  transform = NULL;
  transform = gsk_transform_translate_3d (transform, &GRAPHENE_POINT3D_INIT (0, 0, 50));
  transform = gsk_transform_perspective (transform, 170);
  transform = gsk_transform_translate_3d (transform, &GRAPHENE_POINT3D_INIT (50, 0, 50));
  transform = gsk_transform_rotate (transform, 20);
  transform = gsk_transform_rotate_3d (transform, 20, graphene_vec3_y_axis ());
  sit_fixed_set_child_transform (SIT_FIXED (fixed), button, transform);

  frame = sit_frame_new ("Frame");
  sit_widget_add_css_class (frame, "view");
  sit_frame_set_child (SIT_FRAME (frame), fixed);

  fixed2 = sit_fixed_new ();

  sit_fixed_put (SIT_FIXED (fixed2), frame, 0, 0);

  transform = NULL;
  transform = gsk_transform_translate_3d (transform, &GRAPHENE_POINT3D_INIT (0, 0, 50));
  transform = gsk_transform_perspective (transform, 170);
  transform = gsk_transform_translate_3d (transform, &GRAPHENE_POINT3D_INIT (50, 0, 50));
  transform = gsk_transform_rotate (transform, 20);
  transform = gsk_transform_rotate_3d (transform, 20, graphene_vec3_y_axis ());
  sit_fixed_set_child_transform (SIT_FIXED (fixed2), frame, transform);

  sit_window_set_child (SIT_WINDOW (window), fixed2);

  sit_window_present (SIT_WINDOW (window));

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
