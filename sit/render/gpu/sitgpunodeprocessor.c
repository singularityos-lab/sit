#include "config.h"

#include "sitgpunodeprocessorprivate.h"

#include "sitgpuarithmeticopprivate.h"
#include "sitgpuborderopprivate.h"
#include "sitgpuboxshadowopprivate.h"
#include "sitgpublendmodeopprivate.h"
#include "sitgpublendopprivate.h"
#include "sitgpublitopprivate.h"
#include "sitgpubluropprivate.h"
#include "sitgpucacheprivate.h"
#include "sitgpucachedglyphprivate.h"
#include "sitgpucachedfillprivate.h"
#include "sitgpucachedstrokeprivate.h"
#include "sitgpuclearopprivate.h"
#include "sitgpuclipprivate.h"
#include "sitgpucolorizeopprivate.h"
#include "sitgpucolormatrixopprivate.h"
#include "sitgpucomponenttransferopprivate.h"
#include "sitgpucompositeopprivate.h"
#include "sitgpucoloropprivate.h"
#include "sitgpuconicgradientopprivate.h"
#include "sitgpuconvertbuiltinopprivate.h"
#include "sitgpuconvertcicpopprivate.h"
#include "sitgpuconvertopprivate.h"
#include "sitgpucrossfadeopprivate.h"
#include "sitgpudisplacementopprivate.h"
#include "sitgpudeviceprivate.h"
#include "sitgpuframeprivate.h"
#include "sitgpuglobalsopprivate.h"
#include "sitgpuimageprivate.h"
#include "sitgpulineargradientopprivate.h"
#include "sitgpumaskopprivate.h"
#include "sitgpumipmapopprivate.h"
#include "sitgpuradialgradientopprivate.h"
#include "sitgpurenderpassopprivate.h"
#include "sitgpuroundedcoloropprivate.h"
#include "sitgpuscissoropprivate.h"
#include "sitgputextureopprivate.h"
#include "sitgpuuploadopprivate.h"
#include "sitgpuutilsprivate.h"

#include "sitarithmeticnodeprivate.h"
#include "sitblendnodeprivate.h"
#include "sitblurnode.h"
#include "sitbordernodeprivate.h"
#include "sitcairoblurprivate.h"
#include "sitclipnode.h"
#include "sitcolormatrixnodeprivate.h"
#include "sitcolornodeprivate.h"
#include "sitcomponenttransfernodeprivate.h"
#include "sitcomponenttransferprivate.h"
#include "sitcompositenode.h"
#include "sitconicgradientnodeprivate.h"
#include "sitcontainernodeprivate.h"
#include "sitcrossfadenode.h"
#include "sitrenderdebugprivate.h"
#include "sitdebugnode.h"
#include "sitdisplacementnodeprivate.h"
#include "sitfillnode.h"
#include "sitinsetshadownodeprivate.h"
#include "sitisolationnode.h"
#include "sitlineargradientnodeprivate.h"
#include "sitmasknode.h"
#include "sitopacitynode.h"
#include "sitoutsetshadownodeprivate.h"
#include "sitpath.h"
#include "sitradialgradientnodeprivate.h"
#include "sitrectprivate.h"
#include "sitrendernodeprivate.h"
#include "sitrepeatnodeprivate.h"
#include "sitroundedclipnode.h"
#include "sitroundedrectprivate.h"
#include "sitshadownodeprivate.h"
#include "sitstrokenode.h"
#include "sitsubsurfacenode.h"
#include "sittextnodeprivate.h"
#include "sittexturenode.h"
#include "sittexturescalenode.h"
#include "sittransformnode.h"
#include "sittransformprivate.h"
#include "sitrenderprivate.h"

#include "sit/display/sitcolorstateprivate.h"
#include "sit/display/sitcairoprivate.h"
#include "sit/display/sitmemorytextureprivate.h"
#include "sit/display/sitrgbaprivate.h"
#include "sit/display/sitsubsurfaceprivate.h"
#include "sit/display/sittextureprivate.h"

/* the epsilon we allow pixels to be off due to rounding errors.
 * Chosen rather randomly.
 */
#define EPSILON 0.001

/* the amount of pixels for us to potentially save to warrant
 * carving out a rectangle for an extra render pass
 */
#define MIN_PIXELS_FOR_OCCLUSION_PASS 1000 * 100

/* the amount of the whole image for us to potentially save to warrant
 * carving out a rectangle for an extra render pass
 */
#define MIN_PERCENTAGE_FOR_OCCLUSION_PASS 10

/* A note about coordinate systems
 *
 * The rendering code keeps track of multiple coordinate systems to optimize rendering as
 * much as possible and in the coordinate system it makes most sense in.
 * Sometimes there are cases where GL requires a certain coordinate system, too.
 *
 * 1. the node coordinate system
 * This is the coordinate system of the rendernode. It is basically not used outside of
 * looking at the node and basically never hits the GPU (it does for paths). We immediately
 * convert it to:
 *
 * 2. the basic coordinate system
 * convert on CPU: NodeProcessor.offset
 * convert on GPU: ---
 * This is the coordinate system we emit vertex state in, the clip is tracked here.
 * The main benefit is that most transform nodes only change the offset, so we can avoid
 * updating any state in this coordinate system when that happens.
 *
 * 3. the scaled coordinate system
 * converts on CPU: NodeProcessor.scale
 * converts on GPU: SIT_GLOBAL_SCALE
 * This includes the current scale of the transform. It is usually equal to the scale factor
 * of the window we are rendering to (which is bad because devs without hidpi screens can
 * forget this and then everyone else will see bugs). We make decisions about pixel sizes in
 * this coordinate system, like picking glyphs from the glyph cache or the sizes of offscreens
 * for offscreen rendering.
 *
 * 4. the device coordinate system
 * converts on CPU: NodeProcessor.modelview
 * converts on GPU: ---
 * The scissor rect is tracked in this coordinate system. It represents the actual device pixels.
 * A bunch of optimizations (like glScissor() and glClear()) can be done here, so in the case
 * that modelview == NULL and we end up with integer coordinates (because pixels), we try to go
 * here.
 * This coordinate system does not exist on shaders as they rarely reason about pixels, and if
 * they need to, they can ask the fragment shader via gl_FragCoord.
 *
 * 5. the GL coordinate system
 * converts on CPU: NodeProcessor.projection
 * converts on GPU: SIT_GLOBAL_MVP (from scaled coordinate system)
 * This coordinate system is what GL (or Vulkan) expect coordinates to appear in, and is usually
 * (-1, -1) => (1, 1), but may be flipped etc depending on the render target. The CPU essentially
 * never uses it, other than to allow the vertex shaders to emit its vertices.
 */


typedef struct _SitGpuNodeProcessor SitGpuNodeProcessor;

typedef enum {
  /* The returned image will be sampled outside the bounds, so it is
   * important that it returns the right values.
   * In particular, opaque textures must ensure they return transparency
   * and images must not be contained in an atlas.
   */
  SIT_GPU_AS_IMAGE_SAMPLED_OUT_OF_BOUNDS = (1 << 0),
  /* The returned image needs to be the exact size of the given clip
   * rect, for example because it will be repeated.
   * In detail: out_bounds must equal clip_bounds
   */
  SIT_GPU_AS_IMAGE_EXACT_SIZE = (1 << 1),
} SitGpuAsImageFlags;

typedef enum {
  SIT_GPU_GLOBAL_MATRIX  = (1 << 0),
  SIT_GPU_GLOBAL_SCALE   = (1 << 1),
  SIT_GPU_GLOBAL_CLIP    = (1 << 2),
  SIT_GPU_GLOBAL_SCISSOR = (1 << 3),
  SIT_GPU_GLOBAL_BLEND   = (1 << 4),
} SitGpuGlobals;

struct _SitGpuNodeProcessor
{
  SitGpuFrame                   *frame;
  SitColorState                 *ccs;
  cairo_rectangle_int_t          scissor;
  SitGpuBlend                    blend;
  graphene_point_t               offset;
  graphene_matrix_t              projection;
  graphene_vec2_t                scale;
  SitTransform                  *modelview;
  SitGpuClip                     clip;
  float                          opacity;

  SitGpuGlobals                  pending_globals;
};

typedef struct _SitGpuFirstNodeInfo SitGpuFirstNodeInfo;

struct _SitGpuFirstNodeInfo
{
  SitGpuImage *target;
  cairo_rectangle_int_t extents;
  SitRenderPassType pass_type;
  gsize min_occlusion_pixels;
  float background_color[4];

  guint whole_area : 1;
  guint has_background : 1;
  guint has_started_rendering : 1;
};

static void             sit_gpu_node_processor_add_node_untracked       (SitGpuNodeProcessor            *self,
                                                                         SitRenderNode                  *node);
static gboolean         sit_gpu_node_processor_add_first_node           (SitGpuNodeProcessor            *self,
                                                                         SitGpuFirstNodeInfo            *info,
                                                                         SitRenderNode                  *node,
                                                                         gsize                           pos);
static SitGpuImage *    sit_gpu_get_node_as_image                       (SitGpuFrame                    *frame,
                                                                         SitGpuAsImageFlags              flags,
                                                                         SitColorState                  *ccs,
                                                                         const graphene_rect_t          *clip_bounds,
                                                                         const graphene_vec2_t          *scale,
                                                                         SitRenderNode                  *node,
                                                                         graphene_rect_t                *out_bounds);

static void
sit_gpu_node_processor_finish (SitGpuNodeProcessor *self)
{
  g_clear_pointer (&self->modelview, sit_transform_unref);
}

static void
sit_gpu_node_processor_init (SitGpuNodeProcessor         *self,
                             SitGpuFrame                 *frame,
                             SitGpuImage                 *target,
                             SitColorState               *ccs,
                             const cairo_rectangle_int_t *clip,
                             const graphene_rect_t       *viewport)
{
  gsize width, height;

  width = sit_gpu_image_get_width (target);
  height = sit_gpu_image_get_height (target);

  self->frame = frame;
  self->ccs = ccs;

  self->scissor = *clip;
  self->blend = SIT_GPU_BLEND_OVER;
  if (clip->x == 0 && clip->y == 0 && clip->width == width && clip->height == height)
    {
      sit_gpu_clip_init_empty (&self->clip, &GRAPHENE_RECT_INIT (0, 0, viewport->size.width, viewport->size.height));
    }
  else
    {
      float scale_x = viewport->size.width / width;
      float scale_y = viewport->size.height / height;
      sit_gpu_clip_init_empty (&self->clip,
                               &GRAPHENE_RECT_INIT (
                                   scale_x * clip->x,
                                   scale_y * clip->y,
                                   scale_x * clip->width,
                                   scale_y * clip->height
                               ));
    }

  self->modelview = NULL;
  sit_gpu_image_get_projection_matrix (target, &self->projection);
  graphene_vec2_init (&self->scale,
                      width / viewport->size.width,
                      height / viewport->size.height);
  self->offset = GRAPHENE_POINT_INIT (-viewport->origin.x,
                                      -viewport->origin.y);
  self->opacity = 1.0;
  self->pending_globals = SIT_GPU_GLOBAL_MATRIX | SIT_GPU_GLOBAL_SCALE | SIT_GPU_GLOBAL_CLIP | SIT_GPU_GLOBAL_SCISSOR | SIT_GPU_GLOBAL_BLEND;
}

static void
sit_gpu_node_processor_emit_globals_op (SitGpuNodeProcessor *self)
{
  graphene_matrix_t mvp;

  if (self->modelview)
    {
      sit_transform_to_matrix (self->modelview, &mvp);
      graphene_matrix_multiply (&mvp, &self->projection, &mvp);
    }
  else
    graphene_matrix_init_from_matrix (&mvp, &self->projection);

  sit_gpu_globals_op (self->frame,
                      &self->scale,
                      &mvp,
                      &self->clip.rect);

  self->pending_globals &= ~(SIT_GPU_GLOBAL_MATRIX | SIT_GPU_GLOBAL_SCALE | SIT_GPU_GLOBAL_CLIP);
}

static void
sit_gpu_node_processor_emit_scissor_op (SitGpuNodeProcessor *self)
{
  sit_gpu_scissor_op (self->frame,
                      &self->scissor);
  self->pending_globals &= ~SIT_GPU_GLOBAL_SCISSOR;
}

static void
sit_gpu_node_processor_emit_blend_op (SitGpuNodeProcessor *self)
{
  sit_gpu_blend_op (self->frame, self->blend);
  self->pending_globals &= ~SIT_GPU_GLOBAL_BLEND;
}

static void
sit_gpu_node_processor_sync_globals (SitGpuNodeProcessor *self,
                                     SitGpuGlobals        ignored)
{
  SitGpuGlobals required;

  required = self->pending_globals & ~ignored;

  if (required & (SIT_GPU_GLOBAL_MATRIX | SIT_GPU_GLOBAL_SCALE | SIT_GPU_GLOBAL_CLIP))
    sit_gpu_node_processor_emit_globals_op (self);
  if (required & SIT_GPU_GLOBAL_SCISSOR)
    sit_gpu_node_processor_emit_scissor_op (self);
  if (required & SIT_GPU_GLOBAL_BLEND)
    sit_gpu_node_processor_emit_blend_op (self);
}

static SitGpuImage *
create_offscreen_image (SitGpuFrame     *frame,
                        gboolean         with_mipmap,
                        SitMemoryFormat  format,
                        gboolean         is_srgb,
                        gsize            width,
                        gsize            height)
{
  SitGpuImage *result;
  SitDebugProfile *profile;

  result = sit_gpu_device_create_offscreen_image (sit_gpu_frame_get_device (frame),
                                                  with_mipmap,
                                                  format,
                                                  is_srgb,
                                                  width,
                                                  height);
  if (result == NULL)
    return NULL;

  profile = sit_gpu_frame_get_profile (frame);
  if (profile)
    {
      profile->self.n_offscreens++;
      profile->self.offscreen_pixels += width * height;
    }

  return result;
}
     
static SitGpuImage *
sit_gpu_node_processor_init_draw (SitGpuNodeProcessor   *self,
                                  SitGpuFrame           *frame,
                                  SitColorState         *ccs,
                                  SitMemoryDepth         depth,
                                  const graphene_vec2_t *scale,
                                  const graphene_rect_t *viewport)
{
  SitGpuImage *image;
  cairo_rectangle_int_t area;

  area.x = 0;
  area.y = 0;
  area.width = MAX (1, ceilf (graphene_vec2_get_x (scale) * viewport->size.width - EPSILON));
  area.height = MAX (1, ceilf (graphene_vec2_get_y (scale) * viewport->size.height - EPSILON));

  image = create_offscreen_image (frame,
                                  FALSE,
                                  sit_memory_depth_get_format (depth),
                                  sit_memory_depth_is_srgb (depth),
                                  area.width, area.height);
  if (image == NULL)
    return NULL;

  sit_gpu_node_processor_init (self,
                               frame,
                               image,
                               ccs,
                               &area,
                               viewport);

  sit_gpu_render_pass_begin_op (frame,
                                image,
                                &area,
                                SIT_GPU_LOAD_OP_CLEAR,
                                SIT_VEC4_TRANSPARENT,
                                SIT_RENDER_PASS_OFFSCREEN);

  return image;
}

static void
sit_gpu_node_processor_finish_draw (SitGpuNodeProcessor *self,
                                    SitGpuImage         *image)
{
  sit_gpu_render_pass_end_op (self->frame,
                              image,
                              SIT_RENDER_PASS_OFFSCREEN);

  sit_gpu_node_processor_finish (self);
}

static void
extract_scale_from_transform (SitTransform *transform,
                              float        *out_scale_x,
                              float        *out_scale_y)
{
  switch (sit_transform_get_fine_category (transform))
    {
    default:
      g_assert_not_reached ();
    case SIT_FINE_TRANSFORM_CATEGORY_IDENTITY:
    case SIT_FINE_TRANSFORM_CATEGORY_2D_TRANSLATE:
      *out_scale_x = 1.0f;
      *out_scale_y = 1.0f;
      return;

    case SIT_FINE_TRANSFORM_CATEGORY_2D_AFFINE:
      {
        float scale_x, scale_y, dx, dy;
        sit_transform_to_affine (transform, &scale_x, &scale_y, &dx, &dy);
        *out_scale_x = scale_x;
        *out_scale_y = scale_y;
      }
      return;

    case SIT_FINE_TRANSFORM_CATEGORY_2D_NEGATIVE_AFFINE:
    case SIT_FINE_TRANSFORM_CATEGORY_2D_DIHEDRAL:
    case SIT_FINE_TRANSFORM_CATEGORY_2D:
      {
        float skew_x, skew_y, scale_x, scale_y, angle, dx, dy;
        sit_transform_to_2d_components (transform,
                                        &skew_x, &skew_y,
                                        &scale_x, &scale_y,
                                        &angle,
                                        &dx, &dy);
        *out_scale_x = fabs (scale_x);
        *out_scale_y = fabs (scale_y);
      }
      return;

    case SIT_FINE_TRANSFORM_CATEGORY_UNKNOWN:
    case SIT_FINE_TRANSFORM_CATEGORY_ANY:
    case SIT_FINE_TRANSFORM_CATEGORY_3D:
      {
        graphene_quaternion_t rotation;
        graphene_matrix_t matrix;
        graphene_vec4_t perspective;
        graphene_vec3_t translation;
        graphene_vec3_t matrix_scale;
        graphene_vec3_t shear;

        sit_transform_to_matrix (transform, &matrix);
        graphene_matrix_decompose (&matrix,
                                   &translation,
                                   &matrix_scale,
                                   &rotation,
                                   &shear,
                                   &perspective);

        *out_scale_x = fabs (graphene_vec3_get_x (&matrix_scale));
        *out_scale_y = fabs (graphene_vec3_get_y (&matrix_scale));
      }
      return;
    }
}

static gboolean
sit_gpu_node_processor_rect_clip_to_device (SitGpuNodeProcessor   *self,
                                            const graphene_rect_t *src,
                                            graphene_rect_t       *dest)
{
  graphene_rect_t transformed;
  float scale_x = graphene_vec2_get_x (&self->scale);
  float scale_y = graphene_vec2_get_y (&self->scale);

  switch (sit_transform_get_fine_category (self->modelview))
    {
    case SIT_FINE_TRANSFORM_CATEGORY_UNKNOWN:
    case SIT_FINE_TRANSFORM_CATEGORY_ANY:
    case SIT_FINE_TRANSFORM_CATEGORY_3D:
    case SIT_FINE_TRANSFORM_CATEGORY_2D:
      return FALSE;

    case SIT_FINE_TRANSFORM_CATEGORY_2D_DIHEDRAL:
    case SIT_FINE_TRANSFORM_CATEGORY_2D_NEGATIVE_AFFINE:
    case SIT_FINE_TRANSFORM_CATEGORY_2D_AFFINE:
    case SIT_FINE_TRANSFORM_CATEGORY_2D_TRANSLATE:
      sit_transform_transform_bounds (self->modelview, src, &transformed);
      src = &transformed;
      break;

    case SIT_FINE_TRANSFORM_CATEGORY_IDENTITY:
    default:
      break;
    }

  dest->origin.x = src->origin.x * scale_x;
  dest->origin.y = src->origin.y * scale_y;
  dest->size.width = src->size.width * scale_x;
  dest->size.height = src->size.height * scale_y;

  return TRUE;
}

static gboolean
sit_gpu_node_processor_rect_device_to_clip (SitGpuNodeProcessor   *self,
                                            const graphene_rect_t *src,
                                            graphene_rect_t       *dest)
{
  graphene_rect_t transformed;
  float scale_x = graphene_vec2_get_x (&self->scale);
  float scale_y = graphene_vec2_get_y (&self->scale);

  switch (sit_transform_get_fine_category (self->modelview))
    {
    case SIT_FINE_TRANSFORM_CATEGORY_UNKNOWN:
    case SIT_FINE_TRANSFORM_CATEGORY_ANY:
    case SIT_FINE_TRANSFORM_CATEGORY_3D:
    case SIT_FINE_TRANSFORM_CATEGORY_2D:
      return FALSE;

    case SIT_FINE_TRANSFORM_CATEGORY_2D_DIHEDRAL:
    case SIT_FINE_TRANSFORM_CATEGORY_2D_NEGATIVE_AFFINE:
    case SIT_FINE_TRANSFORM_CATEGORY_2D_AFFINE:
    case SIT_FINE_TRANSFORM_CATEGORY_2D_TRANSLATE:
      {
        SitTransform *inverse = sit_transform_invert (sit_transform_ref (self->modelview));
        g_return_val_if_fail (inverse != NULL, FALSE);
        sit_transform_transform_bounds (inverse, src, &transformed);
        sit_transform_unref (inverse);
        src = &transformed;
      }
      break;

    case SIT_FINE_TRANSFORM_CATEGORY_IDENTITY:
    default:
      break;
    }

  dest->origin.x = src->origin.x / scale_x;
  dest->origin.y = src->origin.y / scale_y;
  dest->size.width = src->size.width / scale_x;
  dest->size.height = src->size.height / scale_y;

  return TRUE;
}

static gboolean
sit_gpu_node_processor_rect_to_device_shrink (SitGpuNodeProcessor   *self,
                                              const graphene_rect_t *rect,
                                              cairo_rectangle_int_t *int_rect)
{
  graphene_rect_t tmp;

  sit_rect_init_offset (&tmp, rect, &self->offset);

  if (!sit_gpu_node_processor_rect_clip_to_device (self, &tmp, &tmp))
    return FALSE;

  return sit_rect_to_cairo_shrink (&tmp, int_rect);
}

static gboolean
sit_gpu_node_processor_rect_is_integer (SitGpuNodeProcessor   *self,
                                        const graphene_rect_t *rect,
                                        cairo_rectangle_int_t *int_rect)
{
  graphene_rect_t tmp;

  if (!sit_gpu_node_processor_rect_clip_to_device (self, rect, &tmp))
    return FALSE;

  if (!sit_rect_to_cairo_shrink (&tmp, int_rect))
    return FALSE;

  return int_rect->x == tmp.origin.x
      && int_rect->y == tmp.origin.y
      && int_rect->width == tmp.size.width
      && int_rect->height == tmp.size.height;
}

static void
sit_gpu_node_processor_get_clip_bounds (SitGpuNodeProcessor *self,
                                        graphene_rect_t     *out_bounds)
{
  graphene_rect_t scissor;

  if (sit_gpu_node_processor_rect_device_to_clip (self,
                                                  &SIT_RECT_INIT_CAIRO (&self->scissor),
                                                  &scissor))
    {
      if (!sit_rect_intersection (&scissor, &self->clip.rect.bounds, out_bounds))
        {
          g_warning ("Clipping is broken, everything is clipped, but we didn't early-exit.");
          *out_bounds = self->clip.rect.bounds;
        }
    }
  else
    {
      *out_bounds = self->clip.rect.bounds;
    }

  out_bounds->origin.x -= self->offset.x;
  out_bounds->origin.y -= self->offset.y;
}
 
static gboolean G_GNUC_WARN_UNUSED_RESULT
sit_gpu_node_processor_clip_node_bounds (SitGpuNodeProcessor *self,
                                         SitRenderNode       *node,
                                         graphene_rect_t     *out_bounds)
{
  graphene_rect_t tmp;

  sit_gpu_node_processor_get_clip_bounds (self, &tmp);
  
  if (!sit_rect_intersection (&tmp, &node->bounds, out_bounds))
    return FALSE;

  return TRUE;
}

static gboolean G_GNUC_WARN_UNUSED_RESULT
sit_gpu_node_processor_clip_node_bounds_and_snap_to_grid (SitGpuNodeProcessor *self,
                                                          SitRenderNode *node,
                                                          graphene_rect_t *out_bounds)
{
  graphene_rect_t tmp;

  sit_gpu_node_processor_get_clip_bounds (self, &tmp);

  if (!sit_rect_intersection (&tmp, &node->bounds, out_bounds))
    return FALSE;

  if (!sit_rect_snap_to_grid (out_bounds, &self->scale, &self->offset, out_bounds))
    return FALSE;

  return TRUE;
}

static SitColorState *
sit_gpu_get_acs_for_builtin (SitColorState *builtin)
{
  switch (SIT_BUILTIN_COLOR_STATE_ID (builtin))
    {
    case SIT_BUILTIN_COLOR_STATE_ID_OKLAB:
    case SIT_BUILTIN_COLOR_STATE_ID_OKLCH:
      return SIT_COLOR_STATE_SRGB_LINEAR;

    case SIT_BUILTIN_COLOR_STATE_N_IDS:
    default:
      g_assert_not_reached ();
      return NULL;
    }
}

static SitColorState *
sit_gpu_get_acs_for_cicp (SitColorState *cicp,
                          SitColorState *ccs)
{
  switch (SIT_DEFAULT_COLOR_STATE_ID (ccs))
    {
      case SIT_COLOR_STATE_ID_SRGB:
      case SIT_COLOR_STATE_ID_SRGB_LINEAR:
        return SIT_COLOR_STATE_SRGB_LINEAR;

      case SIT_COLOR_STATE_ID_REC2100_PQ:
      case SIT_COLOR_STATE_ID_REC2100_LINEAR:
        return SIT_COLOR_STATE_REC2100_LINEAR;

    case SIT_COLOR_STATE_N_IDS:
    default:
      g_assert_not_reached ();
      return NULL;
    }
}

static void
sit_gpu_node_processor_image_op (SitGpuNodeProcessor   *self,
                                 SitGpuImage           *image,
                                 SitColorState         *image_color_state,
                                 SitGpuSampler          sampler,
                                 const graphene_rect_t *rect,
                                 const graphene_rect_t *tex_rect)
{
  SitGpuImage *copy = NULL;

  g_assert (self->pending_globals == 0);

  if (SIT_IS_BUILTIN_COLOR_STATE (image_color_state))
    {
      sit_gpu_convert_builtin_op (self->frame,
                                  sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, rect),
                                  self->ccs,
                                  sit_gpu_get_acs_for_builtin (image_color_state),
                                  self->opacity,
                                  &self->offset,
                                  image,
                                  sampler,
                                  SIT_BUILTIN_COLOR_STATE_ID (image_color_state),
                                  self->opacity < 1.0f,
                                  FALSE,
                                  FALSE,
                                  rect,
                                  tex_rect);
    }
  else if (!SIT_IS_DEFAULT_COLOR_STATE (image_color_state))
    {
      const SitCicp *cicp = sit_color_state_get_cicp (image_color_state);

      g_assert (cicp != NULL);

      sit_gpu_convert_cicp_op (self->frame,
                               sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, rect),
                               self->ccs,
                               sit_gpu_get_acs_for_cicp (image_color_state, self->ccs),
                               self->opacity,
                               &self->offset,
                               image,
                               sampler,
                               self->opacity < 1.0f,
                               TRUE,
                               FALSE,
                               rect,
                               tex_rect,
                               cicp->color_primaries,
                               cicp->transfer_function,
                               cicp->matrix_coefficients,
                               cicp->range == SIT_CICP_RANGE_NARROW ? 0 : 1);
    }
  else if (sit_gpu_image_get_shader_op (image) != SIT_SHADER_DEFAULT ||
           self->opacity < 1.0 ||
           !sit_color_state_equal (image_color_state, self->ccs))
    {
      sit_gpu_convert_op (self->frame,
                          sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, rect),
                          self->ccs,
                          TRUE,
                          image_color_state,
                          self->opacity,
                          &self->offset,
                          image,
                          sampler,
                          self->opacity < 1.0f,
                          rect,
                          tex_rect);
    }
  else
    {
      sit_gpu_texture_op (self->frame,
                          sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, rect),
                          self->ccs,
                          &self->offset,
                          image,
                          sampler,
                          rect,
                          tex_rect);
    }

  g_clear_object (&copy);
}

static SitGpuImage *
sit_gpu_node_processor_create_offscreen (SitGpuFrame           *frame,
                                         SitColorState         *ccs,
                                         const graphene_vec2_t *scale,
                                         const graphene_rect_t *viewport,
                                         SitRenderNode         *node)
{
  SitGpuImage *image;
  cairo_rectangle_int_t area;
  SitMemoryDepth depth;

  area.x = 0;
  area.y = 0;
  area.width = MAX (1, ceilf (graphene_vec2_get_x (scale) * viewport->size.width - EPSILON));
  area.height = MAX (1, ceilf (graphene_vec2_get_y (scale) * viewport->size.height - EPSILON));

  depth = sit_memory_depth_merge (sit_color_state_get_depth (ccs),
                                  sit_render_node_get_preferred_depth (node));

  image = create_offscreen_image (frame,
                                  FALSE,
                                  sit_memory_depth_get_format (depth),
                                  sit_memory_depth_is_srgb (depth),
                                  area.width, area.height);
  if (image == NULL)
    return NULL;

  sit_gpu_node_processor_process (frame,
                                  image,
                                  ccs,
                                  cairo_region_create_rectangle (&area),
                                  node,
                                  viewport,
                                  SIT_RENDER_PASS_OFFSCREEN);

  return image;
}

static void
sit_gpu_node_processor_add_node (SitGpuNodeProcessor *self,
                                 SitRenderNode       *node,
                                 gsize                pos)
{
  sit_gpu_frame_start_node (self->frame, node, pos);

  sit_gpu_node_processor_add_node_untracked (self, node);

  sit_gpu_frame_end_node (self->frame);
}

static SitGpuImage *
sit_gpu_get_node_as_image_via_offscreen (SitGpuFrame           *frame,
                                         SitGpuAsImageFlags     flags,
                                         SitColorState         *ccs,
                                         const graphene_rect_t *clip_bounds,
                                         const graphene_vec2_t *scale,
                                         SitRenderNode         *node,
                                         graphene_rect_t       *out_bounds)
{
  SitGpuImage *result;

  SIT_RENDER_NOTE (FALLBACK, "Offscreening node '%s'", g_type_name_from_instance ((GTypeInstance *) node));
  result = sit_gpu_node_processor_create_offscreen (frame,
                                                    ccs,
                                                    scale,
                                                    clip_bounds,
                                                    node);

  *out_bounds = *clip_bounds;
  return result;
}

/*
 * sit_gpu_node_copy_image:
 * @frame: The frame the image will be copied in
 * @ccs: color state the copy will be in
 * @image: (transfer full): The image to copy
 * @prepare_mipmap: If the copied image should reserve space for
 *   mipmaps
 *
 * Generates a copy of @image, but makes the copy premultiplied and potentially
 * reserves space for mipmaps.
 *
 * Returns: (transfer full): The copy of the image.
 **/
static SitGpuImage *
sit_gpu_copy_image (SitGpuFrame   *frame,
                    SitColorState *ccs,
                    SitGpuImage   *image,
                    SitColorState *image_cs,
                    gboolean       prepare_mipmap)
{
  SitGpuImage *copy;
  gsize width, height;
  SitGpuImageFlags flags;
  SitMemoryDepth depth;

  width = sit_gpu_image_get_width (image);
  height = sit_gpu_image_get_height (image);
  flags = sit_gpu_image_get_flags (image);
  depth = sit_memory_format_get_depth (sit_gpu_image_get_format (image),
                                       sit_gpu_image_get_conversion (image) == SIT_GPU_CONVERSION_SRGB);
  depth = sit_memory_depth_merge (depth, sit_color_state_get_depth (ccs));

  copy = create_offscreen_image (frame,
                                 prepare_mipmap,
                                 sit_memory_depth_get_format (depth),
                                 sit_memory_depth_is_srgb (depth),
                                 width, height);

  if (sit_gpu_frame_should_optimize (frame, SIT_GPU_OPTIMIZE_BLIT) &&
      (flags & (SIT_GPU_IMAGE_BLIT | SIT_GPU_IMAGE_FILTERABLE)) == (SIT_GPU_IMAGE_FILTERABLE | SIT_GPU_IMAGE_BLIT) &&
      sit_gpu_image_get_shader_op (image) == SIT_SHADER_DEFAULT &&
      sit_color_state_equal (ccs, image_cs))
    {
      sit_gpu_blit_op (frame,
                       image,
                       copy,
                       &(cairo_rectangle_int_t) { 0, 0, width, height },
                       &(cairo_rectangle_int_t) { 0, 0, width, height },
                       SIT_GPU_BLIT_NEAREST);
    }
  else
    {
      SitGpuNodeProcessor other;
      graphene_rect_t rect = GRAPHENE_RECT_INIT (0, 0, width, height);

      sit_gpu_node_processor_init (&other,
                                   frame,
                                   copy,
                                   ccs,
                                   &(cairo_rectangle_int_t) { 0, 0, width, height },
                                   &rect);

      sit_gpu_render_pass_begin_op (other.frame,
                                    copy,
                                    &(cairo_rectangle_int_t) { 0, 0, width, height },
                                    SIT_GPU_LOAD_OP_DONT_CARE,
                                    NULL,
                                    SIT_RENDER_PASS_OFFSCREEN);

      other.blend = SIT_GPU_BLEND_NONE;
      other.pending_globals |= SIT_GPU_GLOBAL_BLEND;
      sit_gpu_node_processor_sync_globals (&other, 0);

      sit_gpu_node_processor_image_op (&other,
                                       image,
                                       image_cs,
                                       SIT_GPU_SAMPLER_DEFAULT,
                                       &rect,
                                       &rect);

      sit_gpu_render_pass_end_op (other.frame,
                                  copy,
                                  SIT_RENDER_PASS_OFFSCREEN);

      sit_gpu_node_processor_finish (&other);
    }

  g_object_unref (image);

  return copy;
}

static SitGpuImage *
sit_gpu_node_processor_get_node_as_image_untracked (SitGpuNodeProcessor   *self,
                                                    SitGpuAsImageFlags     flags,
                                                    const graphene_rect_t *clip_bounds,
                                                    SitRenderNode         *node,
                                                    graphene_rect_t       *out_bounds)
{
  graphene_rect_t clip;

  if (flags & SIT_GPU_AS_IMAGE_EXACT_SIZE)
    {
      if (clip_bounds == NULL)
        clip = node->bounds;
      else
        clip = *clip_bounds;
    }
  else
    {
      if (clip_bounds == NULL)
        {
          if (!sit_gpu_node_processor_clip_node_bounds (self, node, &clip))
            return NULL;
        }
      else
        {
          if (!sit_rect_intersection (clip_bounds, &node->bounds, &clip))
            return NULL;
        }
      if (!sit_rect_snap_to_grid (&clip, &self->scale, &self->offset, &clip))
        return NULL;
    }

  return sit_gpu_get_node_as_image (self->frame,
                                    flags,
                                    self->ccs,
                                    &clip,
                                    &self->scale,
                                    node,
                                    out_bounds);
}

/*
 * sit_gpu_node_processor_get_node_as_image:
 * @self: a node processor
 * @flags: flags for the image
 * @clip_bounds: (nullable): clip rectangle to use or NULL to use
 *   the current clip
 * @node: the node to turn into an image
 * @pos: position of the node in the parent for tracking purposes or
 *   -1 to not do tracking
 * @out_bounds: bounds of the the image in node space
 *
 * Generates an image for the given node. The image is restricted to the
 * region in the clip bounds.
 *
 * The resulting image is guaranteed to be premultiplied.
 *
 * Returns: (nullable): The node as an image or %NULL if the node is fully
 *     clipped
 **/
static SitGpuImage *
sit_gpu_node_processor_get_node_as_image (SitGpuNodeProcessor   *self,
                                          SitGpuAsImageFlags     flags,
                                          const graphene_rect_t *clip_bounds,
                                          SitRenderNode         *node,
                                          gsize                  pos,
                                          graphene_rect_t       *out_bounds)
{
  SitGpuImage *result;

  sit_gpu_frame_start_node (self->frame, node, pos);

  result = sit_gpu_node_processor_get_node_as_image_untracked (self,
                                                               flags,
                                                               clip_bounds,
                                                               node,
                                                               out_bounds);

  sit_gpu_frame_end_node (self->frame);

  return result;
}

static void
sit_gpu_node_processor_blur_op (SitGpuNodeProcessor       *self,
                                const graphene_rect_t     *rect,
                                const graphene_point_t    *shadow_offset,
                                float                      blur_radius,
                                const SitColor            *shadow_color,
                                SitGpuImage               *source_image,
                                SitMemoryDepth             source_depth,
                                const graphene_rect_t     *source_rect)
{
  SitGpuNodeProcessor other;
  SitGpuImage *intermediate;
  graphene_vec2_t direction;
  graphene_rect_t clip_rect, intermediate_rect;
  graphene_point_t real_offset;
  float clip_radius;

  clip_radius = sit_cairo_blur_compute_pixels (blur_radius / 2.0);

  /* FIXME: Handle clip radius growing the clip too much */
  sit_gpu_node_processor_get_clip_bounds (self, &clip_rect);
  clip_rect.origin.x -= shadow_offset->x;
  clip_rect.origin.y -= shadow_offset->y;
  graphene_rect_inset (&clip_rect, 0.f, -clip_radius);
  if (!sit_rect_intersection (rect, &clip_rect, &intermediate_rect))
    return;

  if (!sit_rect_snap_to_grid (&intermediate_rect, &self->scale, &self->offset, &intermediate_rect))
    return;

  intermediate = sit_gpu_node_processor_init_draw (&other,
                                                   self->frame,
                                                   self->ccs,
                                                   source_depth,
                                                   &self->scale,
                                                   &intermediate_rect);
  g_return_if_fail (intermediate != NULL);

  sit_gpu_node_processor_sync_globals (&other, 0);

  graphene_vec2_init (&direction, blur_radius, 0.0f);
  sit_gpu_blur_op (other.frame,
                   sit_gpu_clip_get_shader_clip (&other.clip, &other.offset, &intermediate_rect),
                   other.ccs,
                   other.ccs,
                   1.0f,
                   &other.offset,
                   source_image,
                   SIT_GPU_SAMPLER_TRANSPARENT,
                   FALSE,
                   &intermediate_rect,
                   &(SitColor) { .color_state = other.ccs, .values = { 1, 1, 1, 1 } }, /* doesn't matter */
                   source_rect,
                   &direction);

  sit_gpu_node_processor_finish_draw (&other, intermediate);

  real_offset = GRAPHENE_POINT_INIT (self->offset.x + shadow_offset->x,
                                     self->offset.y + shadow_offset->y);
  graphene_vec2_init (&direction, 0.0f, blur_radius);
  if (shadow_color)
    {
      sit_gpu_blur_op (self->frame,
                       sit_gpu_clip_get_shader_clip (&self->clip, &real_offset, rect),
                       self->ccs,
                       sit_gpu_color_states_find (self->ccs, shadow_color),
                       1.0f,
                       &real_offset,
                       intermediate,
                       SIT_GPU_SAMPLER_TRANSPARENT,
                       TRUE,
                       rect,
                       shadow_color,
                       &intermediate_rect,
                       &direction);
    }
  else
    {
      sit_gpu_blur_op (self->frame,
                       sit_gpu_clip_get_shader_clip (&self->clip, &real_offset, rect),
                       self->ccs,
                       self->ccs,
                       1.0f,
                       &real_offset,
                       intermediate,
                       SIT_GPU_SAMPLER_TRANSPARENT,
                       FALSE,
                       rect,
                       &(SitColor) { .color_state = other.ccs, .values = { 1, 1, 1, 1 } }, /* doesn't matter */
                       &intermediate_rect,
                       &direction);
    }

  g_object_unref (intermediate);
}

static void
sit_gpu_node_processor_add_cairo_node (SitGpuNodeProcessor *self,
                                       SitRenderNode       *node)
{
  SitGpuImage *image;
  graphene_rect_t clipped_bounds;

  if (!sit_gpu_node_processor_clip_node_bounds_and_snap_to_grid (self, node, &clipped_bounds))
    return;

  sit_gpu_node_processor_sync_globals (self, 0);

  image = sit_gpu_upload_cairo_op (self->frame,
                                   &self->scale,
                                   &clipped_bounds,
                                   (SitGpuCairoFunc) sit_render_node_draw_fallback,
                                   sit_render_node_ref (node),
                                   (GDestroyNotify) sit_render_node_unref);

  sit_gpu_node_processor_image_op (self,
                                   image,
                                   SIT_COLOR_STATE_SRGB,
                                   SIT_GPU_SAMPLER_DEFAULT,
                                   &node->bounds,
                                   &clipped_bounds);
}

static void
sit_gpu_node_processor_add_with_offscreen (SitGpuNodeProcessor *self,
                                           SitRenderNode       *node)
{
  SitGpuImage *image;
  graphene_rect_t tex_rect;

  sit_gpu_node_processor_sync_globals (self, 0);

  image = sit_gpu_node_processor_get_node_as_image_untracked (self,
                                                              0,
                                                              NULL,
                                                              node,
                                                              &tex_rect);
  if (image == NULL)
    return;

  sit_gpu_node_processor_image_op (self,
                                   image,
                                   self->ccs,
                                   SIT_GPU_SAMPLER_DEFAULT,
                                   &node->bounds,
                                   &tex_rect);

  g_object_unref (image);
}

static void
sit_gpu_node_processor_add_node_clipped (SitGpuNodeProcessor   *self,
                                         SitRenderNode         *node,
                                         gsize                  pos,
                                         const graphene_rect_t *clip_bounds)
{
  SitGpuClip old_clip;
  graphene_rect_t clip;
  cairo_rectangle_int_t scissor;

  if (sit_rect_contains_rect (clip_bounds, &node->bounds))
    {
      sit_gpu_node_processor_add_node (self, node, pos);
      return;
    }

  sit_rect_init_offset (&clip, clip_bounds, &self->offset);

  sit_gpu_clip_init_copy (&old_clip, &self->clip);

  /* Check if we can use scissoring for the clip */
  if (sit_gpu_node_processor_rect_is_integer (self, &clip, &scissor))
    {
      cairo_rectangle_int_t old_scissor;

      if (!sit_rectangle_intersect (&scissor, &self->scissor, &scissor))
        return;

      old_scissor = self->scissor;

      if (sit_gpu_clip_intersect_rect (&self->clip, &old_clip, &clip))
        {
          if (self->clip.type == SIT_GPU_CLIP_ALL_CLIPPED)
            {
              sit_gpu_clip_init_copy (&self->clip, &old_clip);
              return;
            }
          else if ((self->clip.type == SIT_GPU_CLIP_RECT || self->clip.type == SIT_GPU_CLIP_CONTAINED) &&
                   sit_rect_contains_rect (&self->clip.rect.bounds, &clip))
            {
              self->clip.type = SIT_GPU_CLIP_NONE;
            }

          self->scissor = scissor;
          self->pending_globals |= SIT_GPU_GLOBAL_SCISSOR | SIT_GPU_GLOBAL_CLIP;

          sit_gpu_node_processor_add_node (self, node, pos);

          sit_gpu_clip_init_copy (&self->clip, &old_clip);
          self->scissor = old_scissor;
          self->pending_globals |= SIT_GPU_GLOBAL_SCISSOR | SIT_GPU_GLOBAL_CLIP;
        }
      else
        {
          self->scissor = scissor;
          self->pending_globals |= SIT_GPU_GLOBAL_SCISSOR;

          sit_gpu_clip_init_copy (&self->clip, &old_clip);

          sit_gpu_node_processor_add_node (self, node, pos);

          self->scissor = old_scissor;
          self->pending_globals |= SIT_GPU_GLOBAL_SCISSOR;
        }
    }
  else
    {
      graphene_rect_t scissored_clip;

      if (sit_gpu_node_processor_rect_device_to_clip (self,
                                                      &SIT_RECT_INIT_CAIRO (&self->scissor),
                                                      &scissored_clip))
        {
          if (!sit_rect_intersection (&scissored_clip, &clip, &clip))
            {
              sit_gpu_clip_init_copy (&self->clip, &old_clip);
              return;
            }
        }

      if (!sit_gpu_clip_intersect_rect (&self->clip, &old_clip, &clip))
        {
          SitGpuImage *image;
          graphene_rect_t bounds, tex_rect;

          sit_gpu_clip_init_copy (&self->clip, &old_clip);
          sit_gpu_node_processor_sync_globals (self, 0);

          if (sit_gpu_node_processor_clip_node_bounds (self, node, &bounds) &&
              sit_rect_intersection (&bounds, clip_bounds, &bounds))
            image = sit_gpu_node_processor_get_node_as_image (self,
                                                              0,
                                                              &bounds,
                                                              node,
                                                              pos,
                                                              &tex_rect);
          else
            image = NULL;
          if (image)
            {
              sit_gpu_node_processor_image_op (self,
                                               image,
                                               self->ccs,
                                               SIT_GPU_SAMPLER_DEFAULT,
                                               &bounds,
                                               &tex_rect);
              g_object_unref (image);
            }
          return;
        }

      if (self->clip.type == SIT_GPU_CLIP_ALL_CLIPPED)
        {
          sit_gpu_clip_init_copy (&self->clip, &old_clip);
          return;
        }

      self->pending_globals |= SIT_GPU_GLOBAL_CLIP;

      sit_gpu_node_processor_add_node (self, node, pos);

      sit_gpu_clip_init_copy (&self->clip, &old_clip);
      self->pending_globals |= SIT_GPU_GLOBAL_CLIP;
    }
}

static void
sit_gpu_node_processor_add_clip_node (SitGpuNodeProcessor *self,
                                      SitRenderNode       *node)
{
  sit_gpu_node_processor_add_node_clipped (self,
                                           sit_clip_node_get_child (node),
                                           0,
                                           sit_clip_node_get_clip (node));
}

/*
 * sit_gpu_first_node_begin_rendering:
 * @self: The node processor
 * @info: The first node info
 * @clear_color: (nullable): The color to clear to
 *
 * Begins rendering the given scissor rect and if given clears the background
 * to the given clear color.
 **/
static void
sit_gpu_first_node_begin_rendering (SitGpuNodeProcessor *self,
                                    SitGpuFirstNodeInfo *info,
                                    float                clear_color[4])
{
  SitDebugProfile *profile;

  profile = sit_gpu_frame_get_profile (self->frame);
  if (profile)
    {
      profile->self.n_bases++;
      profile->self.base_pixels += self->scissor.width * self->scissor.height;
    }

  if (info->has_started_rendering)
    {
      if (clear_color &&
          (!info->has_background ||
           (info->has_background &&
            (clear_color[0] != info->background_color[0] ||
             clear_color[1] != info->background_color[1] ||
             clear_color[2] != info->background_color[2] ||
             clear_color[3] != info->background_color[3]))))
        {
          sit_gpu_clear_op (self->frame, &self->scissor, clear_color);
        }
    }
  else
    {
      SitGpuLoadOp load_op;

      if (!info->whole_area)
        {
          info->has_background = FALSE;
          load_op = SIT_GPU_LOAD_OP_LOAD;
        }
      else if (clear_color)
        {
          info->background_color[0] = clear_color[0];
          info->background_color[1] = clear_color[1];
          info->background_color[2] = clear_color[2];
          info->background_color[3] = clear_color[3];
          info->has_background = TRUE;
          load_op = SIT_GPU_LOAD_OP_CLEAR;
        }
      else
        {
          info->has_background = FALSE;
          load_op = SIT_GPU_LOAD_OP_DONT_CARE;
        }

      info->has_started_rendering = TRUE;
      sit_gpu_render_pass_begin_op (self->frame,
                                    info->target,
                                    &info->extents,
                                    load_op,
                                    clear_color,
                                    info->pass_type);

      if (!info->whole_area && clear_color)
        sit_gpu_clear_op (self->frame, &self->scissor, clear_color);
    }
}

/*
 * sit_gpu_node_processor_clip_first_node:
 * @self: the nodeprocessor
 * @info: the first pass info
 * @opaque: an opaque rectangle to clip to
 *
 * Shrinks the clip during a first node determination to only cover
 * the passed in opaque rect - or rather its intersection with the
 * previous clip.
 *
 * This can fail if the resulting scissor rect would be smaller than
 * min_occlusion_pixels and not warrant an occlusion pass.
 *
 * Adjusts scissor rect and clip, when not starting a first node,
 * you need to revert them.
 *
 * Returns: TRUE if the adjustment was successful.
 **/
static gboolean
sit_gpu_node_processor_clip_first_node (SitGpuNodeProcessor   *self,
                                        SitGpuFirstNodeInfo   *info,
                                        const graphene_rect_t *opaque)
{
  cairo_rectangle_int_t device_clip;
  graphene_rect_t rect;

  if (!sit_gpu_node_processor_rect_to_device_shrink (self, opaque, &device_clip) ||
      !sit_rectangle_intersect (&device_clip, &self->scissor, &device_clip) ||
      device_clip.width * device_clip.height < info->min_occlusion_pixels)
    return FALSE;

  self->scissor = device_clip;

  sit_gpu_node_processor_rect_device_to_clip (self,
                                              &SIT_RECT_INIT_CAIRO (&device_clip),
                                              &rect);
  sit_gpu_clip_init_empty (&self->clip, &rect);

  return TRUE;
}

static gboolean
sit_gpu_node_processor_add_first_node_clipped (SitGpuNodeProcessor   *self,
                                               SitGpuFirstNodeInfo   *info,
                                               const graphene_rect_t *clip,
                                               SitRenderNode         *node,
                                               gsize                  pos)
{
  SitGpuClip old_clip;
  cairo_rectangle_int_t old_scissor;

  old_scissor = self->scissor;
  sit_gpu_clip_init_copy (&old_clip, &self->clip);

  if (!sit_gpu_node_processor_clip_first_node (self, info, clip))
    return FALSE;

  if (sit_gpu_node_processor_add_first_node (self,
                                             info,
                                             node,
                                             pos))
    {
      /* don't revert clip here, the add_first_node() adjusted it to a correct value */
      return TRUE;
    }

  self->scissor = old_scissor;
  sit_gpu_clip_init_copy (&old_clip, &self->clip);

  return FALSE;
}

static gboolean
sit_gpu_node_processor_add_first_clip_node (SitGpuNodeProcessor *self,
                                            SitGpuFirstNodeInfo *info,
                                            SitRenderNode       *node)
{
  return sit_gpu_node_processor_add_first_node_clipped (self,
                                                        info,
                                                        &node->bounds,
                                                        sit_clip_node_get_child (node),
                                                        0);
}

static void
sit_gpu_node_processor_add_rounded_clip_node_with_mask (SitGpuNodeProcessor *self,
                                                        SitRenderNode       *node)
{
  SitGpuNodeProcessor other;
  graphene_rect_t clip_bounds, child_rect;
  SitGpuImage *child_image, *mask_image;
  SitColor white;

  if (!sit_gpu_node_processor_clip_node_bounds_and_snap_to_grid (self, node, &clip_bounds))
    return;

  child_image = sit_gpu_node_processor_get_node_as_image (self,
                                                          0,
                                                          &clip_bounds,
                                                          sit_rounded_clip_node_get_child (node),
                                                          0,
                                                          &child_rect);
  if (child_image == NULL)
    return;

  mask_image = sit_gpu_node_processor_init_draw (&other,
                                                 self->frame,
                                                 self->ccs,
                                                 sit_memory_depth_merge (sit_color_state_get_depth (self->ccs),
                                                                         sit_render_node_get_preferred_depth (node)),
                                                 &self->scale,
                                                 &clip_bounds);

  g_return_if_fail (mask_image != NULL);

  sit_color_init (&white, self->ccs, ((float[]){ 1, 1, 1, 1 }));
  sit_gpu_node_processor_sync_globals (&other, 0);
  sit_gpu_rounded_color_op (other.frame,
                            sit_gpu_clip_get_shader_clip (&other.clip, &other.offset, &node->bounds),
                            self->ccs,
                            self->ccs,
                            1.0f,
                            &other.offset,
                            sit_rounded_clip_node_get_clip (node),
                            &white);
  sit_gpu_node_processor_finish_draw (&other, mask_image);

  sit_gpu_node_processor_sync_globals (self, 0);
  sit_gpu_mask_op (self->frame,
                   sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &clip_bounds),
                   self->ccs,
                   self->opacity,
                   &self->offset,
                   child_image,
                   SIT_GPU_SAMPLER_DEFAULT,
                   mask_image,
                   SIT_GPU_SAMPLER_DEFAULT,
                   SIT_MASK_MODE_ALPHA,
                   &clip_bounds,
                   &child_rect,
                   &clip_bounds);

  g_object_unref (child_image);
  g_object_unref (mask_image);
  sit_color_finish (&white);
}

static void
sit_gpu_node_processor_add_rounded_clip_node (SitGpuNodeProcessor *self,
                                              SitRenderNode       *node)
{
  SitGpuClip old_clip;
  SitRoundedRect clip;
  const SitRoundedRect *original_clip;
  SitRenderNode *child;
  graphene_rect_t scissor;

  child = sit_rounded_clip_node_get_child (node);
  original_clip = sit_rounded_clip_node_get_clip (node);

  /* Common case for entries etc: rounded solid color background.
   * And we have a shader for that */
  if (sit_render_node_get_node_type (child) == SIT_COLOR_NODE &&
      sit_rect_contains_rect (&child->bounds, &original_clip->bounds))
    {
      const SitColor *color;

      sit_gpu_node_processor_sync_globals (self, 0);

      color = sit_color_node_get_sit_color (child);

      sit_gpu_rounded_color_op (self->frame,
                                sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &original_clip->bounds),
                                self->ccs,
                                sit_gpu_color_states_find (self->ccs, color),
                                self->opacity,
                                &self->offset,
                                original_clip,
                                color);
      return;
    }

  sit_gpu_clip_init_copy (&old_clip, &self->clip);

  clip = *original_clip;
  sit_rounded_rect_offset (&clip, self->offset.x, self->offset.y);

  if (!sit_gpu_clip_intersect_rounded_rect (&self->clip, &old_clip, &clip))
    {
      sit_gpu_clip_init_copy (&self->clip, &old_clip);
      sit_gpu_node_processor_add_rounded_clip_node_with_mask (self, node);
      return;
    }

  if (sit_gpu_node_processor_rect_device_to_clip (self,
                                                  &SIT_RECT_INIT_CAIRO (&self->scissor),
                                                  &scissor))
    {
      SitGpuClip scissored_clip;
      if (sit_gpu_clip_intersect_rect (&scissored_clip, &self->clip, &scissor))
        sit_gpu_clip_init_copy (&self->clip, &scissored_clip);
    }

  if (self->clip.type == SIT_GPU_CLIP_ALL_CLIPPED)
    {
      sit_gpu_clip_init_copy (&self->clip, &old_clip);
      return;
    }

  self->pending_globals |= SIT_GPU_GLOBAL_CLIP;

  sit_gpu_node_processor_add_node (self, sit_rounded_clip_node_get_child (node), 0);

  sit_gpu_clip_init_copy (&self->clip, &old_clip);
  self->pending_globals |= SIT_GPU_GLOBAL_CLIP;
}

static gboolean
sit_gpu_node_processor_add_first_rounded_clip_node (SitGpuNodeProcessor *self,
                                                    SitGpuFirstNodeInfo *info,
                                                    SitRenderNode       *node)
{
  graphene_rect_t cover, clip;

  sit_gpu_node_processor_get_clip_bounds (self, &clip);
  if (!sit_rounded_rect_get_largest_cover (sit_rounded_clip_node_get_clip (node),
                                           &clip,
                                           &cover))
    return FALSE;

  return sit_gpu_node_processor_add_first_node_clipped (self,
                                                        info,
                                                        &cover,
                                                        sit_rounded_clip_node_get_child (node),
                                                        0);
}

static void
sit_gpu_node_processor_add_transform_node (SitGpuNodeProcessor *self,
                                           SitRenderNode       *node)
{
  SitRenderNode *child;
  SitTransform *transform;
  graphene_point_t old_offset;
  graphene_vec2_t old_scale;
  SitTransform *old_modelview;
  SitGpuClip old_clip;

  child = sit_transform_node_get_child (node);
  transform = sit_transform_node_get_transform (node);

  switch (sit_transform_get_fine_category (transform))
    {
    case SIT_FINE_TRANSFORM_CATEGORY_IDENTITY:
    case SIT_FINE_TRANSFORM_CATEGORY_2D_TRANSLATE:
      {
        float dx, dy;
        sit_transform_to_translate (transform, &dx, &dy);
        old_offset = self->offset;
        self->offset.x += dx;
        self->offset.y += dy;
        sit_gpu_node_processor_add_node (self, child, 0);
        self->offset = old_offset;
      }
      return;

    case SIT_FINE_TRANSFORM_CATEGORY_2D_AFFINE:
      {
        float dx, dy, scale_x, scale_y;

        sit_gpu_clip_init_copy (&old_clip, &self->clip);
        old_offset = self->offset;
        old_scale = self->scale;
        old_modelview = self->modelview;

        sit_transform_to_affine (transform, &scale_x, &scale_y, &dx, &dy);
        sit_gpu_clip_scale (&self->clip, &old_clip, SIT_DIHEDRAL_NORMAL, scale_x, scale_y);
        self->offset.x = (self->offset.x + dx) / scale_x;
        self->offset.y = (self->offset.y + dy) / scale_y;
        graphene_vec2_init (&self->scale, scale_x, scale_y);
        graphene_vec2_multiply (&self->scale, &old_scale, &self->scale);
      }
      break;

    case SIT_FINE_TRANSFORM_CATEGORY_2D_NEGATIVE_AFFINE:
    case SIT_FINE_TRANSFORM_CATEGORY_2D_DIHEDRAL:
      {
        SitDihedral dihedral, inverted;
        float xx, xy, yx, yy, dx, dy, scale_x, scale_y, old_scale_x, old_scale_y;

        sit_gpu_clip_init_copy (&old_clip, &self->clip);
        old_offset = self->offset;
        old_scale = self->scale;
        old_modelview = sit_transform_ref (self->modelview);

        sit_transform_to_dihedral (transform, &dihedral, &scale_x, &scale_y, &dx, &dy);
        inverted = sit_dihedral_invert (dihedral);
        sit_dihedral_get_mat2 (inverted, &xx, &xy, &yx, &yy);
        sit_gpu_clip_scale (&self->clip, &old_clip, inverted, scale_x, scale_y);
        self->offset.x = (self->offset.x + dx) / scale_x;
        self->offset.y = (self->offset.y + dy) / scale_y;
        self->offset = GRAPHENE_POINT_INIT (xx * self->offset.x + xy * self->offset.y,
                                            yx * self->offset.x + yy * self->offset.y);
        old_scale_x = graphene_vec2_get_x (&old_scale);
        old_scale_y = graphene_vec2_get_y (&old_scale);
        graphene_vec2_init (&self->scale,
                            fabs (scale_x * (old_scale_x * xx + old_scale_y * yx)),
                            fabs (scale_y * (old_scale_x * xy + old_scale_y * yy)));
        self->modelview = sit_transform_dihedral (self->modelview, dihedral);
      }
      break;

    case SIT_FINE_TRANSFORM_CATEGORY_2D:
    case SIT_FINE_TRANSFORM_CATEGORY_UNKNOWN:
    case SIT_FINE_TRANSFORM_CATEGORY_ANY:
    case SIT_FINE_TRANSFORM_CATEGORY_3D:
      {
        SitTransform *clip_transform;
        float scale_x, scale_y, old_pixels, new_pixels;
        graphene_rect_t scissor;

        clip_transform = sit_transform_transform (sit_transform_translate (NULL, &self->offset), transform);
        sit_gpu_clip_init_copy (&old_clip, &self->clip);

        if (sit_gpu_clip_contains_rect (&self->clip, &self->offset, &node->bounds))
          {
            sit_gpu_clip_init_contained (&self->clip, &child->bounds);
          }
        else if (old_clip.type == SIT_GPU_CLIP_NONE)
          {
            SitTransform *inverse;
            graphene_rect_t new_bounds;
            inverse = sit_transform_invert (sit_transform_ref (clip_transform));
            sit_transform_transform_bounds (inverse, &old_clip.rect.bounds, &new_bounds);
            sit_transform_unref (inverse);
            sit_gpu_clip_init_empty (&self->clip, &new_bounds);
          }
        else if (!sit_gpu_clip_transform (&self->clip, &old_clip, clip_transform, &child->bounds))
          {
            SitGpuImage *image;
            graphene_rect_t tex_rect;
            sit_transform_unref (clip_transform);
            /* This cannot loop because the next time we'll hit the branch above */
            sit_gpu_node_processor_sync_globals (self, 0);
            image = sit_gpu_node_processor_get_node_as_image_untracked (self,
                                                                        0,
                                                                        NULL,
                                                                        node,
                                                                        &tex_rect);
            if (image != NULL)
              {
                sit_gpu_node_processor_image_op (self,
                                                 image,
                                                 self->ccs,
                                                 SIT_GPU_SAMPLER_DEFAULT,
                                                 &node->bounds,
                                                 &tex_rect);
                g_object_unref (image);
              }
            return;
          }

        old_offset = self->offset;
        old_scale = self->scale;
        old_modelview = sit_transform_ref (self->modelview);

        self->modelview = sit_transform_scale (self->modelview,
                                               graphene_vec2_get_x (&self->scale),
                                               graphene_vec2_get_y (&self->scale));
        self->modelview = sit_transform_transform (self->modelview, clip_transform);
        sit_transform_unref (clip_transform);

        extract_scale_from_transform (self->modelview, &scale_x, &scale_y);

        old_pixels = MAX (graphene_vec2_get_x (&old_scale) * old_clip.rect.bounds.size.width,
                          graphene_vec2_get_y (&old_scale) * old_clip.rect.bounds.size.height);
        new_pixels = MAX (scale_x * self->clip.rect.bounds.size.width,
                          scale_y * self->clip.rect.bounds.size.height);

        /* Check that our offscreen doesn't get too big.  1.5 ~ sqrt(2) */
        if (new_pixels > 1.5 * old_pixels)
          {
            float forced_downscale = 2 * old_pixels / new_pixels;
            scale_x *= forced_downscale;
            scale_y *= forced_downscale;
          }

        self->modelview = sit_transform_scale (self->modelview, 1 / scale_x, 1 / scale_y);
        graphene_vec2_init (&self->scale, scale_x, scale_y);
        self->offset = *graphene_point_zero ();

        if (sit_gpu_node_processor_rect_device_to_clip (self,
                                                        &SIT_RECT_INIT_CAIRO (&self->scissor),
                                                        &scissor))
          {
            SitGpuClip scissored_clip;
            if (sit_gpu_clip_intersect_rect (&scissored_clip, &self->clip, &scissor))
              sit_gpu_clip_init_copy (&self->clip, &scissored_clip);

            if (self->clip.type == SIT_GPU_CLIP_ALL_CLIPPED)
              {
                self->offset = old_offset;
                self->scale = old_scale;
                sit_gpu_clip_init_copy (&self->clip, &old_clip);
              }
          }

      }
      break;

    default:
      g_assert_not_reached ();
      break;
    }

  self->pending_globals |= SIT_GPU_GLOBAL_SCALE | SIT_GPU_GLOBAL_CLIP;
  if (self->modelview != old_modelview)
    self->pending_globals |= SIT_GPU_GLOBAL_MATRIX;

  sit_gpu_node_processor_add_node (self, child, 0);

  self->offset = old_offset;
  self->scale = old_scale;
  sit_gpu_clip_init_copy (&self->clip, &old_clip);
  self->pending_globals |= SIT_GPU_GLOBAL_SCALE | SIT_GPU_GLOBAL_CLIP;
  if (self->modelview != old_modelview)
    {
      self->pending_globals |= SIT_GPU_GLOBAL_MATRIX;
      sit_transform_unref (self->modelview);
      self->modelview = old_modelview;
    }
}

static gboolean
sit_gpu_node_processor_add_first_transform_node (SitGpuNodeProcessor *self,
                                                 SitGpuFirstNodeInfo *info,
                                                 SitRenderNode       *node)
{
  SitTransform *transform;
  float dx, dy, scale_x, scale_y;
  SitGpuClip old_clip;
  graphene_point_t old_offset;
  graphene_vec2_t old_scale;
  gboolean result;

  transform = sit_transform_node_get_transform (node);

  switch (sit_transform_get_fine_category (transform))
    {
    case SIT_FINE_TRANSFORM_CATEGORY_IDENTITY:
    case SIT_FINE_TRANSFORM_CATEGORY_2D_TRANSLATE:
      sit_transform_to_translate (transform, &dx, &dy);
      old_offset = self->offset;
      self->offset.x += dx;
      self->offset.y += dy;
      result = sit_gpu_node_processor_add_first_node (self,
                                                      info,
                                                      sit_transform_node_get_child (node),
                                                      0);
      self->offset = old_offset;
      return result;

    case SIT_FINE_TRANSFORM_CATEGORY_2D_AFFINE:
      sit_transform_to_affine (transform, &scale_x, &scale_y, &dx, &dy);

      sit_gpu_clip_init_copy (&old_clip, &self->clip);
      old_offset = self->offset;
      old_scale = self->scale;

      sit_gpu_clip_scale (&self->clip, &old_clip, SIT_DIHEDRAL_NORMAL, scale_x, scale_y);
      self->offset.x = (self->offset.x + dx) / scale_x;
      self->offset.y = (self->offset.y + dy) / scale_y;
      graphene_vec2_init (&self->scale, fabs (scale_x), fabs (scale_y));
      graphene_vec2_multiply (&self->scale, &old_scale, &self->scale);

      self->pending_globals |= SIT_GPU_GLOBAL_SCALE | SIT_GPU_GLOBAL_CLIP;

      result = sit_gpu_node_processor_add_first_node (self,
                                                      info,
                                                      sit_transform_node_get_child (node),
                                                      0);

      self->offset = old_offset;
      self->scale = old_scale;
      sit_gpu_clip_init_copy (&self->clip, &old_clip);

      self->pending_globals |= SIT_GPU_GLOBAL_SCALE | SIT_GPU_GLOBAL_CLIP;

      return result;

    case SIT_FINE_TRANSFORM_CATEGORY_2D_NEGATIVE_AFFINE:
    case SIT_FINE_TRANSFORM_CATEGORY_2D_DIHEDRAL:
      {
        SitDihedral dihedral, inverted;
        float xx, xy, yx, yy, old_scale_x, old_scale_y;
        SitTransform *old_modelview;

        sit_gpu_clip_init_copy (&old_clip, &self->clip);
        old_offset = self->offset;
        old_scale = self->scale;
        old_modelview = sit_transform_ref (self->modelview);

        sit_transform_to_dihedral (transform, &dihedral, &scale_x, &scale_y, &dx, &dy);
        inverted = sit_dihedral_invert (dihedral);
        sit_dihedral_get_mat2 (inverted, &xx, &xy, &yx, &yy);
        sit_gpu_clip_scale (&self->clip, &old_clip, inverted, scale_x, scale_y);
        self->offset.x = (self->offset.x + dx) / scale_x;
        self->offset.y = (self->offset.y + dy) / scale_y;
        self->offset = GRAPHENE_POINT_INIT (xx * self->offset.x + xy * self->offset.y,
                                            yx * self->offset.x + yy * self->offset.y);
        old_scale_x = graphene_vec2_get_x (&old_scale);
        old_scale_y = graphene_vec2_get_y (&old_scale);
        graphene_vec2_init (&self->scale,
                            fabs (scale_x * (old_scale_x * xx + old_scale_y * yx)),
                            fabs (scale_y * (old_scale_x * xy + old_scale_y * yy)));
        self->modelview = sit_transform_dihedral (self->modelview, dihedral);

        self->pending_globals |= SIT_GPU_GLOBAL_MATRIX | SIT_GPU_GLOBAL_SCALE | SIT_GPU_GLOBAL_CLIP;

        result = sit_gpu_node_processor_add_first_node (self,
                                                        info,
                                                        sit_transform_node_get_child (node),
                                                        0);

        self->offset = old_offset;
        self->scale = old_scale;
        sit_gpu_clip_init_copy (&self->clip, &old_clip);
        sit_transform_unref (self->modelview);
        self->modelview = old_modelview;

        self->pending_globals |= SIT_GPU_GLOBAL_MATRIX | SIT_GPU_GLOBAL_SCALE | SIT_GPU_GLOBAL_CLIP;

        return result;
      }

    case SIT_FINE_TRANSFORM_CATEGORY_2D:
    case SIT_FINE_TRANSFORM_CATEGORY_UNKNOWN:
    case SIT_FINE_TRANSFORM_CATEGORY_ANY:
    case SIT_FINE_TRANSFORM_CATEGORY_3D:
      return FALSE;

    default:
      g_assert_not_reached ();
      return FALSE;
    }
}

static void
sit_gpu_node_processor_add_opacity_node (SitGpuNodeProcessor *self,
                                         SitRenderNode       *node)
{
  SitRenderNode *child;
  float old_opacity = self->opacity;

  self->opacity *= sit_opacity_node_get_opacity (node);

  child = sit_opacity_node_get_child (node);

  sit_gpu_frame_start_node (self->frame, child, 0);

  if (sit_render_node_clears_background (child))
    sit_gpu_node_processor_add_with_offscreen (self, child);
  else
    sit_gpu_node_processor_add_node_untracked (self, child);

  sit_gpu_frame_end_node (self->frame);

  self->opacity = old_opacity;
}

static void
sit_gpu_node_processor_add_color_node (SitGpuNodeProcessor *self,
                                       SitRenderNode       *node)
{
  cairo_rectangle_int_t int_clipped;
  graphene_rect_t rect, clipped;
  float clear_color[4];
  const SitColor *color;

  color = sit_color_node_get_sit_color (node);

  sit_rect_init_offset (&rect, &node->bounds, &self->offset);
  if (!sit_rect_intersection (&self->clip.rect.bounds, &rect, &clipped))
    return;

  if (sit_gpu_frame_should_optimize (self->frame, SIT_GPU_OPTIMIZE_CLEAR) &&
      sit_color_is_opaque (color) &&
      self->opacity >= 1.0 &&
      node->bounds.size.width * node->bounds.size.height > 100 * 100 && /* not worth the effort for small images */
      sit_gpu_node_processor_rect_is_integer (self, &clipped, &int_clipped))
    {
      /* now handle all the clip */
      if (!sit_rectangle_intersect (&int_clipped, &self->scissor, &int_clipped))
        return;

      /* we have handled the bounds, now do the corners */
      if (self->clip.type == SIT_GPU_CLIP_ROUNDED)
        {
          graphene_rect_t cover;
          SitGpuShaderClip shader_clip;
          float scale_x, scale_y;

          if (self->modelview)
            {
              /* Yuck, rounded clip and modelview. I give up. */
              sit_gpu_color_op (self->frame,
                                sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &node->bounds),
                                self->ccs,
                                sit_gpu_color_states_find (self->ccs, color),
                                self->opacity,
                                &self->offset,
                                &node->bounds,
                                color);
              return;
            }

          scale_x = graphene_vec2_get_x (&self->scale);
          scale_y = graphene_vec2_get_y (&self->scale);
          clipped = GRAPHENE_RECT_INIT (int_clipped.x / scale_x, int_clipped.y / scale_y,
                                        int_clipped.width / scale_x, int_clipped.height / scale_y);
          shader_clip = sit_gpu_clip_get_shader_clip (&self->clip, graphene_point_zero(), &clipped);
          if (shader_clip != SIT_GPU_SHADER_CLIP_NONE)
            {
              if (sit_rounded_rect_get_largest_cover (&self->clip.rect, &clipped, &cover))
                {
                  int_clipped.x = ceilf (cover.origin.x * scale_x);
                  int_clipped.y = ceilf (cover.origin.y * scale_y);
                  int_clipped.width = floorf ((cover.origin.x + cover.size.width) * scale_x) - int_clipped.x;
                  int_clipped.height = floorf ((cover.origin.y + cover.size.height) * scale_y) - int_clipped.y;
                }
              else
                {
                  int_clipped = (SitRectangle) { 0, 0, 0, 0 };
                }
              if (int_clipped.width == 0 || int_clipped.height == 0)
                {
                  sit_gpu_color_op (self->frame,
                                    shader_clip,
                                    self->ccs,
                                    sit_gpu_color_states_find (self->ccs, color),
                                    self->opacity,
                                    graphene_point_zero (),
                                    &clipped,
                                    color);
                  return;
                }
              cover = GRAPHENE_RECT_INIT (int_clipped.x / scale_x, int_clipped.y / scale_y,
                                          int_clipped.width / scale_x, int_clipped.height / scale_y);
              if (clipped.origin.x != cover.origin.x)
                sit_gpu_color_op (self->frame,
                                  shader_clip,
                                  self->ccs,
                                  sit_gpu_color_states_find (self->ccs, color),
                                  self->opacity,
                                  graphene_point_zero (),
                                  &GRAPHENE_RECT_INIT (clipped.origin.x, clipped.origin.y, cover.origin.x - clipped.origin.x, clipped.size.height),
                                  color);
              if (clipped.origin.y != cover.origin.y)
                sit_gpu_color_op (self->frame,
                                  shader_clip,
                                  self->ccs,
                                  sit_gpu_color_states_find (self->ccs, color),
                                  self->opacity,
                                  graphene_point_zero (),
                                  &GRAPHENE_RECT_INIT (clipped.origin.x, clipped.origin.y, clipped.size.width, cover.origin.y - clipped.origin.y),
                                  color);
              if (clipped.origin.x + clipped.size.width != cover.origin.x + cover.size.width)
                sit_gpu_color_op (self->frame,
                                  shader_clip,
                                  self->ccs,
                                  sit_gpu_color_states_find (self->ccs, color),
                                  self->opacity,
                                  graphene_point_zero (),
                                  &GRAPHENE_RECT_INIT (cover.origin.x + cover.size.width,
                                                       clipped.origin.y,
                                                       clipped.origin.x + clipped.size.width - cover.origin.x - cover.size.width,
                                                       clipped.size.height),
                                  color);
              if (clipped.origin.y + clipped.size.height != cover.origin.y + cover.size.height)
                sit_gpu_color_op (self->frame,
                                  shader_clip,
                                  self->ccs,
                                  sit_gpu_color_states_find (self->ccs, color),
                                  self->opacity,
                                  graphene_point_zero (),
                                  &GRAPHENE_RECT_INIT (clipped.origin.x,
                                                       cover.origin.y + cover.size.height,
                                                       clipped.size.width,
                                                       clipped.origin.y + clipped.size.height - cover.origin.y - cover.size.height),
                                  color);
            }
        }

      sit_color_to_float (color, self->ccs, clear_color);
      sit_gpu_clear_op (self->frame, &int_clipped, clear_color);
      return;
    }

  sit_gpu_color_op (self->frame,
                    sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &node->bounds),
                    self->ccs,
                    sit_gpu_color_states_find (self->ccs, color),
                    self->opacity,
                    &self->offset,
                    &node->bounds,
                    color);
}

static gboolean
sit_gpu_node_processor_add_first_color_node (SitGpuNodeProcessor *self,
                                             SitGpuFirstNodeInfo *info,
                                             SitRenderNode       *node)
{
  float clear_color[4];

  if (!node->fully_opaque)
    return FALSE;

  if (!sit_gpu_node_processor_clip_first_node (self, info, &node->bounds))
    return FALSE;

  sit_color_to_float (sit_color_node_get_sit_color (node), self->ccs, clear_color);
  sit_gpu_first_node_begin_rendering (self, info, clear_color);

  return TRUE;
}

static void
sit_gpu_node_processor_add_border_node (SitGpuNodeProcessor *self,
                                        SitRenderNode       *node)
{
  SitColorState *acs;
  const SitColor *colors;
  graphene_vec4_t widths;

  colors = sit_border_node_get_sit_colors (node);
  acs = sit_gpu_color_states_find (self->ccs, &colors[0]);
  graphene_vec4_init_from_float (&widths, sit_border_node_get_widths (node));

  sit_gpu_border_op (self->frame,
                     sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &node->bounds),
                     self->ccs,
                     acs,
                     self->opacity,
                     &self->offset,
                     sit_border_node_get_outline (node),
                     &colors[0],
                     &colors[1],
                     &colors[2],
                     &colors[3],
                     &widths,
                     graphene_vec2_zero ());
}

static gboolean
texture_node_should_mipmap (SitRenderNode         *node,
                            SitGpuFrame           *frame,
                            const graphene_vec2_t *scale)
{
  SitTexture *texture;

  texture = sit_texture_node_get_texture (node);

  if (!sit_gpu_frame_should_optimize (frame, SIT_GPU_OPTIMIZE_MIPMAP))
    return FALSE;

  return sit_texture_get_width (texture) > 2 * node->bounds.size.width * graphene_vec2_get_x (scale) ||
         sit_texture_get_height (texture) > 2 * node->bounds.size.height * graphene_vec2_get_y (scale);
}

static SitGpuImage *
sit_gpu_lookup_texture (SitGpuFrame    *frame,
                        SitColorState  *ccs,
                        SitTexture     *texture,
                        gboolean        try_mipmap,
                        SitColorState **out_image_cs)
{
  SitGpuCache *cache;
  SitColorState *image_cs;
  SitGpuImage *image;

  cache = sit_gpu_device_get_cache (sit_gpu_frame_get_device (frame));

  image = sit_gpu_cache_lookup_texture_image (cache, texture, ccs);
  if (image)
    {
      *out_image_cs = ccs;
      return image;
    }

  image = sit_gpu_cache_lookup_texture_image (cache, texture, NULL);
  if (image == NULL)
    image = sit_gpu_frame_upload_texture (frame, try_mipmap, texture);

  /* Happens ie for oversized textures */
  if (image == NULL)
    return NULL;

  image_cs = sit_gpu_color_state_apply_conversion (sit_texture_get_color_state (texture),
                                                   sit_gpu_image_get_conversion (image));
  g_assert (image_cs);

  *out_image_cs = image_cs;
  return image;
}

static SitGpuSampler
sit_gpu_sampler_for_scaling_filter (SitScalingFilter scaling_filter)
{
  switch (scaling_filter)
    {
      case SIT_SCALING_FILTER_LINEAR:
        return SIT_GPU_SAMPLER_DEFAULT;

      case SIT_SCALING_FILTER_NEAREST:
        return SIT_GPU_SAMPLER_NEAREST;

      case SIT_SCALING_FILTER_TRILINEAR:
        return SIT_GPU_SAMPLER_MIPMAP_DEFAULT;

      default:
        g_assert_not_reached ();
        return SIT_GPU_SAMPLER_DEFAULT;
    }
}

/* must be set up with BLEND_ADD to avoid seams */
static void
sit_gpu_node_processor_draw_texture_tiles (SitGpuNodeProcessor    *self,
                                           const graphene_rect_t  *texture_bounds,
                                           SitTexture             *texture,
                                           SitScalingFilter        scaling_filter)
{
  SitGpuCache *cache;
  SitGpuDevice *device;
  SitGpuImage *tile;
  SitColorState *tile_cs;
  SitGpuSampler sampler;
  gboolean need_mipmap;
  SitMemoryTexture *memtex;
  SitTexture *subtex;
  float scale_factor, scaled_tile_width, scaled_tile_height;
  gsize tile_size, width, height, n_width, n_height, x, y;
  graphene_rect_t clip_bounds;
  guint lod_level;

  device = sit_gpu_frame_get_device (self->frame);
  cache = sit_gpu_device_get_cache (device);
  sampler = sit_gpu_sampler_for_scaling_filter (scaling_filter);
  need_mipmap = scaling_filter == SIT_SCALING_FILTER_TRILINEAR;
  sit_gpu_node_processor_get_clip_bounds (self, &clip_bounds);
  width = sit_texture_get_width (texture);
  height = sit_texture_get_height (texture);
  tile_size = sit_gpu_device_get_tile_size (device);
  scale_factor = MIN (width / MAX (tile_size, texture_bounds->size.width),
                      height / MAX (tile_size, texture_bounds->size.height));
  if (scale_factor <= 1.0)
    lod_level = 0;
  else
    lod_level = floor (log2f (scale_factor));
  tile_size <<= lod_level;
  n_width = (width + tile_size - 1) / tile_size;
  n_height = (height + tile_size - 1) / tile_size;
  scaled_tile_width = texture_bounds->size.width * tile_size / width;
  scaled_tile_height = texture_bounds->size.height * tile_size / height;

  memtex = NULL;
  for (y = 0; y < n_height; y++)
    {
      for (x = 0; x < n_width; x++)
        {
          graphene_rect_t tile_rect = GRAPHENE_RECT_INIT (texture_bounds->origin.x + scaled_tile_width * x,
                                                          texture_bounds->origin.y + scaled_tile_height * y,
                                                          scaled_tile_width,
                                                          scaled_tile_height);
          if (!sit_rect_intersection (&tile_rect, texture_bounds, &tile_rect) ||
              !sit_rect_intersects (&clip_bounds, &tile_rect))
            continue;

          tile = sit_gpu_cache_lookup_tile (cache, texture, lod_level, scaling_filter, y * n_width + x, &tile_cs);

          if (tile == NULL)
            {
              if (memtex == NULL)
                memtex = sit_memory_texture_from_texture (texture);
              subtex = sit_memory_texture_new_subtexture (memtex,
                                                          x * tile_size,
                                                          y * tile_size,
                                                          MIN (tile_size, width - x * tile_size),
                                                          MIN (tile_size, height - y * tile_size));
              tile = sit_gpu_upload_texture_op_try (self->frame, need_mipmap, lod_level, scaling_filter, subtex);
              g_object_unref (subtex);
              if (tile == NULL)
                {
                  g_warning ("failed to create %zux%zu tile for %zux%zu texture. Out of memory?",
                             tile_size, tile_size, width, height);
                  goto out;
                }

              tile_cs = sit_texture_get_color_state (texture);
              if (sit_gpu_image_get_conversion (tile) == SIT_GPU_CONVERSION_SRGB)
                {
                  tile_cs = sit_color_state_get_no_srgb_tf (tile_cs);
                  g_assert (tile_cs);
                }

              sit_gpu_cache_cache_tile (cache, texture, lod_level, scaling_filter, y * n_width + x, tile, tile_cs);
            }

          if (need_mipmap &&
              (sit_gpu_image_get_shader_op (tile) != SIT_SHADER_DEFAULT ||
               ((sit_gpu_image_get_flags (tile) & SIT_GPU_IMAGE_CAN_MIPMAP)) != SIT_GPU_IMAGE_CAN_MIPMAP))
            {
              tile = sit_gpu_copy_image (self->frame, self->ccs, tile, tile_cs, TRUE);
              tile_cs = self->ccs;
              sit_gpu_cache_cache_tile (cache, texture, lod_level, scaling_filter, y * n_width + x, tile, tile_cs);
            }
          if (need_mipmap && !(sit_gpu_image_get_flags (tile) & SIT_GPU_IMAGE_MIPMAP))
            sit_gpu_mipmap_op (self->frame, tile);

          sit_gpu_node_processor_image_op (self,
                                           tile,
                                           tile_cs,
                                           sampler,
                                           &tile_rect,
                                           &tile_rect);

          g_object_unref (tile);
        }
    }

out:
  g_clear_object (&memtex);
}

static SitGpuImage *
sit_gpu_get_texture_tiles_as_image (SitGpuFrame            *frame,
                                    SitColorState          *ccs,
                                    const graphene_rect_t  *clip_bounds,
                                    const graphene_vec2_t  *scale,
                                    const graphene_rect_t  *texture_bounds,
                                    SitTexture             *texture,
                                    SitScalingFilter        scaling_filter)
{
  SitGpuNodeProcessor self;
  SitGpuImage *image;

  image = sit_gpu_node_processor_init_draw (&self,
                                            frame,
                                            ccs,
                                            sit_texture_get_depth (texture),
                                            scale,
                                            clip_bounds);
  if (image == NULL)
    return NULL;

  self.blend = SIT_GPU_BLEND_ADD;
  self.pending_globals |= SIT_GPU_GLOBAL_BLEND;
  sit_gpu_node_processor_sync_globals (&self, 0);

  sit_gpu_node_processor_draw_texture_tiles (&self,
                                             texture_bounds,
                                             texture,
                                             scaling_filter);

  sit_gpu_node_processor_finish_draw (&self, image);

  return image;
}

static void
sit_gpu_node_processor_add_texture_node (SitGpuNodeProcessor *self,
                                         SitRenderNode       *node)
{
  SitColorState *image_cs;
  SitGpuImage *image;
  SitTexture *texture;
  gboolean should_mipmap;
  SitGpuSampler sampler;

  texture = sit_texture_node_get_texture (node);
  should_mipmap = texture_node_should_mipmap (node, self->frame, &self->scale);

  image = sit_gpu_lookup_texture (self->frame, self->ccs, texture, should_mipmap, &image_cs);

  if (image == NULL)
    {
      graphene_rect_t clip, rounded_clip;

      if (!sit_gpu_node_processor_clip_node_bounds (self, node, &clip))
        return;

      if (!sit_rect_snap_to_grid (&clip, &self->scale, &self->offset, &rounded_clip))
        return;

      image = sit_gpu_get_texture_tiles_as_image (self->frame,
                                                  self->ccs,
                                                  &rounded_clip,
                                                  &self->scale,
                                                  &node->bounds,
                                                  texture,
                                                  should_mipmap ? SIT_SCALING_FILTER_TRILINEAR : SIT_SCALING_FILTER_LINEAR);
      sit_gpu_node_processor_image_op (self,
                                       image,
                                       self->ccs,
                                       SIT_GPU_SAMPLER_DEFAULT,
                                       &clip,
                                       &rounded_clip);
      g_object_unref (image);
      return;
    }

  if (should_mipmap)
    sampler = SIT_GPU_SAMPLER_MIPMAP_DEFAULT;
  else
    sampler = SIT_GPU_SAMPLER_DEFAULT;

  if (!sit_gpu_image_supports_sampler (image, sampler) ||
      (should_mipmap && !sit_color_state_equal (image_cs, self->ccs)))
    {
      image = sit_gpu_copy_image (self->frame, self->ccs, image, image_cs, TRUE);
      sit_color_state_unref (image_cs);
      image_cs = sit_color_state_ref (self->ccs);
      sit_gpu_cache_cache_texture_image (sit_gpu_device_get_cache (sit_gpu_frame_get_device (self->frame)),
                                         texture,
                                         image,
                                         image_cs);
    }

  if (should_mipmap && !(sit_gpu_image_get_flags (image) & SIT_GPU_IMAGE_MIPMAP))
    sit_gpu_mipmap_op (self->frame, image);

  sit_gpu_node_processor_image_op (self,
                                   image,
                                   image_cs,
                                   sampler,
                                   &node->bounds,
                                   &node->bounds);

  sit_color_state_unref (image_cs);
  g_object_unref (image);
}

static gboolean
sit_gpu_node_processor_add_first_node_no_blend (SitGpuNodeProcessor *self,
                                                SitGpuFirstNodeInfo *info,
                                                SitRenderNode       *node)
{
  if (!node->fully_opaque)
    return FALSE;

  if (!sit_gpu_node_processor_clip_first_node (self, info, &node->bounds))
    return FALSE;

  sit_gpu_first_node_begin_rendering (self, info, NULL);

  self->blend = SIT_GPU_BLEND_NONE;
  self->pending_globals |= SIT_GPU_GLOBAL_BLEND;

  sit_gpu_node_processor_add_node_untracked (self, node);

  self->blend = SIT_GPU_BLEND_OVER;
  self->pending_globals |= SIT_GPU_GLOBAL_BLEND;

  return TRUE;
}

static SitGpuImage *
sit_gpu_get_texture_node_as_image (SitGpuFrame           *frame,
                                   SitGpuAsImageFlags     flags,
                                   SitColorState         *ccs,
                                   const graphene_rect_t *clip_bounds,
                                   const graphene_vec2_t *scale,
                                   SitRenderNode         *node,
                                   graphene_rect_t       *out_bounds)
{
  SitTexture *texture = sit_texture_node_get_texture (node);
  SitColorState *image_cs;
  SitGpuImage *image;
  gboolean should_mipmap;

  if ((flags & SIT_GPU_AS_IMAGE_EXACT_SIZE) &&
      !sit_rect_equal (clip_bounds, &node->bounds))
    return sit_gpu_get_node_as_image_via_offscreen (frame, flags, ccs, clip_bounds, scale, node, out_bounds);

  should_mipmap = texture_node_should_mipmap (node, frame, scale);
  image = sit_gpu_lookup_texture (frame, ccs, texture, FALSE, &image_cs);

  if (image == NULL)
    {
      image = sit_gpu_get_texture_tiles_as_image (frame,
                                                  ccs,
                                                  clip_bounds,
                                                  scale,
                                                  &node->bounds,
                                                  sit_texture_node_get_texture (node),
                                                  should_mipmap ? SIT_SCALING_FILTER_TRILINEAR : SIT_SCALING_FILTER_LINEAR);
      *out_bounds = *clip_bounds;
      return image;
    }

  if (should_mipmap)
    {
      sit_color_state_unref (image_cs);
      g_object_unref (image);
      return sit_gpu_get_node_as_image_via_offscreen (frame, flags, ccs, clip_bounds, scale, node, out_bounds);
    }

  if (!sit_color_state_equal (ccs, image_cs) ||
      sit_gpu_image_get_shader_op (image) != SIT_SHADER_DEFAULT ||
      ((flags & SIT_GPU_AS_IMAGE_SAMPLED_OUT_OF_BOUNDS) &&
       sit_memory_format_alpha (sit_gpu_image_get_format (image)) == SIT_MEMORY_ALPHA_OPAQUE))
    {
      image = sit_gpu_copy_image (frame, ccs, image, image_cs, FALSE);
      sit_color_state_unref (image_cs);
      image_cs = sit_color_state_ref (ccs);
      sit_gpu_cache_cache_texture_image (sit_gpu_device_get_cache (sit_gpu_frame_get_device (frame)),
                                         texture,
                                         image,
                                         ccs);
    }

  sit_color_state_unref (image_cs);
  *out_bounds = node->bounds;
  return image;
}

static void
sit_gpu_node_processor_add_texture_scale_node (SitGpuNodeProcessor *self,
                                               SitRenderNode       *node)
{
  SitGpuImage *image;
  SitTexture *texture;
  SitColorState *image_cs;
  SitScalingFilter scaling_filter;
  SitGpuSampler sampler;
  gboolean need_mipmap, need_offscreen;

  texture = sit_texture_scale_node_get_texture (node);
  scaling_filter = sit_texture_scale_node_get_filter (node);
  sampler = sit_gpu_sampler_for_scaling_filter (scaling_filter),
  need_mipmap = scaling_filter == SIT_SCALING_FILTER_TRILINEAR;
  image = sit_gpu_lookup_texture (self->frame, self->ccs, texture, need_mipmap, &image_cs);

  need_offscreen = image == NULL ||
                   self->modelview != NULL ||
                   !graphene_vec2_equal (&self->scale, graphene_vec2_one ());

  if (need_offscreen)
    {
      SitGpuImage *offscreen;
      graphene_rect_t clip_bounds;

      sit_gpu_node_processor_get_clip_bounds (self, &clip_bounds);
      /* first round to pixel boundaries, so we make sure the full pixels are covered */
      if (!sit_rect_snap_to_grid (&clip_bounds, &self->scale, &self->offset, &clip_bounds))
        {
          if (image)
            {
              sit_color_state_unref (image_cs);
              g_object_unref (image);
            }
          return;
        }
      /* then expand by half a pixel so that pixels needed for eventual linear
       * filtering are available */
      graphene_rect_inset (&clip_bounds, -0.5, -0.5);
      /* finally, round to full pixels */
      sit_rect_round_larger (&clip_bounds);
      /* now intersect with actual node bounds */
      if (!sit_rect_intersection (&clip_bounds, &node->bounds, &clip_bounds))
        {
          if (image)
            {
              sit_color_state_unref (image_cs);
              g_object_unref (image);
            }
          return;
        }
      clip_bounds.size.width = ceilf (clip_bounds.size.width);
      clip_bounds.size.height = ceilf (clip_bounds.size.height);
      if (image == NULL)
        {
          offscreen = sit_gpu_get_texture_tiles_as_image (self->frame,
                                                          self->ccs,
                                                          &clip_bounds,
                                                          graphene_vec2_one (),
                                                          &node->bounds,
                                                          texture,
                                                          scaling_filter);
        }
      else
        {
          offscreen = sit_gpu_node_processor_create_offscreen (self->frame,
                                                               self->ccs,
                                                               graphene_vec2_one (),
                                                               &clip_bounds,
                                                               node);
          sit_color_state_unref (image_cs);
          g_object_unref (image);
        }
      sit_gpu_texture_op (self->frame,
                          sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &node->bounds),
                          self->ccs,
                          &self->offset,
                          offscreen,
                          SIT_GPU_SAMPLER_DEFAULT,
                          &node->bounds,
                          &clip_bounds);
      g_object_unref (offscreen);
      return;
    }

  if (!sit_gpu_image_supports_sampler (image, sampler) ||
      (need_mipmap && !sit_color_state_equal (image_cs, self->ccs)))
    {
      image = sit_gpu_copy_image (self->frame, self->ccs, image, image_cs, need_mipmap);
      sit_color_state_unref (image_cs);
      image_cs = sit_color_state_ref (self->ccs);
      sit_gpu_cache_cache_texture_image (sit_gpu_device_get_cache (sit_gpu_frame_get_device (self->frame)),
                                         texture,
                                         image,
                                         image_cs);
    }

  if (need_mipmap && !(sit_gpu_image_get_flags (image) & SIT_GPU_IMAGE_MIPMAP))
    sit_gpu_mipmap_op (self->frame, image);

  sit_gpu_node_processor_image_op (self,
                                   image,
                                   image_cs,
                                   sampler,
                                   &node->bounds,
                                   &node->bounds);

  sit_color_state_unref (image_cs);
  g_object_unref (image);
}

static SitGpuImage *
sit_gpu_get_cairo_node_as_image (SitGpuFrame           *frame,
                                 SitGpuAsImageFlags     flags,
                                 SitColorState         *ccs,
                                 const graphene_rect_t *clip_bounds,
                                 const graphene_vec2_t *scale,
                                 SitRenderNode         *node,
                                 graphene_rect_t       *out_bounds)
{
  SitGpuImage *result;

  if (!sit_color_state_equal (ccs, SIT_COLOR_STATE_SRGB))
    return sit_gpu_get_node_as_image_via_offscreen (frame, flags, ccs, clip_bounds, scale, node, out_bounds);

  result = sit_gpu_upload_cairo_op (frame,
                                    scale,
                                    clip_bounds,
                                    (SitGpuCairoFunc) sit_render_node_draw_fallback,
                                    sit_render_node_ref (node),
                                    (GDestroyNotify) sit_render_node_unref);

  g_object_ref (result);

  *out_bounds = *clip_bounds;
  return result;
}

static void
sit_gpu_node_processor_add_inset_shadow_node (SitGpuNodeProcessor *self,
                                              SitRenderNode       *node)
{
  float spread, blur_radius;
  const SitColor *color;
  const graphene_point_t *offset;

  color = sit_inset_shadow_node_get_sit_color (node);
  spread = sit_inset_shadow_node_get_spread (node);
  blur_radius = sit_inset_shadow_node_get_blur_radius (node);
  offset = sit_inset_shadow_node_get_offset (node);

  if (blur_radius < 0.01)
    {
      graphene_vec4_t widths;
      graphene_vec2_t offset_vec;

      graphene_vec4_init (&widths, spread, spread, spread, spread);
      graphene_vec2_init (&offset_vec, offset->x, offset->y);

      sit_gpu_border_op (self->frame,
                         sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &node->bounds),
                         self->ccs,
                         sit_gpu_color_states_find (self->ccs, color),
                         self->opacity,
                         &self->offset,
                         sit_inset_shadow_node_get_outline (node),
                         color,
                         color,
                         color,
                         color,
                         &widths,
                         &offset_vec);
    }
  else
    {
      sit_gpu_box_shadow_op (self->frame,
                             sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &node->bounds),
                             self->ccs,
                             sit_gpu_color_states_find (self->ccs, color),
                             self->opacity,
                             &self->offset,
                             TRUE,
                             &node->bounds,
                             sit_inset_shadow_node_get_outline (node),
                             &GRAPHENE_SIZE_INIT (offset->x, offset->y),
                             spread,
                             blur_radius,
                             color);
    }
}

static void
sit_gpu_node_processor_add_outset_shadow_node (SitGpuNodeProcessor *self,
                                               SitRenderNode       *node)
{
  float spread, blur_radius;
  const SitColor *color;
  const graphene_point_t *offset;

  color = sit_outset_shadow_node_get_sit_color (node);
  spread = sit_outset_shadow_node_get_spread (node);
  blur_radius = sit_outset_shadow_node_get_blur_radius (node);
  offset = sit_outset_shadow_node_get_offset (node);

  if (blur_radius < 0.01)
    {
      graphene_vec4_t widths;
      graphene_vec2_t offset_vec;
      SitRoundedRect outline;

      graphene_vec4_init (&widths, spread, spread, spread, spread);
      graphene_vec2_init (&offset_vec, - offset->x, - offset->y);
      sit_rounded_rect_init_copy (&outline, sit_outset_shadow_node_get_outline (node));
      sit_rounded_rect_shrink (&outline, -spread, -spread, -spread, -spread);
      sit_rect_init_offset (&outline.bounds, &outline.bounds, offset);

      sit_gpu_border_op (self->frame,
                         sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &node->bounds),
                         self->ccs,
                         sit_gpu_color_states_find (self->ccs, color),
                         self->opacity,
                         &self->offset,
                         &outline,
                         color,
                         color,
                         color,
                         color,
                         &widths,
                         &offset_vec);
    }
  else
    {
      sit_gpu_box_shadow_op (self->frame,
                             sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &node->bounds),
                             self->ccs,
                             sit_gpu_color_states_find (self->ccs, color),
                             self->opacity,
                             &self->offset,
                             FALSE,
                             &node->bounds,
                             sit_outset_shadow_node_get_outline (node),
                             &GRAPHENE_SIZE_INIT (offset->x, offset->y),
                             spread,
                             blur_radius,
                             color);
    }
}

typedef void (* GradientOpFunc) (SitGpuNodeProcessor   *self,
                                 SitColorState         *target,
                                 SitRenderNode         *node,
                                 const SitGradientStop *stops,
                                 gsize                  n_stops);

static void
sit_gpu_node_processor_add_gradient_node (SitGpuNodeProcessor   *self,
                                          SitRenderNode         *node,
                                          SitColorState         *ics,
                                          const SitGradientStop *stops,
                                          gsize                  n_stops,
                                          GradientOpFunc         func)
{
  SitGradientStop real_stops[7];
  SitGpuNodeProcessor other;
  graphene_rect_t bounds;
  gsize i, j;
  SitGpuImage *image;

  if (n_stops < 8 && SIT_IS_DEFAULT_COLOR_STATE (ics))
    {
      func (self, self->ccs, node, stops, n_stops);
      return;
    }

  if (!sit_gpu_node_processor_clip_node_bounds_and_snap_to_grid (self, node, &bounds))
    return;

  image = sit_gpu_node_processor_init_draw (&other,
                                            self->frame,
                                            ics,
                                            sit_memory_depth_merge (sit_color_state_get_depth (self->ccs),
                                                                    sit_render_node_get_preferred_depth (node)),
                                            &self->scale,
                                            &bounds);

  g_return_if_fail (image != NULL);

  other.blend = SIT_GPU_BLEND_ADD;
  other.pending_globals |= SIT_GPU_GLOBAL_BLEND;
  sit_gpu_node_processor_sync_globals (&other, 0);

  for (i = 0; i < n_stops; /* happens inside the loop */)
    {
      if (i == 0)
        {
          real_stops[0].offset = stops[i].offset;
          real_stops[0].transition_hint = stops[i].transition_hint;
          sit_color_init_copy (&real_stops[i].color, &stops[i].color);
          i++;
        }
      else
        {
          real_stops[0].offset = stops[i - 1].offset;
          real_stops[0].transition_hint = stops[i - 1].transition_hint;
          sit_color_init_copy (&real_stops[0].color, &stops[i - 1].color);
          real_stops[0].color.alpha *= 0;
        }
      for (j = 1; j < 6 && i < n_stops; j++)
        {
          real_stops[j].offset = stops[i].offset;
          real_stops[j].transition_hint = stops[i].transition_hint;
          sit_color_init_copy (&real_stops[j].color, &stops[i].color);
          i++;
        }
      if (i == n_stops - 1)
        {
          g_assert (j == 6);
          real_stops[j].offset = stops[i].offset;
          real_stops[j].transition_hint = stops[i].transition_hint;
          sit_color_init_copy (&real_stops[j].color, &stops[i].color);
          j++;
          i++;
        }
      else if (i < n_stops)
        {
          real_stops[j].offset = stops[i].offset;
          real_stops[j].transition_hint = stops[i].transition_hint;
          sit_color_init_copy (&real_stops[j].color, &stops[i].color);
          real_stops[j].color.alpha *= 0;
          j++;
        }

      func (&other, NULL, node, real_stops, j);
    }

  sit_gpu_node_processor_finish_draw (&other, image);

  sit_gpu_node_processor_image_op (self,
                                   image,
                                   ics,
                                   SIT_GPU_SAMPLER_DEFAULT,
                                   &node->bounds,
                                   &bounds);

  g_object_unref (image);
}

static void
sit_gpu_node_processor_linear_gradient_op (SitGpuNodeProcessor   *self,
                                           SitColorState         *target,
                                           SitRenderNode         *node,
                                           const SitGradientStop *stops,
                                           gsize                  n_stops)
{
  const SitGradient *gradient;
  SitColor colors[7];
  graphene_vec4_t offsets[2];
  graphene_vec4_t hints[2];

  gradient = sit_gradient_node_get_gradient (node);

  sit_gpu_color_stops_to_shader (stops,
                                 n_stops,
                                 sit_gradient_get_interpolation (gradient),
                                 sit_gradient_get_hue_interpolation (gradient),
                                 colors,
                                 offsets,
                                 hints);

  sit_gpu_linear_gradient_op (self->frame,
                              sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &node->bounds),
                              target,
                              sit_gradient_get_interpolation (gradient),
                              self->opacity,
                              &self->offset,
                              sit_gpu_frame_should_optimize (self->frame, SIT_GPU_OPTIMIZE_GRADIENTS),
                              sit_gradient_get_premultiplied (gradient),
                              sit_gradient_get_repeat (gradient),
                              &node->bounds,
                              sit_linear_gradient_node_get_start (node),
                              sit_linear_gradient_node_get_end (node),
                              &colors[0],
                              &colors[1],
                              &colors[2],
                              &colors[3],
                              &colors[4],
                              &colors[5],
                              &colors[6],
                              &offsets[0],
                              &offsets[1],
                              &hints[0],
                              &hints[1]);
}

static void
sit_gpu_node_processor_add_linear_gradient_node (SitGpuNodeProcessor *self,
                                                 SitRenderNode       *node)
{
  const SitGradient *gradient = sit_gradient_node_get_gradient (node);

  if (sit_linear_gradient_node_is_zero_length (node))
    {
      switch (sit_gradient_get_repeat (gradient))
        {
        case SIT_REPEAT_NONE:
          return;

        case SIT_REPEAT_PAD:
          /* average first and last color stop */
          {
            SitColor color, start, end;
            SitColorState *interpolation = sit_gradient_get_interpolation (gradient);
            sit_color_convert (&start,
                               interpolation,
                               sit_gradient_get_stop_color (gradient, 0));
            sit_color_convert (&end,
                               interpolation,
                               sit_gradient_get_stop_color (gradient, sit_gradient_get_n_stops (gradient) - 1));
            sit_color_init (&color,
                            interpolation,
                            (float[4]) { 0.5 * (start.values[0] + end.values[0]),
                                         0.5 * (start.values[1] + end.values[1]),
                                         0.5 * (start.values[2] + end.values[2]),
                                         0.5 * (start.values[3] + end.values[3]) });
            sit_gpu_color_op (self->frame,
                              sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &node->bounds),
                              self->ccs,
                              sit_gpu_color_states_find (self->ccs, &color),
                              self->opacity,
                              &self->offset,
                              &node->bounds,
                              &color);
          }
          break;

        case SIT_REPEAT_REPEAT:
        case SIT_REPEAT_REFLECT:
          {
            SitColor color;
            sit_gradient_get_average_color (gradient, &color);
            sit_gpu_color_op (self->frame,
                              sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &node->bounds),
                              self->ccs,
                              sit_gpu_color_states_find (self->ccs, &color),
                              self->opacity,
                              &self->offset,
                              &node->bounds,
                              &color);
            sit_color_finish (&color);
            return;
          }

        default:
          g_assert_not_reached ();
          return;
        }
    }

  sit_gpu_node_processor_add_gradient_node (self,
                                            node,
                                            sit_gradient_get_interpolation (gradient),
                                            sit_gradient_get_stops (gradient),
                                            sit_gradient_get_n_stops (gradient),
                                            sit_gpu_node_processor_linear_gradient_op);
}

static void
sit_gpu_node_processor_radial_gradient_op (SitGpuNodeProcessor   *self,
                                           SitColorState         *target,
                                           SitRenderNode         *node,
                                           const SitGradientStop *stops,
                                           gsize                  n_stops)
{
  const graphene_point_t *start_center, *end_center;
  float start_radius, end_radius, aspect_ratio;
  const SitGradient *gradient;
  SitColor colors[7];
  graphene_vec4_t offsets[2];
  graphene_vec4_t hints[2];

  gradient = sit_gradient_node_get_gradient (node);
  start_center = sit_radial_gradient_node_get_start_center (node);
  start_radius = sit_radial_gradient_node_get_start_radius (node);
  end_center = sit_radial_gradient_node_get_end_center (node);
  end_radius = sit_radial_gradient_node_get_end_radius (node);
  aspect_ratio = sit_radial_gradient_node_get_aspect_ratio (node);

  sit_gpu_color_stops_to_shader (stops,
                                 n_stops,
                                 sit_gradient_get_interpolation (gradient),
                                 sit_gradient_get_hue_interpolation (gradient),
                                 colors,
                                 offsets,
                                 hints);

  sit_gpu_radial_gradient_op (self->frame,
                              sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &node->bounds),
                              target,
                              sit_gradient_get_interpolation (gradient),
                              self->opacity,
                              &self->offset,
                              sit_gpu_frame_should_optimize (self->frame, SIT_GPU_OPTIMIZE_GRADIENTS),
                              graphene_point_equal (start_center, end_center),
                              sit_gradient_get_premultiplied (gradient),
                              sit_gradient_get_repeat (gradient),
                              &node->bounds,
                              &colors[0],
                              &colors[1],
                              &colors[2],
                              &colors[3],
                              &colors[4],
                              &colors[5],
                              &colors[6],
                              &offsets[0],
                              &offsets[1],
                              &hints[0],
                              &hints[1],
                              start_center,
                              &GRAPHENE_SIZE_INIT (
                                  start_radius,
                                  start_radius / aspect_ratio
                              ),
                              end_center,
                              &GRAPHENE_SIZE_INIT (
                                  end_radius,
                                  end_radius / aspect_ratio
                              ));
}

static void
sit_gpu_node_processor_add_radial_gradient_node (SitGpuNodeProcessor *self,
                                                 SitRenderNode       *node)
{
  const SitGradient *gradient = sit_gradient_node_get_gradient (node);

  if (sit_radial_gradient_node_is_zero_length (node))
    {
      switch (sit_gradient_get_repeat (gradient))
        {
        case SIT_REPEAT_NONE:
          return;

        case SIT_REPEAT_PAD:
          /* The default rendering does the right thing */
          break;

        case SIT_REPEAT_REPEAT:
        case SIT_REPEAT_REFLECT:
          {
            SitColor color;
            sit_gradient_get_average_color (gradient, &color);
            sit_gpu_color_op (self->frame,
                              sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &node->bounds),
                              self->ccs,
                              sit_gpu_color_states_find (self->ccs, &color),
                              self->opacity,
                              &self->offset,
                              &node->bounds,
                              &color);
            sit_color_finish (&color);
            return;
          }

        default:
          g_assert_not_reached ();
          return;
        }
    }

  sit_gpu_node_processor_add_gradient_node (self,
                                            node,
                                            sit_gradient_get_interpolation (gradient),
                                            sit_gradient_get_stops (gradient),
                                            sit_gradient_get_n_stops (gradient),
                                            sit_gpu_node_processor_radial_gradient_op);
}

static void
sit_gpu_node_processor_conic_gradient_op (SitGpuNodeProcessor   *self,
                                          SitColorState         *target,
                                          SitRenderNode         *node,
                                          const SitGradientStop *stops,
                                          gsize                  n_stops)
{
  const SitGradient *gradient;
  SitColor colors[7];
  graphene_vec4_t offsets[2];
  graphene_vec4_t hints[2];

  gradient = sit_gradient_node_get_gradient (node);

  sit_gpu_color_stops_to_shader (stops,
                                 n_stops,
                                 sit_gradient_get_interpolation (gradient),
                                 sit_gradient_get_hue_interpolation (gradient),
                                 colors,
                                 offsets,
                                 hints);

  sit_gpu_conic_gradient_op (self->frame,
                             sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &node->bounds),
                             target,
                             sit_gradient_get_interpolation (gradient),
                             self->opacity,
                             &self->offset,
                             sit_gpu_frame_should_optimize (self->frame, SIT_GPU_OPTIMIZE_GRADIENTS),
                             sit_gradient_get_premultiplied (gradient),
                             &node->bounds,
                             sit_conic_gradient_node_get_center (node),
                             sit_conic_gradient_node_get_angle (node),
                             &colors[0],
                             &colors[1],
                             &colors[2],
                             &colors[3],
                             &colors[4],
                             &colors[5],
                             &colors[6],
                             &offsets[0],
                             &offsets[1],
                             &hints[0],
                             &hints[1]);
}

static void
sit_gpu_node_processor_add_conic_gradient_node (SitGpuNodeProcessor *self,
                                                SitRenderNode       *node)
{
  const SitGradient *gradient = sit_gradient_node_get_gradient (node);
  sit_gpu_node_processor_add_gradient_node (self,
                                            node,
                                            sit_gradient_get_interpolation (gradient),
                                            sit_gradient_get_stops (gradient),
                                            sit_gradient_get_n_stops (gradient),
                                            sit_gpu_node_processor_conic_gradient_op);
}

static void
sit_gpu_node_processor_add_blur_node (SitGpuNodeProcessor *self,
                                      SitRenderNode       *node)
{
  SitRenderNode *child;
  SitGpuImage *image;
  graphene_rect_t tex_rect, clip_rect;
  float blur_radius, clip_radius;

  child = sit_blur_node_get_child (node);
  blur_radius = sit_blur_node_get_radius (node);
  if (blur_radius <= 0.f)
    {
      sit_gpu_node_processor_add_node (self, child, 0);
      return;
    }

  clip_radius = sit_cairo_blur_compute_pixels (blur_radius / 2.0);
  sit_gpu_node_processor_get_clip_bounds (self, &clip_rect);
  graphene_rect_inset (&clip_rect, -clip_radius, -clip_radius);
  image = sit_gpu_node_processor_get_node_as_image (self,
                                                    SIT_GPU_AS_IMAGE_SAMPLED_OUT_OF_BOUNDS,
                                                    &clip_rect,
                                                    child,
                                                    0,
                                                    &tex_rect);
  if (image == NULL)
    return;

  sit_gpu_node_processor_blur_op (self,
                                  &node->bounds,
                                  graphene_point_zero (),
                                  blur_radius,
                                  NULL,
                                  image,
                                  sit_memory_format_get_depth (sit_gpu_image_get_format (image),
                                                               sit_gpu_image_get_conversion (image) == SIT_GPU_CONVERSION_SRGB),
                                  &tex_rect);

  g_object_unref (image);
}

static void
sit_gpu_node_processor_add_shadow_node (SitGpuNodeProcessor *self,
                                        SitRenderNode       *node)
{
  SitGpuImage *image;
  graphene_rect_t clip_bounds, tex_rect;
  SitRenderNode *child;
  gsize i, n_shadows;

  n_shadows = sit_shadow_node_get_n_shadows (node);
  child = sit_shadow_node_get_child (node);
  /* enlarge clip for shadow offsets */
  sit_gpu_node_processor_get_clip_bounds (self, &clip_bounds);
  clip_bounds = GRAPHENE_RECT_INIT (clip_bounds.origin.x - node->bounds.size.width + child->bounds.size.width - node->bounds.origin.x + child->bounds.origin.x,
                                    clip_bounds.origin.y - node->bounds.size.height + child->bounds.size.height - node->bounds.origin.y + child->bounds.origin.y,
                                    clip_bounds.size.width + node->bounds.size.width - child->bounds.size.width,
                                    clip_bounds.size.height + node->bounds.size.height - child->bounds.size.height);

  image = sit_gpu_node_processor_get_node_as_image (self,
                                                    SIT_GPU_AS_IMAGE_SAMPLED_OUT_OF_BOUNDS,
                                                    &clip_bounds, 
                                                    child,
                                                    0,
                                                    &tex_rect);
  if (image == NULL)
    return;

  for (i = 0; i < n_shadows; i++)
    {
      const SitShadowEntry *shadow = sit_shadow_node_get_shadow_entry (node, i);

      if (shadow->radius == 0)
        {
          graphene_point_t shadow_offset = GRAPHENE_POINT_INIT (self->offset.x + shadow->offset.x,
                                                                self->offset.y + shadow->offset.y);

          sit_gpu_colorize_op (self->frame,
                               sit_gpu_clip_get_shader_clip (&self->clip, &shadow_offset, &child->bounds),
                               self->ccs,
                               sit_gpu_color_states_find (self->ccs, &shadow->color),
                               1.0f,
                               &shadow_offset,
                               image,
                               SIT_GPU_SAMPLER_TRANSPARENT,
                               &tex_rect,
                               &tex_rect,
                               &shadow->color);
        }
      else
        {
          graphene_rect_t bounds;
          float clip_radius = sit_cairo_blur_compute_pixels (0.5 * shadow->radius);
          graphene_rect_inset_r (&child->bounds, - clip_radius, - clip_radius, &bounds);
          sit_gpu_node_processor_blur_op (self,
                                          &bounds,
                                          &shadow->offset,
                                          shadow->radius,
                                          &shadow->color,
                                          image,
                                          sit_memory_format_get_depth (sit_gpu_image_get_format (image),
                                                                       sit_gpu_image_get_conversion (image) == SIT_GPU_CONVERSION_SRGB),
                                          &tex_rect);
        }
    }

  sit_gpu_texture_op (self->frame,
                      sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &child->bounds),
                      self->ccs,
                      &self->offset,
                      image,
                      SIT_GPU_SAMPLER_DEFAULT,
                      &tex_rect,
                      &tex_rect);

  g_object_unref (image);
}

static void
sit_gpu_node_processor_add_gl_shader_node (SitGpuNodeProcessor *self,
                                           SitRenderNode       *node)
{
  sit_gpu_color_op (self->frame,
                    sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &node->bounds),
                    self->ccs,
                    SIT_COLOR_STATE_SRGB,
                    self->opacity,
                    &self->offset,
                    &node->bounds,
                    &SIT_COLOR_SRGB (1, 105/255., 180/255., 1));
}

static void
sit_gpu_node_processor_add_blend_node (SitGpuNodeProcessor *self,
                                       SitRenderNode       *node)
{
  SitRenderNode *bottom_child, *top_child;
  graphene_rect_t bottom_rect, top_rect;
  SitGpuImage *bottom_image, *top_image;

  bottom_child = sit_blend_node_get_bottom_child (node);
  top_child = sit_blend_node_get_top_child (node);

  bottom_image = sit_gpu_node_processor_get_node_as_image (self,
                                                           0,
                                                           NULL,
                                                           bottom_child,
                                                           0,
                                                           &bottom_rect);
  top_image = sit_gpu_node_processor_get_node_as_image (self,
                                                        0,
                                                        NULL,
                                                        top_child,
                                                        1,
                                                        &top_rect);

  if (bottom_image == NULL)
    {
      if (top_image == NULL)
        return;

      bottom_image = g_object_ref (top_image);
      bottom_rect = *graphene_rect_zero ();
    }
  else if (top_image == NULL)
    {
      top_image = g_object_ref (bottom_image);
      top_rect = *graphene_rect_zero ();
    }

  sit_gpu_blend_mode_op (self->frame,
                         sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &node->bounds),
                         self->ccs,
                         sit_blend_node_get_color_state (node),
                         self->opacity,
                         &self->offset,
                         bottom_image,
                         SIT_GPU_SAMPLER_DEFAULT,
                         top_image,
                         SIT_GPU_SAMPLER_DEFAULT,
                         sit_blend_node_get_blend_mode (node),
                         &node->bounds,
                         &bottom_rect,
                         &top_rect);

  g_object_unref (top_image);
  g_object_unref (bottom_image);
}

static void
sit_gpu_node_processor_add_arithmetic_node (SitGpuNodeProcessor *self,
                                            SitRenderNode       *node)
{
  float k1, k2, k3, k4;
  SitRenderNode *first_child, *second_child;
  graphene_rect_t first_rect, second_rect;
  SitGpuImage *first_image, *second_image;

  sit_arithmetic_node_get_factors (node, &k1, &k2, &k3, &k4);

  first_child = sit_arithmetic_node_get_first_child (node);
  second_child = sit_arithmetic_node_get_second_child (node);

  first_image = sit_gpu_node_processor_get_node_as_image (self,
                                                          0,
                                                          NULL,
                                                          first_child,
                                                          0,
                                                          &first_rect);
  second_image = sit_gpu_node_processor_get_node_as_image (self,
                                                           0,
                                                           NULL,
                                                           second_child,
                                                           1,
                                                           &second_rect);

  if (first_image == NULL)
    {
      if (second_image == NULL)
        return;

      first_image = g_object_ref (second_image);
      first_rect = *graphene_rect_zero ();
    }
  else if (second_image == NULL)
    {
      second_image = g_object_ref (first_image);
      second_rect = *graphene_rect_zero ();
    }

  sit_gpu_arithmetic_op (self->frame,
                         sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &node->bounds),
                         self->ccs,
                         sit_arithmetic_node_get_color_state (node),
                         self->opacity,
                         &self->offset,
                         first_image,
                         SIT_GPU_SAMPLER_DEFAULT,
                         second_image,
                         SIT_GPU_SAMPLER_DEFAULT,
                         &node->bounds,
                         &first_rect,
                         &second_rect,
                         k1, k2, k3, k4);

  g_object_unref (first_image);
  g_object_unref (second_image);
}

static void
sit_gpu_node_processor_add_cross_fade_node (SitGpuNodeProcessor *self,
                                            SitRenderNode       *node)
{
  SitRenderNode *start_child, *end_child;
  graphene_rect_t start_rect, end_rect;
  SitGpuImage *start_image, *end_image;
  float progress, old_opacity;

  start_child = sit_cross_fade_node_get_start_child (node);
  end_child = sit_cross_fade_node_get_end_child (node);
  progress = sit_cross_fade_node_get_progress (node);

  if (progress <= 0.0)
    {
      sit_gpu_node_processor_add_node (self, start_child, 0);
      return;
    }
  if (progress >= 1.0)
    {
      sit_gpu_node_processor_add_node (self, end_child, 1);
      return;
    }

  start_image = sit_gpu_node_processor_get_node_as_image (self,
                                                          0,
                                                          NULL,
                                                          start_child,
                                                          0,
                                                          &start_rect);
  end_image = sit_gpu_node_processor_get_node_as_image (self,
                                                        0,
                                                        NULL,
                                                        end_child,
                                                        1,
                                                        &end_rect);

  if (start_image == NULL)
    {
      if (end_image == NULL)
        return;

      old_opacity = self->opacity;
      self->opacity *= progress;
      sit_gpu_node_processor_image_op (self,
                                       end_image,
                                       self->ccs,
                                       SIT_GPU_SAMPLER_DEFAULT,
                                       &end_child->bounds,
                                       &end_rect);
      g_object_unref (end_image);
      self->opacity = old_opacity;
      return;
    }
  else if (end_image == NULL)
    {
      old_opacity = self->opacity;
      self->opacity *= (1 - progress);
      sit_gpu_node_processor_image_op (self,
                                       start_image,
                                       self->ccs,
                                       SIT_GPU_SAMPLER_DEFAULT,
                                       &start_child->bounds,
                                       &start_rect);
      g_object_unref (start_image);
      self->opacity = old_opacity;
      return;
    }

  sit_gpu_cross_fade_op (self->frame,
                         sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &node->bounds),
                         self->ccs,
                         self->opacity,
                         &self->offset,
                         start_image,
                         SIT_GPU_SAMPLER_DEFAULT,
                         end_image,
                         SIT_GPU_SAMPLER_DEFAULT,
                         &node->bounds,
                         &start_rect,
                         &end_rect,
                         progress);

  g_object_unref (end_image);
  g_object_unref (start_image);
}

static void
sit_gpu_node_processor_add_displacement_node (SitGpuNodeProcessor *self,
                                              SitRenderNode       *node)
{
  graphene_rect_t bounds, child_bounds, displacement_rect, child_rect;
  SitRenderNode *displacement_child, *child;
  SitGpuImage *displacement_image, *child_image;
  const graphene_size_t *max;
  const SitColorChannel *channels;
  const graphene_point_t *offset;

  if (!sit_gpu_node_processor_clip_node_bounds (self, node, &bounds))
    return;

  displacement_child = sit_displacement_node_get_displacement (node);
  child = sit_displacement_node_get_child (node);
  max = sit_displacement_node_get_max (node);
  channels = sit_displacement_node_get_channels (node);
  offset = sit_displacement_node_get_offset (node);

  child_bounds = bounds;
  graphene_rect_inset (&child_bounds, - max->width, - max->height);
  child_image = sit_gpu_node_processor_get_node_as_image (self,
                                                          0,
                                                          &child_bounds,
                                                          child,
                                                          0,
                                                          &child_rect);
  if (child_image == NULL)
    return;

  displacement_image = sit_gpu_node_processor_get_node_as_image (self,
                                                                 0,
                                                                 &bounds,
                                                                 displacement_child,
                                                                 1,
                                                                 &displacement_rect);
  if (displacement_image == NULL)
    return; /* technically we have to render TRANSPARENT everywhere */

  sit_gpu_displacement_op (self->frame,
                           sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &bounds),
                           self->ccs,
                           self->opacity,
                           &self->offset,
                           displacement_image,
                           SIT_GPU_SAMPLER_TRANSPARENT,
                           child_image,
                           SIT_GPU_SAMPLER_TRANSPARENT,
                           &bounds,
                           &displacement_rect,
                           &child_rect,
                           channels[0],
                           channels[1],
                           max,
                           sit_displacement_node_get_scale (node),
                           &GRAPHENE_SIZE_INIT (offset->x, offset->y));

  g_object_unref (displacement_image);
  g_object_unref (child_image);
}

static void
sit_gpu_node_processor_add_mask_node (SitGpuNodeProcessor *self,
                                      SitRenderNode       *node)
{
  SitRenderNode *source_child, *mask_child;
  SitGpuImage *mask_image;
  graphene_rect_t bounds, mask_rect;
  SitMaskMode mask_mode;

  source_child = sit_mask_node_get_source (node);
  mask_child = sit_mask_node_get_mask (node);
  mask_mode = sit_mask_node_get_mask_mode (node);

  if (!sit_gpu_node_processor_clip_node_bounds_and_snap_to_grid (self, node, &bounds))
    return;

  mask_image = sit_gpu_node_processor_get_node_as_image (self,
                                                         0,
                                                         &bounds,
                                                         mask_child,
                                                         1,
                                                         &mask_rect);
  if (mask_image == NULL)
    {
      if (mask_mode == SIT_MASK_MODE_INVERTED_ALPHA)
        sit_gpu_node_processor_add_node (self, source_child, 0);
      return;
    }

  if (sit_render_node_get_node_type (source_child) == SIT_COLOR_NODE &&
      mask_mode == SIT_MASK_MODE_ALPHA)
    {
      const SitColor *color = sit_color_node_get_sit_color (source_child);
      sit_gpu_colorize_op (self->frame,
                           sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &bounds),
                           self->ccs,
                           sit_gpu_color_states_find (self->ccs, color),
                           self->opacity,
                           &self->offset,
                           mask_image,
                           SIT_GPU_SAMPLER_DEFAULT,
                           &bounds,
                           &mask_rect,
                           color);
    }
  else
    {
      SitGpuImage *source_image;
      graphene_rect_t source_rect;

      source_image = sit_gpu_node_processor_get_node_as_image (self,
                                                               0,
                                                               &bounds,
                                                               source_child,
                                                               0,
                                                               &source_rect);
      if (source_image == NULL)
        {
          g_object_unref (mask_image);
          return;
        }

      sit_gpu_mask_op (self->frame,
                       sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &bounds),
                       self->ccs,
                       self->opacity,
                       &self->offset,
                       source_image,
                       SIT_GPU_SAMPLER_DEFAULT,
                       mask_image,
                       SIT_GPU_SAMPLER_DEFAULT,
                       mask_mode,
                       &bounds,
                       &source_rect,
                       &mask_rect);

      g_object_unref (source_image);
    }

  g_object_unref (mask_image);
}

static void
sit_gpu_node_processor_add_glyph_node (SitGpuNodeProcessor *self,
                                       SitRenderNode       *node)
{
  SitGpuCache *cache;
  const PangoGlyphInfo *glyphs;
  PangoFont *font;
  graphene_point_t offset;
  guint num_glyphs;
  float scale;
  float align_scale_x, align_scale_y;
  unsigned int flags_mask;
  const float pango_scale = PANGO_SCALE;
  cairo_hint_style_t hint_style;
  const SitColor *color;
  SitColorState *acs;
  SitColor color2;
  SitGpuShaderClip node_clip;

  if (self->opacity < 1.0 &&
      sit_text_node_has_color_glyphs (node))
    {
      sit_gpu_node_processor_add_with_offscreen (self, node);
      return;
    }

  cache = sit_gpu_device_get_cache (sit_gpu_frame_get_device (self->frame));

  glyphs = sit_text_node_get_glyphs (node, &num_glyphs);
  font = sit_text_node_get_font (node);
  offset = *sit_text_node_get_offset (node);
  hint_style = sit_text_node_get_font_hint_style (node);
  color = sit_text_node_get_sit_color (node);

  acs = sit_gpu_color_states_find (self->ccs, color);
  sit_color_convert (&color2, acs, color);

  node_clip = sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &node->bounds),

  offset.x += self->offset.x;
  offset.y += self->offset.y;

  scale = MAX (graphene_vec2_get_x (&self->scale), graphene_vec2_get_y (&self->scale));

  if (hint_style != CAIRO_HINT_STYLE_NONE)
    {
      align_scale_x = scale * 4;
      align_scale_y = scale;
      flags_mask = 3;
    }
  else
    {
      align_scale_x = align_scale_y = scale * 4;
      flags_mask = 15;
    }

  for (guint i = 0; i < num_glyphs; i++)
    {
      SitGpuImage *image;
      graphene_rect_t glyph_bounds, glyph_tex_rect;
      graphene_point_t glyph_offset, glyph_origin;
      SitGpuGlyphLookupFlags flags;
      SitGpuShaderClip glyph_clip;

      glyph_origin = GRAPHENE_POINT_INIT (offset.x + glyphs[i].geometry.x_offset / pango_scale,
                                          offset.y + glyphs[i].geometry.y_offset / pango_scale);

      glyph_origin.x = floorf (glyph_origin.x * align_scale_x + 0.5f);
      glyph_origin.y = floorf (glyph_origin.y * align_scale_y + 0.5f);
      flags = (((int) glyph_origin.x & 3) | (((int) glyph_origin.y & 3) << 2)) & flags_mask;
      glyph_origin.x /= align_scale_x;
      glyph_origin.y /= align_scale_y;

      image = sit_gpu_cached_glyph_lookup (cache,
                                           self->frame,
                                           font,
                                           glyphs[i].glyph,
                                           flags,
                                           scale,
                                           &glyph_bounds,
                                           &glyph_offset);

      glyph_tex_rect = GRAPHENE_RECT_INIT (-glyph_bounds.origin.x / scale,
                                           -glyph_bounds.origin.y / scale,
                                           sit_gpu_image_get_width (image) / scale,
                                           sit_gpu_image_get_height (image) / scale);
      glyph_bounds = GRAPHENE_RECT_INIT (0,
                                         0,
                                         glyph_bounds.size.width / scale,
                                         glyph_bounds.size.height / scale);
      glyph_origin = GRAPHENE_POINT_INIT (glyph_origin.x - glyph_offset.x / scale,
                                          glyph_origin.y - glyph_offset.y / scale);

      if (node_clip == SIT_GPU_SHADER_CLIP_NONE)
        glyph_clip = SIT_GPU_SHADER_CLIP_NONE;
      else
        glyph_clip = sit_gpu_clip_get_shader_clip (&self->clip, &glyph_origin, &glyph_bounds);

      if (glyphs[i].attr.is_color)
        sit_gpu_texture_op (self->frame,
                            glyph_clip,
                            self->ccs,
                            &glyph_origin,
                            image,
                            SIT_GPU_SAMPLER_DEFAULT,
                            &glyph_bounds,
                            &glyph_tex_rect);
      else
        sit_gpu_colorize_op (self->frame,
                             glyph_clip,
                             self->ccs,
                             acs,
                             self->opacity,
                             &glyph_origin,
                             image,
                             SIT_GPU_SAMPLER_DEFAULT,
                             &glyph_bounds,
                             &glyph_tex_rect,
                             &color2);

      offset.x += glyphs[i].geometry.width / pango_scale;
    }

  sit_color_finish (&color2);
}

static void
sit_gpu_node_processor_add_color_matrix_node (SitGpuNodeProcessor *self,
                                              SitRenderNode       *node)
{
  SitGpuImage *image;
  SitRenderNode *child;
  graphene_matrix_t opacity_matrix;
  const graphene_matrix_t *color_matrix;
  graphene_rect_t tex_rect;

  child = sit_color_matrix_node_get_child (node);

  color_matrix = sit_color_matrix_node_get_color_matrix (node);
  if (self->opacity < 1.0f)
    {
      graphene_matrix_init_from_float (&opacity_matrix,
                                       (float[16]) {
                                           1.0f, 0.0f, 0.0f, 0.0f,
                                           0.0f, 1.0f, 0.0f, 0.0f,
                                           0.0f, 0.0f, 1.0f, 0.0f,
                                           0.0f, 0.0f, 0.0f, self->opacity
                                      });
      graphene_matrix_multiply (&opacity_matrix, color_matrix, &opacity_matrix);
      color_matrix = &opacity_matrix;
    }

  image = sit_gpu_node_processor_get_node_as_image (self,
                                                    0,
                                                    NULL,
                                                    child,
                                                    0,
                                                    &tex_rect);
  if (image == NULL)
    return;

  sit_gpu_color_matrix_op (self->frame,
                           sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &node->bounds),
                           self->ccs,
                           sit_color_matrix_node_get_color_state (node),
                           &self->offset,
                           image,
                           SIT_GPU_SAMPLER_DEFAULT,
                           color_matrix,
                           sit_color_matrix_node_get_color_offset (node),
                           &node->bounds,
                           &tex_rect);

  g_object_unref (image);
}

static void
copy_component_transfer (const SitComponentTransfer *transfer,
                         float                       params[4],
                         float                       table[32],
                         guint                      *n)
{
  params[0] = transfer->kind;
  switch (transfer->kind)
    {
    case SIT_COMPONENT_TRANSFER_IDENTITY:
      break;
    case SIT_COMPONENT_TRANSFER_LEVELS:
      params[1] = transfer->levels.n;
      break;
    case SIT_COMPONENT_TRANSFER_LINEAR:
      params[1] = transfer->linear.m;
      params[2] = transfer->linear.b;
      break;
    case SIT_COMPONENT_TRANSFER_GAMMA:
      params[1] = transfer->gamma.amp;
      params[2] = transfer->gamma.exp;
      params[3] = transfer->gamma.ofs;
      break;
    case SIT_COMPONENT_TRANSFER_DISCRETE:
    case SIT_COMPONENT_TRANSFER_TABLE:
      if (*n + transfer->table.n >= 32)
        g_warning ("tables too big in component transfer");
      params[1] = transfer->table.n;
      params[2] = *n;
      for (guint i = 0; i < transfer->table.n && *n + i < 32; i++)
        table[*n + i] = transfer->table.values[i];
      *n += transfer->table.n;
      break;
    default:
      g_assert_not_reached ();
    }
}

static void
sit_gpu_node_processor_add_component_transfer_node (SitGpuNodeProcessor *self,
                                                    SitRenderNode       *node)
{
  SitGpuImage *image;
  SitRenderNode *child;
  graphene_rect_t tex_rect;
  float params[4];
  graphene_vec4_t params_vec[4];
  float table[32];
  graphene_vec4_t table_vec[8];
  guint i, n;

  child = sit_component_transfer_node_get_child (node);

  image = sit_gpu_node_processor_get_node_as_image (self,
                                                    0,
                                                    NULL,
                                                    child,
                                                    0,
                                                    &tex_rect);
  if (image == NULL)
    return;

  n = 0;
  for (i = 0; i < 4; i++)
    {
      copy_component_transfer (sit_component_transfer_node_get_transfer (node, i),
                               params,
                               table,
                               &n);
      graphene_vec4_init_from_float (&params_vec[i], params);
    }
  for (i = 0; i < 8; i++)
    {
      graphene_vec4_init_from_float (&table_vec[i], &table[4 * i]);
    }

  sit_gpu_component_transfer_op (self->frame,
                                 sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &node->bounds),
                                 self->ccs,
                                 sit_component_transfer_node_get_color_state (node),
                                 self->opacity,
                                 &self->offset,
                                 image,
                                 SIT_GPU_SAMPLER_DEFAULT,
                                 &params_vec[0],
                                 &params_vec[1],
                                 &params_vec[2],
                                 &params_vec[3],
                                 &table_vec[0],
                                 &table_vec[1],
                                 &table_vec[2],
                                 &table_vec[3],
                                 &table_vec[4],
                                 &table_vec[5],
                                 &table_vec[6],
                                 &table_vec[7],
                                 &node->bounds,
                                 &tex_rect);

  g_object_unref (image);
}

static void
sit_gpu_node_processor_repeat_tile (SitGpuNodeProcessor    *self,
                                    const graphene_rect_t  *rect,
                                    float                   x,
                                    float                   y,
                                    SitRenderNode          *child,
                                    const graphene_rect_t  *child_bounds)
{
  SitGpuImage *image;
  graphene_rect_t clipped_child_bounds, offset_rect;

  sit_rect_init_offset (&offset_rect,
                        rect,
                        &GRAPHENE_POINT_INIT (- x * child_bounds->size.width,
                                              - y * child_bounds->size.height));
  if (!sit_rect_intersection (&offset_rect, child_bounds, &clipped_child_bounds))
    {
      /* rounding error hits again */
      return;
    }

  image = sit_gpu_node_processor_get_node_as_image (self,
                                                    SIT_GPU_AS_IMAGE_EXACT_SIZE,
                                                    &clipped_child_bounds,
                                                    child,
                                                    0,
                                                    &clipped_child_bounds);
  g_return_if_fail (image);

  sit_gpu_texture_op (self->frame,
                      sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, rect),
                      self->ccs,
                      &self->offset,
                      image,
                      SIT_GPU_SAMPLER_REPEAT,
                      rect,
                      &GRAPHENE_RECT_INIT (
                          clipped_child_bounds.origin.x + x * child_bounds->size.width,
                          clipped_child_bounds.origin.y + y * child_bounds->size.height,
                          clipped_child_bounds.size.width,
                          clipped_child_bounds.size.height
                      ));

  g_object_unref (image);
}

static void
sit_gpu_node_processor_add_repeat_node (SitGpuNodeProcessor *self,
                                        SitRenderNode       *node)
{
  SitRenderNode *child;
  const graphene_rect_t *child_bounds;
  graphene_rect_t bounds;
  float tile_left, tile_right, tile_top, tile_bottom;
  SitRepeat repeat;
  gboolean avoid_offscreen;

  child = sit_repeat_node_get_child (node);
  child_bounds = sit_repeat_node_get_child_bounds (node);
  if (sit_rect_is_empty (child_bounds))
    return;

  repeat = sit_repeat_node_get_repeat (node);
  if (repeat == SIT_REPEAT_NONE)
    {
      sit_gpu_node_processor_add_node_clipped (self,
                                               child,
                                               0,
                                               &node->bounds);
      return;
    }

  sit_gpu_node_processor_get_clip_bounds (self, &bounds);
  if (!sit_rect_intersection (&bounds, &node->bounds, &bounds))
    return;

  tile_left = (bounds.origin.x - child_bounds->origin.x) / child_bounds->size.width;
  tile_right = (bounds.origin.x + bounds.size.width - child_bounds->origin.x) / child_bounds->size.width;
  tile_top = (bounds.origin.y - child_bounds->origin.y) / child_bounds->size.height;
  tile_bottom = (bounds.origin.y + bounds.size.height - child_bounds->origin.y) / child_bounds->size.height;
  avoid_offscreen = !sit_gpu_frame_should_optimize (self->frame, SIT_GPU_OPTIMIZE_REPEAT);

  if (repeat == SIT_REPEAT_PAD)
    {
      graphene_rect_t clipped_child_bounds;
      SitGpuImage *image;

      sit_repeat_node_compute_rect_for_pad (&bounds,
                                            child_bounds,
                                            &clipped_child_bounds);
      image = sit_gpu_node_processor_get_node_as_image (self,
                                                        SIT_GPU_AS_IMAGE_EXACT_SIZE,
                                                        &clipped_child_bounds,
                                                        child,
                                                        0,
                                                        &clipped_child_bounds);
      g_return_if_fail (image);
      sit_gpu_texture_op (self->frame,
                          sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &bounds),
                          self->ccs,
                          &self->offset,
                          image,
                          SIT_GPU_SAMPLER_DEFAULT,
                          &bounds,
                          &clipped_child_bounds);
      g_object_unref (image);
    }
  else if (repeat == SIT_REPEAT_REFLECT)
    {
      graphene_rect_t clipped_child_bounds;
      graphene_point_t pos;
      SitGpuImage *image;

      sit_repeat_node_compute_rect_for_reflect (&bounds,
                                                child_bounds,
                                                &clipped_child_bounds,
                                                &pos);
      image = sit_gpu_node_processor_get_node_as_image (self,
                                                        SIT_GPU_AS_IMAGE_EXACT_SIZE,
                                                        &clipped_child_bounds,
                                                        child,
                                                        0,
                                                        &clipped_child_bounds);
      g_return_if_fail (image);
      clipped_child_bounds.origin = pos;
      sit_gpu_texture_op (self->frame,
                          sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &bounds),
                          self->ccs,
                          &self->offset,
                          image,
                          SIT_GPU_SAMPLER_REFLECT,
                          &bounds,
                          &clipped_child_bounds);
      g_object_unref (image);
    }
  else
    {
      /* the 1st check tests that a tile fully fits into the bounds,
       * the 2nd check is to catch the case where it fits exactly */
      if (!avoid_offscreen &&
          ceilf (tile_left) < floorf (tile_right) &&
          bounds.size.width > child_bounds->size.width)
        {
          if (ceilf (tile_top) < floorf (tile_bottom) &&
              bounds.size.height > child_bounds->size.height)
            {
              /* tile in both directions */
              sit_gpu_node_processor_repeat_tile (self,
                                                  &bounds,
                                                  ceilf (tile_left),
                                                  ceilf (tile_top),
                                                  child,
                                                  child_bounds);
            }
          else
            {
              /* tile horizontally, repeat vertically */
              float y;
              for (y = floorf (tile_top); y < ceilf (tile_bottom); y++)
                {
                  float start_y = MAX (bounds.origin.y,
                                       child_bounds->origin.y + y * child_bounds->size.height);
                  float end_y = MIN (bounds.origin.y + bounds.size.height,
                                     child_bounds->origin.y + (y + 1) * child_bounds->size.height);
                  sit_gpu_node_processor_repeat_tile (self,
                                                      &GRAPHENE_RECT_INIT (
                                                        bounds.origin.x,
                                                        start_y,
                                                        bounds.size.width,
                                                        end_y - start_y
                                                      ),
                                                      ceilf (tile_left),
                                                      y,
                                                      child,
                                                      child_bounds);
                }
            }
        }
      else if (!avoid_offscreen &&
               ceilf (tile_top) < floorf (tile_bottom) &&
               bounds.size.height > child_bounds->size.height)
        {
          /* repeat horizontally, tile vertically */
          float x;
          for (x = floorf (tile_left); x < ceilf (tile_right); x++)
            {
              float start_x = MAX (bounds.origin.x,
                                   child_bounds->origin.x + x * child_bounds->size.width);
              float end_x = MIN (bounds.origin.x + bounds.size.width,
                                 child_bounds->origin.x + (x + 1) * child_bounds->size.width);
              sit_gpu_node_processor_repeat_tile (self,
                                                  &GRAPHENE_RECT_INIT (
                                                    start_x,
                                                    bounds.origin.y,
                                                    end_x - start_x,
                                                    bounds.size.height
                                                  ),
                                                  x,
                                                  ceilf (tile_top),
                                                  child,
                                                  child_bounds);
            }
        }
      else
        {
          /* repeat in both directions */
          graphene_point_t old_offset, offset;
          graphene_rect_t clip_bounds;
          float x, y;

          old_offset = self->offset;

          for (x = floorf (tile_left); x < ceilf (tile_right); x++)
            {
              offset.x = x * child_bounds->size.width;
              for (y = floorf (tile_top); y < ceilf (tile_bottom); y++)
                {
                  offset.y = y * child_bounds->size.height;
                  self->offset = GRAPHENE_POINT_INIT (old_offset.x + offset.x, old_offset.y + offset.y);
                  clip_bounds = GRAPHENE_RECT_INIT (bounds.origin.x - offset.x,
                                                    bounds.origin.y - offset.y,
                                                    bounds.size.width,
                                                    bounds.size.height);
                  if (!sit_rect_intersection (&clip_bounds, child_bounds, &clip_bounds))
                    continue;
                  sit_gpu_node_processor_add_node_clipped (self,
                                                           child,
                                                           0,
                                                           &clip_bounds);
                }
            }

          self->offset = old_offset;
        }
    }
}

static void
sit_gpu_node_processor_add_fill_node (SitGpuNodeProcessor *self,
                                      SitRenderNode       *node)
{
  graphene_rect_t clip_bounds;
  SitGpuImage *mask_image;
  SitRenderNode *child;
  graphene_rect_t tex_rect;
  SitGpuCache *cache;

  if (!sit_gpu_node_processor_clip_node_bounds_and_snap_to_grid (self, node, &clip_bounds))
    return;

  child = sit_fill_node_get_child (node);

  cache = sit_gpu_device_get_cache (sit_gpu_frame_get_device (self->frame));

  mask_image = sit_gpu_cached_fill_lookup (cache,
                                           self->frame,
                                           &self->scale,
                                           &clip_bounds,
                                           sit_fill_node_get_path (node),
                                           sit_fill_node_get_fill_rule (node),
                                           &tex_rect);
  if (mask_image == NULL)
    return;

  if (SIT_RENDER_NODE_TYPE (child) == SIT_COLOR_NODE)
    {
      const SitColor *color = sit_color_node_get_sit_color (child);

      sit_gpu_colorize_op (self->frame,
                           sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &clip_bounds),
                           self->ccs,
                           sit_gpu_color_states_find (self->ccs, color),
                           self->opacity,
                           &self->offset,
                           mask_image,
                           SIT_GPU_SAMPLER_DEFAULT,
                           &clip_bounds,
                           &tex_rect,
                           color);
    }
  else
    {
      SitGpuImage *source_image;
      graphene_rect_t source_rect;

      source_image = sit_gpu_node_processor_get_node_as_image (self,
                                                               0,
                                                               &clip_bounds,
                                                               child,
                                                               0,
                                                               &source_rect);

      if (source_image != NULL)
        {
          sit_gpu_mask_op (self->frame,
                           sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &clip_bounds),
                           self->ccs,
                           self->opacity,
                           &self->offset,
                           source_image,
                           SIT_GPU_SAMPLER_DEFAULT,
                           mask_image,
                           SIT_GPU_SAMPLER_DEFAULT,
                           SIT_MASK_MODE_ALPHA,
                           &clip_bounds,
                           &source_rect,
                           &tex_rect);

          g_object_unref (source_image);
        }
    }

  g_object_unref (mask_image);
}

static void
sit_gpu_node_processor_add_stroke_node (SitGpuNodeProcessor *self,
                                        SitRenderNode       *node)
{
  graphene_rect_t clip_bounds;
  SitGpuImage *mask_image;
  SitRenderNode *child;
  graphene_rect_t tex_rect;
  SitGpuCache *cache;

  if (!sit_gpu_node_processor_clip_node_bounds_and_snap_to_grid (self, node, &clip_bounds))
    return;

  child = sit_stroke_node_get_child (node);

  cache = sit_gpu_device_get_cache (sit_gpu_frame_get_device (self->frame));

  mask_image = sit_gpu_cached_stroke_lookup (cache,
                                             self->frame,
                                             &self->scale,
                                             &clip_bounds,
                                             sit_stroke_node_get_path (node),
                                             sit_stroke_node_get_stroke (node),
                                             &tex_rect);
  if (mask_image == NULL)
    return;

  if (SIT_RENDER_NODE_TYPE (child) == SIT_COLOR_NODE)
    {
      const SitColor *color = sit_color_node_get_sit_color (child);

      sit_gpu_colorize_op (self->frame,
                           sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &clip_bounds),
                           self->ccs,
                           sit_gpu_color_states_find (self->ccs, color),
                           self->opacity,
                           &self->offset,
                           mask_image,
                           SIT_GPU_SAMPLER_DEFAULT,
                           &clip_bounds,
                           &tex_rect,
                           color);
    }
  else
    {
      SitGpuImage *source_image;
      graphene_rect_t source_rect;

      source_image = sit_gpu_node_processor_get_node_as_image (self,
                                                               0,
                                                               &clip_bounds,
                                                               child,
                                                               0,
                                                               &source_rect);
      if (source_image != NULL)
        {
          sit_gpu_mask_op (self->frame,
                           sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &clip_bounds),
                           self->ccs,
                           self->opacity,
                           &self->offset,
                           source_image,
                           SIT_GPU_SAMPLER_DEFAULT,
                           mask_image,
                           SIT_GPU_SAMPLER_DEFAULT,
                           SIT_MASK_MODE_ALPHA,
                           &clip_bounds,
                           &source_rect,
                           &tex_rect);

          g_object_unref (source_image);
        }
    }

  g_object_unref (mask_image);
}

static void
sit_gpu_node_processor_add_subsurface_node (SitGpuNodeProcessor *self,
                                            SitRenderNode       *node)
{
  SitSubsurface *subsurface;

  subsurface = sit_subsurface_node_get_subsurface (node);
  if (subsurface == NULL ||
      sit_subsurface_get_texture (subsurface) == NULL ||
      sit_subsurface_get_parent (subsurface) != sit_draw_context_get_surface (sit_gpu_frame_get_context (self->frame)))
    {
      sit_gpu_node_processor_add_node (self, sit_subsurface_node_get_child (node), 0);
      return;
    }

  if (!sit_subsurface_is_above_parent (subsurface))
    {
      cairo_rectangle_int_t int_clipped;
      graphene_rect_t rect, clipped;

      sit_rect_init_offset (&rect, &node->bounds, &self->offset);
      if (!sit_rect_intersection (&self->clip.rect.bounds, &rect, &clipped))
        return;

      if (sit_gpu_frame_should_optimize (self->frame, SIT_GPU_OPTIMIZE_CLEAR) &&
          node->bounds.size.width * node->bounds.size.height > 100 * 100 && /* not worth the effort for small images */
          (self->clip.type != SIT_GPU_CLIP_ROUNDED ||
           sit_gpu_clip_contains_rect (&self->clip, &GRAPHENE_POINT_INIT(0,0), &clipped)) &&
          sit_gpu_node_processor_rect_is_integer (self, &clipped, &int_clipped))
        {
          if (sit_rectangle_intersect (&int_clipped, &self->scissor, &int_clipped))
            {
              float color[4] = { 0, 0, 0, 0 };
              sit_gpu_clear_op (self->frame, &int_clipped, color);
            }
        }
      else
        {
          self->blend = SIT_GPU_BLEND_CLEAR;
          self->pending_globals |= SIT_GPU_GLOBAL_BLEND;
          sit_gpu_node_processor_sync_globals (self, 0);
          SitColor white;

          sit_color_init (&white, self->ccs, ((float[]) { 1, 1, 1, 1 }));
          sit_gpu_color_op (self->frame,
                            sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &node->bounds),
                            self->ccs,
                            self->ccs,
                            1,
                            &self->offset,
                            &node->bounds,
                            &white);
          sit_color_finish (&white);

          self->blend = SIT_GPU_BLEND_OVER;
          self->pending_globals |= SIT_GPU_GLOBAL_BLEND;
        }
    }
}

static gboolean
sit_gpu_node_processor_add_first_subsurface_node (SitGpuNodeProcessor *self,
                                                  SitGpuFirstNodeInfo *info,
                                                  SitRenderNode       *node)
{
  SitSubsurface *subsurface;

  subsurface = sit_subsurface_node_get_subsurface (node);
  if (subsurface == NULL ||
      sit_subsurface_get_texture (subsurface) == NULL ||
      sit_subsurface_get_parent (subsurface) != sit_draw_context_get_surface (sit_gpu_frame_get_context (self->frame)))
    {
      return sit_gpu_node_processor_add_first_node (self,
                                                    info,
                                                    sit_subsurface_node_get_child (node),
                                                    0);
    }

  if (sit_subsurface_is_above_parent (subsurface))
    return FALSE;

  if (!sit_gpu_node_processor_clip_first_node (self, info, &node->bounds))
    return FALSE;

  sit_gpu_first_node_begin_rendering (self, info, SIT_VEC4_TRANSPARENT);

  return TRUE;
}

static SitGpuImage *
sit_gpu_get_subsurface_node_as_image (SitGpuFrame           *frame,
                                      SitGpuAsImageFlags     flags,
                                      SitColorState         *ccs,
                                      const graphene_rect_t *clip_bounds,
                                      const graphene_vec2_t *scale,
                                      SitRenderNode         *node,
                                      graphene_rect_t       *out_bounds)
{
  SitGpuImage *result;
  SitRenderNode *child;
#ifndef G_DISABLE_ASSERT
  SitSubsurface *subsurface;

  subsurface = sit_subsurface_node_get_subsurface (node);
  g_assert (subsurface == NULL ||
            sit_subsurface_get_texture (subsurface) == NULL ||
            sit_subsurface_get_parent (subsurface) != sit_draw_context_get_surface (sit_gpu_frame_get_context (frame)));
#endif

  child = sit_subsurface_node_get_child (node);

  sit_gpu_frame_start_node (frame, child, 0);

  result = sit_gpu_get_node_as_image (frame,
                                      flags,
                                      ccs,
                                      clip_bounds,
                                      scale,
                                      child,
                                      out_bounds);

  sit_gpu_frame_end_node (frame);

  return result;
}

static void
sit_gpu_node_processor_add_copy_node (SitGpuNodeProcessor *self,
                                      SitRenderNode       *node)
{
  g_warning_once ("Bug: The GPU renderer should never see copy nodes");
}

static void
sit_gpu_node_processor_add_paste_node (SitGpuNodeProcessor *self,
                                       SitRenderNode       *node)
{
  g_warning_once ("Bug: The GPU renderer should never see paste nodes");
}

static gboolean
sit_gpu_porter_duff_needs_dual_blend (SitPorterDuff op)
{
  switch (op)
  {
    case SIT_PORTER_DUFF_DEST:
    case SIT_PORTER_DUFF_SOURCE_OVER_DEST:
    case SIT_PORTER_DUFF_DEST_IN_SOURCE:
    case SIT_PORTER_DUFF_DEST_OUT_SOURCE:
    case SIT_PORTER_DUFF_CLEAR:
      return FALSE;

    case SIT_PORTER_DUFF_SOURCE:
    case SIT_PORTER_DUFF_DEST_OVER_SOURCE:
    case SIT_PORTER_DUFF_SOURCE_IN_DEST:
    case SIT_PORTER_DUFF_SOURCE_OUT_DEST:
    case SIT_PORTER_DUFF_SOURCE_ATOP_DEST:
    case SIT_PORTER_DUFF_DEST_ATOP_SOURCE:
    case SIT_PORTER_DUFF_XOR:
      return TRUE;

    default:
      g_assert_not_reached ();
      return FALSE;
  }
}

static void
sit_gpu_node_processor_set_porter_duff (SitGpuNodeProcessor *self,
                                        SitPorterDuff        op)
{
  switch (op)
    {
    case SIT_PORTER_DUFF_SOURCE:
      self->blend = SIT_GPU_BLEND_MASK_ONE;
      break;

    case SIT_PORTER_DUFF_DEST_OVER_SOURCE:
    case SIT_PORTER_DUFF_SOURCE_OUT_DEST:
    case SIT_PORTER_DUFF_DEST_ATOP_SOURCE:
    case SIT_PORTER_DUFF_XOR:
      self->blend = SIT_GPU_BLEND_MASK_INV_ALPHA;
      break;

    case SIT_PORTER_DUFF_SOURCE_IN_DEST:
    case SIT_PORTER_DUFF_SOURCE_ATOP_DEST:
      self->blend = SIT_GPU_BLEND_MASK_ALPHA;
      break;

    case SIT_PORTER_DUFF_CLEAR:
    case SIT_PORTER_DUFF_DEST_IN_SOURCE:
    case SIT_PORTER_DUFF_DEST_OUT_SOURCE:
      self->blend = SIT_GPU_BLEND_CLEAR;
      break;

    case SIT_PORTER_DUFF_SOURCE_OVER_DEST:
      self->blend = SIT_GPU_BLEND_OVER;
      break;

    case SIT_PORTER_DUFF_DEST:
    default:
      g_assert_not_reached ();
      break;
    }

  self->pending_globals |= SIT_GPU_GLOBAL_BLEND;
  sit_gpu_node_processor_sync_globals (self, 0);
}

static void
sit_gpu_node_processor_add_composite_node (SitGpuNodeProcessor *self,
                                           SitRenderNode       *node)
{
  SitRenderNode *child;
  SitGpuImage *mask_image;
  graphene_rect_t bounds, mask_rect;
  SitPorterDuff op;

  if (!sit_gpu_node_processor_clip_node_bounds_and_snap_to_grid (self, node, &bounds))
    return;

  op = sit_composite_node_get_operator (node);
  child = sit_composite_node_get_child (node);

  /* There is a no-op operator... */
  if (op == SIT_PORTER_DUFF_DEST)
    return;
  
  sit_gpu_node_processor_set_porter_duff (self, op);

  mask_image = sit_gpu_node_processor_get_node_as_image (self,
                                                         0,
                                                         &bounds,
                                                         sit_composite_node_get_mask (node),
                                                         1,
                                                         &mask_rect);
  if (mask_image == NULL)
    return;

  if (op == SIT_PORTER_DUFF_CLEAR)
    {
      sit_gpu_texture_op (self->frame,
                          sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &child->bounds),
                          self->ccs,
                          &self->offset,
                          mask_image,
                          SIT_GPU_SAMPLER_DEFAULT,
                          &mask_rect,
                          &mask_rect);
    }
  else
    {
      SitGpuImage *child_image;
      graphene_rect_t child_rect;

      child_image = sit_gpu_node_processor_get_node_as_image (self,
                                                              0,
                                                              &bounds,
                                                              child,
                                                              0,
                                                              &child_rect);
      if (child_image == NULL)
        {
          /* FIXME */
          child_image = g_object_ref (mask_image);
          /* put it far away so it won't get sampled */
          child_rect = mask_rect;
          child_rect.origin.x += 2 * mask_rect.size.width;
        }

      if (op == SIT_PORTER_DUFF_DEST_IN_SOURCE)
        {
          sit_gpu_mask_op (self->frame,
                           sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &bounds),
                           self->ccs,
                           self->opacity,
                           &self->offset,
                           mask_image,
                           SIT_GPU_SAMPLER_DEFAULT,
                           child_image,
                           SIT_GPU_SAMPLER_TRANSPARENT,
                           SIT_MASK_MODE_INVERTED_ALPHA,
                           &bounds,
                           &mask_rect,
                           &child_rect);
        }
      else if (!sit_gpu_porter_duff_needs_dual_blend (op))
        {
          sit_gpu_mask_op (self->frame,
                           sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &bounds),
                           self->ccs,
                           self->opacity,
                           &self->offset,
                           child_image,
                           SIT_GPU_SAMPLER_DEFAULT,
                           mask_image,
                           SIT_GPU_SAMPLER_DEFAULT,
                           SIT_MASK_MODE_ALPHA,
                           &bounds,
                           &child_rect,
                           &mask_rect);
        }
      else if (sit_gpu_frame_should_optimize (self->frame, SIT_GPU_OPTIMIZE_DUAL_BLEND))
        {
          sit_gpu_composite_op (self->frame,
                                sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &bounds),
                                self->ccs,
                                self->opacity,
                                &self->offset,
                                child_image,
                                SIT_GPU_SAMPLER_DEFAULT,
                                mask_image,
                                SIT_GPU_SAMPLER_DEFAULT,
                                op,
                                &bounds,
                                &child_rect,
                                &mask_rect);
        }
      else if (op == SIT_PORTER_DUFF_SOURCE)
        {
          /* SOURCE = CLEAR in mask
           *          + ADD source in mask */
          self->blend = SIT_GPU_BLEND_CLEAR;
          self->pending_globals |= SIT_GPU_GLOBAL_BLEND;
          sit_gpu_node_processor_sync_globals (self, 0);
          sit_gpu_texture_op (self->frame,
                              sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &child->bounds),
                              self->ccs,
                              &self->offset,
                              mask_image,
                              SIT_GPU_SAMPLER_DEFAULT,
                              &mask_rect,
                              &mask_rect);
          self->blend = SIT_GPU_BLEND_ADD;
          self->pending_globals |= SIT_GPU_GLOBAL_BLEND;
          sit_gpu_node_processor_sync_globals (self, 0);
          sit_gpu_mask_op (self->frame,
                           sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, &bounds),
                           self->ccs,
                           self->opacity,
                           &self->offset,
                           child_image,
                           SIT_GPU_SAMPLER_DEFAULT,
                           mask_image,
                           SIT_GPU_SAMPLER_DEFAULT,
                           SIT_MASK_MODE_ALPHA,
                           &bounds,
                           &child_rect,
                           &mask_rect);
        }
      else
        {
          g_warning_once ("FIXME: Implement compositing without dual blending support.");
        }

      g_object_unref (child_image);
    }

  g_object_unref (mask_image);

  self->blend = SIT_GPU_BLEND_OVER;
  self->pending_globals |= SIT_GPU_GLOBAL_BLEND;
}

static void
sit_gpu_node_processor_add_isolation_node (SitGpuNodeProcessor *self,
                                           SitRenderNode       *node)
{
  SitRenderNode *child = sit_isolation_node_get_child (node);
  SitIsolation isolations = sit_isolation_node_get_isolations (node);

  if (isolations & SIT_ISOLATION_BACKGROUND)
    {
      if (sit_render_node_get_copy_mode (child) != SIT_COPY_NONE ||
          sit_render_node_clears_background (child))
        {
          sit_gpu_frame_start_node (self->frame, child, 0);
          sit_gpu_node_processor_add_with_offscreen (self, child);
          sit_gpu_frame_end_node (self->frame);
          return;
        }
    }
  
  sit_gpu_node_processor_add_node (self, child, 0);
}

static void
sit_gpu_node_processor_add_container_node (SitGpuNodeProcessor *self,
                                           SitRenderNode       *node)
{
  SitRenderNode **children;
  gsize i, n_children;

  if (self->opacity < 1.0 && !sit_container_node_is_disjoint (node))
    {
      sit_gpu_node_processor_add_with_offscreen (self, node);
      return;
    }

  children = sit_render_node_get_children (node, &n_children);

  if (node->fully_opaque && !sit_container_node_is_disjoint (node) && n_children > 0)
    {
      graphene_rect_t opaque;

      /* Try to find a child that fully covers the container node */
      for (i = n_children - 1; i > 0; i--)
        {
          if (sit_render_node_get_opaque_rect (children[i], &opaque) &&
              sit_rect_equal (&opaque, &node->bounds))
            break;
        }
    }
  else
    i = 0;

  for (; i < n_children; i++)
    sit_gpu_node_processor_add_node (self, children[i], i);
}

static gboolean
sit_gpu_node_processor_add_first_container_node (SitGpuNodeProcessor *self,
                                                 SitGpuFirstNodeInfo *info,
                                                 SitRenderNode       *node)
{
  SitRenderNode **children;
  graphene_rect_t opaque;
  int i;
  gsize n;

  children = sit_render_node_get_children (node, &n);
  if (n == 0)
    return FALSE;

  if (!sit_render_node_get_opaque_rect (node, &opaque) ||
      !sit_gpu_node_processor_clip_first_node (self, info, &opaque))
    return FALSE;

  for (i = n; i-- > 0; )
    {
      if (sit_gpu_node_processor_add_first_node (self, info, children[i], i))
        break;
    }

  if (i < 0)
    sit_gpu_first_node_begin_rendering (self, info, SIT_VEC4_TRANSPARENT);

  for (i++; i < n; i++)
    sit_gpu_node_processor_add_node (self, children[i], i);

  return TRUE;
}

static void
sit_gpu_node_processor_add_debug_node (SitGpuNodeProcessor *self,
                                       SitRenderNode       *node)
{
  sit_gpu_node_processor_add_node (self, sit_debug_node_get_child (node), 0);
}

static gboolean
sit_gpu_node_processor_add_first_debug_node (SitGpuNodeProcessor *self,
                                             SitGpuFirstNodeInfo *info,
                                             SitRenderNode       *node)
{
  return sit_gpu_node_processor_add_first_node (self,
                                                info,
                                                sit_debug_node_get_child (node),
                                                0);
}

static SitGpuImage *
sit_gpu_get_debug_node_as_image (SitGpuFrame           *frame,
                                 SitGpuAsImageFlags     flags,
                                 SitColorState         *ccs,
                                 const graphene_rect_t *clip_bounds,
                                 const graphene_vec2_t *scale,
                                 SitRenderNode         *node,
                                 graphene_rect_t       *out_bounds)
{
  SitGpuImage *result;
  SitRenderNode *child;

  child = sit_debug_node_get_child (node);

  sit_gpu_frame_start_node (frame, child, 0);

  result = sit_gpu_get_node_as_image (frame,
                                      flags,
                                      ccs,
                                      clip_bounds,
                                      scale,
                                      child,
                                      out_bounds);

  sit_gpu_frame_end_node (frame);

  return result;
}

typedef enum {
  SIT_GPU_HANDLE_OPACITY = (1 << 0)
} SitGpuNodeFeatures;

static const struct
{
  SitGpuGlobals ignored_globals;
  SitGpuNodeFeatures features;
  void                  (* process_node)                        (SitGpuNodeProcessor    *self,
                                                                 SitRenderNode          *node);
  gboolean              (* process_first_node)                  (SitGpuNodeProcessor    *self,
                                                                 SitGpuFirstNodeInfo    *info,
                                                                 SitRenderNode          *node);
  SitGpuImage *         (* get_node_as_image)                   (SitGpuFrame            *self,
                                                                 SitGpuAsImageFlags      flags,
                                                                 SitColorState          *ccs,
                                                                 const graphene_rect_t  *clip_bounds,
                                                                 const graphene_vec2_t  *scale,
                                                                 SitRenderNode          *node,
                                                                 graphene_rect_t        *out_bounds);
} nodes_vtable[] = {
  [SIT_NOT_A_RENDER_NODE] = {
    0,
    0,
    NULL,
    NULL,
    NULL,
  },
  [SIT_CONTAINER_NODE] = {
    SIT_GPU_GLOBAL_MATRIX | SIT_GPU_GLOBAL_SCALE | SIT_GPU_GLOBAL_CLIP | SIT_GPU_GLOBAL_SCISSOR,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_container_node,
    sit_gpu_node_processor_add_first_container_node,
    NULL,
  },
  [SIT_CAIRO_NODE] = {
    0,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_cairo_node,
    sit_gpu_node_processor_add_first_node_no_blend,
    sit_gpu_get_cairo_node_as_image,
  },
  [SIT_COLOR_NODE] = {
    0,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_color_node,
    sit_gpu_node_processor_add_first_color_node,
    NULL,
  },
  [SIT_LINEAR_GRADIENT_NODE] = {
    0,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_linear_gradient_node,
    sit_gpu_node_processor_add_first_node_no_blend,
    NULL,
  },
  [SIT_REPEATING_LINEAR_GRADIENT_NODE] = {
    0,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_linear_gradient_node,
    sit_gpu_node_processor_add_first_node_no_blend,
    NULL,
  },
  [SIT_RADIAL_GRADIENT_NODE] = {
    0,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_radial_gradient_node,
    sit_gpu_node_processor_add_first_node_no_blend,
    NULL,
  },
  [SIT_REPEATING_RADIAL_GRADIENT_NODE] = {
    0,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_radial_gradient_node,
    sit_gpu_node_processor_add_first_node_no_blend,
    NULL,
  },
  [SIT_CONIC_GRADIENT_NODE] = {
    0,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_conic_gradient_node,
    sit_gpu_node_processor_add_first_node_no_blend,
    NULL,
  },
  [SIT_BORDER_NODE] = {
    0,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_border_node,
    NULL,
    NULL,
  },
  [SIT_TEXTURE_NODE] = {
    0,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_texture_node,
    sit_gpu_node_processor_add_first_node_no_blend,
    sit_gpu_get_texture_node_as_image,
  },
  [SIT_INSET_SHADOW_NODE] = {
    0,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_inset_shadow_node,
    NULL,
    NULL,
  },
  [SIT_OUTSET_SHADOW_NODE] = {
    0,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_outset_shadow_node,
    NULL,
    NULL,
  },
  [SIT_TRANSFORM_NODE] = {
    SIT_GPU_GLOBAL_MATRIX | SIT_GPU_GLOBAL_SCALE | SIT_GPU_GLOBAL_CLIP | SIT_GPU_GLOBAL_SCISSOR | SIT_GPU_GLOBAL_BLEND,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_transform_node,
    sit_gpu_node_processor_add_first_transform_node,
    NULL,
  },
  [SIT_OPACITY_NODE] = {
    SIT_GPU_GLOBAL_MATRIX | SIT_GPU_GLOBAL_SCALE | SIT_GPU_GLOBAL_CLIP | SIT_GPU_GLOBAL_SCISSOR,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_opacity_node,
    NULL,
    NULL,
  },
  [SIT_COLOR_MATRIX_NODE] = {
    0,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_color_matrix_node,
    NULL,
    NULL,
  },
  [SIT_REPEAT_NODE] = {
    0,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_repeat_node,
    NULL,
    NULL,
  },
  [SIT_CLIP_NODE] = {
    SIT_GPU_GLOBAL_MATRIX | SIT_GPU_GLOBAL_SCALE | SIT_GPU_GLOBAL_CLIP | SIT_GPU_GLOBAL_SCISSOR | SIT_GPU_GLOBAL_BLEND,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_clip_node,
    sit_gpu_node_processor_add_first_clip_node,
    NULL,
  },
  [SIT_ROUNDED_CLIP_NODE] = {
    SIT_GPU_GLOBAL_MATRIX | SIT_GPU_GLOBAL_SCALE | SIT_GPU_GLOBAL_CLIP | SIT_GPU_GLOBAL_SCISSOR | SIT_GPU_GLOBAL_BLEND,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_rounded_clip_node,
    sit_gpu_node_processor_add_first_rounded_clip_node,
    NULL,
  },
  [SIT_SHADOW_NODE] = {
    0,
    0,
    sit_gpu_node_processor_add_shadow_node,
    NULL,
    NULL,
  },
  [SIT_BLEND_NODE] = {
    0,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_blend_node,
    NULL,
    NULL,
  },
  [SIT_CROSS_FADE_NODE] = {
    0,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_cross_fade_node,
    NULL,
    NULL,
  },
  [SIT_TEXT_NODE] = {
    0,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_glyph_node,
    NULL,
    NULL,
  },
  [SIT_BLUR_NODE] = {
    0,
    0,
    sit_gpu_node_processor_add_blur_node,
    NULL,
    NULL,
  },
  [SIT_RENDER_DEBUG_NODE] = {
    SIT_GPU_GLOBAL_MATRIX | SIT_GPU_GLOBAL_SCALE | SIT_GPU_GLOBAL_CLIP | SIT_GPU_GLOBAL_SCISSOR | SIT_GPU_GLOBAL_BLEND,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_debug_node,
    sit_gpu_node_processor_add_first_debug_node,
    sit_gpu_get_debug_node_as_image,
  },
  [SIT_GL_SHADER_NODE] = {
    0,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_gl_shader_node,
    NULL,
    NULL,
  },
  [SIT_TEXTURE_SCALE_NODE] = {
    0,
    0,
    sit_gpu_node_processor_add_texture_scale_node,
    sit_gpu_node_processor_add_first_node_no_blend,
    NULL,
  },
  [SIT_MASK_NODE] = {
    0,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_mask_node,
    NULL,
    NULL,
  },
  [SIT_FILL_NODE] = {
    0,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_fill_node,
    NULL,
    NULL,
  },
  [SIT_STROKE_NODE] = {
    0,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_stroke_node,
    NULL,
    NULL,
  },
  [SIT_SUBSURFACE_NODE] = {
    SIT_GPU_GLOBAL_MATRIX | SIT_GPU_GLOBAL_SCALE | SIT_GPU_GLOBAL_CLIP | SIT_GPU_GLOBAL_SCISSOR | SIT_GPU_GLOBAL_BLEND,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_subsurface_node,
    sit_gpu_node_processor_add_first_subsurface_node,
    sit_gpu_get_subsurface_node_as_image,
  },
  [SIT_COMPONENT_TRANSFER_NODE] = {
    0,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_component_transfer_node,
    NULL,
    NULL,
  },
  [SIT_COPY_NODE] = {
    0,
    0,
    sit_gpu_node_processor_add_copy_node,
    NULL,
    NULL,
  },
  [SIT_PASTE_NODE] = {
    0,
    0,
    sit_gpu_node_processor_add_paste_node,
    NULL,
    NULL,
  },
  [SIT_COMPOSITE_NODE] = {
    0,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_composite_node,
    NULL,
    NULL,
  },
  [SIT_ISOLATION_NODE] = {
    SIT_GPU_GLOBAL_MATRIX | SIT_GPU_GLOBAL_SCALE | SIT_GPU_GLOBAL_CLIP | SIT_GPU_GLOBAL_SCISSOR | SIT_GPU_GLOBAL_BLEND,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_isolation_node,
    NULL,
    NULL,
  },
  [SIT_DISPLACEMENT_NODE] = {
    0,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_displacement_node,
    NULL,
    NULL,
  },
  [SIT_ARITHMETIC_NODE] = {
    0,
    SIT_GPU_HANDLE_OPACITY,
    sit_gpu_node_processor_add_arithmetic_node,
    NULL,
    NULL,
  },
};

static void
sit_gpu_node_processor_add_node_untracked (SitGpuNodeProcessor *self,
                                           SitRenderNode       *node)
{
  SitRenderNodeType node_type;

  /* This catches the corner cases of empty nodes, so after this check
   * there's quaranteed to be at least 1 pixel that needs to be drawn
   */
  if (node->bounds.size.width == 0 || node->bounds.size.height == 0)
    return;

  if (!sit_gpu_clip_may_intersect_rect (&self->clip, &self->offset, &node->bounds))
    return;

  node_type = sit_render_node_get_node_type (node);
  if (node_type >= G_N_ELEMENTS (nodes_vtable))
    {
      g_critical ("unknown node type %u for %s", node_type, g_type_name_from_instance ((GTypeInstance *) node));
      return;
    }

  if (self->opacity < 1.0 && (nodes_vtable[node_type].features & SIT_GPU_HANDLE_OPACITY) == 0)
    {
      sit_gpu_node_processor_add_with_offscreen (self, node);
      return;
    }

  sit_gpu_node_processor_sync_globals (self, nodes_vtable[node_type].ignored_globals);
  g_assert ((self->pending_globals & ~nodes_vtable[node_type].ignored_globals) == 0);

  if (nodes_vtable[node_type].process_node)
    {
      nodes_vtable[node_type].process_node (self, node);
    }
  else
    {
      g_warning_once ("Unimplemented node '%s'",
                      g_type_name_from_instance ((GTypeInstance *) node));
      /* Maybe it's implemented in the Cairo renderer? */
      sit_gpu_node_processor_add_cairo_node (self, node);
    }
}

static void
sit_gpu_first_node_begin_rendering_node (SitGpuNodeProcessor *self,
                                         SitGpuFirstNodeInfo *info,
                                         SitRenderNode       *node)
{
  sit_gpu_first_node_begin_rendering (self, info, SIT_VEC4_TRANSPARENT);

  if (sit_render_node_needs_blending (node))
    {
      sit_gpu_node_processor_add_node_untracked (self, node);
    }
  else
    {
      self->blend = SIT_GPU_BLEND_NONE;
      self->pending_globals |= SIT_GPU_GLOBAL_BLEND;

      sit_gpu_node_processor_add_node_untracked (self, node);

      self->blend = SIT_GPU_BLEND_OVER;
      self->pending_globals |= SIT_GPU_GLOBAL_BLEND;
    }
}

static gboolean
sit_gpu_node_processor_add_first_node_untracked (SitGpuNodeProcessor *self,
                                                 SitGpuFirstNodeInfo *info,
                                                 SitRenderNode       *node)
{
  SitRenderNodeType node_type;
  graphene_rect_t opaque;

  /* This catches the corner cases of empty nodes, so after this check
   * there's quaranteed to be at least 1 pixel that needs to be drawn
   */
  if (node->bounds.size.width == 0 || node->bounds.size.height == 0 ||
      !sit_render_node_get_opaque_rect (node, &opaque))
    return FALSE;

  if (!sit_gpu_clip_may_intersect_rect (&self->clip, &self->offset, &node->bounds))
    return FALSE;

  node_type = sit_render_node_get_node_type (node);
  if (node_type >= G_N_ELEMENTS (nodes_vtable))
    {
      g_critical ("unknown node type %u for %s", node_type, g_type_name_from_instance ((GTypeInstance *) node));
      return FALSE;
    }

  if (nodes_vtable[node_type].process_first_node)
    return nodes_vtable[node_type].process_first_node (self, info, node);

  /* fallback starts here */
  if (!sit_gpu_node_processor_clip_first_node (self, info, &opaque))
    return FALSE;

  sit_gpu_first_node_begin_rendering_node (self, info, node);

  return TRUE;
}

static gboolean
sit_gpu_node_processor_add_first_node (SitGpuNodeProcessor *self,
                                       SitGpuFirstNodeInfo *info,
                                       SitRenderNode       *node,
                                       gsize                pos)
{
  gboolean result;

  sit_gpu_frame_start_node (self->frame, node, pos);

  result = sit_gpu_node_processor_add_first_node_untracked (self, info, node);
  
  sit_gpu_frame_end_node (self->frame);

  return result;
}

/*
 * sit_gpu_get_node_as_image:
 * @frame: frame to render in
 * @flags: flags for the image
 * @ccs: the color state to composite the image in
 * @clip_bounds: region of node that must be included in image
 * @scale: scale factor to use for the image
 * @node: the node to render
 * @pos: position in child to do tracking with or -1 for no tracking
 * @out_bounds: the actual bounds of the result
 *
 * Get the part of the node indicated by the clip bounds as an image.
 *
 * The resulting image will be in the given colorstate and premultiplied.
 *
 * It is perfectly valid for this function to return an image covering
 * a larger or smaller rectangle than the given clip bounds.
 * It can be smaller if the node is actually smaller than the clip
 * bounds and it's not necessary to create such a large offscreen, and
 * it can be larger if only part of a node is drawn but a cached image
 * for the full node (usually a texture node) already exists.
 *
 * The rectangle that is actually covered by the image is returned in
 * out_bounds.
 *
 * Returns: the image or %NULL if there was nothing to render
 **/
static SitGpuImage *
sit_gpu_get_node_as_image (SitGpuFrame           *frame,
                           SitGpuAsImageFlags     flags,
                           SitColorState         *ccs,
                           const graphene_rect_t *clip_bounds,
                           const graphene_vec2_t *scale,
                           SitRenderNode         *node,
                           graphene_rect_t       *out_bounds)
{
  SitRenderNodeType node_type;

  node_type = sit_render_node_get_node_type (node);
  if (node_type >= G_N_ELEMENTS (nodes_vtable))
    {
      g_critical ("unknown node type %u for %s", node_type, g_type_name_from_instance ((GTypeInstance *) node));
      return NULL;
    }

  if (sit_gpu_frame_should_optimize (frame, SIT_GPU_OPTIMIZE_TO_IMAGE) &&
      nodes_vtable[node_type].get_node_as_image)
    {
      return nodes_vtable[node_type].get_node_as_image (frame, flags, ccs, clip_bounds, scale, node, out_bounds);
    }
  else
    {
      SIT_RENDER_NOTE (FALLBACK, "Unsupported node '%s'",
                 g_type_name_from_instance ((GTypeInstance *) node));
      return sit_gpu_get_node_as_image_via_offscreen (frame, flags, ccs, clip_bounds, scale, node, out_bounds);
    }
}

static void
sit_gpu_node_processor_set_scissor (SitGpuNodeProcessor         *self,
                                    const cairo_rectangle_int_t *scissor)
{
  graphene_rect_t clip_rect;

  self->scissor = *scissor;

  if (!sit_gpu_node_processor_rect_device_to_clip (self,
                                                   &SIT_RECT_INIT_CAIRO (scissor),
                                                   &clip_rect))
    {
      /* If the transform is screwed up in the places where we call this function,
       * something has seriously gone wrong.
       */
      g_assert_not_reached ();
    }
  
  sit_gpu_clip_init_empty (&self->clip, &clip_rect);

  self->pending_globals |= SIT_GPU_GLOBAL_CLIP | SIT_GPU_GLOBAL_SCISSOR;
}

static void
sit_gpu_node_processor_render (SitGpuNodeProcessor   *self,
                               SitGpuImage           *target,
                               cairo_region_t        *clip,
                               SitRenderNode         *node,
                               SitRenderPassType      pass_type)
{
  SitGpuFirstNodeInfo info = {
    .target = target,
    .pass_type = pass_type,
  };
  int i, n, best, best_size;
  cairo_rectangle_int_t rect;
  gboolean do_culling;

  cairo_region_get_extents (clip, &info.extents);
  info.whole_area = cairo_region_contains_rectangle (clip, &info.extents) == CAIRO_REGION_OVERLAP_IN;
  info.min_occlusion_pixels = sit_gpu_image_get_width (target) * sit_gpu_image_get_height (target) *
                              MIN_PERCENTAGE_FOR_OCCLUSION_PASS / 100;
  info.min_occlusion_pixels = MAX (info.min_occlusion_pixels, MIN_PIXELS_FOR_OCCLUSION_PASS);

  do_culling = sit_gpu_frame_should_optimize (self->frame, SIT_GPU_OPTIMIZE_OCCLUSION_CULLING);

  while (do_culling &&
         (n = cairo_region_num_rectangles (clip)) > 0)
    {
      best = -1;
      best_size = 0;
      for (i = 0; i < n; i++)
        {
          cairo_region_get_rectangle (clip, i, &rect);
          if (rect.width * rect.height > best_size)
            {
              best = i;
              best_size = rect.width * rect.height;
            }
        }

      cairo_region_get_rectangle (clip, best, &rect);

      if (best_size < MIN_PIXELS_FOR_OCCLUSION_PASS)
        break;

      sit_gpu_node_processor_set_scissor (self, &rect);

      if (!sit_gpu_node_processor_add_first_node_untracked (self,
                                                            &info,
                                                            node))
        {
          sit_gpu_first_node_begin_rendering_node (self, &info, node);
          do_culling = FALSE;
        }

      cairo_region_subtract_rectangle (clip, &self->scissor);
    }

  for (i = 0; i < cairo_region_num_rectangles (clip); i++) 
    {
      cairo_region_get_rectangle (clip, i, &rect);

      sit_gpu_node_processor_set_scissor (self, &rect);

      /* only run pass if it's covering the whole rectangle */
      info.min_occlusion_pixels = rect.width * rect.height;

      if (!sit_gpu_node_processor_add_first_node_untracked (self,
                                                            &info,
                                                            node))
        {
          sit_gpu_first_node_begin_rendering_node (self, &info, node);
        }
    }

  if (info.has_started_rendering)
    {
      sit_gpu_render_pass_end_op (self->frame,
                                  target,
                                  pass_type);
    }
}

static void
sit_gpu_node_processor_convert_to (SitGpuNodeProcessor   *self,
                                   SitShaderOp            target_shader_op,
                                   SitGpuImage           *image,
                                   SitColorState         *image_color_state,
                                   const graphene_rect_t *rect,
                                   const graphene_rect_t *tex_rect)
{
  gboolean target_premultiplied;

  switch (target_shader_op)
    {
    case SIT_SHADER_DEFAULT:
      target_premultiplied = TRUE;
      break;
    case SIT_SHADER_STRAIGHT:
      target_premultiplied = FALSE;
      break;
    case SIT_SHADER_2_PLANES:
    case SIT_SHADER_3_PLANES:
    case SIT_SHADER_3_PLANES_10BIT_LSB:
    case SIT_SHADER_3_PLANES_12BIT_LSB:
    default:
      g_return_if_reached ();
    }

  sit_gpu_node_processor_sync_globals (self, 0);

  if (SIT_IS_BUILTIN_COLOR_STATE (self->ccs))
    {
      sit_gpu_convert_builtin_op (self->frame,
                                  sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, rect),
                                  image_color_state,
                                  sit_gpu_get_acs_for_builtin (self->ccs),
                                  self->opacity,
                                  &self->offset,
                                  image,
                                  SIT_GPU_SAMPLER_DEFAULT,
                                  SIT_BUILTIN_COLOR_STATE_ID (self->ccs),
                                  self->opacity < 1.0f,
                                  target_premultiplied,
                                  TRUE,
                                  rect,
                                  tex_rect);
    }
  else if (!SIT_IS_DEFAULT_COLOR_STATE (self->ccs))
    {
      const SitCicp *cicp = sit_color_state_get_cicp (self->ccs);

      g_assert (cicp != NULL);

      sit_gpu_convert_cicp_op (self->frame,
                               sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, rect),
                               image_color_state,
                               sit_gpu_get_acs_for_cicp (self->ccs, image_color_state),
                               self->opacity,
                               &self->offset,
                               image,
                               SIT_GPU_SAMPLER_DEFAULT,
                               self->opacity < 1.0f,
                               target_premultiplied,
                               TRUE,
                               rect,
                               tex_rect,
                               cicp->color_primaries,
                               cicp->transfer_function,
                               cicp->matrix_coefficients,
                               cicp->range == SIT_CICP_RANGE_NARROW ? 0 : 1);
    }
  else
    {
      sit_gpu_convert_op (self->frame,
                          sit_gpu_clip_get_shader_clip (&self->clip, &self->offset, rect),
                          self->ccs,
                          target_premultiplied,
                          image_color_state,
                          self->opacity,
                          &self->offset,
                          image,
                          SIT_GPU_SAMPLER_DEFAULT,
                          self->opacity < 1.0f,
                          rect,
                          tex_rect);
    }
}

void
sit_gpu_node_processor_process (SitGpuFrame           *frame,
                                SitGpuImage           *target,
                                SitColorState         *target_color_state,
                                cairo_region_t        *clip,
                                SitRenderNode         *node,
                                const graphene_rect_t *viewport,
                                SitRenderPassType      pass_type)
{
  SitGpuNodeProcessor self;
  SitColorState *ccs;
  SitGpuImage *image;
  graphene_rect_t clip_bounds, tex_rect;
  cairo_rectangle_int_t extents;
  int i;

  ccs = sit_color_state_get_rendering_color_state (target_color_state);

  cairo_region_get_extents (clip, &extents);

  sit_gpu_node_processor_init (&self,
                               frame,
                               target,
                               target_color_state,
                               &extents,
                               viewport);

  if (sit_color_state_equal (ccs, target_color_state))
    {
      sit_gpu_node_processor_render (&self, target, clip, node, pass_type);
    }
  else
    {
      for (i = 0; i < cairo_region_num_rectangles (clip); i++)
        {
          cairo_rectangle_int_t rect;

          cairo_region_get_rectangle (clip, i, &rect);
          sit_gpu_node_processor_set_scissor (&self, &rect);

          /* Can't use sit_gpu_node_processor_get_node_as_image () because of colorspaces */
          if (!sit_gpu_node_processor_clip_node_bounds_and_snap_to_grid (&self, node, &clip_bounds))
            continue;

          image = sit_gpu_get_node_as_image (self.frame,
                                             0,
                                             ccs,
                                             &clip_bounds,
                                             &self.scale,
                                             node,
                                             &tex_rect);
          if (image == NULL)
            continue;

          sit_gpu_render_pass_begin_op (frame,
                                        target,
                                        &rect,
                                        SIT_GPU_LOAD_OP_DONT_CARE,
                                        NULL,
                                        pass_type);

          self.blend = SIT_GPU_BLEND_NONE;
          self.pending_globals |= SIT_GPU_GLOBAL_BLEND;

          sit_gpu_node_processor_convert_to (&self,
                                             sit_gpu_image_get_shader_op (target),
                                             image,
                                             ccs,
                                             &clip_bounds,
                                             &tex_rect);

          sit_gpu_render_pass_end_op (frame,
                                      target,
                                      pass_type);

          g_object_unref (image);
        }
    }

  sit_gpu_node_processor_finish (&self);

  cairo_region_destroy (clip);
}

SitGpuImage *
sit_gpu_node_processor_convert_image (SitGpuFrame     *frame,
                                      SitMemoryFormat  target_format,
                                      SitColorState   *target_color_state,
                                      SitGpuImage     *image,
                                      SitColorState   *image_color_state)
{
  SitGpuNodeProcessor self;
  SitGpuImage *target, *intermediate = NULL;
  gsize width, height;
  gboolean target_shader_op, image_shader_op;

  width = sit_gpu_image_get_width (image);
  height = sit_gpu_image_get_height (image);

  target = create_offscreen_image (frame,
                                   FALSE,
                                   target_format,
                                   sit_gpu_image_get_conversion (image) == SIT_GPU_CONVERSION_SRGB,
                                   width,
                                   height);
  if (target == NULL)
    return NULL;

  target_shader_op = sit_gpu_image_get_shader_op (target);
  image_shader_op = sit_gpu_image_get_shader_op (image);

  /* We need to go via an intermediate colorstate */
  if (!(SIT_IS_DEFAULT_COLOR_STATE (image_color_state) && image_shader_op == SIT_SHADER_DEFAULT) &&
      !(SIT_IS_DEFAULT_COLOR_STATE (target_color_state) && target_shader_op == SIT_SHADER_DEFAULT))
    {
      SitColorState *ccs = sit_color_state_get_rendering_color_state (image_color_state);

      intermediate = sit_gpu_copy_image (frame, ccs, g_object_ref (image), image_color_state, FALSE);
      if (intermediate == NULL)
        return NULL;
      image = intermediate;
      image_color_state = ccs;
      image_shader_op = SIT_SHADER_DEFAULT;
    }

  sit_gpu_node_processor_init (&self,
                               frame,
                               target,
                               target_color_state,
                               &(cairo_rectangle_int_t) { 0, 0, width, height },
                               &GRAPHENE_RECT_INIT (0, 0, width, height));
  sit_gpu_render_pass_begin_op (frame,
                                target,
                                &(cairo_rectangle_int_t) { 0, 0, width, height },
                                SIT_GPU_LOAD_OP_DONT_CARE,
                                NULL,
                                SIT_RENDER_PASS_OFFSCREEN);

  self.blend = SIT_GPU_BLEND_NONE;
  self.pending_globals |= SIT_GPU_GLOBAL_BLEND;
  sit_gpu_node_processor_sync_globals (&self, 0);

  if (SIT_IS_DEFAULT_COLOR_STATE (target_color_state) && target_shader_op == SIT_SHADER_DEFAULT)
    {
      sit_gpu_node_processor_image_op (&self,
                                       image,
                                       image_color_state,
                                       SIT_GPU_SAMPLER_DEFAULT,
                                       &GRAPHENE_RECT_INIT (0, 0, width, height),
                                       &GRAPHENE_RECT_INIT (0, 0, width, height));
    }
  else
    {
      sit_gpu_node_processor_convert_to (&self,
                                         target_shader_op,
                                         image,
                                         image_color_state,
                                         &GRAPHENE_RECT_INIT (0, 0, width, height),
                                         &GRAPHENE_RECT_INIT (0, 0, width, height));
    }

  sit_gpu_render_pass_end_op (self.frame,
                              target,
                              SIT_RENDER_PASS_OFFSCREEN);
  sit_gpu_node_processor_finish (&self);

  g_clear_object (&intermediate);

  return target;
}
