/* Masking
 *
 * Demonstrates mask nodes.
 *
 * This demo uses a text node as mask for
 * an animated linear gradient.
 */

#include <sit/sit.h>
#include "demo4widget.h"


SitWidget *
do_mask (SitWidget *do_widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitWidget *box;
      SitWidget *demo;
      SitWidget *scale;

      window = sit_window_new ();
      sit_window_set_title (SIT_WINDOW (window), "Mask Nodes");
      sit_window_set_default_size (SIT_WINDOW (window), 600, 400);
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_window_set_child (SIT_WINDOW (window), box);

      demo = demo4_widget_new ();
      sit_widget_set_hexpand (demo, TRUE);
      sit_widget_set_vexpand (demo, TRUE);

      sit_box_append (SIT_BOX (box), demo);

      scale = sit_scale_new_with_range (SIT_ORIENTATION_HORIZONTAL, 0, 1, 0.1);
      sit_range_set_value (SIT_RANGE (scale), 0.5);
      g_object_bind_property (sit_range_get_adjustment (SIT_RANGE (scale)), "value", demo, "progress", 0);

      sit_box_append (SIT_BOX (box), scale);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
