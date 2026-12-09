/*
 * Copyright © 2020 Benjamin Otte
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Benjamin Otte <otte@gnome.org>
 */


#pragma once

#include "sitpath.h"
#include "sitpathbuilder.h"

G_BEGIN_DECLS

/* We assume that arrays of graphene_point_t are aligned on an 8-byte
 * boundary, which means we can use the lowest 3 bits to represent up
 * to 8 distinct path operations. */
#define SIT_PATHOP_OPERATION_MASK (0x7)

/* graphene_point_t is a struct containing two floats, so an array of
 * graphene_point_t on the stack is not necessarily 8-byte aligned
 * unless we force it to be.
 *
 * Using a union for this means the compiler will warn or error if we
 * have not handled these correctly: for example we can go from a
 * SitAlignedPoint * to a graphene_point_t * (which is always OK) with:
 *
 * SitAlignedPoint *gap = ...;
 * graphene_point_t *gpt;
 * gpt = &gap[0].pt;
 *
 * but going back the other way is not possible without a cast or a
 * compiler warning. */
typedef union
{
  graphene_point_t pt;

  /* On many platforms this will be enough to force the correct alignment. */
  guint64 alignment;

  /* Unfortunately not all platforms require guint64 to be naturally-aligned
   * (for example on i386, only 4-byte alignment is required) so we have to
   * try harder. */
#ifdef __GNUC__
  __attribute__((aligned(8))) guint64 really_aligned;
#endif
} SitAlignedPoint;

G_STATIC_ASSERT (sizeof (SitAlignedPoint) == sizeof (graphene_point_t));
G_STATIC_ASSERT (G_ALIGNOF (SitAlignedPoint) >= SIT_PATHOP_OPERATION_MASK + 1);

typedef gpointer sitpathop;

static inline
sitpathop               sit_pathop_encode                       (SitPathOperation        op,
                                                                 const SitAlignedPoint  *pts);
static inline
const SitAlignedPoint  *sit_pathop_aligned_points               (sitpathop               pop);
static inline
const graphene_point_t *sit_pathop_points                       (sitpathop               pop);
static inline
SitPathOperation        sit_pathop_op                           (sitpathop               pop);

static inline
gboolean                sit_pathop_foreach                      (sitpathop               pop,
                                                                 SitPathForeachFunc      func,
                                                                 gpointer                user_data);

/* included inline so tests can use them */
static inline
void                    sit_path_builder_pathop_to              (SitPathBuilder         *builder,
                                                                 sitpathop               op);
static inline
void                    sit_path_builder_pathop_reverse_to      (SitPathBuilder         *builder,
                                                                 sitpathop               op);

/* IMPLEMENTATION */

/* Note:
 *
 * The weight of conics is encoded as p[2].x, and the endpoint is p[3].
 * This is important, since contours store the points of adjacent
 * operations overlapping, so we can't put the weight at the end.
 */

static inline sitpathop
sit_pathop_encode (SitPathOperation        op,
                   const SitAlignedPoint  *pts)
{
  /* g_assert (op & SIT_PATHOP_OPERATION_MASK == op); */
  g_assert ((GPOINTER_TO_SIZE (pts) & SIT_PATHOP_OPERATION_MASK) == 0);

  return GSIZE_TO_POINTER (GPOINTER_TO_SIZE (pts) | op);
}

static inline const SitAlignedPoint *
sit_pathop_aligned_points (sitpathop pop)
{
  return GSIZE_TO_POINTER (GPOINTER_TO_SIZE (pop) & ~SIT_PATHOP_OPERATION_MASK);
}

static inline const graphene_point_t *
sit_pathop_points (sitpathop pop)
{
  return &(sit_pathop_aligned_points (pop)->pt);
}

static inline
SitPathOperation sit_pathop_op (sitpathop pop)
{
  return GPOINTER_TO_SIZE (pop) & SIT_PATHOP_OPERATION_MASK;
}

static inline gboolean
sit_pathop_foreach (sitpathop          pop,
                    SitPathForeachFunc func,
                    gpointer           user_data)
{
  switch (sit_pathop_op (pop))
  {
    case SIT_PATH_MOVE:
      return func (sit_pathop_op (pop), sit_pathop_points (pop), 1, 0, user_data);

    case SIT_PATH_CLOSE:
    case SIT_PATH_LINE:
      return func (sit_pathop_op (pop), sit_pathop_points (pop), 2, 0, user_data);

    case SIT_PATH_QUAD:
      return func (sit_pathop_op (pop), sit_pathop_points (pop), 3, 0, user_data);

    case SIT_PATH_CUBIC:
      return func (sit_pathop_op (pop), sit_pathop_points (pop), 4, 0, user_data);

    case SIT_PATH_CONIC:
      {
        const graphene_point_t *pts = sit_pathop_points (pop);
        return func (sit_pathop_op (pop), (graphene_point_t[3]) { pts[0], pts[1], pts[3] }, 3, pts[2].x, user_data);
      }

    default:
      g_assert_not_reached ();
      return TRUE;
    }
}

static inline void
sit_path_builder_pathop_to (SitPathBuilder *builder,
                            sitpathop       op)
{
  const graphene_point_t *pts = sit_pathop_points (op);

  switch (sit_pathop_op (op))
  {
    case SIT_PATH_MOVE:
      sit_path_builder_move_to (builder, pts[0].x, pts[0].y);
      break;

    case SIT_PATH_CLOSE:
      sit_path_builder_close (builder);
      break;

    case SIT_PATH_LINE:
      sit_path_builder_line_to (builder, pts[1].x, pts[1].y);
      break;

    case SIT_PATH_QUAD:
      sit_path_builder_quad_to (builder, pts[1].x, pts[1].y, pts[2].x, pts[2].y);
      break;

    case SIT_PATH_CUBIC:
      sit_path_builder_cubic_to (builder, pts[1].x, pts[1].y, pts[2].x, pts[2].y, pts[3].x, pts[3].y);
      break;

    case SIT_PATH_CONIC:
      sit_path_builder_conic_to (builder, pts[1].x, pts[1].y, pts[3].x, pts[3].y, pts[2].x);
      break;

    default:
      g_assert_not_reached ();
      break;
  }
}

static inline void
sit_path_builder_pathop_reverse_to (SitPathBuilder *builder,
                                    sitpathop       op)
{
  const graphene_point_t *pts = sit_pathop_points (op);

  switch (sit_pathop_op (op))
  {
    case SIT_PATH_MOVE:
      sit_path_builder_move_to (builder, pts[0].x, pts[0].y);
      break;

    case SIT_PATH_CLOSE:
      sit_path_builder_line_to (builder, pts[0].x, pts[0].y);
      break;

    case SIT_PATH_LINE:
      sit_path_builder_line_to (builder, pts[1].x, pts[1].y);
      break;

    case SIT_PATH_QUAD:
      sit_path_builder_quad_to (builder, pts[1].x, pts[1].y, pts[0].x, pts[0].y);
      break;

    case SIT_PATH_CUBIC:
      sit_path_builder_cubic_to (builder, pts[2].x, pts[2].y, pts[1].x, pts[1].y, pts[0].x, pts[0].y);
      break;

    case SIT_PATH_CONIC:
      sit_path_builder_conic_to (builder, pts[1].x, pts[1].y, pts[0].x, pts[0].y, pts[2].x);
      break;

    default:
      g_assert_not_reached ();
      break;
  }
}


G_END_DECLS
