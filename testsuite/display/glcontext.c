#include <sit/sit.h>

#define ALL_APIS (SIT_GL_API_GL | SIT_GL_API_GLES)

static SitGLAPI
is_unique (SitGLAPI api)
{
  return (api & (api - 1)) == 0;
}

static void
test_allowed_backends (gconstpointer data)
{
  SitGLAPI allowed = GPOINTER_TO_SIZE (data);
  SitGLAPI not_allowed = (~allowed) & ALL_APIS;
  SitGLAPI api, random_apis;
  SitDisplay *display;
  SitGLContext *context;
  GError *error = NULL;

  display = sit_display_get_default ();
  if (!sit_display_prepare_gl (display, &error))
    {
      g_test_skip_printf ("no GL support: %s", error->message);
      g_clear_error (&error);
      return;
    }

  context = sit_display_create_gl_context (display, &error);
  g_assert_nonnull (context);
  g_assert_no_error (error);
  g_assert_cmpint (sit_gl_context_get_api (context), ==, 0);
  g_assert_cmpint (sit_gl_context_get_allowed_apis (context), ==, ALL_APIS);

  sit_gl_context_set_allowed_apis (context, allowed);
  g_assert_cmpint (sit_gl_context_get_allowed_apis (context), ==, allowed);
  g_assert_cmpint (sit_gl_context_get_api (context), ==, 0);

  if (!sit_gl_context_realize (context, &error))
    {
      g_assert_cmpint (sit_gl_context_get_api (context), ==, 0);

      if (not_allowed && g_error_matches (error, SIT_GL_ERROR, SIT_GL_ERROR_NOT_AVAILABLE))
        {
          g_clear_error (&error);
          g_object_unref (context);
          return;
        }
      g_assert_no_error (error);
    }

  g_assert_no_error (error);

  g_assert_cmpint (sit_gl_context_get_allowed_apis (context), ==, allowed);

  api = sit_gl_context_get_api (context);
  g_assert_cmpint (api, !=, 0);
  g_assert_true (is_unique (api));
  g_assert_cmpint (api & allowed, ==, api);
  g_assert_cmpint (api & not_allowed, ==, 0);

  random_apis = g_test_rand_int_range (0, ALL_APIS + 1);
  sit_gl_context_set_allowed_apis (context, random_apis);
  g_assert_cmpint (sit_gl_context_get_allowed_apis (context), ==, random_apis);
  g_assert_cmpint (sit_gl_context_get_api (context), ==, api);

  g_object_unref (context);
}

static void
test_use_es (void)
{
  SitDisplay *display;
  SitGLContext *context;
  GError *error = NULL;
  SitGLAPI allowed_apis, api;
  SitGLContext *shared;

  display = sit_display_get_default ();
  if (!sit_display_prepare_gl (display, &error))
    {
      g_test_skip_printf ("no GL support: %s", error->message);
      g_clear_error (&error);
      return;
    }

  context = sit_display_create_gl_context (display, &error);
  g_assert_nonnull (context);
  g_assert_no_error (error);

  g_object_set (context, "allowed-apis", SIT_GL_API_GL | SIT_GL_API_GLES, NULL);

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  sit_gl_context_set_use_es (context, 1);
  g_assert_true (sit_gl_context_get_allowed_apis (context) == SIT_GL_API_GLES);
  sit_gl_context_set_use_es (context, 0);
  g_assert_true (sit_gl_context_get_allowed_apis (context) == SIT_GL_API_GL);
  sit_gl_context_set_use_es (context, -1);
  g_assert_true (sit_gl_context_get_allowed_apis (context) == (SIT_GL_API_GL | SIT_GL_API_GLES));
G_GNUC_END_IGNORE_DEPRECATIONS

  api = sit_gl_context_realize (context, &error);
  g_assert_no_error (error);
  g_assert_true (api != 0);

  g_object_get (context,
                "allowed-apis", &allowed_apis,
                "api", &api,
                "shared-context", &shared,
                NULL);

  g_assert_true (allowed_apis == (SIT_GL_API_GL | SIT_GL_API_GLES));
  g_assert_true (api == SIT_GL_API_GL || api == SIT_GL_API_GLES);
  g_assert_null (shared);

  g_object_unref (context);
}

static void
test_version (void)
{
  SitDisplay *display;
  SitGLContext *context;
  GError *error = NULL;
  int major, minor;

  display = sit_display_get_default ();
  if (!sit_display_prepare_gl (display, &error))
    {
      g_test_skip_printf ("no GL support: %s", error->message);
      g_clear_error (&error);
      return;
    }

  context = sit_display_create_gl_context (display, &error);
  g_assert_nonnull (context);
  g_assert_no_error (error);

  sit_gl_context_get_required_version (context, &major, &minor);
  g_assert_true (major == 0 && minor == 0);

  sit_gl_context_set_required_version (context, 4, 0);
  sit_gl_context_get_required_version (context, &major, &minor);
  g_assert_true (major == 4 && minor == 0);

  g_object_unref (context);
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_data_func ("/allowed-apis/none", GSIZE_TO_POINTER (0), test_allowed_backends);
  g_test_add_data_func ("/allowed-apis/gl", GSIZE_TO_POINTER (SIT_GL_API_GL), test_allowed_backends);
  g_test_add_data_func ("/allowed-apis/gles", GSIZE_TO_POINTER (SIT_GL_API_GLES), test_allowed_backends);
  g_test_add_data_func ("/allowed-apis/all", GSIZE_TO_POINTER (SIT_GL_API_GL | SIT_GL_API_GLES), test_allowed_backends);

  g_test_add_func ("/allowed-apis/use-es", test_use_es);
  g_test_add_func ("/allowed-apis/version", test_version);

  return g_test_run ();
}
