#include <sit/sit.h>
#include <cairo-gobject.h>

static void
test_cursor_named (void)
{
  SitCursor *cursor;

  cursor = sit_cursor_new_from_name ("default", NULL);

  g_assert_cmpstr (sit_cursor_get_name (cursor), ==, "default");
  g_assert_null (sit_cursor_get_fallback (cursor));
  g_assert_cmpint (sit_cursor_get_hotspot_x (cursor), ==, 0);
  g_assert_cmpint (sit_cursor_get_hotspot_y (cursor), ==, 0);
  g_assert_null (sit_cursor_get_texture (cursor));

  g_object_unref (cursor);
}

static void
test_cursor_texture (void)
{
  GBytes *bytes;
  SitTexture *texture;
  SitCursor *cursor;

  bytes = g_bytes_new_take (g_malloc (32 * 32 * 4), 32 * 32 * 4);
  texture = sit_memory_texture_new (32, 32, SIT_MEMORY_DEFAULT, bytes, 32 * 4);

  cursor = sit_cursor_new_from_texture (texture, 1, 2, NULL);

  g_assert_null (sit_cursor_get_name (cursor));
  g_assert_null (sit_cursor_get_fallback (cursor));
  g_assert_cmpint (sit_cursor_get_hotspot_x (cursor), ==, 1);
  g_assert_cmpint (sit_cursor_get_hotspot_y (cursor), ==, 2);
  g_assert_true (sit_cursor_get_texture (cursor) == texture);

  g_object_unref (cursor);
  g_object_unref (texture);
  g_bytes_unref (bytes);
}

static void
test_cursor_fallback (void)
{
  SitCursor *fallback;
  SitCursor *cursor;

  fallback = sit_cursor_new_from_name ("default", NULL);
  cursor = sit_cursor_new_from_name ("text", fallback);

  g_assert_true (sit_cursor_get_fallback (cursor) == fallback);

  g_object_unref (cursor);
  g_object_unref (fallback);
}

int
main (int argc, char *argv[])
{
  (g_test_init) (&argc, &argv, NULL);

  sit_init ();

  g_test_add_func ("/cursor/named", test_cursor_named);
  g_test_add_func ("/cursor/texture", test_cursor_texture);
  g_test_add_func ("/cursor/fallback", test_cursor_fallback);

  return g_test_run ();
}
