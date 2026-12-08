/* GTK - The GIMP Toolkit
 * Copyright (C) 2013 Benjamin Otte <otte@gnome.org>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include <sit/sit.h>
#include <locale.h>

/* This test tests functions that are supposed to work without calling sit_init()
 * or gdk_init().
 */

static void
test_gdk_texture_png_roundtrip (void)
{
  static const guchar pixels[] = {
    0xff, 0x00, 0x00, 0xff,  0x00, 0xff, 0x00, 0xff,
    0x00, 0x00, 0xff, 0xff,  0x80, 0x80, 0x80, 0x80,
  };
  GdkTextureDownloader *downloader;
  GdkTexture *texture, *loaded;
  guchar data[sizeof (pixels)];
  GError *error = NULL;
  GBytes *bytes, *png;

  bytes = g_bytes_new_static (pixels, sizeof (pixels));
  texture = gdk_memory_texture_new (2, 2, GDK_MEMORY_R8G8B8A8, bytes, 8);
  png = gdk_texture_save_to_png_bytes (texture);
  g_assert_nonnull (png);

  loaded = gdk_texture_new_from_bytes (png, &error);
  g_assert_no_error (error);
  g_assert_cmpint (gdk_texture_get_width (loaded), ==, 2);
  g_assert_cmpint (gdk_texture_get_height (loaded), ==, 2);

  downloader = gdk_texture_downloader_new (loaded);
  gdk_texture_downloader_set_format (downloader, GDK_MEMORY_R8G8B8A8);
  gdk_texture_downloader_download_into (downloader, data, 8);
  g_assert_cmpmem (data, sizeof (data), pixels, sizeof (pixels));

  gdk_texture_downloader_free (downloader);
  g_object_unref (loaded);
  g_bytes_unref (png);
  g_object_unref (texture);
  g_bytes_unref (bytes);
}

int
main (int   argc,
      char *argv[])
{
  /* Keep in sync with sit_test_init() */
  (g_test_init) (&argc, &argv, NULL);
  setlocale (LC_ALL, "C");


  g_test_add_func ("/no_gtk_init/gdk_texture_png_roundtrip", test_gdk_texture_png_roundtrip);


  return g_test_run();
}
