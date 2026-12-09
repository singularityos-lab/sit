#include "config.h"

#include "sitdeferredtextureprivate.h"

#include "sitcolorstateprivate.h"
#include "sitmemoryformatprivate.h"
#include "sitpaintable.h"
#include "sitdisplaysnapshot.h"
#include "sittextureprivate.h"
#include "loaders/sitjpegprivate.h"
#include "loaders/sitpngprivate.h"
#include "sitschedulerprivate.h"

#include <string.h>

#define MIN_DEFERRED_BYTES (64 * 1024)

enum {
  QUEUED,
  DECODING,
  DONE
};

typedef SitTexture * (* Loader) (GBytes *bytes, GError **error);

struct _SitDeferredTexture
{
  SitTexture parent_instance;

  GMutex lock;
  GCond cond;
  int state;
  Loader loader;
  GBytes *bytes;
  SitTexture *decoded;
  gboolean shown;
};

static SitPaintableInterface *parent_paintable;

static void sit_deferred_texture_paintable_init (SitPaintableInterface *iface);

G_DEFINE_FINAL_TYPE_WITH_CODE (SitDeferredTexture, sit_deferred_texture, SIT_TYPE_TEXTURE,
                               G_IMPLEMENT_INTERFACE (SIT_TYPE_PAINTABLE,
                                                      sit_deferred_texture_paintable_init))

static void
sit_deferred_texture_snapshot (SitPaintable *paintable,
                               SitSnapshotBase  *snapshot,
                               double        width,
                               double        height)
{
  SitDeferredTexture *self = SIT_DEFERRED_TEXTURE (paintable);

  if (g_atomic_int_get (&self->state) == DONE)
    parent_paintable->snapshot (paintable, snapshot, width, height);
}

static SitPaintableFlags
sit_deferred_texture_get_flags (SitPaintable *paintable)
{
  SitDeferredTexture *self = SIT_DEFERRED_TEXTURE (paintable);

  if (self->shown)
    return parent_paintable->get_flags (paintable);

  return SIT_PAINTABLE_STATIC_SIZE;
}

static void
sit_deferred_texture_paintable_init (SitPaintableInterface *iface)
{
  parent_paintable = g_type_interface_peek_parent (iface);
  iface->get_current_image = parent_paintable->get_current_image;
  iface->get_intrinsic_width = parent_paintable->get_intrinsic_width;
  iface->get_intrinsic_height = parent_paintable->get_intrinsic_height;
  iface->get_intrinsic_aspect_ratio = parent_paintable->get_intrinsic_aspect_ratio;
  iface->snapshot = sit_deferred_texture_snapshot;
  iface->get_flags = sit_deferred_texture_get_flags;
}

typedef struct
{
  SitJob job;
  SitDeferredTexture *texture;
} DecodeJob;

static SitTexture *
load_png (GBytes  *bytes,
          GError **error)
{
  return sit_load_png (bytes, NULL, error);
}

static void
decode (SitDeferredTexture *self)
{
  GError *error = NULL;
  SitTexture *decoded;
  GBytes *bytes;

  g_mutex_lock (&self->lock);
  bytes = g_steal_pointer (&self->bytes);
  g_mutex_unlock (&self->lock);

  decoded = self->loader (bytes, &error);
  if (decoded &&
      (sit_texture_get_width (decoded) != SIT_TEXTURE (self)->width ||
       sit_texture_get_height (decoded) != SIT_TEXTURE (self)->height))
    {
      g_warning ("Image size changed while decoding: %dx%d, expected %dx%d",
                 sit_texture_get_width (decoded), sit_texture_get_height (decoded),
                 SIT_TEXTURE (self)->width, SIT_TEXTURE (self)->height);
      g_clear_object (&decoded);
    }
  else if (!decoded)
    {
      g_warning ("Could not decode image: %s", error ? error->message : "unknown error");
    }
  g_clear_error (&error);
  g_bytes_unref (bytes);

  g_mutex_lock (&self->lock);
  self->decoded = decoded;
  self->state = DONE;
  g_cond_broadcast (&self->cond);
  g_mutex_unlock (&self->lock);
}

static void
decode_job_run (SitJob *job)
{
  DecodeJob *self = (DecodeJob *) job;

  if (g_atomic_int_compare_and_exchange (&self->texture->state, QUEUED, DECODING))
    decode (self->texture);

  sit_scheduler_post (job);
}

static void
decode_job_deliver (SitJob *job)
{
  DecodeJob *self = (DecodeJob *) job;

  if (!self->texture->shown)
    {
      sit_paintable_invalidate_contents (SIT_PAINTABLE (self->texture));
      self->texture->shown = TRUE;
    }
  g_object_unref (self->texture);
  g_free (self);
}

static void
sit_deferred_texture_download (SitTexture            *texture,
                               guchar                *data,
                               const SitMemoryLayout *layout,
                               SitColorState         *color_state)
{
  SitDeferredTexture *self = SIT_DEFERRED_TEXTURE (texture);
  SitTexture *decoded;

  if (g_atomic_int_compare_and_exchange (&self->state, QUEUED, DECODING))
    decode (self);

  g_mutex_lock (&self->lock);
  while (self->state != DONE)
    g_cond_wait (&self->cond, &self->lock);
  decoded = self->decoded;
  g_mutex_unlock (&self->lock);

  if (decoded)
    sit_texture_do_download (decoded, data, layout, color_state);
  else
    memset (data, 0, layout->size);
}

static void
sit_deferred_texture_finalize (GObject *object)
{
  SitDeferredTexture *self = SIT_DEFERRED_TEXTURE (object);

  g_clear_pointer (&self->bytes, g_bytes_unref);
  g_clear_object (&self->decoded);
  g_mutex_clear (&self->lock);
  g_cond_clear (&self->cond);

  G_OBJECT_CLASS (sit_deferred_texture_parent_class)->finalize (object);
}

static void
sit_deferred_texture_class_init (SitDeferredTextureClass *klass)
{
  SitTextureClass *texture_class = SIT_TEXTURE_CLASS (klass);
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  texture_class->download = sit_deferred_texture_download;
  object_class->finalize = sit_deferred_texture_finalize;
}

static void
sit_deferred_texture_init (SitDeferredTexture *self)
{
  g_mutex_init (&self->lock);
  g_cond_init (&self->cond);
}

SitTexture *
sit_deferred_texture_try_new (GBytes *bytes)
{
  SitDeferredTexture *self;
  SitColorState *color_state = NULL;
  SitMemoryFormat format;
  guint width, height;
  Loader loader;
  DecodeJob *job;

  if (!sit_scheduler_enabled () ||
      g_bytes_get_size (bytes) < MIN_DEFERRED_BYTES ||
      !g_main_context_is_owner (g_main_context_default ()))
    return NULL;

  if (sit_is_png (bytes))
    {
      if (!sit_png_probe (bytes, &width, &height, &format, &color_state))
        return NULL;
      loader = load_png;
    }
  else if (sit_is_jpeg (bytes))
    {
      if (!sit_jpeg_probe (bytes, &width, &height, &format, &color_state))
        return NULL;
      loader = sit_load_jpeg;
    }
  else
    return NULL;

  if (width == 0 || height == 0 || width > G_MAXINT || height > G_MAXINT)
    {
      sit_color_state_unref (color_state);
      return NULL;
    }

  self = g_object_new (SIT_TYPE_DEFERRED_TEXTURE,
                       "width", (int) width,
                       "height", (int) height,
                       "color-state", color_state,
                       NULL);
  sit_color_state_unref (color_state);
  SIT_TEXTURE (self)->format = format;
  self->loader = loader;
  self->bytes = g_bytes_ref (bytes);

  job = g_new0 (DecodeJob, 1);
  job->job.qos = SIT_JOB_USER;
  job->job.run = decode_job_run;
  job->job.deliver = decode_job_deliver;
  job->texture = g_object_ref (self);
  sit_scheduler_submit (&job->job);

  return SIT_TEXTURE (self);
}
