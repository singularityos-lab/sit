/* Sliding Puzzle
 * #Keywords: SitPaintable, SitGesture, SitShortcutController, game
 *
 * This demo demonstrates how to use gestures and paintables to create a
 * small sliding puzzle game.
 */

#include "config.h"
#include <sit/sit.h>

/* Include the header for the puzzle piece */
#include "puzzlepiece.h"
#include "paintable.h"


static SitWidget *window = NULL;
static SitWidget *frame = NULL;
static SitWidget *choices = NULL;
static SitWidget *size_spin = NULL;
static SitPaintable *puzzle = NULL;

static gboolean solved = TRUE;
static guint width = 3;
static guint height = 3;
static guint pos_x;
static guint pos_y;

static void
ended (GObject *object)
{
  g_object_unref (object);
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

  g_signal_connect (stream, "notify::ended", G_CALLBACK (ended), NULL);
  g_free (path);
}

static gboolean
move_puzzle (SitWidget *grid,
             int        dx,
             int        dy)
{
  SitWidget *pos, *next;
  SitPaintable *piece;
  guint next_x, next_y;

  /* We don't move anything if the puzzle is solved */
  if (solved)
    return FALSE;

  /* Return FALSE if we can't move to where the call 
   * wants us to move.
   */
  if ((dx < 0 && pos_x < -dx) ||
      dx + pos_x >= width ||
      (dy < 0 && pos_y < -dy) ||
      dy + pos_y >= height)
    return FALSE;

  /* Compute the new position */
  next_x = pos_x + dx;
  next_y = pos_y + dy;

  /* Get the current and next image */
  pos = sit_grid_get_child_at (SIT_GRID (grid), pos_x, pos_y);
  next = sit_grid_get_child_at (SIT_GRID (grid), next_x, next_y);

  /* Move the displayed piece. */
  piece = sit_picture_get_paintable (SIT_PICTURE (next));
  sit_picture_set_paintable (SIT_PICTURE (pos), piece);
  sit_picture_set_paintable (SIT_PICTURE (next), NULL);

  /* Update the current position */
  pos_x = next_x;
  pos_y = next_y;

  /* Return TRUE because we successfully moved the piece */
  return TRUE;
}

static void
shuffle_puzzle (SitWidget *grid)
{
  guint i, n_steps;

  /* Do this many random moves */
  n_steps = width * height * 50;

  for (i = 0; i < n_steps; i++)
    {
      /* Get a random number for the direction to move in */
      switch (g_random_int_range (0, 4))
        {
        case 0:
          /* left */
          move_puzzle (grid, -1, 0);
          break;

        case 1:
          /* up */
          move_puzzle (grid, 0, -1);
          break;

        case 2:
          /* right */
          move_puzzle (grid, 1, 0);
          break;

        case 3:
          /* down */
          move_puzzle (grid, 0, 1);
          break;

        default:
          g_assert_not_reached ();
          continue;
        }
    }
}

static gboolean
check_solved (SitWidget *grid)
{
  SitWidget *picture;
  SitPaintable *piece;
  guint x, y;

  /* Nothing to check if the puzzle is already solved */
  if (solved)
    return TRUE;

  /* If the empty cell isn't in the bottom right,
   * the puzzle is obviously not solved */
  if (pos_x != width - 1 ||
      pos_y != height - 1)
    return FALSE;

  /* Check that all pieces are in the right position */
  for (y = 0; y < height; y++)
    {
      for (x = 0; x < width; x++)
        {
          picture = sit_grid_get_child_at (SIT_GRID (grid), x, y);
          piece = sit_picture_get_paintable (SIT_PICTURE (picture));

          /* empty cell */
          if (piece == NULL)
            continue;

          if (sit_puzzle_piece_get_x (SIT_PUZZLE_PIECE (piece)) != x ||
              sit_puzzle_piece_get_y (SIT_PUZZLE_PIECE (piece)) != y)
            return FALSE;
        }
    }

  /* We solved the puzzle!
   */
  solved = TRUE;

  /* Fill the empty cell to show that we're done.
   */
  picture = sit_grid_get_child_at (SIT_GRID (grid), 0, 0);
  piece = sit_picture_get_paintable (SIT_PICTURE (picture));

  piece = sit_puzzle_piece_new (sit_puzzle_piece_get_puzzle (SIT_PUZZLE_PIECE (piece)),
                                pos_x, pos_y,
                                width, height);
  picture = sit_grid_get_child_at (SIT_GRID (grid), pos_x, pos_y);
  sit_picture_set_paintable (SIT_PICTURE (picture), piece);

  celebrate (TRUE);

  return TRUE;
}

static gboolean
puzzle_key_pressed (SitWidget *grid,
                    GVariant  *args,
                    gpointer   unused)
{
  int dx, dy;

  g_variant_get (args, "(ii)", &dx, &dy);

  if (!move_puzzle (grid, dx, dy))
    {
      /* Make the error sound and then return TRUE.
       * We handled this key, even though we didn't
       * do anything to the puzzle.
       */
      sit_widget_error_bell (grid);
      return TRUE;
    }

  check_solved (grid);

  return TRUE;
}

static void
puzzle_button_pressed (SitGestureClick *gesture,
                       int              n_press,
                       double           x,
                       double           y,
                       SitWidget       *grid)
{
  SitWidget *child;
  int l, t, i;
  int pos;

  child = sit_widget_pick (grid, x, y, SIT_PICK_DEFAULT);

  if (!child)
    {
      sit_widget_error_bell (grid);
      return;
    }

  sit_grid_query_child (SIT_GRID (grid), child, &l, &t, NULL, NULL);

  if (l == pos_x && t == pos_y)
    {
      sit_widget_error_bell (grid);
    }
  else if (l == pos_x)
    {
      pos = pos_y;
      for (i = t; i < pos; i++)
        {
          if (!move_puzzle (grid, 0, -1))
            sit_widget_error_bell (grid);
        }
      for (i = pos; i < t; i++)
        {
          if (!move_puzzle (grid, 0, 1))
            sit_widget_error_bell (grid);
        }
    }
  else if (t == pos_y)
    {
      pos = pos_x;
      for (i = l; i < pos; i++)
        {
          if (!move_puzzle (grid, -1, 0))
            sit_widget_error_bell (grid);
        }
      for (i = pos; i < l; i++)
        {
          if (!move_puzzle (grid, 1, 0))
            sit_widget_error_bell (grid);
        }
    }
  else
    {
      sit_widget_error_bell (grid);
    }

  check_solved (grid);
}

static void
add_move_binding (SitShortcutController *controller,
                  guint                  keyval,
                  guint                  kp_keyval,
                  int                    dx,
                  int                    dy)
{
  SitShortcut *shortcut;

  shortcut = sit_shortcut_new_with_arguments (
                 sit_alternative_trigger_new (sit_keyval_trigger_new (keyval, 0),
                                              sit_keyval_trigger_new (kp_keyval, 0)),
                 sit_callback_action_new (puzzle_key_pressed, NULL, NULL),
                 "(ii)", dx, dy);
  sit_shortcut_controller_add_shortcut (controller, shortcut);
}

static void
start_puzzle (SitPaintable *paintable)
{
  SitWidget *picture, *grid;
  SitEventController *controller;
  guint x, y;
  float aspect_ratio;

  /* Create a new grid */
  grid = sit_grid_new ();
  sit_widget_set_focusable (grid, TRUE);
  sit_aspect_frame_set_child (SIT_ASPECT_FRAME (frame), grid);
  aspect_ratio = sit_paintable_get_intrinsic_aspect_ratio (paintable);
  if (aspect_ratio == 0.0)
    aspect_ratio = 1.0;
  sit_aspect_frame_set_ratio (SIT_ASPECT_FRAME (frame), aspect_ratio);
  sit_aspect_frame_set_obey_child (SIT_ASPECT_FRAME (frame), FALSE);

  /* Add shortcuts so people can use the arrow
   * keys to move the puzzle
   */
  controller = sit_shortcut_controller_new ();
  sit_shortcut_controller_set_scope (SIT_SHORTCUT_CONTROLLER (controller),
                                     SIT_SHORTCUT_SCOPE_LOCAL);
  add_move_binding (SIT_SHORTCUT_CONTROLLER (controller),
                    SIT_KEY_Left, SIT_KEY_KP_Left,
                    -1, 0);
  add_move_binding (SIT_SHORTCUT_CONTROLLER (controller),
                    SIT_KEY_Right, SIT_KEY_KP_Right,
                    1, 0);
  add_move_binding (SIT_SHORTCUT_CONTROLLER (controller),
                    SIT_KEY_Up, SIT_KEY_KP_Up,
                    0, -1);
  add_move_binding (SIT_SHORTCUT_CONTROLLER (controller),
                    SIT_KEY_Down, SIT_KEY_KP_Down,
                    0, 1);
  sit_widget_add_controller (SIT_WIDGET (grid), controller);

  controller = SIT_EVENT_CONTROLLER (sit_gesture_click_new ());
  g_signal_connect (controller, "pressed",
                    G_CALLBACK (puzzle_button_pressed),
                    grid);
  sit_widget_add_controller (SIT_WIDGET (grid), controller);

  /* Make sure the cells have equal size */
  sit_grid_set_row_homogeneous (SIT_GRID (grid), TRUE);
  sit_grid_set_column_homogeneous (SIT_GRID (grid), TRUE);

  /* Reset the variables */
  solved = FALSE;
  pos_x = width - 1;
  pos_y = height - 1;

  /* add a picture for every cell */
  for (y = 0; y < height; y++)
    {
      for (x = 0; x < width; x++)
        {
          SitPaintable *piece;

          /* Don't paint anything for the lsiding part of the video */
          if (x == pos_x && y == pos_y)
            piece = NULL;
          else
            piece = sit_puzzle_piece_new (paintable,
                                          x, y,
                                          width, height);
          picture = sit_picture_new_for_paintable (piece);
          sit_picture_set_content_fit (SIT_PICTURE (picture), SIT_CONTENT_FIT_FILL);
          sit_grid_attach (SIT_GRID (grid),
                           picture,
                           x, y,
                           1, 1);
        }
    }

  shuffle_puzzle (grid);
}

static void
reshuffle (void)
{
  SitWidget *grid;

  if (solved)
    {
      start_puzzle (puzzle);
      grid = sit_aspect_frame_get_child (SIT_ASPECT_FRAME (frame));
    }
  else
    {
      grid = sit_aspect_frame_get_child (SIT_ASPECT_FRAME (frame));
      shuffle_puzzle (grid);
    }
  sit_widget_grab_focus (grid);
}

static void
reconfigure (void)
{
  SitWidget *popover;
  SitWidget *grid;
  SitWidget *child;
  SitWidget *image;
  GList *selected;

  width = height = sit_spin_button_get_value_as_int (SIT_SPIN_BUTTON (size_spin));

  selected = sit_flow_box_get_selected_children (SIT_FLOW_BOX (choices));
  if (selected == NULL)
    child = sit_widget_get_first_child (choices);
  else
    {
      child = selected->data;
      g_list_free (selected);
    }

  image = sit_flow_box_child_get_child (SIT_FLOW_BOX_CHILD (child));
  puzzle = sit_image_get_paintable (SIT_IMAGE (image));

  start_puzzle (puzzle);
  popover = sit_widget_get_ancestor (size_spin, SIT_TYPE_POPOVER);
  sit_popover_popdown (SIT_POPOVER (popover));
  grid = sit_aspect_frame_get_child (SIT_ASPECT_FRAME (frame));
  sit_widget_grab_focus (grid);
}

static void
add_choice (SitWidget    *container,
            SitPaintable *paintable)
{
  SitWidget *icon;

  icon = sit_image_new_from_paintable (paintable);
  sit_image_set_icon_size (SIT_IMAGE (icon), SIT_ICON_SIZE_LARGE);

  sit_flow_box_insert (SIT_FLOW_BOX (container), icon, -1);
}

static void
widget_destroyed (gpointer data,
                  GObject *widget)
{
  if (data)
    *(gpointer *) data = NULL;
}


SitWidget *
do_sliding_puzzle (SitWidget *do_widget)
{
  if (!window)
    {
      SitWidget *header;
      SitWidget *restart;
      SitWidget *tweak;
      SitWidget *popover;
      SitWidget *tweaks;
      SitWidget *apply;
      SitWidget *label;
      SitWidget *sw;
      SitMediaStream *media;

      puzzle = SIT_PAINTABLE (sit_texture_new_from_resource ("/sliding_puzzle/portland-rose.jpg"));

      tweaks = sit_grid_new ();
      sit_grid_set_row_spacing (SIT_GRID (tweaks), 10);
      sit_grid_set_column_spacing (SIT_GRID (tweaks), 10);
      sit_widget_set_margin_start (tweaks, 10);
      sit_widget_set_margin_end (tweaks, 10);
      sit_widget_set_margin_top (tweaks, 10);
      sit_widget_set_margin_bottom (tweaks, 10);

      choices = sit_flow_box_new ();
      sit_widget_add_css_class (choices, "view");
      add_choice (choices, puzzle);
      add_choice (choices, sit_nuclear_animation_new (TRUE));
      media = sit_media_file_new_for_resource ("/images/sit-logo.webm");
      sit_media_stream_set_loop (media, TRUE);
      sit_media_stream_set_muted (media, TRUE);
      sit_media_stream_play (media);
      add_choice (choices, SIT_PAINTABLE (media));
      sw = sit_scrolled_window_new ();
      sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), choices);
      sit_grid_attach (SIT_GRID (tweaks), sw, 0, 0, 2, 1);

      label = sit_label_new ("Size");
      sit_label_set_xalign (SIT_LABEL (label), 0.0);
      sit_grid_attach (SIT_GRID (tweaks), label, 0, 1, 1, 1);
      size_spin = sit_spin_button_new_with_range (2, 10, 1);
      sit_spin_button_set_value (SIT_SPIN_BUTTON (size_spin), width);
      sit_grid_attach (SIT_GRID (tweaks), size_spin, 1, 1, 1, 1);

      apply = sit_button_new_with_label ("Apply");
      sit_widget_set_halign (apply, SIT_ALIGN_END);
      sit_grid_attach (SIT_GRID (tweaks), apply, 1, 2, 1, 1);
      g_signal_connect (apply, "clicked", G_CALLBACK (reconfigure), NULL);

      popover = sit_popover_new ();
      sit_popover_set_child (SIT_POPOVER (popover), tweaks);

      tweak = sit_menu_button_new ();
      sit_menu_button_set_popover (SIT_MENU_BUTTON (tweak), popover);
      sit_menu_button_set_icon_name (SIT_MENU_BUTTON (tweak), "open-menu-symbolic");

      restart = sit_button_new_from_icon_name ("view-refresh-symbolic");
      g_signal_connect (restart, "clicked", G_CALLBACK (reshuffle), NULL);

      header = sit_header_bar_new ();
      sit_header_bar_pack_start (SIT_HEADER_BAR (header), restart);
      sit_header_bar_pack_end (SIT_HEADER_BAR (header), tweak);
      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_title (SIT_WINDOW (window), "Sliding Puzzle");
      sit_window_set_titlebar (SIT_WINDOW (window), header);
      sit_window_set_default_size (SIT_WINDOW (window), 400, 300);
      g_object_weak_ref (G_OBJECT (window), widget_destroyed, &window);

      frame = sit_aspect_frame_new (0.5, 0.5, (float) sit_paintable_get_intrinsic_aspect_ratio (puzzle), FALSE);
      sit_window_set_child (SIT_WINDOW (window), frame);

      start_puzzle (puzzle);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
