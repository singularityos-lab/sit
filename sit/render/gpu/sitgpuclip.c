#include "config.h"

#include "sitgpuclipprivate.h"

#include "sitrectprivate.h"
#include "sitroundedrectprivate.h"
#include "sittransform.h"

void
sit_gpu_clip_init_empty (SitGpuClip            *clip,
                         const graphene_rect_t *rect)
{
  clip->type = SIT_GPU_CLIP_NONE;
  sit_rounded_rect_init_from_rect (&clip->rect, rect, 0);
}

void
sit_gpu_clip_init_contained (SitGpuClip            *clip,
                             const graphene_rect_t *rect)
{
  clip->type = SIT_GPU_CLIP_CONTAINED;
  sit_rounded_rect_init_from_rect (&clip->rect, rect, 0);
}

void
sit_gpu_clip_init_rect (SitGpuClip            *clip,
                        const graphene_rect_t *rect)
{
  clip->type = SIT_GPU_CLIP_RECT;
  sit_rounded_rect_init_from_rect (&clip->rect, rect, 0);
}

static void
sit_gpu_clip_init_rounded_rect (SitGpuClip           *self,
                                const SitRoundedRect *rect)
{
  self->type = SIT_GPU_CLIP_ROUNDED;
  sit_rounded_rect_init_copy (&self->rect, rect);
}

void
sit_gpu_clip_init_copy (SitGpuClip       *self,
                        const SitGpuClip *src)
{
  self->type = src->type;
  sit_rounded_rect_init_copy (&self->rect, &src->rect);
}

static gboolean
sit_gpu_clip_init_after_intersection (SitGpuClip                 *self,
                                      SitRoundedRectIntersection  res)
{
  if (res == SIT_INTERSECTION_NOT_REPRESENTABLE)
    return FALSE;

  if (res == SIT_INTERSECTION_EMPTY)
    self->type = SIT_GPU_CLIP_ALL_CLIPPED;
  else if (sit_rounded_rect_is_rectilinear (&self->rect))
    self->type = SIT_GPU_CLIP_RECT;
  else
    self->type = SIT_GPU_CLIP_ROUNDED;

  return TRUE;
}

gboolean
sit_gpu_clip_intersect_rect (SitGpuClip            *dest,
                             const SitGpuClip      *src,
                             const graphene_rect_t *rect)
{
  SitRoundedRectIntersection res;

  switch (src->type)
    {
    case SIT_GPU_CLIP_ALL_CLIPPED:
      dest->type = SIT_GPU_CLIP_ALL_CLIPPED;
      break;

    case SIT_GPU_CLIP_NONE:
      if (sit_rect_contains_rect (rect, &src->rect.bounds))
        {
          sit_gpu_clip_init_copy (dest, src);
          return TRUE;
        }
      G_GNUC_FALLTHROUGH;

    case SIT_GPU_CLIP_CONTAINED:
      sit_gpu_clip_init_copy (dest, src);
      if (sit_rect_intersection (&dest->rect.bounds, rect, &dest->rect.bounds))
        dest->type = SIT_GPU_CLIP_RECT;
      else
        dest->type = SIT_GPU_CLIP_ALL_CLIPPED;
      break;

    case SIT_GPU_CLIP_RECT:
      sit_gpu_clip_init_copy (dest, src);
      if (!sit_rect_intersection (&dest->rect.bounds, rect, &dest->rect.bounds))
        dest->type = SIT_GPU_CLIP_ALL_CLIPPED;
      break;

    case SIT_GPU_CLIP_ROUNDED:
      res = sit_rounded_rect_intersect_with_rect (&src->rect, rect, &dest->rect);
      if (!sit_gpu_clip_init_after_intersection (dest, res))
        return FALSE;
      break;

    default:
      g_assert_not_reached ();
      return FALSE;
    }

  return TRUE;
}

gboolean
sit_gpu_clip_intersect_rounded_rect (SitGpuClip           *dest,
                                     const SitGpuClip     *src,
                                     const SitRoundedRect *rounded)
{
  SitRoundedRectIntersection res;

  if (sit_rounded_rect_contains_rect (rounded, &src->rect.bounds))
    {
      sit_gpu_clip_init_copy (dest, src);
      return TRUE;
    }
  if (!sit_rect_intersects (&rounded->bounds, &src->rect.bounds))
    {
      dest->type = SIT_GPU_CLIP_ALL_CLIPPED;
      return TRUE;
    }

  switch (src->type)
    {
    case SIT_GPU_CLIP_ALL_CLIPPED:
      dest->type = SIT_GPU_CLIP_ALL_CLIPPED;
      break;

    case SIT_GPU_CLIP_NONE:
      res = sit_rounded_rect_intersect_with_rect (rounded, &src->rect.bounds, &dest->rect);
      if (sit_gpu_clip_init_after_intersection (dest, res))
        break;
      /* XXX: This may grow the bounds quite substantially */
      sit_gpu_clip_init_rounded_rect (dest, rounded);
      break;

    case SIT_GPU_CLIP_CONTAINED:
    case SIT_GPU_CLIP_RECT:
      res = sit_rounded_rect_intersect_with_rect (rounded, &src->rect.bounds, &dest->rect);
      if (!sit_gpu_clip_init_after_intersection (dest, res))
        return FALSE;
      break;

    case SIT_GPU_CLIP_ROUNDED:
      res = sit_rounded_rect_intersection (&src->rect, rounded, &dest->rect);
      if (!sit_gpu_clip_init_after_intersection (dest, res))
        return FALSE;
      break;

    default:
      g_assert_not_reached ();
      return FALSE;
    }

  return TRUE;
}

void
sit_gpu_clip_scale (SitGpuClip       *dest,
                    const SitGpuClip *src,
                    SitDihedral       dihedral,
                    float             scale_x,
                    float             scale_y)
{
  SitRoundedRect tmp;
  dest->type = src->type;
  sit_rounded_rect_dihedral (&tmp, &src->rect, dihedral);
  sit_rounded_rect_scale_affine (&dest->rect, 
                                 &tmp,
                                 1.0f / scale_x, 1.0f / scale_y,
                                 0, 0);
}

gboolean
sit_gpu_clip_transform (SitGpuClip            *dest,
                        const SitGpuClip      *src,
                        SitTransform          *transform,
                        const graphene_rect_t *viewport)
{
  switch (src->type)
    {
    default:
      g_assert_not_reached();
      return FALSE;

    case SIT_GPU_CLIP_ALL_CLIPPED:
      sit_gpu_clip_init_copy (dest, src);
      return TRUE;

    case SIT_GPU_CLIP_NONE:
    case SIT_GPU_CLIP_CONTAINED:
    case SIT_GPU_CLIP_RECT:
    case SIT_GPU_CLIP_ROUNDED:
      switch (sit_transform_get_category (transform))
        {
        case SIT_TRANSFORM_CATEGORY_IDENTITY:
          sit_gpu_clip_init_copy (dest, src);
          return TRUE;

        case SIT_TRANSFORM_CATEGORY_2D_TRANSLATE:
          {
            float dx, dy;

            sit_transform_to_translate (transform, &dx, &dy);
            sit_gpu_clip_init_copy (dest, src);
            dest->rect.bounds.origin.x -= dx;
            dest->rect.bounds.origin.y -= dy;
          }
          return TRUE;

        case SIT_TRANSFORM_CATEGORY_2D_AFFINE:
          {
            float dx, dy, scale_x, scale_y;

            sit_transform_to_affine (transform, &scale_x, &scale_y, &dx, &dy);
            scale_x = 1. / scale_x;
            scale_y = 1. / scale_y;
            sit_gpu_clip_init_copy (dest, src);
            dest->rect.bounds.origin.x = (dest->rect.bounds.origin.x - dx) * scale_x;
            dest->rect.bounds.origin.y = (dest->rect.bounds.origin.y - dy) * scale_y;
            dest->rect.bounds.size.width *= scale_x;
            dest->rect.bounds.size.height *= scale_y;
            if (src->type == SIT_GPU_CLIP_ROUNDED)
              {
                dest->rect.corner[0].width *= scale_x;
                dest->rect.corner[0].height *= scale_y;
                dest->rect.corner[1].width *= scale_x;
                dest->rect.corner[1].height *= scale_y;
                dest->rect.corner[2].width *= scale_x;
                dest->rect.corner[2].height *= scale_y;
                dest->rect.corner[3].width *= scale_x;
                dest->rect.corner[3].height *= scale_y;
              }
          }
          return TRUE;

        case SIT_TRANSFORM_CATEGORY_UNKNOWN:
        case SIT_TRANSFORM_CATEGORY_ANY:
        case SIT_TRANSFORM_CATEGORY_3D:
        case SIT_TRANSFORM_CATEGORY_2D:
        default:
          return FALSE;
        }
    }
}

gboolean
sit_gpu_clip_may_intersect_rect (const SitGpuClip       *self,
                                 const graphene_point_t *offset,
                                 const graphene_rect_t  *rect)
{
  graphene_rect_t r = *rect;
  r.origin.x += offset->x;
  r.origin.y += offset->y;

  switch (self->type)
    {
    default:
      g_assert_not_reached();
    case SIT_GPU_CLIP_ALL_CLIPPED:
      return FALSE;

    case SIT_GPU_CLIP_NONE:
    case SIT_GPU_CLIP_CONTAINED:
    case SIT_GPU_CLIP_RECT:
    case SIT_GPU_CLIP_ROUNDED:
      return sit_rect_intersects (&self->rect.bounds, &r);
    }
}

gboolean
sit_gpu_clip_contains_rect (const SitGpuClip       *self,
                            const graphene_point_t *offset,
                            const graphene_rect_t  *rect)
{
  graphene_rect_t r = *rect;
  r.origin.x += offset->x;
  r.origin.y += offset->y;

  switch (self->type)
    {
    default:
      g_assert_not_reached();
    case SIT_GPU_CLIP_ALL_CLIPPED:
      return FALSE;

    case SIT_GPU_CLIP_NONE:
    case SIT_GPU_CLIP_CONTAINED:
    case SIT_GPU_CLIP_RECT:
      return sit_rect_contains_rect (&self->rect.bounds, &r);

    case SIT_GPU_CLIP_ROUNDED:
      return sit_rounded_rect_contains_rect (&self->rect, &r);
    }
}

SitGpuShaderClip
sit_gpu_clip_get_shader_clip (const SitGpuClip       *self,
                              const graphene_point_t *offset,
                              const graphene_rect_t  *rect)
{
  switch (self->type)
    {
      case SIT_GPU_CLIP_NONE:
      case SIT_GPU_CLIP_CONTAINED:
        return SIT_GPU_SHADER_CLIP_NONE;

      case SIT_GPU_CLIP_RECT:
        if (sit_gpu_clip_contains_rect (self, offset, rect))
          return SIT_GPU_SHADER_CLIP_NONE;
        else
          return SIT_GPU_SHADER_CLIP_RECT;

      case SIT_GPU_CLIP_ROUNDED:
        if (sit_gpu_clip_contains_rect (self, offset, rect))
          return SIT_GPU_SHADER_CLIP_NONE;
        else
          return SIT_GPU_SHADER_CLIP_ROUNDED;

      case SIT_GPU_CLIP_ALL_CLIPPED:
      default:
        g_return_val_if_reached (SIT_GPU_SHADER_CLIP_NONE);
    }
}

