/* Path/Maze
 *
 * This demo shows how to use a SitPath to create a maze and use
 * sit_path_get_closest_point() to check the mouse stays
 * on the path.
 *
 * It also shows off the performance of SitPath (or not) as this
 * is a rather complex path.
 */

#include "config.h"
#include <glib/gi18n.h>
#include <sit/sit.h>

#include "paintable.h"

#define MAZE_GRID_SIZE 20
#define MAZE_STROKE_SIZE_ACTIVE (MAZE_GRID_SIZE - 4)
#define MAZE_STROKE_SIZE_INACTIVE (MAZE_GRID_SIZE - 12)
#define MAZE_WIDTH 31
#define MAZE_HEIGHT 21

#define SIT_TYPE_MAZE (sit_maze_get_type ())
G_DECLARE_FINAL_TYPE (SitMaze, sit_maze, SIT, MAZE, SitWidget)

struct _SitMaze
{
  SitWidget parent_instance;

  int width;
  int height;
  SitPath *path;
  SitPathMeasure *measure;
  SitPaintable *background;

  gboolean active;
};

struct _SitMazeClass
{
  SitWidgetClass parent_class;
};

G_DEFINE_TYPE (SitMaze, sit_maze, SIT_TYPE_WIDGET)

static void
sit_maze_measure (SitWidget      *widget,
                  SitOrientation  orientation,
                  int             for_size,
                  int            *minimum,
                  int            *natural,
                  int            *minimum_baseline,
                  int            *natural_baseline)
{
  SitMaze *self = SIT_MAZE (widget);

  if (orientation == SIT_ORIENTATION_HORIZONTAL)
    *minimum = *natural = self->width;
  else
    *minimum = *natural = self->height;
}

static void
sit_maze_snapshot (SitWidget   *widget,
                   SitSnapshotBase *snapshot)
{
  SitMaze *self = SIT_MAZE (widget);
  double width = sit_widget_get_width (widget);
  double height = sit_widget_get_height (widget);
  SitStroke *stroke;

  stroke = sit_stroke_new (MAZE_STROKE_SIZE_INACTIVE);
  if (self->active)
    sit_stroke_set_line_width (stroke, MAZE_STROKE_SIZE_ACTIVE);
  sit_stroke_set_line_join (stroke, SIT_LINE_JOIN_ROUND);
  sit_stroke_set_line_cap (stroke, SIT_LINE_CAP_ROUND);
  sit_snapshot_push_stroke (snapshot, self->path, stroke);
  sit_stroke_free (stroke);

  if (self->background)
    {
      sit_paintable_snapshot (self->background, snapshot, width, height);
    }
  else
    {
      sit_snapshot_append_linear_gradient (snapshot,
                                           &GRAPHENE_RECT_INIT (0, 0, width, height),
                                           &GRAPHENE_POINT_INIT (0, 0),
                                           &GRAPHENE_POINT_INIT (width, height),
                                           (SitColorStop[8]) {
                                             { 0.0, { 1.0, 0.0, 0.0, 1.0 } },
                                             { 0.2, { 1.0, 0.0, 0.0, 1.0 } },
                                             { 0.3, { 1.0, 1.0, 0.0, 1.0 } },
                                             { 0.4, { 0.0, 1.0, 0.0, 1.0 } },
                                             { 0.6, { 0.0, 1.0, 1.0, 1.0 } },
                                             { 0.7, { 0.0, 0.0, 1.0, 1.0 } },
                                             { 0.8, { 1.0, 0.0, 1.0, 1.0 } },
                                             { 1.0, { 1.0, 0.0, 1.0, 1.0 } }
                                           },
                                           8);
    }

  sit_snapshot_pop (snapshot);

}

static void
sit_maze_dispose (GObject *object)
{
  SitMaze *self = SIT_MAZE (object);

  g_clear_pointer (&self->path, sit_path_unref);
  g_clear_pointer (&self->measure, sit_path_measure_unref);
  if (self->background)
    {
      g_signal_handlers_disconnect_matched (self->background, G_SIGNAL_MATCH_DATA, 0, 0, NULL, NULL, self);
      g_clear_object (&self->background);
    }

  G_OBJECT_CLASS (sit_maze_parent_class)->dispose (object);
}

static void
sit_maze_class_init (SitMazeClass *klass)
{
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->dispose = sit_maze_dispose;

  widget_class->measure = sit_maze_measure;
  widget_class->snapshot = sit_maze_snapshot;
}

static void
celebrate (gboolean win)
{
  char *path;
  SitMediaStream *stream;

  if (win)
    path = g_build_filename (SIT_DATADIR, "sounds", "freedesktop", "stereo", "complete.oga", NULL);
  else
    path = g_build_filename (SIT_DATADIR, "sounds", "freedesktop", "stereo", "suspend-error.oga", NULL);
  stream = sit_media_file_new_for_filename (path);
  sit_media_stream_set_volume (stream, 1.0);
  sit_media_stream_play (stream);

  g_signal_connect (stream, "notify::ended", G_CALLBACK (g_object_unref), NULL);
  g_free (path);
}

static void
pointer_motion (SitEventControllerMotion *controller,
                double                    x,
                double                    y,
                SitMaze                  *self)
{
  SitPathPoint point;
  float distance;

  if (!self->active)
    return;

  if (sit_path_get_closest_point (self->path,
                                  &GRAPHENE_POINT_INIT (x, y),
                                  INFINITY,
                                  &point,
                                  &distance))
    {
      if (distance < MAZE_STROKE_SIZE_ACTIVE / 2.f)
        return;
    }

  celebrate (FALSE);

  self->active = FALSE;
  sit_widget_queue_draw (SIT_WIDGET (self));
}

static void
pointer_leave (SitEventControllerMotion *controller,
               SitMaze                  *self)
{
  if (!self->active)
    {
      self->active = TRUE;
      sit_widget_queue_draw (SIT_WIDGET (self));
    }
}

static void
sit_maze_init (SitMaze *self)
{
  SitEventController *controller;

  controller = SIT_EVENT_CONTROLLER (sit_event_controller_motion_new ());
  g_signal_connect (controller, "motion", G_CALLBACK (pointer_motion), self);
  g_signal_connect (controller, "leave", G_CALLBACK (pointer_leave), self);
  sit_widget_add_controller (SIT_WIDGET (self), controller);

  self->active = TRUE;
}

static void
sit_maze_set_path (SitMaze *self,
                   SitPath *path)
{
  g_clear_pointer (&self->path, sit_path_unref);
  g_clear_pointer (&self->measure, sit_path_measure_unref);
  self->path = sit_path_ref (path);
  self->measure = sit_path_measure_new (path);

  sit_widget_queue_draw (SIT_WIDGET (self));
}

SitWidget *
sit_maze_new (SitPath      *path,
              SitPaintable *background,
              int           width,
              int           height)
{
  SitMaze *self;

  self = g_object_new (SIT_TYPE_MAZE, NULL);

  sit_maze_set_path (self, path);
  sit_path_unref (path);
  self->background = background;
  if (self->background)
    {
      g_signal_connect_swapped (self->background, "invalidate-contents", G_CALLBACK (sit_widget_queue_draw), self);
      g_signal_connect_swapped (self->background, "invalidate-size", G_CALLBACK (sit_widget_queue_resize), self);
    }
  self->width = width;
  self->height = height;

  return SIT_WIDGET (self);
}

static void
add_point_to_maze (SitBitset      *maze,
                   SitPathBuilder *builder,
                   guint           x,
                   guint           y)
{
  gboolean set[4] = { FALSE, FALSE, FALSE, FALSE };
  guint dir;

  sit_bitset_add (maze, y * MAZE_WIDTH + x);

  while (TRUE)
    {
      set[0] = set[0] || x == 0 || sit_bitset_contains (maze, y * MAZE_WIDTH + x - 1);
      set[1] = set[1] || y == 0 || sit_bitset_contains (maze, (y - 1) * MAZE_WIDTH + x);
      set[2] = set[2] || x + 1 == MAZE_WIDTH || sit_bitset_contains (maze, y * MAZE_WIDTH + x + 1);
      set[3] = set[3] || y + 1 == MAZE_HEIGHT || sit_bitset_contains (maze, (y + 1) * MAZE_WIDTH + x);

      if (set[0] && set[1] && set[2] && set[3])
        return;
      
      do
        {
          dir = g_random_int_range (0, 4);
        }
      while (set[dir]);

      switch (dir)
        {
          case 0:
            sit_path_builder_move_to (builder, (x + 0.5) * MAZE_GRID_SIZE, (y + 0.5) * MAZE_GRID_SIZE);
            sit_path_builder_line_to (builder, (x - 0.5) * MAZE_GRID_SIZE, (y + 0.5) * MAZE_GRID_SIZE);
            add_point_to_maze (maze, builder, x - 1, y);
            break;

          case 1:
            sit_path_builder_move_to (builder, (x + 0.5) * MAZE_GRID_SIZE, (y + 0.5) * MAZE_GRID_SIZE);
            sit_path_builder_line_to (builder, (x + 0.5) * MAZE_GRID_SIZE, (y - 0.5) * MAZE_GRID_SIZE);
            add_point_to_maze (maze, builder, x, y - 1);
            break;

          case 2:
            sit_path_builder_move_to (builder, (x + 0.5) * MAZE_GRID_SIZE, (y + 0.5) * MAZE_GRID_SIZE);
            sit_path_builder_line_to (builder, (x + 1.5) * MAZE_GRID_SIZE, (y + 0.5) * MAZE_GRID_SIZE);
            add_point_to_maze (maze, builder, x + 1, y);
            break;

          case 3:
            sit_path_builder_move_to (builder, (x + 0.5) * MAZE_GRID_SIZE, (y + 0.5) * MAZE_GRID_SIZE);
            sit_path_builder_line_to (builder, (x + 0.5) * MAZE_GRID_SIZE, (y + 1.5) * MAZE_GRID_SIZE);
            add_point_to_maze (maze, builder, x, y + 1);
            break;

          default:
            g_assert_not_reached ();
            break;
        }
    }
}

static SitPath *
create_path_for_maze (SitWidget *widget)
{
  SitPathBuilder *builder;
  SitBitset *maze;

  builder = sit_path_builder_new ();
  maze = sit_bitset_new_empty ();
  /* make sure the outer lines are unreachable:
   * Set the full range, then remove the center again. */
  sit_bitset_add_range (maze, 0, MAZE_WIDTH * MAZE_HEIGHT);
  sit_bitset_remove_rectangle (maze, MAZE_WIDTH + 1, MAZE_WIDTH - 2, MAZE_HEIGHT - 2, MAZE_WIDTH);

  /* Fill the maze */
  add_point_to_maze (maze, builder, MAZE_WIDTH / 2, MAZE_HEIGHT / 2);

  /* Add start and stop lines */
  sit_path_builder_move_to (builder, 1.5 * MAZE_GRID_SIZE, -0.5 * MAZE_GRID_SIZE);
  sit_path_builder_line_to (builder, 1.5 * MAZE_GRID_SIZE, 1.5 * MAZE_GRID_SIZE);
  sit_path_builder_move_to (builder, (MAZE_WIDTH - 1.5) * MAZE_GRID_SIZE, (MAZE_HEIGHT - 1.5) * MAZE_GRID_SIZE);
  sit_path_builder_line_to (builder, (MAZE_WIDTH - 1.5) * MAZE_GRID_SIZE, (MAZE_HEIGHT + 0.5) * MAZE_GRID_SIZE);


  sit_bitset_unref (maze);

  return sit_path_builder_free_to_path (builder);
}

SitWidget *
do_path_maze (SitWidget *do_widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitWidget *maze;
      SitMediaStream *stream;
      SitPath *path;

      window = sit_window_new ();
      sit_window_set_resizable (SIT_WINDOW (window), FALSE);
      sit_window_set_title (SIT_WINDOW (window), "Follow the maze with the mouse");
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

#if 0
      stream = sit_media_file_new_for_resource ("/images/sit-logo.webm");
#else
      stream = sit_nuclear_media_stream_new ();
#endif
      sit_media_stream_play (stream);
      sit_media_stream_set_loop (stream, TRUE);

      path = create_path_for_maze (window);

      maze = sit_maze_new (path,
                           SIT_PAINTABLE (stream),
                           MAZE_WIDTH * MAZE_GRID_SIZE,
                           MAZE_HEIGHT * MAZE_GRID_SIZE);

      sit_window_set_child (SIT_WINDOW (window), maze);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
