/* Path/Spinner
 *
 * This demo shows how to use SitPath to draw a simple animation
 * that could be used as a spinner.
 */

#include <glib/gi18n.h>
#include <sit/sit.h>

#include "paintable.h"

#undef SHOW_CONTROLS

#define SIT_TYPE_SPINNER_PAINTABLE (sit_spinner_paintable_get_type ())
G_DECLARE_FINAL_TYPE (SitSpinnerPaintable, sit_spinner_paintable, SIT, SPINNER_PAINTABLE, GObject)

struct _SitSpinnerPaintable
{
  GObject parent_instance;

  gint64 start_time;

  int width;
  double angle;
  double completion;

  SitPath *circle;
  SitPath *path;
  SitStroke *stroke;
  SitRGBA color;
  SitRGBA circle_color;
#ifdef SHOW_CONTROLS
  SitPath *controls;
  SitRGBA control_color;
#endif
};

struct _SitSpinnerPaintableClass
{
  GObjectClass parent_class;
};

static int
sit_spinner_paintable_get_intrinsic_width (SitPaintable *paintable)
{
  SitSpinnerPaintable *self = SIT_SPINNER_PAINTABLE (paintable);

  return self->width;
}

static int
sit_spinner_paintable_get_intrinsic_height (SitPaintable *paintable)
{
  SitSpinnerPaintable *self = SIT_SPINNER_PAINTABLE (paintable);

  return self->width;
}

static void
sit_spinner_paintable_snapshot (SitPaintable *paintable,
                                SitSnapshotBase  *snapshot,
                                double        width,
                                double        height)
{
  SitSpinnerPaintable *self = SIT_SPINNER_PAINTABLE (paintable);

  sit_snapshot_append_stroke (snapshot, self->circle, self->stroke, &self->circle_color);
  sit_snapshot_append_stroke (snapshot, self->path, self->stroke, &self->color);
#ifdef SHOW_CONTROLS
  SitStroke *stroke = sit_stroke_new (1);
  sit_snapshot_append_stroke (snapshot, self->controls, stroke, &self->control_color);
  sit_stroke_free (stroke);
#endif
}

static SitPaintableFlags
sit_spinner_paintable_get_flags (SitPaintable *paintable)
{
  return SIT_PAINTABLE_STATIC_SIZE;
}

static void
sit_spinner_paintable_paintable_init (SitPaintableInterface *iface)
{
  iface->get_intrinsic_width = sit_spinner_paintable_get_intrinsic_width;
  iface->get_intrinsic_height = sit_spinner_paintable_get_intrinsic_height;
  iface->snapshot = sit_spinner_paintable_snapshot;
  iface->get_flags = sit_spinner_paintable_get_flags;
}

/* When defining the GType, we need to implement the SitPaintable interface */
G_DEFINE_TYPE_WITH_CODE (SitSpinnerPaintable, sit_spinner_paintable, G_TYPE_OBJECT,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_PAINTABLE,
                                                sit_spinner_paintable_paintable_init))

static void
sit_spinner_paintable_dispose (GObject *object)
{
  SitSpinnerPaintable *self = SIT_SPINNER_PAINTABLE (object);

  sit_path_unref (self->circle);
  sit_path_unref (self->path);
#ifdef SHOW_CONTROLS
  sit_path_unref (self->controls);
#endif

  sit_stroke_free (self->stroke);

  G_OBJECT_CLASS (sit_spinner_paintable_parent_class)->dispose (object);
}

static void
sit_spinner_paintable_class_init (SitSpinnerPaintableClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->dispose = sit_spinner_paintable_dispose;
}

static void
sit_spinner_paintable_init (SitSpinnerPaintable *self)
{
}

static SitPaintable *
sit_spinner_paintable_new (void)
{
  SitSpinnerPaintable *self;
  SitPathBuilder *builder;

  self = g_object_new (SIT_TYPE_SPINNER_PAINTABLE, NULL);

  builder = sit_path_builder_new ();
  sit_path_builder_add_circle (builder, &GRAPHENE_POINT_INIT (50, 50), 40);
  self->circle = sit_path_builder_free_to_path (builder);

  self->width = 100;
  self->angle = 0;
  self->completion = 1;
  sit_rgba_parse (&self->color, "green");
  sit_rgba_parse (&self->circle_color, "lightgray");
#ifdef SHOW_CONTROLS
  sit_rgba_parse (&self->control_color, "black");
#endif
  self->stroke = sit_stroke_new (5);

  return SIT_PAINTABLE (self);
}

#ifdef SHOW_CONTROLS
static gboolean
add_controls (SitPathOperation        op,
              const graphene_point_t *pts,
              gsize                   n_pts,
              float                   weight,
              gpointer                data)
{
  SitPathBuilder *builder = data;

  switch (op)
    {
    case SIT_PATH_MOVE:
      sit_path_builder_move_to (builder, pts[0].x, pts[0].y);
      break;

    case SIT_PATH_CLOSE:
    case SIT_PATH_LINE:
      sit_path_builder_line_to (builder, pts[1].x, pts[1].y);
      break;

    case SIT_PATH_QUAD:
    case SIT_PATH_CONIC:
      sit_path_builder_line_to (builder, pts[1].x, pts[1].y);
      sit_path_builder_line_to (builder, pts[2].x, pts[2].y);
      break;

    case SIT_PATH_CUBIC:
      sit_path_builder_line_to (builder, pts[1].x, pts[1].y);
      sit_path_builder_line_to (builder, pts[2].x, pts[2].y);
      sit_path_builder_line_to (builder, pts[3].x, pts[3].y);
      break;

    default:
      g_assert_not_reached ();
    }

  return TRUE;
}
#endif

static void
update_path (SitSpinnerPaintable *self)
{
  SitPathBuilder *builder;
  SitPathPoint start, end;
  graphene_point_t p0, p1;
  float start_angle, end_angle;

  start_angle = self->angle;
  end_angle = fmod (self->angle + 360 * self->completion / 100, 360);

  p0 = GRAPHENE_POINT_INIT (50 + 40 * cos (M_PI * start_angle / 180),
                            50 + 40 * sin (M_PI * start_angle / 180));
  p1 = GRAPHENE_POINT_INIT (50 + 40 * cos (M_PI * end_angle / 180),
                            50 + 40 * sin (M_PI * end_angle / 180));

  g_clear_pointer (&self->path, sit_path_unref);

  sit_path_get_closest_point (self->circle, &p0, INFINITY, &start, NULL);
  sit_path_get_closest_point (self->circle, &p1, INFINITY, &end, NULL);

  builder = sit_path_builder_new ();
  sit_path_builder_add_segment (builder, self->circle, &start, &end);
  self->path = sit_path_builder_free_to_path (builder);

#ifdef SHOW_CONTROLS
  g_clear_pointer (&self->controls, sit_path_unref);
  builder = sit_path_builder_new ();
  sit_path_foreach (self->path, -1, add_controls, builder);
  self->controls = sit_path_builder_free_to_path (builder);
#endif

  sit_paintable_invalidate_contents (SIT_PAINTABLE (self));
}

static void
sit_spinner_paintable_set_completion (SitSpinnerPaintable *self,
                                   float             completion)
{
  self->completion = CLAMP (completion, 0, 100);
  update_path (self);
}

static float
sit_spinner_paintable_get_completion (SitSpinnerPaintable *self)
{
  return self->completion;
}

static void
sit_spinner_paintable_set_frame_time (SitSpinnerPaintable *self,
                                      gint64            time)
{
  double delta;

  if (self->start_time == 0)
    self->start_time = time;

  delta = (time - self->start_time) / (double) G_TIME_SPAN_SECOND;
  self->angle = fmod (60 * delta, 360);
  update_path (self);
}

static gboolean
tick_cb (SitWidget *widget,
         SitFrameClock *clock,
         gpointer data)
{
  SitSpinnerPaintable *self = data;

  sit_spinner_paintable_set_frame_time (self, sit_frame_clock_get_frame_time (clock));
  return G_SOURCE_CONTINUE;
}

static gboolean
progress_timeout (gpointer data)
{
  SitSpinnerPaintable *self = data;
  static float progress_delta = 0.5;
  float progress;

  progress = sit_spinner_paintable_get_completion (self);
  if (progress >= 100 || progress <= 0)
    progress_delta = -progress_delta;

  sit_spinner_paintable_set_completion (self, progress + progress_delta);

  return G_SOURCE_CONTINUE;
}

static void
unset_timeout (gpointer data)
{
  g_source_remove (GPOINTER_TO_UINT (data));
}

SitWidget *
do_path_spinner (SitWidget *do_widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitWidget *picture;
      SitPaintable *paintable;
      guint timeout_id;

      window = sit_window_new ();
      sit_window_set_resizable (SIT_WINDOW (window), TRUE);
      sit_window_set_title (SIT_WINDOW (window), "Spinner");
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      paintable = sit_spinner_paintable_new ();
      picture = sit_picture_new_for_paintable (paintable);
      sit_widget_set_halign (picture, SIT_ALIGN_CENTER);
      sit_widget_set_valign (picture, SIT_ALIGN_CENTER);
      sit_picture_set_content_fit (SIT_PICTURE (picture), SIT_CONTENT_FIT_CONTAIN);
      sit_picture_set_can_shrink (SIT_PICTURE (picture), FALSE);
      g_object_unref (paintable);

      sit_widget_add_tick_callback (picture, tick_cb, paintable, NULL);
      timeout_id = g_timeout_add (100, progress_timeout, paintable);

      g_object_set_data_full (G_OBJECT (picture), "timeout", GUINT_TO_POINTER (timeout_id), unset_timeout);

      sit_window_set_child (SIT_WINDOW (window), picture);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
