#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static void
start_resize (SitGestureClick *gesture,
              int n_press,
              double x,
              double y,
              gpointer   data)
{
  SitWidget *widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (gesture));
  GdkSurfaceEdge edge = GPOINTER_TO_INT (data);
  GdkSurface *surface;
  GdkEvent *event;
  guint button;
  guint32 timestamp;

  sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_CLAIMED);

  surface = sit_native_get_surface (sit_widget_get_native (widget));
  event = sit_event_controller_get_current_event (SIT_EVENT_CONTROLLER (gesture));
  if (gdk_event_get_event_type (event) == GDK_BUTTON_PRESS)
    button = gdk_button_event_get_button (event);
  else
    button = 0;
  timestamp = gdk_event_get_time (event);

  sit_widget_translate_coordinates (widget, SIT_WIDGET (sit_widget_get_root (widget)),
                                    x, y, &x, &y);
  gdk_toplevel_begin_resize (GDK_TOPLEVEL (surface), edge, gdk_event_get_device (event), button, x, y, timestamp);

  sit_event_controller_reset (SIT_EVENT_CONTROLLER (gesture));
}

static SitWidget *
resize_button (GdkSurfaceEdge edge)
{
  SitWidget *button;
  SitGesture *gesture;

  button = sit_image_new_from_icon_name ("view-fullscreen-symbolic");
  sit_widget_set_hexpand (button, TRUE);
  sit_widget_set_vexpand (button, TRUE);
  gesture = sit_gesture_click_new ();
  g_signal_connect (gesture, "pressed", G_CALLBACK (start_resize), GINT_TO_POINTER (edge));
  sit_widget_add_controller (button, SIT_EVENT_CONTROLLER (gesture));

  return button;
}

static void
start_move (SitGestureClick *gesture,
            int n_press,
            double x,
            double y,
            gpointer   data)
{
  SitWidget *widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (gesture));
  GdkSurface *surface;
  GdkEvent *event;
  guint button;
  guint32 timestamp;

  sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_CLAIMED);

  surface = sit_native_get_surface (sit_widget_get_native (widget));
  event = sit_event_controller_get_current_event (SIT_EVENT_CONTROLLER (gesture));
  if (gdk_event_get_event_type (event) == GDK_BUTTON_PRESS)
    button = gdk_button_event_get_button (event);
  else
    button = 0;
  timestamp = gdk_event_get_time (event);

  sit_widget_translate_coordinates (widget, SIT_WIDGET (sit_widget_get_root (widget)),
                                    x, y, &x, &y);
  gdk_toplevel_begin_move (GDK_TOPLEVEL (surface), gdk_event_get_device (event), button, x, y, timestamp);
  sit_event_controller_reset (SIT_EVENT_CONTROLLER (gesture));
}

static SitWidget *
move_button (void)
{
  SitWidget *button;
  SitGesture *gesture;

  button = sit_image_new_from_icon_name ("view-grid-symbolic");
  sit_widget_set_hexpand (button, TRUE);
  sit_widget_set_vexpand (button, TRUE);
  gesture = sit_gesture_click_new ();
  g_signal_connect (gesture, "pressed", G_CALLBACK (start_move), NULL);
  sit_widget_add_controller (button, SIT_EVENT_CONTROLLER (gesture));

  return button;
}

int
main (int argc, char *argv[])
{
  SitWidget *window;
  SitWidget *grid;

  sit_init ();

  window = sit_window_new ();
  sit_window_set_titlebar (SIT_WINDOW (window), sit_header_bar_new ());

  grid = sit_grid_new ();
  sit_window_set_child (SIT_WINDOW (window), grid);

  sit_grid_attach (SIT_GRID (grid),
                   resize_button (GDK_SURFACE_EDGE_NORTH_WEST), 
                   0, 0, 1, 1);
  sit_grid_attach (SIT_GRID (grid),
                   resize_button (GDK_SURFACE_EDGE_NORTH), 
                   1, 0, 1, 1);
  sit_grid_attach (SIT_GRID (grid),
                   resize_button (GDK_SURFACE_EDGE_NORTH_EAST), 
                   2, 0, 1, 1);
  sit_grid_attach (SIT_GRID (grid),
                   resize_button (GDK_SURFACE_EDGE_WEST), 
                   0, 1, 1, 1);
  sit_grid_attach (SIT_GRID (grid),
                   move_button (),
                   1, 1, 1, 1);
  sit_grid_attach (SIT_GRID (grid),
                   resize_button (GDK_SURFACE_EDGE_EAST), 
                   2, 1, 1, 1);
  sit_grid_attach (SIT_GRID (grid),
                   resize_button (GDK_SURFACE_EDGE_SOUTH_WEST), 
                   0, 2, 1, 1);
  sit_grid_attach (SIT_GRID (grid),
                   resize_button (GDK_SURFACE_EDGE_SOUTH), 
                   1, 2, 1, 1);
  sit_grid_attach (SIT_GRID (grid),
                   resize_button (GDK_SURFACE_EDGE_SOUTH_EAST), 
                   2, 2, 1, 1);

  sit_window_present (SIT_WINDOW (window));

  while (TRUE)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
