#pragma once

#include <sit/render/sitrendertypes.h>

G_BEGIN_DECLS

typedef struct _SitBoundingBox SitBoundingBox;

struct _SitBoundingBox {
  graphene_point_t min;
  graphene_point_t max;
};

static inline SitBoundingBox *
sit_bounding_box_init (SitBoundingBox         *self,
                       const graphene_point_t *a,
                       const graphene_point_t *b)
{
  self->min.x = MIN (a->x, b->x);
  self->min.y = MIN (a->y, b->y);
  self->max.x = MAX (a->x, b->x);
  self->max.y = MAX (a->y, b->y);
  return self;
}

static inline SitBoundingBox *
sit_bounding_box_init_copy (SitBoundingBox       *self,
                            const SitBoundingBox *src)
{
  self->min = src->min;
  self->max = src->max;
  return self;
}

static inline SitBoundingBox *
sit_bounding_box_init_from_rect (SitBoundingBox        *self,
                                 const graphene_rect_t *bounds)
{
  self->min = bounds->origin;
  self->max.x = bounds->origin.x + bounds->size.width;
  self->max.y = bounds->origin.y + bounds->size.height;
  return self;
}

static inline void
sit_bounding_box_expand (SitBoundingBox         *self,
                         const graphene_point_t *p)
{
  self->min.x = MIN (self->min.x, p->x);
  self->min.y = MIN (self->min.y, p->y);
  self->max.x = MAX (self->max.x, p->x);
  self->max.y = MAX (self->max.y, p->y);
}

static inline graphene_rect_t *
sit_bounding_box_to_rect (const SitBoundingBox  *self,
                          graphene_rect_t       *rect)
{
  rect->origin = self->min;
  rect->size.width = self->max.x - self->min.x;
  rect->size.height = self->max.y - self->min.y;
  return rect;
}

static inline gboolean
sit_bounding_box_contains_point (const SitBoundingBox   *self,
                                 const graphene_point_t *p)
{
  return self->min.x <= p->x && p->x <= self->max.x &&
         self->min.y <= p->y && p->y <= self->max.y;
}

static inline gboolean
sit_bounding_box_contains_point_with_epsilon (const SitBoundingBox   *self,
                                              const graphene_point_t *p,
                                              float                   epsilon)
{
  return self->min.x - epsilon <= p->x && p->x <= self->max.x + epsilon &&
         self->min.y - epsilon <= p->y && p->y <= self->max.y + epsilon;
}

static inline gboolean
sit_bounding_box_intersection (const SitBoundingBox *a,
                               const SitBoundingBox *b,
                               SitBoundingBox       *res)
{
  graphene_point_t min, max;

  min.x = MAX (a->min.x, b->min.x);
  min.y = MAX (a->min.y, b->min.y);
  max.x = MIN (a->max.x, b->max.x);
  max.y = MIN (a->max.y, b->max.y);

  if (res)
    sit_bounding_box_init (res, &min, &max);

  return min.x <= max.x && min.y <= max.y;
}

static inline void
sit_bounding_box_union (const SitBoundingBox *a,
                        const SitBoundingBox *b,
                        SitBoundingBox       *res)
{
  graphene_point_t min, max;

  min.x = MIN (a->min.x, b->min.x);
  min.y = MIN (a->min.y, b->min.y);
  max.x = MAX (a->max.x, b->max.x);
  max.y = MAX (a->max.y, b->max.y);

  sit_bounding_box_init (res, &min, &max);
}

static inline void
sit_bounding_box_get_corner (const SitBoundingBox   *b,
                             SitRectCorner               c,
                             graphene_point_t       *p)
{
  switch (c)
    {
    case SIT_RECT_CORNER_TOP_LEFT:
      *p = b->min;
      break;

    case SIT_RECT_CORNER_TOP_RIGHT:
      p->x = b->max.x;
      p->y = b->min.y;
      break;

    case SIT_RECT_CORNER_BOTTOM_RIGHT:
      *p = b->max;
      break;

    case SIT_RECT_CORNER_BOTTOM_LEFT:
      p->x = b->min.x;
      p->y = b->max.y;
      break;

    default:
      g_assert_not_reached ();
    }
}
