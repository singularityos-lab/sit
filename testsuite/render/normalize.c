#include <sit/sit.h>
#include "sit/render/sitrectprivate.h"
#include "../reftests/reftest-compare.h"

static void
test_normalize (SitRenderNode *node1,
                SitRenderNode *node2)
{
  SitRenderer *renderer = sit_cairo_renderer_new ();
  graphene_rect_t bounds1, bounds2;
  SitTexture *texture1, *texture2, *diff;
  GError *error = NULL;

  sit_renderer_realize_for_display (renderer, sit_display_get_default (), &error);
  g_assert_no_error (error);

  sit_render_node_get_bounds (node1, &bounds1);
  sit_render_node_get_bounds (node2, &bounds2);

  texture1 = sit_renderer_render_texture (renderer, node1, &bounds1);
  texture2 = sit_renderer_render_texture (renderer, node2, &bounds2);

  diff = reftest_compare_textures (texture1, texture2);
  g_assert_null (diff);

  g_object_unref (texture1);
  g_object_unref (texture2);
  sit_renderer_unrealize (renderer);
  g_object_unref (renderer);
}

static void
test_normalize_color (void)
{
  SitRenderNode *node1, *node2;
  SitRGBA red = { 1, 0, 0, 1 };

  node1 = sit_color_node_new (&red, &GRAPHENE_RECT_INIT (0, 0, 100, 100));
  node2 = sit_color_node_new (&red, &GRAPHENE_RECT_INIT (0, 100, 100, -100));

  test_normalize (node1, node2);

  sit_render_node_unref (node1);
  sit_render_node_unref (node2);
}

static void
test_normalize_linear_gradient (void)
{
  SitRenderNode *node1, *node2;
  SitColorStop stops[] = {
    { 0, { 1, 0, 0, 1 } },
    { 1, { 0, 0, 1, 1 } },
  };

  node1 = sit_linear_gradient_node_new (&GRAPHENE_RECT_INIT (0, 0, 100, 100),
                                        &GRAPHENE_POINT_INIT (0, 0),
                                        &GRAPHENE_POINT_INIT (100, 100),
                                        stops,
                                        G_N_ELEMENTS (stops));
  node2 = sit_linear_gradient_node_new (&GRAPHENE_RECT_INIT (0, 100, 100, -100),
                                        &GRAPHENE_POINT_INIT (0, 0),
                                        &GRAPHENE_POINT_INIT (100, 100),
                                        stops,
                                        G_N_ELEMENTS (stops));

  test_normalize (node1, node2);

  sit_render_node_unref (node1);
  sit_render_node_unref (node2);
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv);

  g_test_add_func ("/node/normalize/color", test_normalize_color);
  g_test_add_func ("/node/normalize/linear-gradient", test_normalize_linear_gradient);

  return g_test_run ();
}
