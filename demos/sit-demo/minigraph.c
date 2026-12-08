#include <math.h>
#include "minigraph.h"

typedef enum {
  IDENTITY,
  LEVELS,
  LINEAR,
  GAMMA,
  DISCRETE,
  TABLE,
} FilterKind;

struct _MiniGraph
{
  SitWidget parent_instance;

  FilterKind filter_kind;

  union {
    struct {
      guint n;
    } levels;

    struct {
      float m;
      float b;
    } linear;

    struct {
      float amp;
      float exp;
      float ofs;
    } gamma;

    struct {
      guint n;
      float values[6];
    } discrete;

    struct {
      guint n;
      float values[6];
    } table;
  };
};

struct _MiniGraphClass
{
  SitWidgetClass parent_class;
};

G_DEFINE_TYPE (MiniGraph, mini_graph, SIT_TYPE_WIDGET)

static void
mini_graph_init (MiniGraph *self)
{
}

static void
mini_graph_dispose (GObject *object)
{
  //MiniGraph *self = MINI_GRAPH (object);

  G_OBJECT_CLASS (mini_graph_parent_class)->dispose (object);
}

static SitPath *
create_path (MiniGraph *self,
             int        size)
{
  SitPathBuilder *builder = sit_path_builder_new ();

  switch (self->filter_kind)
    {
    case IDENTITY:
      sit_path_builder_move_to (builder, 0, size);
      sit_path_builder_line_to (builder, size, 0);
      break;

    case LEVELS:
      {
        float x0, x1, x, y;

        x1 = 0;
        for (guint i = 0; i < self->levels.n; i++)
          {
            x0 = x1;
            x1 = (i + 1) / (float) self->levels.n;
            x = (x0 + x1) / 2;
            y = (floorf (x * self->levels.n) + 0.5) / self->levels.n;

            sit_path_builder_move_to (builder, x0 * size, (1 - y) * size);
            sit_path_builder_line_to (builder, x1 * size, (1 - y) * size);
          }
      }
      break;

    case LINEAR:
      {
        float y0, y1, x0, x1;

        y0 = self->linear.b;
        y1 = self->linear.m + self->linear.b;

        if (y0 <= 0)
          {
            if (y1 <= 0)
              {
                sit_path_builder_move_to (builder, 0, size);
                sit_path_builder_line_to (builder, size, size);
              }
            else if (y1 <= 1)
              {
                x0 = - self->linear.b / self->linear.m;

                sit_path_builder_move_to (builder, 0, size);
                sit_path_builder_line_to (builder, x0 * size, size);
                sit_path_builder_line_to (builder, size, (1 - y1) * size);
              }
            else
              {
                x0 = - self->linear.b / self->linear.m;
                x1 = (1 - self->linear.b) / self->linear.m;

                sit_path_builder_move_to (builder, 0, size);
                sit_path_builder_line_to (builder, x0 * size, size);
                sit_path_builder_line_to (builder, x1 * size, 0);
                sit_path_builder_line_to (builder, size, 0);
              }
          }
        else if (y0 <= 1)
          {
            if (y1 <= 0)
              {
                x0 = - self->linear.b / self->linear.m;

                sit_path_builder_move_to (builder, 0, (1 - y0) * size);
                sit_path_builder_line_to (builder, x0 * size, size);
                sit_path_builder_line_to (builder, size, size);
              }
            else if (y1 <= 1)
              {
                sit_path_builder_move_to (builder, 0, (1 - y0) * size);
                sit_path_builder_line_to (builder, size, (1 - y1) * size);
              }
            else
              {
                x1 = (1 - self->linear.b) / self->linear.m;

                sit_path_builder_move_to (builder, 0, (1 - y0) * size);
                sit_path_builder_line_to (builder, x1 * size, 0);
                sit_path_builder_line_to (builder, size, 0);
              }
          }
        else
          {
            if (y1 <= 0)
              {
                x0 = (1 - self->linear.b) / self->linear.m;
                x1 = - self->linear.b / self->linear.m;

                sit_path_builder_move_to (builder, 0, 0);
                sit_path_builder_line_to (builder, x0 * size, 0);
                sit_path_builder_line_to (builder, x1 * size, size);
                sit_path_builder_line_to (builder, size, size);
              }
            else if (y1 <= 1)
              {
                x0 = (1 - self->linear.b) / self->linear.m;

                sit_path_builder_move_to (builder, 0, 0);
                sit_path_builder_line_to (builder, x0 * size, 0);
                sit_path_builder_line_to (builder, size, (1 - y1) * size);
              }
            else
              {
                sit_path_builder_move_to (builder, 0, 0);
                sit_path_builder_line_to (builder, size, 0);
              }
          }
      }
      break;

    case GAMMA:
      {
        float x, y;

        for (int i = 0; i <= size; i++)
          {
            x = i / (float) size;
            y = self->gamma.amp * powf (x, self->gamma.exp) + self->gamma.ofs;
            y = CLAMP (y, 0, 1);

            if (i == 0)
              sit_path_builder_move_to (builder, x * size, (1 - y) * size);
            else
              sit_path_builder_line_to (builder, x * size, (1 - y) * size);
          }
      }
      break;

    case DISCRETE:
      {
        float x0, x1, y;

        x1 = 0;
        for (guint i = 0; i < self->discrete.n; i++)
          {
            x0 = x1;
            x1 = (i + 1) / (float) self->discrete.n;
            y = self->discrete.values[i];

            sit_path_builder_move_to (builder, x0 * size, (1 - y) * size);
            sit_path_builder_line_to (builder, x1 * size, (1 - y) * size);
          }
      }
      break;

    case TABLE:
      {
        float x, y;

        for (guint i = 0; i < self->table.n; i++)
          {
            x = i / (float) (self->table.n - 1);
            y = self->table.values[i];

            if (i == 0)
              sit_path_builder_move_to (builder, x * size, (1 - y) * size);
            else
              sit_path_builder_line_to (builder, x * size, (1 - y) * size);
          }
      }
      break;

    default:
      g_assert_not_reached ();
    }

  return sit_path_builder_free_to_path (builder);
}

static void
mini_graph_snapshot (SitWidget   *widget,
                     SitSnapshot *snapshot)
{
  MiniGraph *self = MINI_GRAPH (widget);
  int width, height, size;
  SitPath *path;
  SitStroke *stroke;

  width = sit_widget_get_width (widget);
  height = sit_widget_get_height (widget);

  size = MIN (width, height);

  sit_snapshot_save (snapshot);
  sit_snapshot_translate (snapshot,
                          &GRAPHENE_POINT_INIT ((width - size) / 2,
                                                (height - size) / 2));

  sit_snapshot_append_color (snapshot,
                             &(SitRGBA) { 1, 1, 1, 1 },
                             &GRAPHENE_RECT_INIT (0, 0, size, size));
  sit_snapshot_append_border (snapshot,
                              &SIT_ROUNDED_RECT_INIT (0, 0, size, size),
                              (float [4]) { 1, 1, 1, 1 },
                              (SitRGBA[4]) {
                                { 0, 0, 0, 0.75 },
                                { 0, 0, 0, 0.75 },
                                { 0, 0, 0, 0.75 },
                                { 0, 0, 0, 0.75 },
                              });

  path = create_path (self, size);

  stroke = sit_stroke_new (2);

  sit_snapshot_append_stroke (snapshot, path, stroke, &(SitRGBA) { 0, 0, 1, 1 });

  sit_stroke_free (stroke);

  sit_path_unref (path);

  sit_snapshot_restore (snapshot);
}

static void
mini_graph_class_init (MiniGraphClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);

  object_class->dispose = mini_graph_dispose;
  widget_class->snapshot = mini_graph_snapshot;
}

SitWidget *
mini_graph_new (void)
{
  return g_object_new (mini_graph_get_type (), NULL);
}

void
mini_graph_set_identity (MiniGraph *self)
{
  self->filter_kind = IDENTITY;

  sit_widget_queue_draw (SIT_WIDGET (self));
}

void
mini_graph_set_levels (MiniGraph *self,
                       guint      levels)
{
  self->filter_kind = LEVELS;
  self->levels.n = levels;

  sit_widget_queue_draw (SIT_WIDGET (self));
}

void
mini_graph_set_linear (MiniGraph *self,
                       float      m,
                       float      b)
{
  self->filter_kind = LINEAR;
  self->linear.m = m;
  self->linear.b = b;

  sit_widget_queue_draw (SIT_WIDGET (self));
}

void
mini_graph_set_gamma (MiniGraph *self,
                      float      amp,
                      float      exp,
                      float      ofs)
{
  self->filter_kind = GAMMA;
  self->gamma.amp = amp;
  self->gamma.exp = exp;
  self->gamma.ofs = ofs;

  sit_widget_queue_draw (SIT_WIDGET (self));
}

void
mini_graph_set_discrete (MiniGraph *self,
                         guint      n,
                         float     *values)
{
  self->filter_kind = DISCRETE;
  self->discrete.n = MIN (n, 6);
  for (guint i = 0; i < self->discrete.n; i++)
    self->discrete.values[i] = values[i];

  sit_widget_queue_draw (SIT_WIDGET (self));
}

void
mini_graph_set_table (MiniGraph *self,
                      guint      n,
                      float     *values)
{
  self->filter_kind = TABLE;
  self->table.n = MIN (n, 6);
  for (guint i = 0; i < self->table.n; i++)
    self->table.values[i] = values[i];

  sit_widget_queue_draw (SIT_WIDGET (self));
}
