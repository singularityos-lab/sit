#include "config.h"

#include <sit/sit.h>
#include "sit/display/sitdmabuffourccprivate.h"
#include "udmabuf.h"

static void
test_dmabuf_no_gpu (void)
{
  guchar buffer[UDMABUF_STRIDE_ALIGN];
  SitTexture *texture;
  GError *error = NULL;
  SitTextureDownloader *downloader;
  gsize stride;
  GBytes *bytes;
  const guchar *data;

  if (!udmabuf_initialize (&error))
    {
      g_test_fail_printf ("%s", error->message);
      g_error_free (error);
      return;
    }

  buffer[0] = 255;
  buffer[1] = 0;
  buffer[2] = 0;
  buffer[3] = 255;

  bytes = g_bytes_new_static (buffer, G_N_ELEMENTS(buffer));

  texture = udmabuf_texture_new (1, 1,
                                 DRM_FORMAT_RGBA8888,
                                 sit_color_state_get_srgb (),
                                 FALSE,
                                 bytes,
                                 UDMABUF_STRIDE_ALIGN,
                                 &error);
  g_assert_no_error (error);

  g_bytes_unref (bytes);

  downloader = sit_texture_downloader_new (texture);
  sit_texture_downloader_set_format (downloader, sit_texture_get_format (texture));
  sit_texture_downloader_set_color_state (downloader, sit_texture_get_color_state (texture));

  bytes = sit_texture_downloader_download_bytes (downloader, &stride);

  sit_texture_downloader_free (downloader);

  data = g_bytes_get_data (bytes, NULL);
  g_assert_true (memcmp (data, buffer, 4) == 0);

  g_bytes_unref (bytes);

  g_object_unref (texture);
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/dmabuf/no-gpu", test_dmabuf_no_gpu);

  return g_test_run ();
}
