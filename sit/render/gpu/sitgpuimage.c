#include "config.h"

#include "sitgpuimageprivate.h"

typedef struct _SitGpuImagePrivate SitGpuImagePrivate;

struct _SitGpuImagePrivate
{
  SitGpuImageFlags flags;
  SitGpuConversion conversion;
  SitShaderOp shader_op;
  SitMemoryFormat format;
  gsize width;
  gsize height;
};

#define ORTHO_NEAR_PLANE        -10000
#define ORTHO_FAR_PLANE          10000

G_DEFINE_TYPE_WITH_PRIVATE (SitGpuImage, sit_gpu_image, G_TYPE_OBJECT)

static void
sit_gpu_image_get_default_projection_matrix (SitGpuImage       *self,
                                             graphene_matrix_t *out_projection)
{
  SitGpuImagePrivate *priv = sit_gpu_image_get_instance_private (self);

  graphene_matrix_init_ortho (out_projection,
                              0, priv->width,
                              0, priv->height,
                              ORTHO_NEAR_PLANE,
                              ORTHO_FAR_PLANE);
}

static void
sit_gpu_image_texture_toggle_ref_cb (gpointer  texture,
                                     GObject  *image,
                                     gboolean  is_last_ref)
{
  if (is_last_ref)
    g_object_unref (texture);
  else
    g_object_ref (texture);
}

static void
sit_gpu_image_dispose (GObject *object)
{
  SitGpuImage *self = SIT_GPU_IMAGE (object);
  SitGpuImagePrivate *priv = sit_gpu_image_get_instance_private (self);

  if (priv->flags & SIT_GPU_IMAGE_TOGGLE_REF)
    {
      priv->flags &= ~SIT_GPU_IMAGE_TOGGLE_REF;
      G_OBJECT (self)->ref_count++;
      g_object_remove_toggle_ref (G_OBJECT (self), sit_gpu_image_texture_toggle_ref_cb, NULL);
    }

  G_OBJECT_CLASS (sit_gpu_image_parent_class)->dispose (object);
}

static void
sit_gpu_image_class_init (SitGpuImageClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->dispose = sit_gpu_image_dispose;

  klass->get_projection_matrix = sit_gpu_image_get_default_projection_matrix;
}

static void
sit_gpu_image_init (SitGpuImage *self)
{
}

void
sit_gpu_image_setup (SitGpuImage      *self,
                     SitGpuImageFlags  flags,
                     SitGpuConversion  conversion,
                     SitShaderOp       shader_op,
                     SitMemoryFormat   format,
                     gsize             width,
                     gsize             height)
{
  SitGpuImagePrivate *priv = sit_gpu_image_get_instance_private (self);

  priv->flags = flags;
  priv->format = format;
  priv->conversion = conversion;
  priv->shader_op = shader_op;
  priv->width = width;
  priv->height = height;
}

/*
 * sit_gpu_image_toggle_ref_texture:
 * @self: a SitGpuImage
 * @texture: the texture owning @self
 *
 * This function must be called whenever the texture owns the data
 * used by the image. It will then add a toggle ref, so that ref'ing
 * the image will ref the texture and unrefing the image will unref it
 * again.
 *
 * This ensures that whenever the image is used, the texture will keep
 * being referenced and not go away. But once all the image's references
 * get unref'ed, the texture is free to go away.
 **/
void
sit_gpu_image_toggle_ref_texture (SitGpuImage *self,
                                  SitTexture  *texture)
{
  SitGpuImagePrivate *priv = sit_gpu_image_get_instance_private (self);

  g_assert ((priv->flags & SIT_GPU_IMAGE_TOGGLE_REF) == 0);

  priv->flags |= SIT_GPU_IMAGE_TOGGLE_REF;
  g_object_ref (texture);
  g_object_add_toggle_ref (G_OBJECT (self), sit_gpu_image_texture_toggle_ref_cb, texture);
  g_object_unref (self);
}

SitMemoryFormat
sit_gpu_image_get_format (SitGpuImage *self)
{
  SitGpuImagePrivate *priv = sit_gpu_image_get_instance_private (self);

  return priv->format;
}

gsize
sit_gpu_image_get_width (SitGpuImage *self)
{
  SitGpuImagePrivate *priv = sit_gpu_image_get_instance_private (self);

  return priv->width;
}

gsize
sit_gpu_image_get_height (SitGpuImage *self)
{
  SitGpuImagePrivate *priv = sit_gpu_image_get_instance_private (self);

  return priv->height;
}

SitGpuImageFlags
sit_gpu_image_get_flags (SitGpuImage *self)
{
  SitGpuImagePrivate *priv = sit_gpu_image_get_instance_private (self);

  return priv->flags;
}

/*<private>
 * sit_gpu_image_get_conversion:
 * @self: the image
 *
 * Returns the conversion applied by the image between the actual raw
 * image data and the way it's read in shaders/framebuffers.
 *
 * Returns: the conversion
 **/
SitGpuConversion
sit_gpu_image_get_conversion (SitGpuImage *self)
{
  SitGpuImagePrivate *priv = sit_gpu_image_get_instance_private (self);

  return priv->conversion;
}

SitShaderOp
sit_gpu_image_get_shader_op (SitGpuImage *self)
{
  SitGpuImagePrivate *priv = sit_gpu_image_get_instance_private (self);

  return priv->shader_op;
}

void
sit_gpu_image_set_flags (SitGpuImage      *self,
                         SitGpuImageFlags  flags)
{
  SitGpuImagePrivate *priv = sit_gpu_image_get_instance_private (self);

  priv->flags |= flags;
}

void
sit_gpu_image_get_projection_matrix (SitGpuImage       *self,
                                     graphene_matrix_t *out_projection)
{
  SIT_GPU_IMAGE_GET_CLASS (self)->get_projection_matrix (self, out_projection);
}

gboolean
sit_gpu_image_supports_sampler (SitGpuImage   *self,
                                SitGpuSampler  sampler)
{
  SitGpuImagePrivate *priv = sit_gpu_image_get_instance_private (self);

  switch (sampler)
    {
      case SIT_GPU_SAMPLER_NEAREST:
        if (priv->shader_op != SIT_SHADER_DEFAULT)
          return FALSE;
        return TRUE;

      case SIT_GPU_SAMPLER_DEFAULT:
      case SIT_GPU_SAMPLER_REPEAT:
      case SIT_GPU_SAMPLER_REFLECT:
        return (priv->flags & SIT_GPU_IMAGE_FILTERABLE) != 0; 

      case SIT_GPU_SAMPLER_TRANSPARENT:
        if (sit_memory_format_alpha (priv->format) == SIT_MEMORY_ALPHA_OPAQUE)
          return FALSE;
        return (priv->flags & SIT_GPU_IMAGE_FILTERABLE) != 0; 

      case SIT_GPU_SAMPLER_MIPMAP_DEFAULT:
        /* Our mipmap algorithm can't deal with this */
        if (priv->shader_op != SIT_SHADER_DEFAULT)
          return FALSE;
        return (priv->flags & (SIT_GPU_IMAGE_CAN_MIPMAP | SIT_GPU_IMAGE_FILTERABLE)) ==
               (SIT_GPU_IMAGE_CAN_MIPMAP | SIT_GPU_IMAGE_FILTERABLE);

      case SIT_GPU_SAMPLER_N_SAMPLERS:
      default:
        g_return_val_if_reached (FALSE);
    }
}

