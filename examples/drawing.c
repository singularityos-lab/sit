#include <sit/sit.h>

/* Surface to store current scribbles */
static cairo_surface_t *surface = NULL;

static void
clear_surface (void)
{
  cairo_t *cr;

  cr = cairo_create (surface);

  cairo_set_source_rgb (cr, 1, 1, 1);
  cairo_paint (cr);

  cairo_destroy (cr);
}

/* Create a new surface of the appropriate size to store our scribbles */
static void
resize_cb (SitWidget *widget,
           int        width,
           int        height,
           gpointer   data)
{
  if (surface)
    {
      cairo_surface_destroy (surface);
      surface = NULL;
    }

  if (sit_native_get_surface (sit_widget_get_native (widget)))
    {
      surface = cairo_image_surface_create (CAIRO_FORMAT_ARGB32,
                                            sit_widget_get_width (widget),
                                            sit_widget_get_height (widget));

      /* Initialize the surface to white */
      clear_surface ();
    }
}

/* Redraw the screen from the surface. Note that the draw
 * callback receives a ready-to-be-used cairo_t that is already
 * clipped to only draw the exposed areas of the widget
 */
static void
draw_cb (SitDrawingArea *drawing_area,
         cairo_t        *cr,
         int             width,
         int             height,
         gpointer        data)
{
  cairo_set_source_surface (cr, surface, 0, 0);
  cairo_paint (cr);
}

/* Draw a rectangle on the surface at the given position */
static void
draw_brush (SitWidget *widget,
            double     x,
            double     y)
{
  cairo_t *cr;

  /* Paint to the surface, where we store our state */
  cr = cairo_create (surface);

  cairo_rectangle (cr, x - 3, y - 3, 6, 6);
  cairo_fill (cr);

  cairo_destroy (cr);

  /* Now invalidate the drawing area. */
  sit_widget_queue_draw (widget);
}

static double start_x;
static double start_y;

static void
drag_begin (SitGestureDrag *gesture,
            double          x,
            double          y,
            SitWidget      *area)
{
  start_x = x;
  start_y = y;

  draw_brush (area, x, y);
}

static void
drag_update (SitGestureDrag *gesture,
             double          x,
             double          y,
             SitWidget      *area)
{
  draw_brush (area, start_x + x, start_y + y);
}

static void
drag_end (SitGestureDrag *gesture,
          double          x,
          double          y,
          SitWidget      *area)
{
  draw_brush (area, start_x + x, start_y + y);
}

static void
pressed (SitGestureClick *gesture,
         int              n_press,
         double           x,
         double           y,
         SitWidget       *area)
{
  clear_surface ();
  sit_widget_queue_draw (area);
}

static void
close_window (void)
{
  if (surface)
    cairo_surface_destroy (surface);
}

static void
activate (SitApplication *app,
          gpointer        user_data)
{
  SitWidget *window;
  SitWidget *drawing_area;
  SitGesture *drag;
  SitGesture *press;

  window = sit_application_window_new (app);
  sit_window_set_title (SIT_WINDOW (window), "Drawing Area");

  g_signal_connect (window, "destroy", G_CALLBACK (close_window), NULL);

  drawing_area = sit_drawing_area_new ();
  /* set a minimum size */
  sit_widget_set_size_request (drawing_area, 100, 100);

  sit_window_set_child (SIT_WINDOW (window), drawing_area);

  sit_drawing_area_set_draw_func (SIT_DRAWING_AREA (drawing_area), draw_cb, NULL, NULL);

  g_signal_connect_after (drawing_area, "resize", G_CALLBACK (resize_cb), NULL);

  drag = sit_gesture_drag_new ();
  sit_gesture_single_set_button (SIT_GESTURE_SINGLE (drag), SIT_BUTTON_PRIMARY);
  sit_widget_add_controller (drawing_area, SIT_EVENT_CONTROLLER (drag));
  g_signal_connect (drag, "drag-begin", G_CALLBACK (drag_begin), drawing_area);
  g_signal_connect (drag, "drag-update", G_CALLBACK (drag_update), drawing_area);
  g_signal_connect (drag, "drag-end", G_CALLBACK (drag_end), drawing_area);

  press = sit_gesture_click_new ();
  sit_gesture_single_set_button (SIT_GESTURE_SINGLE (press), SIT_BUTTON_SECONDARY);
  sit_widget_add_controller (drawing_area, SIT_EVENT_CONTROLLER (press));

  g_signal_connect (press, "pressed", G_CALLBACK (pressed), drawing_area);

  sit_window_present (SIT_WINDOW (window));
}

int
main (int    argc,
      char **argv)
{
  SitApplication *app;
  int status;

  app = sit_application_new ("org.sinty.sit.example", G_APPLICATION_DEFAULT_FLAGS);
  g_signal_connect (app, "activate", G_CALLBACK (activate), NULL);
  status = g_application_run (G_APPLICATION (app), argc, argv);
  g_object_unref (app);

  return status;
}
