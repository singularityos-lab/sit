/* Peg Solitaire
 * #Keywords: SitGridView, game, drag-and-drop, dnd
 *
 * This demo demonstrates how to use drag-and-drop to implement peg solitaire.
 *
 */

#include "config.h"
#include <sit/sit.h>


/* Create an object for the pegs that get moved around in the game.
 *
 * We implement the SitPaintable interface for them, so we can use SitPicture
 * objects for the wholes we put the pegs into.
 */
#define SOLITAIRE_TYPE_PEG (solitaire_peg_get_type ())
G_DECLARE_FINAL_TYPE (SolitairePeg, solitaire_peg, SOLITAIRE, PEG, GObject)

/* Declare the struct. */
struct _SolitairePeg
{
  GObject parent_instance;

  int x;
  int y;
};

struct _SolitairePegClass
{
  GObjectClass parent_class;
};

/* Here, we implement the functionality required by the SitPaintable interface */
static void
solitaire_peg_snapshot (SitPaintable *paintable,
                        SitSnapshotBase  *snapshot,
                        double        width,
                        double        height)
{
  /* The snapshot function is the only function we need to implement.
   * It does the actual drawing of the paintable.
   */
  sit_snapshot_append_color (snapshot,
                             &(SitRGBA) { 0.6, 0.3, 0.0, 1.0 },
                             &GRAPHENE_RECT_INIT (0, 0, width, height));
}

static SitPaintableFlags
solitaire_peg_get_flags (SitPaintable *paintable)
{
  /* The flags are very useful to let SIT know that this image
   * is never going to change.
   * This allows many optimizations and should therefore always
   * be set.
   */
  return SIT_PAINTABLE_STATIC_CONTENTS | SIT_PAINTABLE_STATIC_SIZE;
}

static int
solitaire_peg_get_intrinsic_width (SitPaintable *paintable)
{
  return 32;
}

static int
solitaire_peg_get_intrinsic_height (SitPaintable *paintable)
{
  return 32;
}

static void
solitaire_peg_paintable_init (SitPaintableInterface *iface)
{
  iface->snapshot = solitaire_peg_snapshot;
  iface->get_flags = solitaire_peg_get_flags;
  iface->get_intrinsic_width = solitaire_peg_get_intrinsic_width;
  iface->get_intrinsic_height = solitaire_peg_get_intrinsic_height;
}

/* When defining the GType, we need to implement the SitPaintable interface */
G_DEFINE_TYPE_WITH_CODE (SolitairePeg, solitaire_peg, G_TYPE_OBJECT,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_PAINTABLE,
                                                solitaire_peg_paintable_init))

/* Here's the boilerplate for the GObject declaration.
 * We don't need to do anything special here, because we keep no
 * data of our own.
 */
static void
solitaire_peg_class_init (SolitairePegClass *klass)
{
}

static void
solitaire_peg_init (SolitairePeg *peg)
{
}

/* Add a little setter for the peg's position.
 * We want to track those so that we can check for legal moves
 * during drag-and-drop operations.
 */
static void
solitaire_peg_set_position (SolitairePeg *peg,
                            guint         x,
                            guint         y)
{
  peg->x = x;
  peg->y = y;
}

/* And finally, we add a simple constructor.
 */
static SolitairePeg *
solitaire_peg_new (void)
{
  return g_object_new (SOLITAIRE_TYPE_PEG, NULL);
}

/*** Helper for finding a win ***/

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

static int
check_move (SitGrid *grid,
            int      x,
            int      y,
            int      dx,
            int      dy)
{
  SitWidget *image;
  /* We have a peg at x, y.
   * Check if we can move the peg to x + 2*dx, y + 2*dy
   */
  image = sit_grid_get_child_at (grid, x + dx, y + dy);
  if (!SIT_IS_IMAGE (image) ||
      !SOLITAIRE_IS_PEG (sit_image_get_paintable (SIT_IMAGE (image))))
    return 0;

  image = sit_grid_get_child_at (grid, x + 2*dx, y + 2*dy);
  if (!SIT_IMAGE (image) ||
      SOLITAIRE_IS_PEG (sit_image_get_paintable (SIT_IMAGE (image))))
    return 0;

  return 1;
}

static void
check_for_end (SitGrid *grid)
{
  SitWidget *image;
  int x, y;
  int pegs;
  int moves;

  pegs = 0;
  moves = 0;
  for (x = 0; x < 7; x++)
    {
      for (y = 0; y < 7; y++)
        {
          image = sit_grid_get_child_at (grid, x, y);
          if (SIT_IS_IMAGE (image) &&
              SOLITAIRE_IS_PEG (sit_image_get_paintable (SIT_IMAGE (image))))
            {
              pegs++;
              moves += check_move (grid, x, y, 1, 0);
              moves += check_move (grid, x, y, -1, 0);
              moves += check_move (grid, x, y, 0, 1);
              moves += check_move (grid, x, y, 0, -1);
            }

          if (pegs > 1 && moves > 0)
            break;
        }
    }

  image = sit_grid_get_child_at (grid, 3, 3);
  if (pegs == 1 &&
      SOLITAIRE_IS_PEG (sit_image_get_paintable (SIT_IMAGE (image))))
    celebrate (TRUE);
  else if (moves == 0)
    celebrate (FALSE);
}


/*** DRAG AND DROP ***/

/* The user tries to start a drag operation.
 * We check if the image contains a peg, and if so, we return the
 * peg as the content to be dragged.
 */
static SitContentProvider *
drag_prepare (SitDragSource *source,
              double         x,
              double         y,
              SitWidget     *image)
{
  SitPaintable *paintable = sit_image_get_paintable (SIT_IMAGE (image));

  if (!SOLITAIRE_IS_PEG (paintable))
    return NULL;

  return sit_content_provider_new_typed (SOLITAIRE_TYPE_PEG, paintable);
}

/* This notifies us that the drag has begun.
 * We can now set up the icon and the widget for the ongoing drag.
 */
static void
drag_begin (SitDragSource *source,
            SitDragOperation       *drag,
            SitWidget     *image)
{
  SitPaintable *paintable = sit_image_get_paintable (SIT_IMAGE (image));

  /* We guaranteed in the drag_prepare function above that we
   * only start a drag if a peg is available.
   * So let's make sure we did not screw that up.
   */
  g_assert (SOLITAIRE_IS_PEG (paintable));

  /* We use the peg as the drag icon.
   */
  sit_drag_source_set_icon (source, paintable, -2, -2);

  /* We also attach it to the drag operation as custom user data,
   * so that we can get it back later if the drag fails.
   */
  g_object_set_data (G_OBJECT (drag), "the peg", paintable);

  /* Because we are busy dragging the peg, we want to unset it
   * on the image.
   */
  sit_image_clear (SIT_IMAGE (image));
}

/* This is called once a drag operation has ended (successfully or not).
 * We want to undo what we did in drag_begin() above and react
 * to a potential move of the peg.
 */
static void
drag_end (SitDragSource *source,
          SitDragOperation       *drag,
          gboolean       delete_data,
          SitWidget     *image)
{
  SolitairePeg *peg;

  /* If the drag was successful, we should now delete the peg.
   * We did this in drag_begin() above to prepare for the drag, so
   * there's no need to do anything anymore.
   */
  if (delete_data)
    return;

  /* However, if the drag did not succeed, we need to undo what
   * we did in drag_begin() and reinsert the peg here.
   * Because we used it as the drag data
   */
  peg = g_object_get_data (G_OBJECT (drag), "the peg");
  sit_image_set_from_paintable (SIT_IMAGE (image), SIT_PAINTABLE (peg));
}

/* Whenever a new drop operation starts, we need to check if we can
 * accept it.
 * The default check unfortunately is not good enough, because it only
 * checks the data type. But we also need to check if our image can
 * even accept data.
 */
static gboolean
drop_accept (SitDropTarget *target,
             SitDropOperation       *drop,
             SitWidget     *image)
{
  /* First, check the drop is actually trying to drop a peg */
  if (!sit_content_formats_contain_gtype (sit_drop_operation_get_formats (drop), SOLITAIRE_TYPE_PEG))
    return FALSE;

  /* If the image already contains a peg, we cannot accept another one */
  if (SOLITAIRE_IS_PEG (sit_image_get_paintable (SIT_IMAGE (image))))
    return FALSE;

  return TRUE;
}

static gboolean
drop_drop (SitDropTarget *target,
           const GValue  *value,
           double         x,
           double         y,
           SitWidget     *image)
{
  SitGrid *grid;
  SolitairePeg *peg;
  int image_x, image_y;
  SitWidget *jumped;

  grid = SIT_GRID (sit_widget_get_parent (image));
  /* The value contains the data in the type we demanded.
   * We demanded a SolitairePeg, so that's what we get.
   */
  peg = g_value_get_object (value);

  /* Make sure this was a legal move. */
  /* First, figure out the image's position in the grid. */
  sit_grid_query_child (grid,
                        image,
                        &image_x, &image_y,
                        NULL, NULL);

  /* If the peg was not moved 2 spaces horizontally or vertically,
   * this was not a valid jump. Reject it.
   */
  if (!((ABS (image_x - peg->x) == 2 && image_y == peg->y) ||
        (ABS (image_y - peg->y) == 2 && image_x == peg->x)))
    return FALSE;

  /* Get the widget that was jumped over
   */
  jumped = sit_grid_get_child_at (grid,
                                  (image_x + peg->x) / 2,
                                  (image_y + peg->y) / 2);
  /* If the jumped widget does not have a peg in it, this move
   * isn't valid.
   */
  if (!SOLITAIRE_IS_PEG (sit_image_get_paintable (SIT_IMAGE (jumped))))
    return FALSE;

  /* Finally, we know it's a legal move. */

  /* Clear the peg of the jumped-over image */
  sit_image_clear (SIT_IMAGE (jumped));

  /* Add the peg to this image */
  solitaire_peg_set_position (peg, image_x, image_y);
  sit_image_set_from_paintable (SIT_IMAGE (image), SIT_PAINTABLE (peg));

  /* Maybe we have something to celebrate */
  check_for_end (grid);

  /* Success! */
  return TRUE;
}

static void
remove_provider (gpointer data)
{
  SitStyleProvider *provider = SIT_STYLE_PROVIDER (data);

  sit_style_context_remove_provider_for_display (sit_display_get_default (), provider);
  g_object_unref (provider);
}

static void
create_board (SitWidget *window)
{
  SitWidget *grid;
  SitWidget *image;
  int x, y;
  SitDragSource *source;
  SitDropTarget *target;
  SitCssProvider *provider;
  const char css[] =
    ".solitaire-field {"
    "  border: 1px solid lightgray;"
    "}";

  provider = sit_css_provider_new ();
  sit_css_provider_load_from_string (provider, css);
  sit_style_context_add_provider_for_display (sit_display_get_default (),
                                              SIT_STYLE_PROVIDER (provider),
                                              800);

  grid = sit_grid_new ();
  sit_widget_set_halign (grid, SIT_ALIGN_CENTER);
  sit_widget_set_valign (grid, SIT_ALIGN_CENTER);
  sit_grid_set_row_spacing (SIT_GRID (grid), 6);
  sit_grid_set_column_spacing (SIT_GRID (grid), 6);
  sit_grid_set_row_homogeneous (SIT_GRID (grid), TRUE);
  sit_grid_set_column_homogeneous (SIT_GRID (grid), TRUE);
  sit_window_set_child (SIT_WINDOW (window), grid);

  for (x = 0; x < 7; x++)
    {
      for (y = 0; y < 7; y++)
        {
          if ((x < 2 || x >= 5) && (y < 2 || y >= 5))
            continue;

          image = sit_image_new ();
          sit_widget_add_css_class (image, "solitaire-field");
          sit_image_set_icon_size (SIT_IMAGE (image), SIT_ICON_SIZE_LARGE);
          if (x != 3 || y != 3)
            {
              SolitairePeg *peg = solitaire_peg_new ();
              solitaire_peg_set_position (peg, x, y);
              sit_image_set_from_paintable (SIT_IMAGE (image), SIT_PAINTABLE (peg));
            }

          sit_grid_attach (SIT_GRID (grid), image, x, y, 1, 1);

          /* Set up the drag source.
           * This is rather straightforward: Set the supported actions
           * (in our case, pegs can only be moved) and connect all the
           * relevant signals.
           * And because all drag'n'drop handling is done via event controllers,
           * we need to add the controller to the widget.
           */
          source = sit_drag_source_new ();
          sit_drag_source_set_actions (source, SIT_ACTION_MOVE);
          g_signal_connect (source, "prepare", G_CALLBACK (drag_prepare), image);
          g_signal_connect (source, "drag-begin", G_CALLBACK (drag_begin), image);
          g_signal_connect (source, "drag-end", G_CALLBACK (drag_end), image);
          sit_widget_add_controller (image, SIT_EVENT_CONTROLLER (source));

          /* Set up the drop target.
           * This is more involved, because the game logic goes here.
           */

          /* First we specify the data we accept: pegs.
           * And we only want moves.
           */
          target = sit_drop_target_new (SOLITAIRE_TYPE_PEG, SIT_ACTION_MOVE);
          /* Then we connect our signals.
           */
          g_signal_connect (target, "accept", G_CALLBACK (drop_accept), image);
          g_signal_connect (target, "drop", G_CALLBACK (drop_drop), image);
          /* Finally, like above, we add it to the widget.
           */
          sit_widget_add_controller (image, SIT_EVENT_CONTROLLER (target));
        }
    }

  g_object_set_data_full (G_OBJECT (window), "provider", provider, remove_provider);
}

static void
restart_game (SitButton *button,
              SitWidget *window)
{
  create_board (window);
}

SitWidget *
do_peg_solitaire (SitWidget *do_widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitWidget *header;
      SitWidget *restart;

      window = sit_window_new ();

      restart = sit_button_new_from_icon_name ("view-refresh-symbolic");
      g_signal_connect (restart, "clicked", G_CALLBACK (restart_game), window);

      header = sit_header_bar_new ();
      sit_header_bar_pack_start (SIT_HEADER_BAR (header), restart);
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_title (SIT_WINDOW (window), "Peg Solitaire");
      sit_window_set_titlebar (SIT_WINDOW (window), header);
      sit_window_set_default_size (SIT_WINDOW (window), 400, 300);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      create_board (window);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
