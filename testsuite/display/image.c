#include <sit/sit.h>
#include "sit/display/loaders/sitpngprivate.h"
#include "sit/display/loaders/sittiffprivate.h"
#include "sit/display/loaders/sitjpegprivate.h"
#include "sit/display/loaders/sitwebpprivate.h"
#include "sit/display/loaders/sitgifprivate.h"
#include "sit/display/loaders/sitbmpprivate.h"
#include "sit/display/loaders/siticoprivate.h"
#include "sit/display/loaders/sitxpmprivate.h"

static void
assert_texture_equal (SitTexture *t1,
                      SitTexture *t2)
{
  int width;
  int height;
  int stride;
  guchar *d1;
  guchar *d2;

  width = sit_texture_get_width (t1);
  height = sit_texture_get_height (t1);
  stride = 4 * width;

  g_assert_cmpint (width, ==, sit_texture_get_width (t2));
  g_assert_cmpint (height, ==, sit_texture_get_height (t2));

  d1 = g_malloc (stride * height);
  d2 = g_malloc (stride * height);

  sit_texture_download (t1, d1, stride);
  sit_texture_download (t2, d2, stride);

  g_assert_cmpmem (d1, stride * height, d2, stride * height);

  g_free (d1);
  g_free (d2);
}

static void
test_load_image (gconstpointer data)
{
  const char *filename = data;
  SitTexture *texture;
  char *path;
  GFile *file;
  GBytes *bytes;
  GError *error = NULL;

  path = g_test_build_filename (G_TEST_DIST, "image-data", filename, NULL);
  file = g_file_new_for_path (path);
  bytes = g_file_load_bytes (file, NULL, NULL, &error);
  g_assert_no_error (error);

  /* use the internal api, we want to test each decoder directly */
  if (g_str_has_suffix (filename, ".png"))
    texture = sit_load_png (bytes, NULL, &error);
  else if (g_str_has_suffix (filename, ".tiff"))
    texture = sit_load_tiff (bytes, &error);
  else if (g_str_has_suffix (filename, ".jpeg"))
    texture = sit_load_jpeg (bytes, &error);
  else if (g_str_has_suffix (filename, ".webp"))
    texture = sit_load_webp (bytes, &error);
  else if (g_str_has_suffix (filename, ".gif"))
    texture = sit_load_gif (bytes, &error);
  else if (g_str_has_suffix (filename, ".bmp"))
    texture = sit_load_bmp (bytes, &error);
  else if (g_str_has_suffix (filename, ".ico"))
    texture = sit_load_ico (bytes, &error);
  else if (g_str_has_suffix (filename, ".xpm"))
    texture = sit_load_xpm (bytes, &error);
  else
    g_assert_not_reached ();

  g_assert_no_error (error);
  g_assert_true (SIT_IS_TEXTURE (texture));
  g_assert_cmpint (sit_texture_get_width (texture), >, 0);
  g_assert_cmpint (sit_texture_get_height (texture), >, 0);

  g_object_unref (texture);
  g_bytes_unref (bytes);
  g_object_unref (file);
  g_free (path);
}

static void
test_save_image (gconstpointer test_data)
{
  const char *filename = test_data;
  char *path;
  SitTexture *texture;
  GFile *file;
  SitTexture *texture2;
  GError *error = NULL;
  GBytes *bytes = NULL;
  GIOStream *stream;

  path = g_test_build_filename (G_TEST_DIST, "image-data", filename, NULL);
  texture = sit_texture_new_from_filename (path, &error);
  g_assert_no_error (error);

  /* Test the internal apis here */
  if (g_str_has_suffix (filename, ".png"))
    bytes = sit_save_png (texture, NULL);
  else if (g_str_has_suffix (filename, ".tiff"))
    bytes = sit_save_tiff (texture);
  else if (g_str_has_suffix (filename, ".jpeg"))
    bytes = sit_save_jpeg (texture);
  else
    g_assert_not_reached ();

  file = g_file_new_tmp ("imageXXXXXX", (GFileIOStream **)&stream, NULL);
  g_object_unref (stream);
  g_file_replace_contents (file,
                           g_bytes_get_data (bytes, NULL),
                           g_bytes_get_size (bytes),
                           NULL, FALSE, 0,
                           NULL, NULL, &error);
  g_assert_no_error (error);

  texture2 = sit_texture_new_from_file (file, &error);
  g_assert_no_error (error);


  if (!g_str_has_suffix (filename, ".jpeg"))
    assert_texture_equal (texture, texture2);

  g_bytes_unref (bytes);
  g_object_unref (texture2);
  g_object_unref (texture);
  g_object_unref (file);
  g_free (path);
}

static SitTexture *
load_test_image (const char *filename)
{
  SitTexture *texture;
  GError *error = NULL;
  char *path;

  path = g_test_build_filename (G_TEST_DIST, "image-data", filename, NULL);
  texture = sit_texture_new_from_filename (path, &error);
  g_assert_no_error (error);
  g_free (path);

  return texture;
}

static void
test_compare_image (gconstpointer data)
{
  const char * const *pair = data;
  SitTexture *texture;
  SitTexture *reference;

  texture = load_test_image (pair[0]);
  reference = load_test_image (pair[1]);

  assert_texture_equal (texture, reference);

  g_object_unref (reference);
  g_object_unref (texture);
}

static void
test_load_image_fail (gconstpointer data)
{
  const char *filename = data;
  char *path;
  SitTexture *texture;
  GError *error = NULL;

  path = g_test_build_filename (G_TEST_DIST, "bad-image-data", filename, NULL);
  texture = sit_texture_new_from_filename (path, &error);
  g_assert_nonnull (error);
  g_assert_null (texture);

  g_error_free (error);

  g_free (path);
}

static const char *compared_images[][2] = {
  { "loader-opaque.webp", "loader-opaque.png" },
  { "loader-alpha.webp", "loader-alpha.png" },
  { "loader-opaque.gif", "loader-opaque.png" },
  { "loader-alpha.gif", "loader-alpha.png" },
  { "loader-opaque-4.bmp", "loader-opaque.png" },
  { "loader-opaque-8.bmp", "loader-opaque.png" },
  { "loader-opaque-24.bmp", "loader-opaque.png" },
  { "loader-opaque-rle4.bmp", "loader-opaque.png" },
  { "loader-opaque-rle8.bmp", "loader-opaque.png" },
  { "loader-opaque16-565.bmp", "loader-opaque16.png" },
  { "loader-alpha-32-v4.bmp", "loader-alpha.png" },
  { "loader-alpha-png.ico", "loader-alpha.png" },
  { "loader-alpha-dib.ico", "loader-alpha.png" },
  { "loader-opaque.xpm", "loader-opaque.png" },
  { "loader-alpha.xpm", "loader-alpha.png" },
  { "loader-alpha-xpm2.xpm", "loader-alpha.png" },
  { "loader-names.xpm", "loader-names.png" },
};

int
main (int argc, char *argv[])
{
  char *path;
  GDir *dir;
  GError *error = NULL;
  const char *name;

  (g_test_init) (&argc, &argv, NULL);

  path = g_test_build_filename (G_TEST_DIST, "image-data", NULL);
  dir = g_dir_open (path, 0, &error);
  g_assert_no_error (error);
  g_free (path);

  while ((name = g_dir_read_name (dir)) != NULL)
   {
     char *test = g_strconcat ("/image/load/", name, NULL);
     g_test_add_data_func_full (test, g_strdup (name), test_load_image, g_free);
     g_free (test);
   }

  g_dir_close (dir);

  path = g_test_build_filename (G_TEST_DIST, "bad-image-data", NULL);
  dir = g_dir_open (path, 0, &error);
  g_assert_no_error (error);
  g_free (path);

  while ((name = g_dir_read_name (dir)) != NULL)
   {
     char *test = g_strconcat ("/image/fail/", name, NULL);
     g_test_add_data_func_full (test, g_strdup (name), test_load_image_fail, g_free);
     g_free (test);
   }

  g_dir_close (dir);

  for (gsize i = 0; i < G_N_ELEMENTS (compared_images); i++)
    {
      char *test = g_strconcat ("/image/compare/", compared_images[i][0], NULL);
      g_test_add_data_func (test, compared_images[i], test_compare_image);
      g_free (test);
    }

  g_test_add_data_func ("/image/save/image.png", "image.png", test_save_image);
  g_test_add_data_func ("/image/save/image.tiff", "image.tiff", test_save_image);
  g_test_add_data_func ("/image/save/image.jpeg", "image.jpeg", test_save_image);

  return g_test_run ();
}
