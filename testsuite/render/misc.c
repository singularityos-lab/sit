#include <sit/sit.h>
#include "sit/render/sitcontainernodeprivate.h"
#include "sit/render/sitbordernodeprivate.h"
#include "sit/render/sitgradientprivate.h"
#include "sit/render/sitradialgradientnodeprivate.h"

#include <gobject/gvaluecollector.h>

static void
test_rendernode_gvalue (void)
{
  GValue value = G_VALUE_INIT;
  GValue value2 = G_VALUE_INIT;
  SitRenderNode *node, *node2;

  g_assert_false (SIT_VALUE_HOLDS_RENDER_NODE (&value));
  g_value_init (&value, SIT_TYPE_RENDER_NODE);
  g_assert_true (SIT_VALUE_HOLDS_RENDER_NODE (&value));

  node = sit_value_get_render_node (&value);
  g_assert_null (node);

  node = sit_color_node_new (&(SitRGBA){0,1,1,1}, &GRAPHENE_RECT_INIT (0, 0, 50, 50));
  sit_value_set_render_node (&value, node);

  node2 = sit_value_dup_render_node (&value);
  g_assert_true (node == node2);

  g_value_reset (&value);
  sit_value_take_render_node (&value, node);

  g_value_init (&value2, SIT_TYPE_RENDER_NODE);
  g_value_copy (&value, &value2);
  g_assert_true (sit_value_get_render_node (&value2) == node);

  sit_value_set_render_node (&value, NULL);
  sit_value_take_render_node (&value2, NULL);

  g_value_unset (&value);
  g_value_unset (&value2);
}

static void
test_collect_varargs (SitRenderNode *node, ...)
{
  va_list ap;
  char *err = NULL;
  GValue value = G_VALUE_INIT;

  g_value_init (&value, SIT_TYPE_RENDER_NODE);

  va_start (ap, node);
  G_VALUE_COLLECT (&value, ap, 0, &err);
  va_end (ap);

  g_assert_true (sit_value_get_render_node (&value) == node);

  g_value_unset (&value);
}

static void
test_rendernode_varargs (void)
{
  SitRenderNode *node;

  node = sit_color_node_new (&(SitRGBA){0,1,1,1}, &GRAPHENE_RECT_INIT (0, 0, 50, 50));

  test_collect_varargs (node, node, NULL);

  sit_render_node_unref (node);
}

static void
test_bordernode_uniform (void)
{
  SitRenderNode *node;
  SitRoundedRect rect;
  SitRGBA colors[4] = {
    { 0, 0, 0, 1 },
    { 0, 0, 0, 1 },
    { 0, 0, 0, 1 },
    { 0, 0, 0, 1 },
  };

  sit_rounded_rect_init (&rect,
                         &GRAPHENE_RECT_INIT (0, 0, 50, 50),
                         &GRAPHENE_SIZE_INIT (10, 10),
                         &GRAPHENE_SIZE_INIT (10, 10),
                         &GRAPHENE_SIZE_INIT (10, 10),
                         &GRAPHENE_SIZE_INIT (10, 10));

  node = sit_border_node_new (&rect, (const float[]){ 1, 1, 1, 1}, colors);

  g_assert_true (sit_border_node_get_uniform (node));
  g_assert_true (sit_border_node_get_uniform_color (node));

  sit_render_node_unref (node);

  node = sit_border_node_new (&rect, (const float[]){ 1, 2, 3, 4}, colors);

  g_assert_false (sit_border_node_get_uniform (node));
  g_assert_true (sit_border_node_get_uniform_color (node));

  sit_render_node_unref (node);
}

#define DEG_TO_RAD(x)          ((x) * (G_PI / 180.f))

static void
test_conic_gradient_angle (void)
{
  SitRenderNode *node;
  SitColorStop stops[] = {
    { 0.f, (SitRGBA) { 0, 0, 0, 1} },
    { 1.f, (SitRGBA) { 1, 0, 1, 1} },
  };

  node = sit_conic_gradient_node_new (&GRAPHENE_RECT_INIT (0, 0, 50, 50),
                                      &GRAPHENE_POINT_INIT (10, 20),
                                      33.f,
                                      stops,
                                      G_N_ELEMENTS (stops));

  g_assert_cmpfloat_with_epsilon (sit_conic_gradient_node_get_angle (node), DEG_TO_RAD (90.f - 33.f), 0.001);

  sit_render_node_unref (node);
}

static void
test_container_disjoint (void)
{
  SitRenderNode *node, *nodes[2];

  nodes[0] = sit_color_node_new (&(SitRGBA){0,1,1,1}, &GRAPHENE_RECT_INIT (0, 0, 50, 50));
  nodes[1] = sit_color_node_new (&(SitRGBA){0,1,1,1}, &GRAPHENE_RECT_INIT (50, 0, 50, 50));
  node = sit_container_node_new (nodes, 2);

  g_assert_true (sit_container_node_is_disjoint (node));

  sit_render_node_unref (node);
  sit_render_node_unref (nodes[0]);
  sit_render_node_unref (nodes[1]);

  nodes[0] = sit_color_node_new (&(SitRGBA){0,1,1,1}, &GRAPHENE_RECT_INIT (0, 0, 50, 50));
  nodes[1] = sit_color_node_new (&(SitRGBA){0,1,1,1}, &GRAPHENE_RECT_INIT (25, 0, 50, 50));
  node = sit_container_node_new (nodes, 2);

  g_assert_false (sit_container_node_is_disjoint (node));

  sit_render_node_unref (node);
  sit_render_node_unref (nodes[0]);
  sit_render_node_unref (nodes[1]);
}

static void
test_renderer (SitRenderer *renderer)
{
  SitDisplay *display;
  gboolean realized;
  SitSurface *surface;
  GError *error = NULL;

  g_assert_true (SIT_IS_RENDERER (renderer));

  display = sit_display_open (NULL);

  g_object_get (renderer,
                "realized", &realized,
                "surface", &surface,
                NULL);

  g_assert_false (realized);
  g_assert_null (surface);

  g_assert_null (sit_renderer_get_surface (renderer));

  surface = sit_surface_new_toplevel (display ? display : sit_display_get_default ());

  if (!sit_renderer_realize (renderer, surface, &error))
    {
      g_test_skip_printf ("%s not available: %s", G_OBJECT_TYPE_NAME (renderer), error->message);
    }
  else
    {
      g_assert_no_error (error);

      g_assert_true (sit_renderer_is_realized (renderer));
      g_assert_true (sit_renderer_get_surface (renderer) == surface);

      sit_renderer_unrealize (renderer);
    }

  g_assert_false (sit_renderer_is_realized (renderer));
  g_assert_null (sit_renderer_get_surface (renderer));

  sit_surface_destroy (surface);

  if (display)
    sit_display_close (display);

}

static void
test_cairo_renderer (void)
{
  SitRenderer *renderer;

  renderer = sit_cairo_renderer_new ();
  test_renderer (renderer);
  g_clear_object (&renderer);
}

static void
test_gl_renderer (void)
{
#ifdef SIT_RENDERING_GL
  SitRenderer *renderer;

  renderer = sit_gl_renderer_new ();
  test_renderer (renderer);
  g_clear_object (&renderer);
#else
  g_test_skip ("no GL support");
#endif
}

static void
test_vulkan_renderer (void)
{
#ifdef SIT_RENDERING_VULKAN
  SitRenderer *renderer;

  renderer = sit_vulkan_renderer_new ();
  test_renderer (renderer);
  g_clear_object (&renderer);
#else
  g_test_skip ("no Vulkan support");
#endif
}

static void
test_gradient_opaque (void)
{
  SitGradient *gradient;

  gradient = sit_gradient_new ();

  g_assert_false (sit_gradient_is_opaque (gradient));

  sit_gradient_add_stop (gradient, 0, 0.5, &SIT_COLOR_SRGB (0,0,0,1));

  g_assert_true (sit_gradient_is_opaque (gradient));
  g_assert_nonnull (sit_gradient_check_single_color (gradient));

  sit_gradient_add_stop (gradient, 0.5, 0.5, &SIT_COLOR_SRGB (1,0,1,1));

  g_assert_true (sit_gradient_is_opaque (gradient));
  g_assert_null (sit_gradient_check_single_color (gradient));

  sit_gradient_set_repeat (gradient, SIT_REPEAT_REPEAT);

  g_assert_true (sit_gradient_is_opaque (gradient));

  sit_gradient_set_repeat (gradient, SIT_REPEAT_NONE);

  g_assert_false (sit_gradient_is_opaque (gradient));

  sit_gradient_free (gradient);
}

static void
test_radial_gradient_opaque (void)
{
  SitRenderNode *node;
  SitGradient *gradient;
  SitColorStop stops[] = {
    { 0.f, (SitRGBA) { 0, 0, 0, 1} },
    { 1.f, (SitRGBA) { 1, 0, 1, 1} },
  };
  graphene_rect_t rect;

  gradient = sit_gradient_new ();
  sit_gradient_add_color_stops (gradient, stops, G_N_ELEMENTS (stops));

  node = sit_radial_gradient_node_new2 (&GRAPHENE_RECT_INIT (0, 0, 50, 50),
                                        &GRAPHENE_POINT_INIT (25, 25),
                                        10,
                                        &GRAPHENE_POINT_INIT (25, 25),
                                        5,
                                        1,
                                        gradient);

  g_assert_true (sit_render_node_get_opaque_rect (node, &rect));
  sit_render_node_unref (node);

  node = sit_radial_gradient_node_new2 (&GRAPHENE_RECT_INIT (0, 0, 50, 50),
                                        &GRAPHENE_POINT_INIT (25, 25),
                                        10,
                                        &GRAPHENE_POINT_INIT (35, 25),
                                        5,
                                        1,
                                        gradient);

  g_assert_false (sit_render_node_get_opaque_rect (node, &rect));
  sit_render_node_unref (node);

  sit_gradient_set_repeat (gradient, SIT_REPEAT_NONE);

  node = sit_radial_gradient_node_new2 (&GRAPHENE_RECT_INIT (0, 0, 50, 50),
                                        &GRAPHENE_POINT_INIT (25, 25),
                                        10,
                                        &GRAPHENE_POINT_INIT (25, 25),
                                        5,
                                        1,
                                        gradient);

  g_assert_false (sit_render_node_get_opaque_rect (node, &rect));
  sit_render_node_unref (node);

  sit_gradient_free (gradient);
}

int
main (int argc, char *argv[])
{
  (g_test_init) (&argc, &argv, NULL);
  sit_init ();

  g_test_add_func ("/rendernode/gvalue", test_rendernode_gvalue);
  g_test_add_func ("/rendernode/varargs", test_rendernode_varargs);
  g_test_add_func ("/rendernode/border/uniform", test_bordernode_uniform);
  g_test_add_func ("/rendernode/conic-gradient/angle", test_conic_gradient_angle);
  g_test_add_func ("/rendernode/container/disjoint", test_container_disjoint);
  g_test_add_func ("/renderer/cairo", test_cairo_renderer);
  g_test_add_func ("/renderer/gl", test_gl_renderer);
  g_test_add_func ("/renderer/vulkan", test_vulkan_renderer);
  g_test_add_func ("/gradient/opaque", test_gradient_opaque);
  g_test_add_func ("/rendernode/radial-gradient/opaque", test_radial_gradient_opaque);

  return g_test_run ();
}
