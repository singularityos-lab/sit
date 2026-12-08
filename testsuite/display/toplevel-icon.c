#include <sit/sit.h>

#ifdef SIT_WINDOWING_WAYLAND
#include <sit/display/wayland/sitwayland.h>
#endif

static void
test_toplevel_icon (gconstpointer data)
{
  SitDisplay *display = sit_display_get_default ();
  SitWidget *window;
  SitSurface *surface;
  GBytes *bytes;
  SitTexture *texture;
  GList icons;
  guint32 pixels[32 * 32];
  guint replacements = GPOINTER_TO_UINT (data);

#ifdef SIT_WINDOWING_WAYLAND
  if (!SIT_IS_WAYLAND_DISPLAY (display) ||
      !sit_wayland_display_query_registry (display, "xdg_toplevel_icon_manager_v1"))
#endif
    {
      g_test_skip ("No Wayland toplevel icon support");
      return;
    }

  window = sit_window_new ();
  sit_window_set_child (SIT_WINDOW (window), sit_label_new ("Toplevel icon"));
  sit_window_set_default_size (SIT_WINDOW (window), 200, 100);
  sit_window_present (SIT_WINDOW (window));
  sit_display_sync (display);
  surface = sit_native_get_surface (SIT_NATIVE (window));
  g_assert_true (SIT_IS_TOPLEVEL (surface));

  for (guint i = 0; i < G_N_ELEMENTS (pixels); i++)
    pixels[i] = 0xff336699;
  bytes = g_bytes_new (pixels, sizeof pixels);
  texture = sit_memory_texture_new (32, 32, SIT_MEMORY_DEFAULT, bytes, 32 * 4);
  g_bytes_unref (bytes);
  icons = (GList) { .data = texture };

  for (guint i = 0; i < replacements; i++)
    {
      sit_toplevel_set_icon_list (SIT_TOPLEVEL (surface), &icons);
      sit_display_sync (display);
      while (g_main_context_pending (NULL))
        g_main_context_iteration (NULL, FALSE);
    }

  if (replacements > 1)
    {
      sit_toplevel_set_icon_list (SIT_TOPLEVEL (surface), NULL);
      sit_display_sync (display);
    }
  sit_window_destroy (SIT_WINDOW (window));
  g_object_unref (texture);
  sit_display_sync (display);
  while (g_main_context_pending (NULL))
    g_main_context_iteration (NULL, FALSE);
}

int
main (int argc, char **argv)
{
  sit_test_init (&argc, &argv);
  g_test_add_data_func ("/toplevel-icon/destroy", GUINT_TO_POINTER (1), test_toplevel_icon);
  g_test_add_data_func ("/toplevel-icon/replace", GUINT_TO_POINTER (8), test_toplevel_icon);
  return g_test_run ();
}
