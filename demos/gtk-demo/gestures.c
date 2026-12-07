/* Gestures
 * #Keywords: SitGesture
 *
 * Perform gestures on touchscreens and other input devices. This
 * demo reacts to long presses and swipes from all devices, plus
 * multi-touch rotate and zoom gestures.
 */

#include <sit/sit.h>

static SitGesture *rotate = NULL;
static SitGesture *zoom = NULL;
static double swipe_x = 0;
static double swipe_y = 0;
static gboolean long_pressed = FALSE;

static gboolean
touchpad_swipe_gesture_begin (SitGesture       *gesture,
                              GdkEventSequence *sequence,
                              SitWidget        *widget)
{
  /* Disallow touchscreen events here */
  if (sequence != NULL)
    sit_gesture_set_state (gesture, SIT_EVENT_SEQUENCE_DENIED);
  return sequence == NULL;
}

static void
swipe_gesture_swept (SitGestureSwipe *gesture,
                     double           velocity_x,
                     double           velocity_y,
                     SitWidget       *widget)
{
  swipe_x = velocity_x / 10;
  swipe_y = velocity_y / 10;
  sit_widget_queue_draw (widget);
}

static void
long_press_gesture_pressed (SitGestureLongPress *gesture,
                            double               x,
                            double               y,
                            SitWidget           *widget)
{
  long_pressed = TRUE;
  sit_widget_queue_draw (widget);
}

static void
long_press_gesture_end (SitGesture       *gesture,
                        GdkEventSequence *sequence,
                        SitWidget        *widget)
{
  long_pressed = FALSE;
  sit_widget_queue_draw (widget);
}

static void
rotation_angle_changed (SitGestureRotate *gesture,
                        double            angle,
                        double            delta,
                        SitWidget        *widget)
{
  sit_widget_queue_draw (widget);
}

static void
zoom_scale_changed (SitGestureZoom *gesture,
                    double          scale,
                    SitWidget      *widget)
{
  sit_widget_queue_draw (widget);
}

static void
drawing_area_draw (SitDrawingArea *area,
                   cairo_t        *cr,
                   int             width,
                   int             height,
                   gpointer        data)
{
  if (swipe_x != 0 || swipe_y != 0)
    {
      cairo_save (cr);
      cairo_set_line_width (cr, 6);
      cairo_move_to (cr, width / 2, height / 2);
      cairo_rel_line_to (cr, swipe_x, swipe_y);
      cairo_set_source_rgba (cr, 1, 0, 0, 0.5);
      cairo_stroke (cr);
      cairo_restore (cr);
    }

  if (sit_gesture_is_recognized (rotate) || sit_gesture_is_recognized (zoom))
    {
      cairo_pattern_t *pat;
      cairo_matrix_t matrix;
      double angle, scale;
      double x_center, y_center;

      sit_gesture_get_bounding_box_center (SIT_GESTURE (zoom), &x_center, &y_center);

      cairo_get_matrix (cr, &matrix);
      cairo_matrix_translate (&matrix, x_center, y_center);

      cairo_save (cr);

      angle = sit_gesture_rotate_get_angle_delta (SIT_GESTURE_ROTATE (rotate));
      cairo_matrix_rotate (&matrix, angle);

      scale = sit_gesture_zoom_get_scale_delta (SIT_GESTURE_ZOOM (zoom));
      cairo_matrix_scale (&matrix, scale, scale);

      cairo_set_matrix (cr, &matrix);
      cairo_rectangle (cr, -100, -100, 200, 200);

      pat = cairo_pattern_create_linear (-100, 0, 200, 0);
      cairo_pattern_add_color_stop_rgb (pat, 0, 0, 0, 1);
      cairo_pattern_add_color_stop_rgb (pat, 1, 1, 0, 0);
      cairo_set_source (cr, pat);
      cairo_fill (cr);

      cairo_restore (cr);

      cairo_pattern_destroy (pat);
    }

  if (long_pressed)
    {
      cairo_save (cr);
      cairo_arc (cr,
                 width / 2, height / 2,
                 50, 0, 2 * G_PI);

      cairo_set_source_rgba (cr, 0, 1, 0, 0.5);
      cairo_stroke (cr);

      cairo_restore (cr);
    }
}

SitWidget *
do_gestures (SitWidget *do_widget)
{
  static SitWidget *window = NULL;
  SitWidget *drawing_area;
  SitGesture *gesture;

  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_default_size (SIT_WINDOW (window), 400, 400);
      sit_window_set_title (SIT_WINDOW (window), "Gestures");
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      drawing_area = sit_drawing_area_new ();
      sit_window_set_child (SIT_WINDOW (window), drawing_area);

      sit_drawing_area_set_draw_func (SIT_DRAWING_AREA (drawing_area),
                                      drawing_area_draw,
                                      NULL, NULL);

      /* Swipe */
      gesture = sit_gesture_swipe_new ();
      g_signal_connect (gesture, "swipe",
                        G_CALLBACK (swipe_gesture_swept), drawing_area);
      sit_event_controller_set_propagation_phase (SIT_EVENT_CONTROLLER (gesture),
                                                  SIT_PHASE_BUBBLE);
      sit_widget_add_controller (drawing_area, SIT_EVENT_CONTROLLER (gesture));

      /* 3fg swipe for touchpads */
      gesture = g_object_new (SIT_TYPE_GESTURE_SWIPE,
                              "n-points", 3,
                              NULL);
      g_signal_connect (gesture, "begin",
                        G_CALLBACK (touchpad_swipe_gesture_begin), drawing_area);
      g_signal_connect (gesture, "swipe",
                        G_CALLBACK (swipe_gesture_swept), drawing_area);
      sit_event_controller_set_propagation_phase (SIT_EVENT_CONTROLLER (gesture),
                                                  SIT_PHASE_BUBBLE);
      sit_widget_add_controller (drawing_area, SIT_EVENT_CONTROLLER (gesture));


      /* Long press */
      gesture = sit_gesture_long_press_new ();
      g_signal_connect (gesture, "pressed",
                        G_CALLBACK (long_press_gesture_pressed), drawing_area);
      g_signal_connect (gesture, "end",
                        G_CALLBACK (long_press_gesture_end), drawing_area);
      sit_event_controller_set_propagation_phase (SIT_EVENT_CONTROLLER (gesture),
                                                  SIT_PHASE_BUBBLE);
      sit_widget_add_controller (drawing_area, SIT_EVENT_CONTROLLER (gesture));

      /* Rotate */
      rotate = gesture = sit_gesture_rotate_new ();
      g_signal_connect (gesture, "angle-changed",
                        G_CALLBACK (rotation_angle_changed), drawing_area);
      sit_event_controller_set_propagation_phase (SIT_EVENT_CONTROLLER (gesture),
                                                  SIT_PHASE_BUBBLE);
      sit_widget_add_controller (drawing_area, SIT_EVENT_CONTROLLER (gesture));

      /* Zoom */
      zoom = gesture = sit_gesture_zoom_new ();
      g_signal_connect (gesture, "scale-changed",
                        G_CALLBACK (zoom_scale_changed), drawing_area);
      sit_event_controller_set_propagation_phase (SIT_EVENT_CONTROLLER (gesture),
                                                  SIT_PHASE_BUBBLE);
      sit_widget_add_controller (drawing_area, SIT_EVENT_CONTROLLER (gesture));
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
