#include "config.h"

#include "sitdmabufdownloaderprivate.h"

G_DEFINE_INTERFACE (SitDmabufDownloader, sit_dmabuf_downloader, G_TYPE_OBJECT)

static void
sit_dmabuf_downloader_default_init (SitDmabufDownloaderInterface *iface)
{
}

void
sit_dmabuf_downloader_close (SitDmabufDownloader *self)
{
  SitDmabufDownloaderInterface *iface;

  iface = SIT_DMABUF_DOWNLOADER_GET_IFACE (self);
  iface->close (self);
}

gboolean
sit_dmabuf_downloader_download (SitDmabufDownloader   *self,
                                SitDmabufTexture      *texture,
                                guchar                *data,
                                const SitMemoryLayout *layout,
                                SitColorState         *color_state)
{
  SitDmabufDownloaderInterface *iface;

  g_return_val_if_fail (SIT_IS_DMABUF_DOWNLOADER (self), FALSE);

  iface = SIT_DMABUF_DOWNLOADER_GET_IFACE (self);
  return iface->download (self, texture, data, layout, color_state);
}
