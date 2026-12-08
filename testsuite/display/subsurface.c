#include <sit/sit.h>
#include "sit/display/sitsurfaceprivate.h"
#include "sit/display/sitsubsurfaceprivate.h"
#include "sit/display/sitdisplaydebugprivate.h"

#ifdef SIT_WINDOWING_WAYLAND
#include "sit/display/wayland/sitwayland.h"
#endif

#define TEXTURE_RECT(t) \
  GRAPHENE_RECT_INIT (0, 0, \
                      sit_texture_get_width (t), \
                      sit_texture_get_height (t))

static void
test_subsurface_basics (void)
{
  SitSurface *surface;
  SitSubsurface *sub;
  SitTexture *texture;
  graphene_rect_t rect;
  char *path;

#ifdef SIT_WINDOWING_WAYLAND
  if (!SIT_IS_WAYLAND_DISPLAY (sit_display_get_default ()))
#endif
    {
      g_test_skip ("No subsurface support");
      return;
    }

  surface = sit_surface_new_toplevel (sit_display_get_default ());

  g_assert_true (surface->subsurfaces_below == NULL);
  g_assert_true (surface->subsurfaces_above == NULL);

  sub = sit_surface_create_subsurface (surface);

  g_assert_true (sit_subsurface_get_parent (sub) == surface);

  g_assert_null (sit_subsurface_get_texture (sub));
  g_assert_false (sit_subsurface_is_above_parent (sub));
  g_assert_true (sit_subsurface_get_transform (sub) == SIT_DIHEDRAL_NORMAL);

  path = g_test_build_filename (G_TEST_DIST, "image-data", "image.jpeg", NULL);
  texture = sit_texture_new_from_filename (path, NULL);
  g_assert_nonnull (texture);
  g_free (path);

  sit_subsurface_attach (sub, texture, &TEXTURE_RECT (texture), &GRAPHENE_RECT_INIT (0, 0, 10, 10), SIT_DIHEDRAL_90, &GRAPHENE_RECT_INIT (0, 0, 20, 20), TRUE, NULL);

  g_assert_true (sit_subsurface_get_texture (sub) == texture);
  g_assert_true (sit_subsurface_is_above_parent (sub));
  g_assert_true (sit_subsurface_get_transform (sub) == SIT_DIHEDRAL_90);
  sit_subsurface_get_source_rect (sub, &rect);
  g_assert_true (graphene_rect_equal (&rect, &TEXTURE_RECT (texture)));
  sit_subsurface_get_texture_rect (sub, &rect);
  g_assert_true (graphene_rect_equal (&rect, &GRAPHENE_RECT_INIT (0, 0, 10, 10)));
  sit_subsurface_get_background_rect (sub, &rect);
  g_assert_true (graphene_rect_equal (&rect, &GRAPHENE_RECT_INIT (0, 0, 20, 20)));

  g_object_unref (sub);
  g_object_unref (texture);
  sit_surface_destroy (surface);
}

static void
test_subsurface_stacking (void)
{
  SitSurface *surface;
  SitSubsurface *sub0, *sub1, *sub2;
  SitTexture *texture;
  char *path;

#ifdef SIT_WINDOWING_WAYLAND
  if (!SIT_IS_WAYLAND_DISPLAY (sit_display_get_default ()))
#endif
    {
      g_test_skip ("No subsurface support");
      return;
    }

  surface = sit_surface_new_toplevel (sit_display_get_default ());

  g_assert_true (surface->subsurfaces_below == NULL);
  g_assert_true (surface->subsurfaces_above == NULL);

  sub0 = sit_surface_create_subsurface (surface);
  sub1 = sit_surface_create_subsurface (surface);
  sub2 = sit_surface_create_subsurface (surface);

  g_assert_true (sit_surface_get_n_subsurfaces (surface) == 3);
  g_assert_true (sit_surface_get_subsurface (surface, 0) == sub0);
  g_assert_true (sit_surface_get_subsurface (surface, 1) == sub1);
  g_assert_true (sit_surface_get_subsurface (surface, 2) == sub2);

  path = g_test_build_filename (G_TEST_DIST, "image-data", "image.jpeg", NULL);
  texture = sit_texture_new_from_filename (path, NULL);
  g_assert_nonnull (texture);
  g_free (path);

  sit_subsurface_attach (sub0, texture, &TEXTURE_RECT (texture), &GRAPHENE_RECT_INIT (0, 0, 10, 10), SIT_DIHEDRAL_NORMAL, NULL, TRUE, NULL);
  sit_subsurface_attach (sub1, texture, &TEXTURE_RECT (texture), &GRAPHENE_RECT_INIT (0, 0, 10, 10), SIT_DIHEDRAL_NORMAL, NULL, TRUE, NULL);
  sit_subsurface_attach (sub2, texture, &TEXTURE_RECT (texture), &GRAPHENE_RECT_INIT (0, 0, 10, 10), SIT_DIHEDRAL_NORMAL, NULL, TRUE, NULL);

  g_assert_true (surface->subsurfaces_above == sub2);
  g_assert_true (sub2->sibling_below == NULL);
  g_assert_true (sub2->sibling_above == sub1);
  g_assert_true (sub2->above_parent);
  g_assert_true (sub1->sibling_below == sub2);
  g_assert_true (sub1->sibling_above == sub0);
  g_assert_true (sub1->above_parent);
  g_assert_true (sub0->sibling_below == sub1);
  g_assert_true (sub0->sibling_above == NULL);
  g_assert_true (sub0->above_parent);

  sit_subsurface_detach (sub1);

  g_assert_true (surface->subsurfaces_above == sub2);
  g_assert_true (sub2->sibling_below == NULL);
  g_assert_true (sub2->sibling_above == sub0);
  g_assert_true (sub2->above_parent);
  g_assert_true (sub0->sibling_below == sub2);
  g_assert_true (sub0->sibling_above == NULL);
  g_assert_true (sub0->above_parent);

  sit_subsurface_attach (sub2, texture, &TEXTURE_RECT (texture), &GRAPHENE_RECT_INIT (0, 0, 10, 10), SIT_DIHEDRAL_NORMAL, NULL, FALSE, NULL);

  g_assert_true (surface->subsurfaces_above == sub0);
  g_assert_true (sub0->sibling_below == NULL);
  g_assert_true (sub0->sibling_above == NULL);
  g_assert_true (sub0->above_parent);

  g_assert_true (surface->subsurfaces_below == sub2);
  g_assert_true (sub2->sibling_below == NULL);
  g_assert_true (sub2->sibling_above == NULL);
  g_assert_false (sub2->above_parent);

  sit_subsurface_attach (sub1, texture, &TEXTURE_RECT (texture), &GRAPHENE_RECT_INIT (0, 0, 10, 10), SIT_DIHEDRAL_NORMAL, NULL, TRUE, sub2);

  g_assert_true (surface->subsurfaces_below == sub1);
  g_assert_true (sub1->sibling_above == NULL);
  g_assert_true (sub1->sibling_below == sub2);
  g_assert_false (sub1->above_parent);
  g_assert_true (sub2->sibling_above == sub1);
  g_assert_true (sub2->sibling_below == NULL);
  g_assert_false (sub2->above_parent);

  g_object_unref (sub0);
  g_object_unref (sub1);
  g_object_unref (sub2);

  g_object_unref (texture);

  sit_surface_destroy (surface);
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  sit_display_set_debug_flags (sit_display_get_default (), SIT_DISPLAY_DEBUG_FORCE_OFFLOAD);

  g_test_add_func ("/subsurface/basics", test_subsurface_basics);
  g_test_add_func ("/subsurface/stacking", test_subsurface_stacking);

  return g_test_run ();
}
