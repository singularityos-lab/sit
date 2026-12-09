#pragma once

#include "sitdmabufformatsbuilderprivate.h"
#include "sitmemorylayoutprivate.h"

#ifdef SIT_RENDERING_VULKAN
#include <vulkan/vulkan.h>
#endif

#define SIT_DMABUF_MAX_PLANES 4

typedef struct _SitDmabuf SitDmabuf;

struct _SitDmabuf
{
  guint32 fourcc;
  guint64 modifier;
  unsigned int n_planes;
  struct {
    int fd;
    unsigned int stride;
    unsigned int offset;
  } planes[SIT_DMABUF_MAX_PLANES];
};

void                        sit_dmabuf_close_fds                (SitDmabuf                      *dmabuf);

gboolean                    sit_memory_layout_init_from_dmabuf  (SitMemoryLayout                *self,
                                                                 const SitDmabuf                *dmabuf,
                                                                 gboolean                        premultiplied,
                                                                 gsize                           width,
                                                                 gsize                           height);

#ifdef HAVE_DMABUF

int                         sit_dmabuf_new_for_bytes            (GBytes                         *bytes,
                                                                 GError                        **error);

SitDmabufFormats *          sit_dmabuf_get_mmap_formats         (void) G_GNUC_CONST;
gboolean                    sit_dmabuf_download_mmap            (SitTexture                     *texture,
                                                                 guchar                         *data,
                                                                 const SitMemoryLayout          *layout,
                                                                 SitColorState                  *color_state);

int                         sit_dmabuf_ioctl                    (int                             fd,
                                                                 unsigned long                   request,
                                                                 void                           *arg);
gboolean                    sit_dmabuf_import_sync_file         (int                             dmabuf_fd,
                                                                 guint32                         flags,
                                                                 int                             sync_file_fd);
int                         sit_dmabuf_export_sync_file         (int                             dmabuf_fd,
                                                                 guint32                         flags);
const guchar *              sit_dmabuf_mmap                     (int                             dmabuf_fd,
                                                                 gsize                          *out_size);
void                        sit_dmabuf_munmap                   (int                             dmabuf_fd,
                                                                 const guchar *                  addr,
                                                                 gsize                           size);


gboolean                    sit_dmabuf_sanitize                 (SitDmabuf                      *dest,
                                                                 gsize                           width,
                                                                 gsize                           height,
                                                                 const SitDmabuf                *src,
                                                                 GError                        **error);

gboolean                    sit_dmabuf_is_disjoint              (const SitDmabuf                *dmabuf);
#endif
