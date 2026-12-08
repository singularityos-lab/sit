/* Cursors
 *
 * Demonstrates a useful set of available cursors. The cursors shown here are the
 * ones defined by CSS, which we assume to be available. The example shows creating
 * cursors by name or from an image, with or without a fallback.
 */

#include <sit/sit.h>

static SitWidget *window = NULL;

static void
on_destroy (gpointer data)
{
  window = NULL;
}

static GdkTexture *
cursor_callback (GdkCursor *cursor,
                 int        cursor_size,
                 double     scale,
                 int       *width,
                 int       *height,
                 int       *hotspot_x,
                 int       *hotspot_y,
                 gpointer   data)
{
  GskRenderer *renderer;
  SitSnapshot *snapshot;
  GskRenderNode *node;
  GdkTexture *texture;
  SitSvg *svg;
  int scaled_size;

  scaled_size = ceil (cursor_size * scale);

  svg = sit_svg_new_from_resource ("/cursors/images/gtk-logo.svg");

  snapshot = sit_snapshot_new ();
  gdk_paintable_snapshot (GDK_PAINTABLE (svg), snapshot, scaled_size, scaled_size);
  node = sit_snapshot_free_to_node (snapshot);
  g_object_unref (svg);

  if (!node)
    return NULL;

  renderer = gsk_cairo_renderer_new ();
  gsk_renderer_realize_for_display (renderer, gdk_display_get_default (), NULL);
  texture = gsk_renderer_render_texture (renderer, node,
                                         &GRAPHENE_RECT_INIT (0, 0, scaled_size, scaled_size));
  gsk_renderer_unrealize (renderer);

  g_object_unref (renderer);
  gsk_render_node_unref (node);

  *width = cursor_size;
  *height = cursor_size;
  *hotspot_x = 18 * cursor_size / 32.0;
  *hotspot_y = 2 * cursor_size / 32.0;

  return texture;
}

SitWidget *
do_cursors (SitWidget *do_widget)
{
  if (!window)
    {
      SitBuilder *builder;
      SitWidget *logo_callback;
      GdkCursor *cursor;
      SitCssProvider *provider;

      provider = sit_css_provider_new ();
      sit_css_provider_load_from_resource (provider, "/cursors/cursors.css");
      sit_style_context_add_provider_for_display (gdk_display_get_default (),
                                                  SIT_STYLE_PROVIDER (provider),
                                                  800);
      g_object_unref (provider);

      builder = sit_builder_new_from_resource ("/cursors/cursors.ui");
      window = SIT_WIDGET (sit_builder_get_object (builder, "window"));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      g_signal_connect (window, "destroy",
                        G_CALLBACK (on_destroy), NULL);
      logo_callback = SIT_WIDGET (sit_builder_get_object (builder, "logo_callback"));
      cursor = gdk_cursor_new_from_callback (cursor_callback, NULL, NULL, NULL);
      sit_widget_set_cursor (logo_callback, cursor);
      g_object_unref (cursor);
      g_object_unref (builder);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
