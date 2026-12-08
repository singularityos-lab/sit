#pragma once

#include "sittexture.h"

#include "sitdisplayenums.h"
#include "sitmemoryformatprivate.h"

G_BEGIN_DECLS

typedef struct _SitTextureChain SitTextureChain;

struct _SitTextureChain
{
  gatomicrefcount ref_count;
  GMutex lock;
};

#define SIT_TEXTURE_CLASS(klass)            (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_TEXTURE, SitTextureClass))
#define SIT_IS_TEXTURE_CLASS(klass)         (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_TEXTURE))
#define SIT_TEXTURE_GET_CLASS(obj)          (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_TEXTURE, SitTextureClass))

struct _SitTexture
{
  GObject parent_instance;

  SitMemoryFormat format;
  int width;
  int height;
  SitColorState *color_state;

  gpointer render_key;
  gpointer render_data;
  GDestroyNotify render_notify;

  /* for diffing swapchain-like textures.
   * Textures in the same chain are connected in a double linked list which is
   * protected using the chain's shared mutex.
   */
  SitTextureChain *chain;  /* lazy, atomic, shared by all chain links */
  SitTexture *next_texture;  /* no reference, guarded by chain lock */
  SitTexture *previous_texture;  /* no reference, guarded by chain lock */
  cairo_region_t *diff_to_previous;  /* guarded by chain lock */
};

struct _SitTextureClass {
  GObjectClass parent_class;

  /* mandatory: Download in the given format into data */
  void                  (* download)                    (SitTexture             *texture,
                                                         guchar                 *data,
                                                         const SitMemoryLayout  *layout,
                                                         SitColorState          *color_state);
};

gboolean                sit_texture_can_load            (GBytes                 *bytes);
SitTexture *            sit_texture_new_from_raster_bytes (GBytes               *bytes,
                                                          GError              **error);

SitTexture *            sit_texture_new_for_surface     (cairo_surface_t        *surface);
cairo_surface_t *       sit_texture_download_surface    (SitTexture             *texture,
                                                         SitColorState          *color_state);

SitMemoryDepth          sit_texture_get_depth           (SitTexture             *self);

void                    sit_texture_do_download         (SitTexture             *texture,
                                                         guchar                 *data,
                                                         const SitMemoryLayout  *layout,
                                                         SitColorState          *color_state);
GBytes *                sit_texture_download_bytes      (SitTexture             *self,
                                                         SitMemoryLayout        *out_layout);
void                    sit_texture_diff                (SitTexture             *self,
                                                         SitTexture             *other,
                                                         cairo_region_t         *region);

void                    sit_texture_set_diff            (SitTexture             *self,
                                                         SitTexture             *previous,
                                                         cairo_region_t         *diff);

gboolean                sit_texture_set_render_data     (SitTexture             *self,
                                                         gpointer                key,
                                                         gpointer                data,
                                                         GDestroyNotify          notify);
void                    sit_texture_steal_render_data   (SitTexture             *self);
void                    sit_texture_clear_render_data   (SitTexture             *self);
gpointer                sit_texture_get_render_data     (SitTexture             *self,
                                                         gpointer                key);

G_END_DECLS

