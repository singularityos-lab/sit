/* OpenGL/Gears
 *
 * This is a classic OpenGL demo, running in a SitGLArea.
 */


#include <stdlib.h>
#include <sit/sit.h>

#include "sitgears.h"

/************************************************************************
 *                 DEMO CODE                                            *
 ************************************************************************/

static void
on_axis_value_change (SitAdjustment *adjustment,
                      gpointer       data)
{
  SitGears *gears = SIT_GEARS (data);
  int axis = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (adjustment), "axis"));

  sit_gears_set_axis (gears, axis, sit_adjustment_get_value (adjustment));
}


static SitWidget *
create_axis_slider (SitGears *gears,
                    int axis)
{
  SitWidget *box, *label, *slider;
  SitAdjustment *adj;
  const char *text;

  box = sit_box_new (SIT_ORIENTATION_VERTICAL, FALSE);

  switch (axis)
    {
    case SIT_GEARS_X_AXIS:
      text = "X";
      break;

    case SIT_GEARS_Y_AXIS:
      text = "Y";
      break;

    case SIT_GEARS_Z_AXIS:
      text = "Z";
      break;

    default:
      g_assert_not_reached ();
    }

  label = sit_label_new (text);
  sit_box_append (SIT_BOX (box), label);

  adj = sit_adjustment_new (sit_gears_get_axis (gears, axis), 0.0, 360.0, 1.0, 12.0, 0.0);
  g_object_set_data (G_OBJECT (adj), "axis", GINT_TO_POINTER (axis));
  g_signal_connect (adj, "value-changed",
                    G_CALLBACK (on_axis_value_change),
                    gears);
  slider = sit_scale_new (SIT_ORIENTATION_VERTICAL, adj);
  sit_scale_set_draw_value (SIT_SCALE (slider), FALSE);
  sit_box_append (SIT_BOX (box), slider);
  sit_widget_set_vexpand (slider, TRUE);

  return box;
}

SitWidget *
do_gears (SitWidget *do_widget)
{
  static SitWidget *window = NULL;
  SitWidget *box, *hbox, *fps_label, *gears, *overlay, *frame;
  int i;

  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_title (SIT_WINDOW (window), "Gears");
      sit_window_set_resizable (SIT_WINDOW (window), TRUE);
      sit_window_set_default_size (SIT_WINDOW (window), 640, 640);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      overlay = sit_overlay_new ();
      sit_widget_set_margin_start (overlay, 12);
      sit_widget_set_margin_end (overlay, 12);
      sit_widget_set_margin_top (overlay, 12);
      sit_widget_set_margin_bottom (overlay, 12);

      sit_window_set_child (SIT_WINDOW (window), overlay);

      frame = sit_frame_new (NULL);
      sit_widget_set_halign (frame, SIT_ALIGN_START);
      sit_widget_set_valign (frame, SIT_ALIGN_START);
      sit_widget_add_css_class (frame, "app-notification");
      sit_overlay_add_overlay (SIT_OVERLAY (overlay), frame);

      fps_label = sit_label_new ("");
      sit_widget_set_halign (fps_label, SIT_ALIGN_START);
      sit_frame_set_child (SIT_FRAME (frame), fps_label);

      box = sit_box_new (SIT_ORIENTATION_VERTICAL, FALSE);
      sit_box_set_spacing (SIT_BOX (box), 6);
      sit_overlay_set_child (SIT_OVERLAY (overlay), box);

      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, FALSE);
      sit_box_set_spacing (SIT_BOX (box), 6);
      sit_box_append (SIT_BOX (box), hbox);

      gears = sit_gears_new ();
      sit_widget_set_hexpand (gears, TRUE);
      sit_widget_set_vexpand (gears, TRUE);
      sit_box_append (SIT_BOX (hbox), gears);

      for (i = 0; i < SIT_GEARS_N_AXIS; i++)
        sit_box_append (SIT_BOX (hbox), create_axis_slider (SIT_GEARS (gears), i));

      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, FALSE);
      sit_box_set_spacing (SIT_BOX (hbox), 6);
      sit_box_append (SIT_BOX (box), hbox);

      sit_gears_set_fps_label (SIT_GEARS (gears), SIT_LABEL (fps_label));
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
