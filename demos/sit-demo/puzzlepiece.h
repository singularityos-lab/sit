#pragma once

#include <sit/sit.h>

/* First, add the boilerplate for the object itself.
 */
#define SIT_TYPE_PUZZLE_PIECE (sit_puzzle_piece_get_type ())
G_DECLARE_FINAL_TYPE (SitPuzzlePiece, sit_puzzle_piece, SIT, PUZZLE_PIECE, GObject)

/* Then, declare all constructors */
SitPaintable *  sit_puzzle_piece_new            (SitPaintable           *puzzle,
                                                 guint                   x,
                                                 guint                   y,
                                                 guint                   width,
                                                 guint                   height);

/* Next, add the getters and setters for object properties */
SitPaintable *  sit_puzzle_piece_get_puzzle     (SitPuzzlePiece         *self);
guint           sit_puzzle_piece_get_x          (SitPuzzlePiece         *self);
guint           sit_puzzle_piece_get_y          (SitPuzzlePiece         *self);
