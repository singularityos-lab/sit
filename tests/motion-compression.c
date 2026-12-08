#include <sit/sit.h>
#include <math.h>

SitAdjustment *adjustment;
int cursor_x, cursor_y;

static void
motion_cb (SitEventControllerMotion *motion,
           double                    x,
           double                    y,
           SitWidget                *widget)
{
  float processing_ms = sit_adjustment_get_value (adjustment);
  g_usleep (processing_ms * 1000);

  cursor_x = x;
  cursor_y = y;
  sit_widget_queue_draw (widget);
}

static void
on_draw (SitDrawingArea *da,
         cairo_t        *cr,
         int             width,
         int             height,
         gpointer        data)
{
  cairo_set_source_rgb (cr, 1, 1, 1);
  cairo_paint (cr);

  cairo_set_source_rgb (cr, 0, 0.5, 0.5);

  cairo_arc (cr, cursor_x, cursor_y, 10, 0, 2 * M_PI);
  cairo_stroke (cr);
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
  SitWidget *window;
  SitWidget *vbox;
  SitWidget *label;
  SitWidget *scale;
  SitWidget *da;
  SitEventController *controller;
  gboolean done = FALSE;

  sit_init ();

  window = sit_window_new ();
  sit_window_set_default_size (SIT_WINDOW (window), 300, 300);

  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_window_set_child (SIT_WINDOW (window), vbox);

  da = sit_drawing_area_new ();
  sit_drawing_area_set_draw_func (SIT_DRAWING_AREA (da), on_draw, NULL, NULL);
  sit_widget_set_vexpand (da, TRUE);
  sit_box_append (SIT_BOX (vbox), da);

  label = sit_label_new ("Event processing time (ms):");
  sit_widget_set_halign (label, SIT_ALIGN_CENTER);
  sit_box_append (SIT_BOX (vbox), label);

  adjustment = sit_adjustment_new (20, 0, 200, 1, 10, 0);
  scale = sit_scale_new (SIT_ORIENTATION_HORIZONTAL, adjustment);
  sit_box_append (SIT_BOX (vbox), scale);

  controller = sit_event_controller_motion_new ();
  g_signal_connect (controller, "motion",
                    G_CALLBACK (motion_cb), da);
  sit_widget_add_controller (da, controller);

  g_signal_connect (window, "destroy",
                    G_CALLBACK (quit_cb), &done);

  sit_window_present (SIT_WINDOW (window));
  while (!done)
    g_main_context_iteration (NULL, TRUE); 

  return 0;
}
