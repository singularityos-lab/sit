#include "graphwidget.h"

struct _GraphWidget
{
  SitWidget parent_instance;

  SitPath *path;
  SitStroke *stroke;
  SitRGBA color;

  guint tick_cb;
  guint64 start_time;

  double period;
  double amplitude;
};

struct _GraphWidgetClass
{
  SitWidgetClass parent_class;
};

G_DEFINE_TYPE (GraphWidget, graph_widget, SIT_TYPE_WIDGET)

static void
update_path (GraphWidget *self,
             float        amplitude)
{
  graphene_point_t p[20];
  SitPathBuilder *builder;

  g_clear_pointer (&self->path, sit_path_unref);

  for (int i = 0; i < 20; i++)
    {
      p[i].x = 10 * i;
      p[i].y = 50;

      if (i % 4 == 1 || i % 4 == 2)
        {
          if (i % 8 < 4)
            p[i].y += amplitude;
          else
            p[i].y -= amplitude;
        }
    }

  builder = sit_path_builder_new ();
  sit_path_builder_move_to (builder, p[0].x, p[0].y);

  for (int i = 0; i < 20; i += 4)
    sit_path_builder_cubic_to (builder,
                               p[i+1].x, p[i+1].y,
                               p[i+2].x, p[i+2].y,
                               p[i+3].x, p[i+3].y);

  self->path = sit_path_builder_free_to_path (builder);
}

static gboolean
tick_cb (SitWidget     *widget,
         SitFrameClock *frame_clock,
         gpointer       user_data)
{
  GraphWidget *self = GRAPH_WIDGET (widget);
  guint64 now;
  double angle;

  now = sit_frame_clock_get_frame_time (frame_clock);

  if (self->start_time == 0)
    self->start_time = now;

  angle = 360 * (now - self->start_time) / (double)(self->period * G_TIME_SPAN_MINUTE);
  update_path (self, sin (angle) * self->amplitude);

  sit_widget_queue_draw (widget);

  return G_SOURCE_CONTINUE;
}

static void
graph_widget_init (GraphWidget *self)
{
  self->color.red = g_random_double_range (0, 1);
  self->color.green = g_random_double_range (0, 1);
  self->color.blue = g_random_double_range (0, 1);
  self->color.alpha = 1;

  self->period = g_random_double_range (0.5, 1);
  self->amplitude = g_random_double_range (10, 25);

  self->stroke = sit_stroke_new (2);

  update_path (self, 0);

  self->start_time = 0;
  self->tick_cb = sit_widget_add_tick_callback (SIT_WIDGET (self), tick_cb, NULL, NULL);
}

static void
graph_widget_dispose (GObject *object)
{
  GraphWidget *self = GRAPH_WIDGET (object);

  g_clear_pointer (&self->path, sit_path_unref);
  sit_stroke_free (self->stroke);

  G_OBJECT_CLASS (graph_widget_parent_class)->dispose (object);
}

static void
graph_widget_snapshot (SitWidget   *widget,
                      SitSnapshot *snapshot)
{
  GraphWidget *self = GRAPH_WIDGET (widget);

  sit_snapshot_append_stroke (snapshot, self->path, self->stroke, &self->color);
}

static void
graph_widget_measure (SitWidget      *widget,
                      SitOrientation  orientation,
                      int             for_size,
                      int            *minimum,
                      int            *natural,
                      int            *minimum_baseline,
                      int            *natural_baseline)
{
  if (orientation == SIT_ORIENTATION_HORIZONTAL)
    *minimum = *natural = 200;
  else
    *minimum = *natural = 100;
}


static void
graph_widget_class_init (GraphWidgetClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);

  object_class->dispose = graph_widget_dispose;

  widget_class->snapshot = graph_widget_snapshot;
  widget_class->measure = graph_widget_measure;
}

SitWidget *
graph_widget_new (void)
{
  return g_object_new (GRAPH_TYPE_WIDGET, NULL);
}
