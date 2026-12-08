/* Path/Sweep
 *
 * This demo shows how path intersections can be used.
 *
 * The world map that is used here is a path with 211 lines and 1569 cubic
 * Bėzier segments in 121 contours.
 */

#include <glib/gi18n.h>
#include <sit/sit.h>

#define SIT_TYPE_PATH_SWEEP (sit_path_sweep_get_type ())
G_DECLARE_FINAL_TYPE (SitPathSweep, sit_path_sweep, SIT, PATH_SWEEP, SitWidget)

#define POINT_SIZE 8

enum {
  PROP_0,
  PROP_PATH,
  N_PROPS
};

struct _SitPathSweep
{
  SitWidget parent_instance;

  SitPath *path;
  graphene_rect_t bounds;
  float y_pos;
  gboolean in;
};

struct _SitPathSweepClass
{
  SitWidgetClass parent_class;
};

static GParamSpec *properties[N_PROPS] = { NULL, };

G_DEFINE_TYPE (SitPathSweep, sit_path_sweep, SIT_TYPE_WIDGET)

static gboolean
intersection_cb (SitPath             *path1,
                 const SitPathPoint  *point1,
                 SitPath             *path2,
                 const SitPathPoint  *point2,
                 SitPathIntersection  kind,
                 gpointer             data)
{
  SitPathBuilder *builder = data;
  graphene_point_t p;

  sit_path_point_get_position (point1, path1, &p);
  sit_path_builder_add_circle (builder, &p, 4);

  return TRUE;
}

static SitPath *
get_intersection_path (SitPath *path1,
                       SitPath *path2)
{
  SitPathBuilder *builder = sit_path_builder_new ();

  sit_path_foreach_intersection (path1, path2, intersection_cb, builder);

  return sit_path_builder_free_to_path (builder);
}

static void
sit_path_sweep_snapshot (SitWidget   *widget,
                        SitSnapshot *snapshot)
{
  SitPathSweep *self = SIT_PATH_SWEEP (widget);
  SitStroke *stroke;

  if (self->path == NULL)
    return;

  sit_snapshot_save (snapshot);

  stroke = sit_stroke_new (2.0);

  sit_snapshot_append_stroke (snapshot, self->path, stroke, &(SitRGBA) { 0, 0, 0, 1 });

  if (self->in)
    {
      graphene_rect_t bounds;
      SitPathBuilder *builder;
      SitPath *line, *isecs;

      sit_path_get_stroke_bounds (self->path, stroke, &bounds);

      builder = sit_path_builder_new ();
      sit_path_builder_move_to (builder, bounds.origin.x, bounds.origin.y + self->y_pos);
      sit_path_builder_line_to (builder, bounds.origin.x + bounds.size.width, bounds.origin.y + self->y_pos);
      line = sit_path_builder_free_to_path (builder);

      sit_snapshot_append_stroke (snapshot, line, stroke, &(SitRGBA) { 0, 0, 0, 1 });

      isecs = get_intersection_path (self->path, line);

      sit_snapshot_append_fill (snapshot, isecs, SIT_FILL_RULE_WINDING, &(SitRGBA) { 1, 0, 0, 1 });
      sit_snapshot_append_stroke (snapshot, isecs, stroke, &(SitRGBA) { 0, 0, 0, 1 });

      sit_path_unref (isecs);
      sit_path_unref (line);
    }

  sit_stroke_free (stroke);

  sit_snapshot_restore (snapshot);
}

static void
sit_path_sweep_measure (SitWidget      *widget,
                        SitOrientation  orientation,
                        int             for_size,
                        int            *minimum,
                        int            *natural,
                        int            *minimum_baseline,
                        int            *natural_baseline)
{
  SitPathSweep *self = SIT_PATH_SWEEP (widget);

  if (orientation == SIT_ORIENTATION_HORIZONTAL)
    *minimum = *natural = (int) ceilf (self->bounds.size.width);
  else
    *minimum = *natural = (int) ceilf (self->bounds.size.height);
}

static void
sit_path_sweep_set_path (SitPathSweep *self,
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
    }

  sit_widget_queue_resize (SIT_WIDGET (self));

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_PATH]);
}

static void
sit_path_sweep_set_property (GObject      *object,
                            guint         prop_id,
                            const GValue *value,
                            GParamSpec   *pspec)

{
  SitPathSweep *self = SIT_PATH_SWEEP (object);

  switch (prop_id)
    {
    case PROP_PATH:
      sit_path_sweep_set_path (self, g_value_get_boxed (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_path_sweep_get_property (GObject    *object,
                            guint       prop_id,
                            GValue     *value,
                            GParamSpec *pspec)
{
  SitPathSweep *self = SIT_PATH_SWEEP (object);

  switch (prop_id)
    {
    case PROP_PATH:
      g_value_set_boxed (value, self->path);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_path_sweep_dispose (GObject *object)
{
  SitPathSweep *self = SIT_PATH_SWEEP (object);

  g_clear_pointer (&self->path, sit_path_unref);

  G_OBJECT_CLASS (sit_path_sweep_parent_class)->dispose (object);
}

static void
sit_path_sweep_class_init (SitPathSweepClass *klass)
{
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->dispose = sit_path_sweep_dispose;
  object_class->set_property = sit_path_sweep_set_property;
  object_class->get_property = sit_path_sweep_get_property;

  widget_class->snapshot = sit_path_sweep_snapshot;
  widget_class->measure = sit_path_sweep_measure;

  properties[PROP_PATH] =
    g_param_spec_boxed ("path", NULL, NULL,
                        SIT_TYPE_PATH,
                        G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, N_PROPS, properties);
}

static void
motion_cb (SitEventControllerMotion *controller,
           double                    x,
           double                    y,
           gpointer                  data)
{
  SitPathSweep *self = data;

  self->y_pos = y;
  sit_widget_queue_draw (SIT_WIDGET (self));
}

static void
enter_cb (SitEventControllerMotion *controller,
          double                    x,
          double                    y,
          gpointer                  data)
{
  SitPathSweep *self = data;

  self->in = TRUE;
  self->y_pos = y;
  sit_widget_queue_draw (SIT_WIDGET (self));
}

static void
leave_cb (SitEventControllerMotion *controller,
          gpointer                  data)
{
  SitPathSweep *self = data;

  self->in = FALSE;
  sit_widget_queue_draw (SIT_WIDGET (self));
}

static void
sit_path_sweep_init (SitPathSweep *self)
{
  SitEventController *controller;

  /* Data taken from
   * https://commons.wikimedia.org/wiki/Maps_of_the_world#/media/File:Simplified_blank_world_map_without_Antartica_(no_borders).svg
   */
  GBytes *data = g_resources_lookup_data ("/path_sweep/path_world.txt", 0, NULL);
  SitPath *path = sit_path_parse (g_bytes_get_data (data, NULL));
  g_bytes_unref (data);
  sit_path_sweep_set_path (self, path);
  sit_path_unref (path);

  controller = sit_event_controller_motion_new ();
  g_signal_connect (controller, "motion", G_CALLBACK (motion_cb), self);
  g_signal_connect (controller, "enter", G_CALLBACK (enter_cb), self);
  g_signal_connect (controller, "leave", G_CALLBACK (leave_cb), self);
  sit_widget_add_controller (SIT_WIDGET (self), controller);
}

SitWidget *
sit_path_sweep_new (void)
{
  SitPathSweep *self;

  self = g_object_new (SIT_TYPE_PATH_SWEEP, NULL);

  return SIT_WIDGET (self);
}

SitWidget *
do_path_sweep (SitWidget *do_widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitBuilder *builder;

      g_type_ensure (SIT_TYPE_PATH_SWEEP);

      builder = sit_builder_new_from_resource ("/path_sweep/path_sweep.ui");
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
