#include <stdlib.h>
#include <sit/sit.h>

static void
test_popup_layout_basic (void)
{
  SitPopupLayout *layout;
  SitPopupLayout *layout2;
  SitRectangle anchor = { 0, 0, 20, 20 };
  const SitRectangle *rect;
  int dx, dy;
  int l, r, t, b;

  layout = sit_popup_layout_new (&anchor, SIT_GRAVITY_SOUTH, SIT_GRAVITY_NORTH);

  rect = sit_popup_layout_get_anchor_rect (layout);
  g_assert_true (sit_rectangle_equal (&anchor, rect));

  layout2 = sit_popup_layout_copy (layout);

  sit_popup_layout_ref (layout2);
  g_assert_true (sit_popup_layout_equal (layout, layout2));
  sit_popup_layout_unref (layout2);

  sit_popup_layout_set_offset (layout, 10, 10);
  g_assert_false (sit_popup_layout_equal (layout, layout2));
  sit_popup_layout_get_offset (layout, &dx, &dy);
  g_assert_true (dx == 10 && dy == 10);

  sit_popup_layout_set_shadow_width (layout, 1, 2, 3, 4);
  sit_popup_layout_get_shadow_width (layout, &l, &r, &t, &b);
  g_assert_true (l == 1 && r == 2 && t == 3 && b == 4);

  anchor.x = 1;
  anchor.y = 2;
  sit_popup_layout_set_anchor_rect (layout, &anchor);
  rect = sit_popup_layout_get_anchor_rect (layout);
  g_assert_true (sit_rectangle_equal (&anchor, rect));

  sit_popup_layout_set_rect_anchor (layout, SIT_GRAVITY_NORTH_WEST);
  g_assert_true (sit_popup_layout_get_rect_anchor (layout) == SIT_GRAVITY_NORTH_WEST);

  sit_popup_layout_set_surface_anchor (layout, SIT_GRAVITY_SOUTH_EAST);
  g_assert_true (sit_popup_layout_get_surface_anchor (layout) == SIT_GRAVITY_SOUTH_EAST);

  sit_popup_layout_set_anchor_hints (layout, SIT_ANCHOR_FLIP_X | SIT_ANCHOR_RESIZE_Y);
  g_assert_true (sit_popup_layout_get_anchor_hints (layout) == (SIT_ANCHOR_FLIP_X | SIT_ANCHOR_RESIZE_Y));

  sit_popup_layout_unref (layout2);
  sit_popup_layout_unref (layout);
}

int
main (int argc, char *argv[])
{
  (g_test_init) (&argc, &argv, NULL);

  sit_init ();

  g_test_add_func ("/popuplayout/basic", test_popup_layout_basic);

  return g_test_run ();
}
