#pragma once

#include "sitroundedrect.h"

#include "sit/display/sitdihedralprivate.h"

#include <cairo.h>

G_BEGIN_DECLS

#define OPPOSITE_CORNER(corner) ((corner) ^ 2)
G_STATIC_ASSERT (OPPOSITE_CORNER (SIT_RECT_CORNER_TOP_LEFT) == SIT_RECT_CORNER_BOTTOM_RIGHT);
G_STATIC_ASSERT (OPPOSITE_CORNER (SIT_RECT_CORNER_TOP_RIGHT) == SIT_RECT_CORNER_BOTTOM_LEFT);
G_STATIC_ASSERT (OPPOSITE_CORNER (SIT_RECT_CORNER_BOTTOM_LEFT) == SIT_RECT_CORNER_TOP_RIGHT);
G_STATIC_ASSERT (OPPOSITE_CORNER (SIT_RECT_CORNER_BOTTOM_RIGHT) == SIT_RECT_CORNER_TOP_LEFT);

#define OPPOSITE_CORNER_X(corner) ((corner) ^ 1)
G_STATIC_ASSERT (OPPOSITE_CORNER_X (SIT_RECT_CORNER_TOP_LEFT) == SIT_RECT_CORNER_TOP_RIGHT);
G_STATIC_ASSERT (OPPOSITE_CORNER_X (SIT_RECT_CORNER_TOP_RIGHT) == SIT_RECT_CORNER_TOP_LEFT);
G_STATIC_ASSERT (OPPOSITE_CORNER_X (SIT_RECT_CORNER_BOTTOM_LEFT) == SIT_RECT_CORNER_BOTTOM_RIGHT);
G_STATIC_ASSERT (OPPOSITE_CORNER_X (SIT_RECT_CORNER_BOTTOM_RIGHT) == SIT_RECT_CORNER_BOTTOM_LEFT);

#define OPPOSITE_CORNER_Y(corner) ((corner) ^ 3)
G_STATIC_ASSERT (OPPOSITE_CORNER_Y (SIT_RECT_CORNER_TOP_LEFT) == SIT_RECT_CORNER_BOTTOM_LEFT);
G_STATIC_ASSERT (OPPOSITE_CORNER_Y (SIT_RECT_CORNER_TOP_RIGHT) == SIT_RECT_CORNER_BOTTOM_RIGHT);
G_STATIC_ASSERT (OPPOSITE_CORNER_Y (SIT_RECT_CORNER_BOTTOM_LEFT) == SIT_RECT_CORNER_TOP_LEFT);
G_STATIC_ASSERT (OPPOSITE_CORNER_Y (SIT_RECT_CORNER_BOTTOM_RIGHT) == SIT_RECT_CORNER_TOP_RIGHT);

#define SIT_ROUNDED_RECT_INIT_FROM_RECT(_r)   \
  (SitRoundedRect) { .bounds = _r, \
                     .corner = { \
                        GRAPHENE_SIZE_INIT(0, 0),\
                        GRAPHENE_SIZE_INIT(0, 0),\
                        GRAPHENE_SIZE_INIT(0, 0),\
                        GRAPHENE_SIZE_INIT(0, 0),\
                     }}


void                     sit_rounded_rect_scale_affine          (SitRoundedRect           *dest,
                                                                 const SitRoundedRect     *src,
                                                                 float                     scale_x,
                                                                 float                     scale_y,
                                                                 float                     dx,
                                                                 float                     dy);
void                     sit_rounded_rect_dihedral              (SitRoundedRect           *dest,
                                                                 const SitRoundedRect     *src,
                                                                 SitDihedral               dihedral);

gboolean                 sit_rounded_rect_is_circular           (const SitRoundedRect     *self) G_GNUC_PURE;

void                     sit_rounded_rect_path                  (const SitRoundedRect     *self,
                                                                 cairo_t                  *cr);
void                     sit_rounded_rect_to_float              (const SitRoundedRect     *self,
                                                                 const graphene_point_t   *offset,
                                                                 float                     rect[12]);

gboolean                 sit_rounded_rect_equal                 (gconstpointer             rect1,
                                                                 gconstpointer             rect2) G_GNUC_PURE;
char *                   sit_rounded_rect_to_string             (const SitRoundedRect     *self) G_GNUC_MALLOC;

gboolean                 sit_rounded_rect_get_largest_cover     (const SitRoundedRect     *self,
                                                                 const graphene_rect_t    *rect,
                                                                 graphene_rect_t          *result) G_GNUC_WARN_UNUSED_RESULT;

typedef enum {
  SIT_INTERSECTION_EMPTY,
  SIT_INTERSECTION_NONEMPTY,
  SIT_INTERSECTION_NOT_REPRESENTABLE
} SitRoundedRectIntersection;

SitRoundedRectIntersection sit_rounded_rect_intersect_with_rect   (const SitRoundedRect     *self,
                                                                   const graphene_rect_t    *rect,
                                                                   SitRoundedRect           *result) G_GNUC_PURE;
SitRoundedRectIntersection sit_rounded_rect_intersection          (const SitRoundedRect     *a,
                                                                   const SitRoundedRect     *b,
                                                                   SitRoundedRect           *result);

gboolean sit_rounded_rect_corner_box_contains_point (const SitRoundedRect   *self,
                                                     SitRectCorner               corner,
                                                     const graphene_point_t *point);

static inline void
sit_rounded_rect_init_uniform (SitRoundedRect *rect,
                               float x, float y,
                               float w, float h,
                               float r)
{
  rect->bounds.origin.x = x;
  rect->bounds.origin.y = y;
  rect->bounds.size.width = w;
  rect->bounds.size.height = h;
  rect->corner[0].width = rect->corner[0].height = r;
  rect->corner[1].width = rect->corner[1].height = r;
  rect->corner[2].width = rect->corner[2].height = r;
  rect->corner[3].width = rect->corner[3].height = r;
}

G_END_DECLS

