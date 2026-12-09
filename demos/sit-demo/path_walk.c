/* Path/Walk
 *
 * This demo draws a world map and shows how to animate objects along a SitPath.
 *
 * The world map that is used here is a path with 211 lines and 1569 cubic
 * Bėzier segments in 121 contours.
 */

#include <glib/gi18n.h>
#include <sit/sit.h>

#define SIT_TYPE_PATH_WALK (sit_path_walk_get_type ())
G_DECLARE_FINAL_TYPE (SitPathWalk, sit_path_walk, SIT, PATH_WALK, SitWidget)

#define POINT_SIZE 8

enum {
  PROP_0,
  PROP_N_POINTS,
  PROP_PATH,
  N_PROPS
};

struct _SitPathWalk
{
  SitWidget parent_instance;

  SitPath *path;
  SitPathMeasure *measure;
  graphene_rect_t bounds;
  SitPath *arrow_path;
  guint n_points;
};

struct _SitPathWalkClass
{
  SitWidgetClass parent_class;
};

static GParamSpec *properties[N_PROPS] = { NULL, };

G_DEFINE_TYPE (SitPathWalk, sit_path_walk, SIT_TYPE_WIDGET)

static void
rgba_init_from_hsla (SitRGBA *rgba,
                     float    hue,
                     float    saturation,
                     float    lightness,
                     float    alpha)
{
  float m1, m2;

  if (lightness <= 0.5)
    m2 = lightness * (1 + saturation);
  else
    m2 = lightness + saturation - lightness * saturation;
  m1 = 2 * lightness - m2;

  rgba->alpha = alpha;

  if (saturation == 0)
    {
      rgba->red = lightness;
      rgba->green = lightness;
      rgba->blue = lightness;
    }
  else
    {
      hue = hue + 120;
      while (hue > 360)
        hue -= 360;
      while (hue < 0)
        hue += 360;

      if (hue < 60)
        rgba->red = m1 + (m2 - m1) * hue / 60;
      else if (hue < 180)
        rgba->red = m2;
      else if (hue < 240)
        rgba->red = m1 + (m2 - m1) * (240 - hue) / 60;
      else
        rgba->red = m1;

      hue -= 120;
      if (hue < 0)
        hue += 360;

      if (hue < 60)
        rgba->green = m1 + (m2 - m1) * hue / 60;
      else if (hue < 180)
        rgba->green = m2;
      else if (hue < 240)
        rgba->green = m1 + (m2 - m1) * (240 - hue) / 60;
      else
        rgba->green = m1;

      hue -= 120;
      if (hue < 0)
        hue += 360;

      if (hue < 60)
        rgba->blue = m1 + (m2 - m1) * hue / 60;
      else if (hue < 180)
        rgba->blue = m2;
      else if (hue < 240)
        rgba->blue = m1 + (m2 - m1) * (240 - hue) / 60;
      else
        rgba->blue = m1;
    }
}

static void
sit_path_walk_snapshot (SitWidget   *widget,
                        SitSnapshot *snapshot)
{
  SitPathWalk *self = SIT_PATH_WALK (widget);
  double width = sit_widget_get_width (widget);
  double height = sit_widget_get_height (widget);
  float length, progress;
  SitStroke *stroke;
  guint i;

  if (self->path == NULL)
    return;

  sit_snapshot_save (snapshot);

  stroke = sit_stroke_new (2.0);
  sit_snapshot_push_stroke (snapshot, self->path, stroke);
  sit_snapshot_append_color (snapshot, &(SitRGBA) { 0, 0, 0, 1 }, &GRAPHENE_RECT_INIT (0, 0, width, height));
  sit_snapshot_pop (snapshot);
  sit_stroke_free (stroke);

  length = sit_path_measure_get_length (self->measure);
  progress = 25.f * sit_frame_clock_get_frame_time (sit_widget_get_frame_clock (widget)) / G_USEC_PER_SEC;

  stroke = sit_stroke_new (1.0);
  for (i = 0; i < self->n_points; i++)
    {
      SitPathPoint point;
      graphene_point_t position;
      float angle;
      SitRGBA color;
      float distance;

      distance = i * length / self->n_points;
      distance = fmod (distance + progress, length);

      sit_path_measure_get_point (self->measure, distance, &point);
      sit_path_point_get_position (&point, self->path, &position);
      angle = sit_path_point_get_rotation (&point, self->path, SIT_PATH_FROM_START);
      rgba_init_from_hsla (&color, 360.f * i / self->n_points, 1, 0.5, 1);

      sit_snapshot_save (snapshot);
      sit_snapshot_translate (snapshot, &position);
      sit_snapshot_rotate (snapshot, angle);
      sit_snapshot_append_fill (snapshot, self->arrow_path, SIT_FILL_RULE_EVEN_ODD, &color);
      sit_snapshot_append_stroke (snapshot, self->arrow_path, stroke, &(SitRGBA) { 0, 0, 0, 1 });
      sit_snapshot_restore (snapshot);
    }

  sit_stroke_free (stroke);
  sit_snapshot_restore (snapshot);
}

static void
sit_path_walk_measure (SitWidget      *widget,
                       SitOrientation  orientation,
                       int             for_size,
                       int            *minimum,
                       int            *natural,
                       int            *minimum_baseline,
                       int            *natural_baseline)
{
  SitPathWalk *self = SIT_PATH_WALK (widget);

  if (orientation == SIT_ORIENTATION_HORIZONTAL)
    *minimum = *natural = (int) ceilf (self->bounds.size.width);
  else
    *minimum = *natural = (int) ceilf (self->bounds.size.height);
}

static void
sit_path_walk_set_n_points (SitPathWalk *self,
                            gsize        n_points)
{
  if (self->n_points == n_points)
    return;

  self->n_points = n_points;

  sit_widget_queue_draw (SIT_WIDGET (self));

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_N_POINTS]);
}

static void
sit_path_walk_set_path (SitPathWalk *self,
                        SitPath     *path)
{
  if (self->path == path)
    return;

  g_clear_pointer (&self->path, sit_path_unref);
  graphene_rect_init (&self->bounds, 0, 0, 0, 0);
  if (path)
    {
      SitStroke *stroke;

      self->path = sit_path_ref (path);
      stroke = sit_stroke_new (2.0);
      sit_path_get_stroke_bounds (path, stroke, &self->bounds);
      sit_stroke_free (stroke);
      self->measure = sit_path_measure_new (self->path);
    }

  sit_widget_queue_resize (SIT_WIDGET (self));

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_PATH]);
}

static void
sit_path_walk_set_property (GObject      *object,
                            guint         prop_id,
                            const GValue *value,
                            GParamSpec   *pspec)

{
  SitPathWalk *self = SIT_PATH_WALK (object);

  switch (prop_id)
    {
    case PROP_N_POINTS:
      sit_path_walk_set_n_points (self, g_value_get_uint (value));
      break;

    case PROP_PATH:
      sit_path_walk_set_path (self, g_value_get_boxed (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_path_walk_get_property (GObject    *object,
                            guint       prop_id,
                            GValue     *value,
                            GParamSpec *pspec)
{
  SitPathWalk *self = SIT_PATH_WALK (object);

  switch (prop_id)
    {
    case PROP_N_POINTS:
      g_value_set_uint (value, self->n_points);
      break;

    case PROP_PATH:
      g_value_set_boxed (value, self->path);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_path_walk_dispose (GObject *object)
{
  SitPathWalk *self = SIT_PATH_WALK (object);

  g_clear_pointer (&self->path, sit_path_unref);
  g_clear_pointer (&self->measure, sit_path_measure_unref);
  g_clear_pointer (&self->arrow_path, sit_path_unref);

  G_OBJECT_CLASS (sit_path_walk_parent_class)->dispose (object);
}

static void
sit_path_walk_class_init (SitPathWalkClass *klass)
{
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->dispose = sit_path_walk_dispose;
  object_class->set_property = sit_path_walk_set_property;
  object_class->get_property = sit_path_walk_get_property;

  widget_class->snapshot = sit_path_walk_snapshot;
  widget_class->measure = sit_path_walk_measure;

  properties[PROP_N_POINTS] =
    g_param_spec_uint ("n-points",
                       NULL, NULL,
                       1, G_MAXUINT,
                       500,
                       G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  properties[PROP_PATH] =
    g_param_spec_boxed ("path",
                        NULL, NULL,
                        SIT_TYPE_PATH,
                        G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, N_PROPS, properties);
}

static gboolean
tick_tick_tick (SitWidget     *self,
                SitFrameClock *frame_clock,
                gpointer       unused)
{
  sit_widget_queue_draw (SIT_WIDGET (self));

  return G_SOURCE_CONTINUE;
}

static void
sit_path_walk_init (SitPathWalk *self)
{
  /* Data taken from
   * https://commons.wikimedia.org/wiki/Maps_of_the_world#/media/File:Simplified_blank_world_map_without_Antartica_(no_borders).svg
   */
  GBytes *data = g_resources_lookup_data ("/path_walk/path_world.txt", 0, NULL);
  SitPath *path = sit_path_parse (g_bytes_get_data (data, NULL));
  g_bytes_unref (data);
  sit_path_walk_set_path (self, path);
  sit_path_unref (path);
  self->arrow_path = sit_path_parse ("M 5 0 L 0 -5. 0 -2, -5 -2, -5 2, 0 2, 0 5 Z");
  self->n_points = 500;
  sit_widget_add_tick_callback (SIT_WIDGET (self), tick_tick_tick, NULL, NULL);
}

SitWidget *
sit_path_walk_new (void)
{
  SitPathWalk *self;

  self = g_object_new (SIT_TYPE_PATH_WALK, NULL);

  return SIT_WIDGET (self);
}

SitWidget *
do_path_walk (SitWidget *do_widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitBuilder *builder;

      g_type_ensure (SIT_TYPE_PATH_WALK);

      builder = sit_builder_new_from_resource ("/path_walk/path_walk.ui");
      window = SIT_WIDGET (sit_builder_get_object (builder, "window"));
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *) &window);
      g_object_unref (builder);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
