#include "config.h"

#include "sitgpuframeprivate.h"

#include "sitgpubufferprivate.h"
#include "sitgpucacheprivate.h"
#include "sitgpudeviceprivate.h"
#include "sitgpudownloadopprivate.h"
#include "sitgpuglobalsopprivate.h"
#include "sitgpuimageprivate.h"
#include "sitgpunodeprocessorprivate.h"
#include "sitgpuopprivate.h"
#include "sitgpurendererprivate.h"
#include "sitgpuuploadopprivate.h"
#include "sitgpuutilsprivate.h"

#include "sitcopypasteutilsprivate.h"
#include "sitrenderdebugprivate.h"
#include "sitrendererprivate.h"

#include "sit/display/sitdmabufdownloaderprivate.h"
#include "sit/display/sitdmabuftextureprivate.h"
#include "sit/display/sitdrawcontextprivate.h"
#include "sit/display/sittexturedownloaderprivate.h"

#define DEFAULT_VERTEX_BUFFER_SIZE 128 * 1024

/* GL_MAX_UNIFORM_BLOCK_SIZE is at 16384 */
#define DEFAULT_STORAGE_BUFFER_SIZE 16 * 1024 * 64
#define DEFAULT_N_GLOBALS_SIZE 16384

#define SIT_ARRAY_NAME sit_gpu_ops
#define SIT_ARRAY_TYPE_NAME SitGpuOps
#define SIT_ARRAY_ELEMENT_TYPE guchar
#define SIT_ARRAY_BY_VALUE 1
#include "sit/display/sitarrayimpl.c"

typedef struct _SitNodeStackNode SitNodeStackNode;
struct _SitNodeStackNode {
  SitRenderNode *node;
  guint pos;
};

#define SIT_ARRAY_NAME sit_node_stack
#define SIT_ARRAY_TYPE_NAME SitNodeStack
#define SIT_ARRAY_ELEMENT_TYPE SitNodeStackNode
#define SIT_ARRAY_BY_VALUE 1
#define SIT_ARRAY_PREALLOC 64
#include "sit/display/sitarrayimpl.c"

typedef struct _SitGpuFramePrivate SitGpuFramePrivate;

struct _SitGpuFramePrivate
{
  SitGpuRenderer *renderer;
  SitGpuDevice *device;
  SitGpuOptimizations optimizations;
  gsize texture_vertex_size;
  gint64 timestamp;

  SitGpuOps ops;
  SitGpuOp *first_op;
  SitGpuOp *last_op;

  SitGpuBuffer *vertex_buffer;
  guchar *vertex_buffer_data;
  gsize vertex_buffer_used;
  SitGpuBuffer *globals_buffer;
  guchar *globals_buffer_data;
  gsize n_globals;
  SitGpuBuffer *storage_buffer;
  guchar *storage_buffer_data;
  gsize storage_buffer_used;

  SitNodeStack node_stack;
};

G_DEFINE_TYPE_WITH_PRIVATE (SitGpuFrame, sit_gpu_frame, G_TYPE_OBJECT)

static void
sit_gpu_frame_default_setup (SitGpuFrame *self)
{
}

static void
sit_gpu_frame_default_cleanup (SitGpuFrame *self)
{
  SitGpuFramePrivate *priv = sit_gpu_frame_get_instance_private (self);
  SitGpuOp *op;
  gsize i;

  g_assert (sit_node_stack_get_size (&priv->node_stack) == 0);

  priv->n_globals = 0;

  for (i = 0; i < sit_gpu_ops_get_size (&priv->ops); i += op->op_class->size)
    {
      op = (SitGpuOp *) sit_gpu_ops_index (&priv->ops, i);

      sit_gpu_op_finish (op);
    }
  sit_gpu_ops_set_size (&priv->ops, 0);

  priv->first_op = NULL;
  priv->last_op = NULL;
}

static void
sit_gpu_frame_default_begin (SitGpuFrame           *self,
                             SitDrawContext        *context,
                             SitMemoryDepth         depth,
                             const cairo_region_t  *region,
                             const graphene_rect_t *opaque)
{
  sit_draw_context_begin_frame_full (context, NULL, depth, region, opaque);
}

static void
sit_gpu_frame_default_end (SitGpuFrame    *self,
                           SitDrawContext *context)
{
  sit_draw_context_end_frame_full (context, NULL);
}

static void
sit_gpu_frame_default_sync (SitGpuFrame *self)
{
}

static gboolean
sit_gpu_frame_is_clean (SitGpuFrame *self)
{
  SitGpuFramePrivate *priv = sit_gpu_frame_get_instance_private (self);

  return sit_gpu_ops_get_size (&priv->ops) == 0;
}

static void
sit_gpu_frame_cleanup (SitGpuFrame *self)
{
  if (sit_gpu_frame_is_clean (self))
    return;

  SIT_GPU_FRAME_GET_CLASS (self)->cleanup (self);
}

static SitGpuImage *
sit_gpu_frame_default_upload_texture (SitGpuFrame *self,
                                      gboolean     with_mipmap,
                                      SitTexture  *texture)
{
  return NULL;
}

static gpointer
sit_gpu_frame_default_alloc_op (SitGpuFrame         *self,
                                const SitGpuOpClass *op_class)
{
  SitGpuFramePrivate *priv = sit_gpu_frame_get_instance_private (self);
  SitGpuOp *op;
  gsize pos;

  pos = sit_gpu_ops_get_size (&priv->ops);

  sit_gpu_ops_splice (&priv->ops,
                      pos,
                      0, FALSE,
                      NULL,
                      op_class->size);

  op = (SitGpuOp *) sit_gpu_ops_index (&priv->ops, pos);

  op->op_class = op_class;

  priv->last_op = op;

  return op;
}

static void
sit_gpu_frame_default_start_node (SitGpuFrame   *self,
                                  SitRenderNode *node,
                                  gsize          pos)
{
  SitGpuFramePrivate *priv = sit_gpu_frame_get_instance_private (self);

  sit_node_stack_append (&priv->node_stack, &(SitNodeStackNode) { node, pos });
}

static void
sit_gpu_frame_default_end_node (SitGpuFrame *self)
{
  SitGpuFramePrivate *priv = sit_gpu_frame_get_instance_private (self);

  sit_node_stack_set_size (&priv->node_stack, sit_node_stack_get_size (&priv->node_stack) - 1);
}

static SitDebugProfile *
sit_gpu_frame_default_get_profile (SitGpuFrame *self)
{
  return NULL;
}

static void
sit_gpu_frame_dispose (GObject *object)
{
  SitGpuFrame *self = SIT_GPU_FRAME (object);

  sit_gpu_frame_cleanup (self);

  G_OBJECT_CLASS (sit_gpu_frame_parent_class)->dispose (object);
}

static void
sit_gpu_frame_finalize (GObject *object)
{
  SitGpuFrame *self = SIT_GPU_FRAME (object);
  SitGpuFramePrivate *priv = sit_gpu_frame_get_instance_private (self);

  sit_gpu_ops_clear (&priv->ops);
  sit_node_stack_clear (&priv->node_stack);

  g_clear_object (&priv->vertex_buffer);
  g_clear_object (&priv->globals_buffer);
  g_clear_object (&priv->storage_buffer);

  g_object_unref (priv->device);

  G_OBJECT_CLASS (sit_gpu_frame_parent_class)->finalize (object);
}

static void
sit_gpu_frame_class_init (SitGpuFrameClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  klass->setup = sit_gpu_frame_default_setup;
  klass->cleanup = sit_gpu_frame_default_cleanup;
  klass->begin = sit_gpu_frame_default_begin;
  klass->end = sit_gpu_frame_default_end;
  klass->sync = sit_gpu_frame_default_sync;
  klass->upload_texture = sit_gpu_frame_default_upload_texture;
  klass->alloc_op = sit_gpu_frame_default_alloc_op;
  klass->start_node = sit_gpu_frame_default_start_node;
  klass->end_node = sit_gpu_frame_default_end_node;
  klass->get_profile = sit_gpu_frame_default_get_profile;

  object_class->dispose = sit_gpu_frame_dispose;
  object_class->finalize = sit_gpu_frame_finalize;
}

static void
sit_gpu_frame_init (SitGpuFrame *self)
{
  SitGpuFramePrivate *priv = sit_gpu_frame_get_instance_private (self);

  sit_gpu_ops_init (&priv->ops);
  sit_node_stack_init (&priv->node_stack);
}

void
sit_gpu_frame_setup (SitGpuFrame         *self,
                     SitGpuRenderer      *renderer,
                     SitGpuDevice        *device,
                     SitGpuOptimizations  optimizations)
{
  SitGpuFramePrivate *priv = sit_gpu_frame_get_instance_private (self);

  /* no reference, the renderer owns us */
  priv->renderer = renderer;
  priv->device = g_object_ref (device);
  priv->optimizations = optimizations;

  SIT_GPU_FRAME_GET_CLASS (self)->setup (self);
}

/*
 * sit_gpu_frame_set_texture_vertex_size:
 * @self: the frame
 * @texture_vertex_size: bytes to reserve in the vertex data per
 *   texture rendered
 *
 * Some renderers want to attach vertex data for textures, usually
 * for supporting bindless textures. This is the number of bytes
 * reserved per texture.
 *
 * SitGpuFrameClass::write_texture_vertex_data() is used to write that
 * data.
 **/
void
sit_gpu_frame_set_texture_vertex_size (SitGpuFrame *self,
                                       gsize        texture_vertex_size)
{
  SitGpuFramePrivate *priv = sit_gpu_frame_get_instance_private (self);

  priv->texture_vertex_size = texture_vertex_size;
}

void
sit_gpu_frame_begin (SitGpuFrame          *self,
                     SitDrawContext       *context,
                     SitMemoryDepth        depth,
                     const cairo_region_t *region,
                     const graphene_rect_t *opaque)
{
  SIT_GPU_FRAME_GET_CLASS (self)->begin (self, context, depth, region, opaque);
}

/* Must do equivalent of sit_gpu_frame_sync() */
void
sit_gpu_frame_end (SitGpuFrame    *self,
                   SitDrawContext *context)
{
  SIT_GPU_FRAME_GET_CLASS (self)->end (self, context);
}

/*<private>
 * sit_gpu_frame_sync:
 * @self: the frame that should install a sync point.
 * 
 * Installs a sync point after submit()ing commands.
 * 
 * After the installation of a sync point, the application
 * must call sit_gpu_frame_wait() before it can install a sync
 * point again.
 * 
 * Another method to install a sync point is via
 * sit_gpu_frame_end().
 */
void
sit_gpu_frame_sync (SitGpuFrame *self)
{
  SIT_GPU_FRAME_GET_CLASS (self)->sync (self);
}

SitGpuDevice *
sit_gpu_frame_get_device (SitGpuFrame *self)
{
  SitGpuFramePrivate *priv = sit_gpu_frame_get_instance_private (self);

  return priv->device;
}

SitDrawContext *
sit_gpu_frame_get_context (SitGpuFrame *self)
{
  SitGpuFramePrivate *priv = sit_gpu_frame_get_instance_private (self);

  return sit_gpu_renderer_get_context (priv->renderer);
}

gint64
sit_gpu_frame_get_timestamp (SitGpuFrame *self)
{
  SitGpuFramePrivate *priv = sit_gpu_frame_get_instance_private (self);

  return priv->timestamp;
}

gboolean
sit_gpu_frame_should_optimize (SitGpuFrame         *self,
                               SitGpuOptimizations  optimization)
{
  SitGpuFramePrivate *priv = sit_gpu_frame_get_instance_private (self);

  return (priv->optimizations & optimization) == optimization;
}

static void
sit_gpu_frame_verbose_print (SitGpuFrame *self,
                             const char  *heading)
{
  SitGpuFramePrivate *priv = sit_gpu_frame_get_instance_private (self);

  if (SIT_RENDERER_DEBUG_CHECK (SIT_RENDERER (priv->renderer), VERBOSE))
    {
      SitGpuOp *op;
      guint indent = 1;
      GString *string = g_string_new (heading);
      g_string_append (string, ":\n");

      for (op = priv->first_op; op; op = op->next)
        {
          if (op->op_class->stage == SIT_GPU_STAGE_END_PASS)
            indent--;
          sit_gpu_op_print (op, self, string, indent);
          if (op->op_class->stage == SIT_GPU_STAGE_BEGIN_PASS)
            indent++;
        }

      sit_debug_message ("%s", string->str);
      g_string_free (string, TRUE);
    }
}

static void
sit_gpu_frame_seal_ops (SitGpuFrame *self)
{
  SitGpuFramePrivate *priv = sit_gpu_frame_get_instance_private (self);
  SitGpuOp *last, *op;
  gsize i;

  if (sit_gpu_ops_get_size (&priv->ops) == 0)
    return;

  priv->first_op = (SitGpuOp *) sit_gpu_ops_index (&priv->ops, 0);

  last = priv->first_op;
  for (i = last->op_class->size; i < sit_gpu_ops_get_size (&priv->ops); i += op->op_class->size)
    {
      op = (SitGpuOp *) sit_gpu_ops_index (&priv->ops, i);

      last->next = op;
      last = op;
    }
}

typedef struct 
{
  struct {
    SitGpuOp *first;
    SitGpuOp *last;
  } upload, command;
} SortData;

static SitGpuOp *
sit_gpu_frame_sort_render_pass (SitGpuFrame *self,
                                SitGpuOp    *op,
                                SortData    *sort_data)
{
  SortData subpasses = { { NULL, NULL }, { NULL, NULL } };
  SortData pass = { { NULL, NULL }, { NULL, NULL } };

  if (op->op_class->stage == SIT_GPU_STAGE_BEGIN_PASS)
    {
      pass.command.first = op;
      pass.command.last = op;
      op = op->next;
    }

  while (op)
    {
      switch (op->op_class->stage)
      {
        case SIT_GPU_STAGE_UPLOAD:
          if (pass.upload.first == NULL)
            pass.upload.first = op;
          else
            pass.upload.last->next = op;
          pass.upload.last = op;
          op = op->next;
          break;

        case SIT_GPU_STAGE_COMMAND:
        case SIT_GPU_STAGE_SHADER:
          if (pass.command.first == NULL)
            pass.command.first = op;
          else
            pass.command.last->next = op;
          pass.command.last = op;
          op = op->next;
          break;

        case SIT_GPU_STAGE_PASS:
          if (subpasses.command.first == NULL)
            subpasses.command.first = op;
          else
            subpasses.command.last->next = op;
          subpasses.command.last = op;
          op = op->next;
          break;

        case SIT_GPU_STAGE_BEGIN_PASS:
          /* append subpass to existing subpasses */
          op = sit_gpu_frame_sort_render_pass (self, op, &subpasses);
          break;

        case SIT_GPU_STAGE_END_PASS:
          pass.command.last->next = op;
          pass.command.last = op;
          op = op->next;
          goto out;

        default:
          g_assert_not_reached ();
          break;
      }
    }

out:
  /* append to the sort data, first the subpasses, then the current pass */
  if (subpasses.upload.first)
    {
      if (sort_data->upload.first != NULL)
        sort_data->upload.last->next = subpasses.upload.first;
      else
        sort_data->upload.first = subpasses.upload.first;
      sort_data->upload.last = subpasses.upload.last;
    }
  if (pass.upload.first)
    {
      if (sort_data->upload.first != NULL)
        sort_data->upload.last->next = pass.upload.first;
      else
        sort_data->upload.first = pass.upload.first;
      sort_data->upload.last = pass.upload.last;
    }
  if (subpasses.command.first)
    {
      if (sort_data->command.first != NULL)
        sort_data->command.last->next = subpasses.command.first;
      else
        sort_data->command.first = subpasses.command.first;
      sort_data->command.last = subpasses.command.last;
    }
  if (pass.command.first)
    {
      if (sort_data->command.first != NULL)
        sort_data->command.last->next = pass.command.first;
      else
        sort_data->command.first = pass.command.first;
      sort_data->command.last = pass.command.last;
    }

  return op;
}

static void
sit_gpu_frame_sort_ops (SitGpuFrame *self)
{
  SitGpuFramePrivate *priv = sit_gpu_frame_get_instance_private (self);
  SortData sort_data = { { NULL, }, };
  SitGpuOp *op;

  op = priv->first_op;
  while (op)
    {
      op = sit_gpu_frame_sort_render_pass (self, op, &sort_data);
    }

  if (sort_data.upload.first)
    {
      sort_data.upload.last->next = sort_data.command.first;
      priv->first_op = sort_data.upload.first;
    }
  else
    priv->first_op = sort_data.command.first;
  if (sort_data.command.last)
    sort_data.command.last->next = NULL;

  priv->last_op = NULL;
}

gpointer
sit_gpu_frame_alloc_op (SitGpuFrame         *self,
                        const SitGpuOpClass *op_class)
{
  return SIT_GPU_FRAME_GET_CLASS (self)->alloc_op (self, op_class);
}

SitGpuOp *
sit_gpu_frame_get_last_op (SitGpuFrame *self)
{
  SitGpuFramePrivate *priv = sit_gpu_frame_get_instance_private (self);

  return priv->last_op;
}

static SitGpuImage *
sit_gpu_frame_do_upload_texture (SitGpuFrame  *self,
                                 gboolean      dmabuf_import,
                                 gboolean      with_mipmap,
                                 SitTexture   *texture)
{
  SitGpuFramePrivate *priv = sit_gpu_frame_get_instance_private (self);
  SitGpuImage *image;

  image = SIT_GPU_FRAME_GET_CLASS (self)->upload_texture (self, with_mipmap, texture);

  if (image == NULL && !dmabuf_import)
    image = sit_gpu_upload_texture_op_try (self, with_mipmap, 0, SIT_SCALING_FILTER_NEAREST, texture);

  if (image)
    sit_gpu_cache_cache_texture_image (sit_gpu_device_get_cache (priv->device), texture, image, NULL);

  return image;
}

SitGpuImage *
sit_gpu_frame_upload_texture (SitGpuFrame  *self,
                              gboolean      with_mipmap,
                              SitTexture   *texture)
{
  return sit_gpu_frame_do_upload_texture (self, FALSE, with_mipmap, texture);
}

static SitGpuBuffer *
sit_gpu_frame_create_vertex_buffer (SitGpuFrame *self,
                                    gsize        size)
{
  return SIT_GPU_FRAME_GET_CLASS (self)->create_vertex_buffer (self, size);
}

static SitGpuBuffer *
sit_gpu_frame_create_globals_buffer (SitGpuFrame *self,
                                     gsize        size)
{
  return SIT_GPU_FRAME_GET_CLASS (self)->create_globals_buffer (self, size);
}

static SitGpuBuffer *
sit_gpu_frame_create_storage_buffer (SitGpuFrame *self,
                                     gsize        size)
{
  return SIT_GPU_FRAME_GET_CLASS (self)->create_storage_buffer (self, size);
}

static inline gsize
round_up (gsize number, gsize divisor)
{
  return (number + divisor - 1) / divisor * divisor;
}

gsize
sit_gpu_frame_get_texture_vertex_size (SitGpuFrame *self,
                                       gsize        n_textures)
{
  SitGpuFramePrivate *priv = sit_gpu_frame_get_instance_private (self);

  return priv->texture_vertex_size * n_textures;
}

gsize
sit_gpu_frame_reserve_vertex_data (SitGpuFrame *self,
                                   gsize        size)
{
  SitGpuFramePrivate *priv = sit_gpu_frame_get_instance_private (self);
  gsize size_needed;

  if (priv->vertex_buffer == NULL)
    priv->vertex_buffer = sit_gpu_frame_create_vertex_buffer (self, DEFAULT_VERTEX_BUFFER_SIZE);

  size_needed = round_up (priv->vertex_buffer_used, size) + size;

  if (sit_gpu_buffer_get_size (priv->vertex_buffer) < size_needed)
    {
      gsize old_size = sit_gpu_buffer_get_size (priv->vertex_buffer);
      SitGpuBuffer *new_buffer = sit_gpu_frame_create_vertex_buffer (self, old_size * 2);
      guchar *new_data = sit_gpu_buffer_map (new_buffer);

      if (priv->vertex_buffer_data)
        {
          memcpy (new_data, priv->vertex_buffer_data, old_size);
          sit_gpu_buffer_unmap (priv->vertex_buffer, old_size);
        }
      g_object_unref (priv->vertex_buffer);
      priv->vertex_buffer = new_buffer;
      priv->vertex_buffer_data = new_data;
    }

  priv->vertex_buffer_used = size_needed;

  return size_needed - size;
}

gsize
sit_gpu_frame_add_globals (SitGpuFrame                 *self,
                           const SitGpuGlobalsInstance *globals)
{
  SitGpuFramePrivate *priv = sit_gpu_frame_get_instance_private (self);
  gsize size_needed, globals_size, result;

  globals_size = sit_gpu_device_get_globals_aligned_size (priv->device);

  if (priv->globals_buffer == NULL)
    {
      priv->globals_buffer = sit_gpu_frame_create_globals_buffer (self, DEFAULT_N_GLOBALS_SIZE);
      if (priv->globals_buffer == NULL)
        return 0;
    }
  if (priv->globals_buffer_data == NULL)
    priv->globals_buffer_data = sit_gpu_buffer_map (priv->globals_buffer);

  size_needed = globals_size * (priv->n_globals + 1);

  if (sit_gpu_buffer_get_size (priv->globals_buffer) < size_needed)
    {
      gsize old_size = sit_gpu_buffer_get_size (priv->globals_buffer);
      SitGpuBuffer *new_buffer = sit_gpu_frame_create_globals_buffer (self, old_size * 2);
      guchar *new_data = sit_gpu_buffer_map (new_buffer);

      if (priv->globals_buffer_data)
        {
          memcpy (new_data, priv->globals_buffer_data, old_size);
          sit_gpu_buffer_unmap (priv->globals_buffer, old_size);
        }
      g_object_unref (priv->globals_buffer);
      priv->globals_buffer = new_buffer;
      priv->globals_buffer_data = new_data;
    }

  result = priv->n_globals;

  *((SitGpuGlobalsInstance *) (priv->globals_buffer_data + priv->n_globals * globals_size)) = *globals;
  priv->n_globals++;

  return result;
}

guchar *
sit_gpu_frame_get_vertex_data (SitGpuFrame *self,
                               gsize        offset)
{
  SitGpuFramePrivate *priv = sit_gpu_frame_get_instance_private (self);

  if (priv->vertex_buffer_data == NULL)
    priv->vertex_buffer_data = sit_gpu_buffer_map (priv->vertex_buffer);

  return priv->vertex_buffer_data + offset;
}

static void
sit_gpu_frame_ensure_storage_buffer (SitGpuFrame *self)
{
  SitGpuFramePrivate *priv = sit_gpu_frame_get_instance_private (self);

  if (priv->storage_buffer_data != NULL)
    return;

  if (priv->storage_buffer == NULL)
    priv->storage_buffer = sit_gpu_frame_create_storage_buffer (self, DEFAULT_STORAGE_BUFFER_SIZE);

  priv->storage_buffer_data = sit_gpu_buffer_map (priv->storage_buffer);
}

void
sit_gpu_frame_write_texture_vertex_data (SitGpuFrame    *self,
                                         guchar         *data,
                                         SitGpuImage   **images,
                                         SitGpuSampler  *samplers,
                                         gsize           n_images)
{
  SIT_GPU_FRAME_GET_CLASS (self)->write_texture_vertex_data (self, data, images, samplers, n_images);
}

SitGpuBuffer *
sit_gpu_frame_write_storage_buffer (SitGpuFrame  *self,
                                    const guchar *data,
                                    gsize         size,
                                    gsize        *out_offset)
{
  SitGpuFramePrivate *priv = sit_gpu_frame_get_instance_private (self);
  gsize offset;

  sit_gpu_frame_ensure_storage_buffer (self);

  offset = priv->storage_buffer_used;
  if (offset + size > sit_gpu_buffer_get_size (priv->storage_buffer))
    {
      g_assert (offset > 0);

      sit_gpu_buffer_unmap (priv->storage_buffer, 0);
      g_clear_object (&priv->storage_buffer);
      priv->storage_buffer_data = 0;
      priv->storage_buffer_used = 0;
      sit_gpu_frame_ensure_storage_buffer (self);

      offset = priv->storage_buffer_used;
    }

  if (size)
    {
      memcpy (priv->storage_buffer_data + offset, data, size);
      priv->storage_buffer_used += size;
    }

  *out_offset = offset;
  return priv->storage_buffer;
}

gboolean
sit_gpu_frame_is_busy (SitGpuFrame *self)
{
  if (sit_gpu_frame_is_clean (self))
    return FALSE;

  return SIT_GPU_FRAME_GET_CLASS (self)->is_busy (self);
}

void
sit_gpu_frame_wait (SitGpuFrame *self)
{
  if (sit_gpu_frame_is_clean (self))
    return;

  SIT_GPU_FRAME_GET_CLASS (self)->wait (self);

  sit_gpu_frame_cleanup (self);
}

static void
sit_gpu_frame_record (SitGpuFrame            *self,
                      gint64                  timestamp,
                      SitGpuImage            *target,
                      SitColorState          *target_color_state,
                      cairo_region_t         *clip,
                      SitRenderNode          *node,
                      const graphene_rect_t  *viewport,
                      SitTexture            **texture)
{
  SitGpuFramePrivate *priv = sit_gpu_frame_get_instance_private (self);
  SitRenderPassType pass_type = texture ? SIT_RENDER_PASS_EXPORT : SIT_RENDER_PASS_PRESENT;

  priv->timestamp = timestamp;
  sit_gpu_cache_set_time (sit_gpu_device_get_cache (priv->device), timestamp);

  sit_gpu_frame_start_node (self, node, 0);

  sit_gpu_node_processor_process (self, target, target_color_state, clip, node, viewport, pass_type);

  sit_gpu_frame_end_node (self);

  if (texture)
    sit_gpu_download_op (self, target, target_color_state, texture);
}

static void
sit_gpu_frame_submit (SitGpuFrame       *self,
                      SitRenderPassType  pass_type)
{
  SitGpuFramePrivate *priv = sit_gpu_frame_get_instance_private (self);

  sit_gpu_frame_seal_ops (self);
  sit_gpu_frame_verbose_print (self, "start of frame");
  sit_gpu_frame_sort_ops (self);
  sit_gpu_frame_verbose_print (self, "after sort");

  if (priv->vertex_buffer)
    {
      sit_gpu_buffer_unmap (priv->vertex_buffer, priv->vertex_buffer_used);
      priv->vertex_buffer_data = NULL;
      priv->vertex_buffer_used = 0;
    }

  if (priv->globals_buffer)
    {
      gsize globals_size = sit_gpu_device_get_globals_aligned_size (sit_gpu_frame_get_device (self));

      sit_gpu_buffer_unmap (priv->globals_buffer, globals_size * priv->n_globals);
      priv->globals_buffer_data = NULL;
    }

  if (priv->storage_buffer_data)
    {
      sit_gpu_buffer_unmap (priv->storage_buffer, priv->storage_buffer_used);
      priv->storage_buffer_data = NULL;
      priv->storage_buffer_used = 0;
    }

  SIT_GPU_FRAME_GET_CLASS (self)->submit (self,
                                          pass_type,
                                          priv->vertex_buffer,
                                          priv->globals_buffer,
                                          priv->first_op);
}

void
sit_gpu_frame_render (SitGpuFrame            *self,
                      gint64                  timestamp,
                      SitGpuImage            *target,
                      SitColorState          *target_color_state,
                      cairo_region_t         *clip,
                      SitRenderNode          *node,
                      const graphene_rect_t  *viewport,
                      SitTexture            **texture)
{
  SitRenderPassType pass_type = texture ? SIT_RENDER_PASS_EXPORT : SIT_RENDER_PASS_PRESENT;

  node = sit_render_node_replace_copy_paste (sit_render_node_ref (node));

  sit_gpu_frame_cleanup (self);

  sit_gpu_frame_record (self, timestamp, target, target_color_state, clip, node, viewport, texture);

  sit_gpu_frame_submit (self, pass_type);

  sit_render_node_unref (node);
}

static gboolean
image_is_uploaded (SitGpuImage *image)
{
  /* If we explicitly uploaded an image, we don't need the toggle ref to
   * keep the texture alive, because uploaded images are copies. */
  return (sit_gpu_image_get_flags (image) & SIT_GPU_IMAGE_TOGGLE_REF) == 0;
}

gboolean
sit_gpu_frame_download_texture (SitGpuFrame           *self,
                                gint64                 timestamp,
                                SitTexture            *texture,
                                guchar                *data,
                                const SitMemoryLayout *layout,
                                SitColorState         *color_state)
{
  SitGpuFramePrivate *priv = sit_gpu_frame_get_instance_private (self);
  const SitDmabuf *dmabuf;
  SitColorState *image_cs;
  SitGpuImage *image;

  priv->timestamp = timestamp;
  sit_gpu_cache_set_time (sit_gpu_device_get_cache (priv->device), timestamp);

  image = sit_gpu_cache_lookup_texture_image (sit_gpu_device_get_cache (priv->device), texture, NULL);
  if (image && image_is_uploaded (image))
    g_clear_object (&image);

  if (image == NULL)
    image = sit_gpu_frame_do_upload_texture (self, TRUE, FALSE, texture);

  if (image == NULL)
    return FALSE;

  image_cs = sit_texture_get_color_state (texture);
  dmabuf = sit_dmabuf_texture_get_dmabuf (SIT_DMABUF_TEXTURE (texture));

  sit_gpu_frame_cleanup (self);

  if ((sit_memory_format_get_dmabuf_rgb_fourcc (sit_gpu_image_get_format (image)) != dmabuf->fourcc &&
       sit_memory_format_get_dmabuf_yuv_fourcc (sit_gpu_image_get_format (image)) != dmabuf->fourcc) ||
      !(sit_gpu_image_get_flags (image) & SIT_GPU_IMAGE_DOWNLOADABLE) ||
      image_cs != color_state)
    {
      SitGpuImage *converted;

      image_cs = sit_gpu_color_state_apply_conversion (sit_texture_get_color_state (texture),
                                                       sit_gpu_image_get_conversion (image));
      g_assert (image_cs);

      converted = sit_gpu_node_processor_convert_image (self,
                                                        layout->format,
                                                        color_state,
                                                        image,
                                                        image_cs);
      sit_color_state_unref (image_cs);
      if (converted == NULL)
        {
          g_object_unref (image);
          return FALSE;
        }
      g_object_unref (image);
      image = converted;
      image_cs = color_state;
    }

  sit_gpu_download_into_op (self,
                            image,
                            image_cs,
                            data,
                            layout,
                            color_state);

  sit_gpu_frame_submit (self, SIT_RENDER_PASS_EXPORT);
  sit_gpu_frame_sync (self);

  g_object_unref (image);

  return TRUE;
}

/*<private>
 * sit_gpu_frame_start_node:
 * @self: the frame
 * @node: the rendernode to track
 * @pos: the position in the parent node
 *
 * Starts rendering the given node, which is the child of
 * the currently rendered node at the given position.
 *
 * To end rendering that node, call sit_gpu_frame_end_node().
 **/
void
sit_gpu_frame_start_node (SitGpuFrame   *self,
                          SitRenderNode *node,
                          gsize          pos)
{
#ifndef G_DISABLE_ASSERT
  SitGpuFramePrivate *priv = sit_gpu_frame_get_instance_private (self);
  gsize n = sit_node_stack_get_size (&priv->node_stack);

  if (n > 0)
    {
      SitNodeStackNode *stack;
      SitRenderNode **children;
      gsize n_children;

      stack = sit_node_stack_get (&priv->node_stack, n - 1);
      children = sit_render_node_get_children (stack->node, &n_children);
      g_assert (pos < n_children);
      g_assert (children[pos] == node);
    }
  else
    {
      g_assert (pos == 0);
    }
#endif

  SIT_GPU_FRAME_GET_CLASS (self)->start_node (self, node, pos);
}

/*<private>
 * sit_gpu_frame_end_node:
 * @self: the frame
 *
 * Ends the current node and continues with its parent.
 **/
void
sit_gpu_frame_end_node (SitGpuFrame *self)
{
#ifndef G_DISABLE_ASSERT
  SitGpuFramePrivate *priv = sit_gpu_frame_get_instance_private (self);

  g_assert (sit_node_stack_get_size (&priv->node_stack) > 0);
#endif

  SIT_GPU_FRAME_GET_CLASS (self)->end_node (self);
}

SitDebugProfile *
sit_gpu_frame_get_profile (SitGpuFrame *self)
{
  return SIT_GPU_FRAME_GET_CLASS (self)->get_profile (self);
}

