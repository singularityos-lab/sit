#include "config.h"

#include <sit/sit.h>
#include <sit/display/sitdisplaydisplayprivate.h>
#include <sit/display/sitdmabufeglprivate.h>
#include <sit/display/sitdmabuffourccprivate.h>
#include <sit/display/sitdmabuftextureprivate.h>
#include <sit/display/sitglcontextprivate.h>

static cairo_surface_t *
make_surface (int width,
              int height)
{
  cairo_surface_t *surface;
  cairo_t *cr;
  guchar *data;
  int stride;

  stride = width * 4;
  data = g_malloc (stride * height);
  surface = cairo_image_surface_create_for_data (data,
                                                 CAIRO_FORMAT_ARGB32,
                                                 width, height, stride);
  cr = cairo_create (surface);
  cairo_set_source_rgb (cr, 1, 0, 0);
  cairo_paint (cr);
  cairo_destroy (cr);

  return surface;
}

static unsigned int
upload_gl_texture (SitGLContext    *context,
                   cairo_surface_t *surface)
{
  unsigned int id;
  int width, height;

  width = cairo_image_surface_get_width (surface);
  height = cairo_image_surface_get_height (surface);

  glGenTextures (1, &id);
  glActiveTexture (GL_TEXTURE0);
  glBindTexture (GL_TEXTURE_2D, id);
  glTexImage2D (GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_BGRA, GL_UNSIGNED_BYTE,
                cairo_image_surface_get_data (surface));

  g_assert_true (glGetError () == GL_NO_ERROR);

  return id;
}

static void
export_dmabuf (SitGLContext *context,
               unsigned int  texture_id,
               SitDmabuf    *dmabuf)
{
  gboolean ret;

  ret = sit_gl_context_export_dmabuf (context, texture_id, dmabuf);

  g_assert_true (ret);
}

static void
free_dmabuf (gpointer data)
{
  SitDmabuf *dmabuf = data;

  for (int i = 0; i < dmabuf->n_planes; i++)
    close (dmabuf->planes[i].fd);

  g_free (dmabuf);
}

static SitTexture *
make_dmabuf_texture (SitDisplay   *display,
                     int           width,
                     int           height,
                     gboolean      premultiplied,
                     SitDmabuf    *dmabuf)
{
  SitDmabufTextureBuilder *builder;
  SitTexture *texture;
  SitDmabuf *dmabuf2;

  builder = sit_dmabuf_texture_builder_new ();

  sit_dmabuf_texture_builder_set_display (builder, display);
  sit_dmabuf_texture_builder_set_width (builder, width);
  sit_dmabuf_texture_builder_set_premultiplied (builder, premultiplied);
  sit_dmabuf_texture_builder_set_height (builder, height);
  sit_dmabuf_texture_builder_set_fourcc (builder, dmabuf->fourcc);
  sit_dmabuf_texture_builder_set_modifier (builder, dmabuf->modifier);
  sit_dmabuf_texture_builder_set_n_planes (builder, dmabuf->n_planes);
  for (int i = 0; i < dmabuf->n_planes; i++)
    {
      sit_dmabuf_texture_builder_set_fd (builder, i, dmabuf->planes[i].fd);
      sit_dmabuf_texture_builder_set_stride (builder, i, dmabuf->planes[i].stride);
      sit_dmabuf_texture_builder_set_offset (builder, i, dmabuf->planes[i].offset);
    }

  dmabuf2 = g_new (SitDmabuf, 1);
  memcpy (dmabuf2, dmabuf, sizeof (SitDmabuf));

  texture = sit_dmabuf_texture_builder_build (builder, free_dmabuf, dmabuf2, NULL);

  g_assert_true (texture != NULL);

  g_object_unref (builder);

  return texture;
}

/* Make a dmabuftexture by exporting a GL texture,
 * then download it and compare with the original
 */
static void
test_dmabuf_export (void)
{
  SitDisplay *display;
  SitGLContext *context;
  GError *error = NULL;
  cairo_surface_t *surface;
  unsigned int texture_id;
  SitDmabuf dmabuf;
  SitTexture *texture;
  guchar *data;

  display = sit_display_get_default ();
  if (!sit_display_prepare_gl (display, &error))
    {
      g_test_skip_printf ("no GL support: %s", error->message);
      g_clear_error (&error);
      return;
    }

  if (sit_dmabuf_formats_get_n_formats (sit_display_get_dmabuf_formats (display)) == 0)
    {
      g_test_skip_printf ("no dmabuf support");
      return;
    }

  context = sit_display_create_gl_context (display, &error);
  g_assert_nonnull (context);
  g_assert_no_error (error);

  sit_gl_context_realize (context, &error);
  g_assert_no_error (error);

  surface = make_surface (64, 64);

  sit_gl_context_make_current (context);

  texture_id = upload_gl_texture (context, surface);
  export_dmabuf (context, texture_id, &dmabuf);
  texture = make_dmabuf_texture (display, 64, 64, TRUE, &dmabuf);

  data = g_malloc (64 * 64 * 4);
  sit_texture_download (texture, data, 64 * 4);

  g_assert_true (memcmp (cairo_image_surface_get_data (surface), data, 64 * 64 * 4) == 0);

  g_free (data);
  g_object_unref (texture);
  cairo_surface_destroy (surface);

  sit_gl_context_make_current (context);
  glDeleteTextures (1, &texture_id);

  g_object_unref (context);
}

/* Make a dmabuftexture by exporting a GL texture,
 * then import it into another GL context, download
 * the resulting texture, and compare it to the original.
 */
static void
test_dmabuf_import (void)
{
  SitDisplay *display;
  SitGLContext *context;
  SitGLContext *context2;
  GError *error = NULL;
  cairo_surface_t *surface;
  unsigned int texture_id;
  unsigned int texture_id2;
  SitDmabuf dmabuf;
  const SitDmabuf *dmabuf2;
  SitTexture *texture;
  SitTexture *texture2;
  SitGLTextureBuilder *builder;
  guchar *data;
  gboolean external;

  display = sit_display_get_default ();
  if (!sit_display_prepare_gl (display, &error))
    {
      g_test_skip_printf ("no GL support: %s", error->message);
      g_clear_error (&error);
      return;
    }

  if (sit_dmabuf_formats_get_n_formats (sit_display_get_dmabuf_formats (display)) == 0)
    {
      g_test_skip_printf ("no dmabuf support");
      return;
    }

  context = sit_display_create_gl_context (display, &error);
  g_assert_nonnull (context);
  g_assert_no_error (error);

  sit_gl_context_realize (context, &error);
  g_assert_no_error (error);

  surface = make_surface (64, 64);

  sit_gl_context_make_current (context);

  texture_id = upload_gl_texture (context, surface);
  export_dmabuf (context, texture_id, &dmabuf);
  texture = make_dmabuf_texture (display, 64, 64, TRUE, &dmabuf);

  context2 = sit_display_create_gl_context (display, &error);
  g_assert_nonnull (context2);
  g_assert_no_error (error);

  sit_gl_context_realize (context2, &error);
  g_assert_no_error (error);

  dmabuf2 = sit_dmabuf_texture_get_dmabuf (SIT_DMABUF_TEXTURE (texture));
  texture_id2 = sit_dmabuf_egl_import_dmabuf (context2, 64, 64, dmabuf2, EGL_ITU_REC601_EXT, EGL_YUV_NARROW_RANGE_EXT, &external);
  g_assert_cmpint (texture_id2, !=, 0);
  g_assert_false (external);

  builder = sit_gl_texture_builder_new ();
  sit_gl_texture_builder_set_context (builder, context2);
  sit_gl_texture_builder_set_id (builder, texture_id2);
  sit_gl_texture_builder_set_width (builder, 64);
  sit_gl_texture_builder_set_height (builder, 64);
  sit_gl_texture_builder_set_format (builder, SIT_MEMORY_A8R8G8B8_PREMULTIPLIED);
  texture2 = sit_gl_texture_builder_build (builder, NULL, NULL);

  data = g_malloc (64 * 64 * 4);
  sit_texture_download (texture2, data, 64 * 4);

  g_assert_true (memcmp (cairo_image_surface_get_data (surface), data, 64 * 64 * 4) == 0);

  g_free (data);
  g_object_unref (texture);
  g_object_unref (texture2);

  sit_gl_context_make_current (context);
  glDeleteTextures (1, &texture_id);

  g_object_unref (context);
  g_object_unref (context2);
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/dmabuf/export", test_dmabuf_export);
  g_test_add_func ("/dmabuf/import", test_dmabuf_import);

  return g_test_run ();
}
