#pragma once

#include <sit/display/sitdisplaytypes.h>

#include "sitmemorylayoutprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_DMABUF_DOWNLOADER               (sit_dmabuf_downloader_get_type ())

SIT_AVAILABLE_IN_ALL
G_DECLARE_INTERFACE (SitDmabufDownloader, sit_dmabuf_downloader, SIT, DMABUF_DOWNLOADER, GObject)

struct _SitDmabufDownloaderInterface
{
  GTypeInterface g_iface;

  void                  (* close)                               (SitDmabufDownloader            *downloader);
  gboolean              (* download)                            (SitDmabufDownloader            *downloader,
                                                                 SitDmabufTexture               *texture,
                                                                 guchar                         *data,
                                                                 const SitMemoryLayout          *layout,
                                                                 SitColorState                  *color_state);

};

void                    sit_dmabuf_downloader_close             (SitDmabufDownloader            *self);
gboolean                sit_dmabuf_downloader_download          (SitDmabufDownloader            *downloader,
                                                                 SitDmabufTexture               *texture,
                                                                 guchar                         *data,
                                                                 const SitMemoryLayout          *layout,
                                                                 SitColorState                  *color_state);


G_END_DECLS

