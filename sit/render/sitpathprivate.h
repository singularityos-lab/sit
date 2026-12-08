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

#include "sitpathopprivate.h"

G_BEGIN_DECLS

typedef enum
{
  /* path has only lines */
  SIT_PATH_FLAT,
  /* all points of the path are identical */
  SIT_PATH_ZERO_LENGTH,
  /* all contours are closed */
  SIT_PATH_CLOSED
} SitPathFlags;

typedef struct _SitContour SitContour;
typedef struct _SitRealPathPoint SitRealPathPoint;

/* Same as Skia, so looks like a good value. ¯\_(ツ)_/¯ */
#define SIT_PATH_TOLERANCE_DEFAULT (0.5)

SitPath *               sit_path_new_from_contours              (const GSList           *contours);

gsize                   sit_path_get_n_contours                 (const SitPath          *self);
const SitContour *      sit_path_get_contour                    (const SitPath          *self,
                                                                 gsize                   i);

SitPathFlags            sit_path_get_flags                      (const SitPath          *self);

gboolean                sit_path_foreach_with_tolerance         (SitPath                *self,
                                                                 SitPathForeachFlags     flags,
                                                                 double                  tolerance,
                                                                 SitPathForeachFunc      func,
                                                                 gpointer                user_data);


void                    sit_path_builder_add_contour            (SitPathBuilder         *builder,
                                                                 SitContour             *contour);

void                    sit_path_builder_add_op                 (SitPathBuilder         *builder,
                                                                 SitPathOperation        op,
                                                                 const graphene_point_t *pts,
                                                                 gsize                   n_pts,
                                                                 float                   weight);


/* implemented in sitstrokenode.c */
void                    sit_cairo_stroke_path                   (cairo_t                *cr,
                                                                 SitPath                *path,
                                                                 SitStroke              *stroke);

static inline void
sit_cairo_set_fill_rule (cairo_t     *cr,
                         SitFillRule  fill_rule)
{
  switch (fill_rule)
    {
      case SIT_FILL_RULE_WINDING:
        cairo_set_fill_rule (cr, CAIRO_FILL_RULE_WINDING);
        break;
      case SIT_FILL_RULE_EVEN_ODD:
        cairo_set_fill_rule (cr, CAIRO_FILL_RULE_EVEN_ODD);
        break;
      default:
        g_assert_not_reached ();
        break;
    }
}

/* Callbacks for sit_path_parse_full
 * add_rect, add_circle and add_rounded_rect
 * are optional - the parser will just emit
 * equivalent ops if they are not provided
 */
typedef struct
{
  gboolean (* add_op)        (SitPathOperation        op,
                              const graphene_point_t *pts,
                              size_t                  n_pts,
                              float                   weight,
                              gpointer                user_data);
  gboolean (* add_arc)       (float                   rx,
                              float                   ry,
                              float                   x_axis_rotation,
                              gboolean                large_arc,
                              gboolean                positive_sweep,
                              float                   x,
                              float                   y,
                              gpointer                user_data);
  gboolean (* add_rect)      (const graphene_rect_t  *rect,
                              gpointer                user_data);
  gboolean (* add_circle)    (const graphene_point_t *center,
                              float                   radius,
                              gpointer                user_data);
  gboolean (* add_rounded_rect)
                             (const SitRoundedRect   *rect,
                              gpointer                user_data);
} SitPathParser;

gboolean sit_path_parse_full (const char    *string,
                              SitPathParser *callbacks,
                              gpointer       data);

G_END_DECLS
