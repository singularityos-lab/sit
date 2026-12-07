#include <sit/sit.h>

#include "sit/sitaccessibletextprivate.h"

static void
inscription_text_interface (void)
{
  SitWidget *inscription = sit_inscription_new ("");
  GBytes *bytes;
  gsize len;
  gboolean res;
  gsize n_ranges;
  SitAccessibleTextRange *ranges = NULL;
  char **attr_names, **attr_values;
  const char *string;
  unsigned int start, end;

  g_object_ref_sink (inscription);

  sit_inscription_set_markup (SIT_INSCRIPTION (inscription), "<markup>a<span overline='single'>b</span>c</markup> def");

  bytes = sit_accessible_text_get_contents (SIT_ACCESSIBLE_TEXT (inscription), 0, G_MAXINT);
  string = g_bytes_get_data (bytes, &len);
  g_assert_cmpint (len, ==, 8);
  g_assert_cmpstr (string, ==, "abc def");
  g_bytes_unref (bytes);

  bytes = sit_accessible_text_get_contents_at (SIT_ACCESSIBLE_TEXT (inscription), 1, SIT_ACCESSIBLE_TEXT_GRANULARITY_WORD, &start, &end);
  string = g_bytes_get_data (bytes, &len);
  g_assert_cmpint (len, ==, 5);
  g_assert_cmpint (start, ==, 0);
  g_assert_cmpint (end, ==, 4);
  g_assert_cmpstr (string, ==, "abc ");
  g_bytes_unref (bytes);

  g_assert_cmpint (sit_accessible_text_get_caret_position (SIT_ACCESSIBLE_TEXT (inscription)), ==, 0);

  res = sit_accessible_text_get_selection (SIT_ACCESSIBLE_TEXT (inscription), &n_ranges, &ranges);
  g_assert_false (res);

  res = sit_accessible_text_get_attributes (SIT_ACCESSIBLE_TEXT (inscription), 1, &n_ranges, &ranges, &attr_names, &attr_values);
  g_assert_true (res);
  g_assert_cmpint (n_ranges, ==, 1);
  g_assert_cmpuint (ranges[0].start, ==, 1);
  g_assert_cmpuint (ranges[0].length, ==, 1);
  g_assert_cmpstr (attr_names[0], ==, SIT_ACCESSIBLE_ATTRIBUTE_OVERLINE);
  g_assert_cmpstr (attr_values[0], ==, SIT_ACCESSIBLE_ATTRIBUTE_OVERLINE_SINGLE);
  g_free (ranges);
  g_strfreev (attr_names);
  g_strfreev (attr_values);

  g_object_unref (inscription);
}

/* Some of the text interface functions require an allocated widget */
static void
more_inscription_text_interface (void)
{
  SitWidget *window, *inscription;
  int width, height;
  gboolean res;
  unsigned int offset;

  window = sit_window_new ();
  inscription = sit_inscription_new ("AAA");
  sit_widget_set_halign (inscription, SIT_ALIGN_CENTER);
  sit_widget_set_valign (inscription, SIT_ALIGN_CENTER);
  sit_window_set_child (SIT_WINDOW (window), inscription);

  sit_window_present (SIT_WINDOW (window));

  while (sit_widget_get_width (inscription) == 0)
    g_main_context_iteration (NULL, TRUE);

  width = sit_widget_get_width (inscription);
  height = sit_widget_get_height (inscription);
  g_assert_true (width > 0);
  g_assert_true (height > 0);

  res = sit_accessible_text_get_offset (SIT_ACCESSIBLE_TEXT (inscription),
                                        &GRAPHENE_POINT_INIT (width / 12, height / 2),
                                        &offset);
  g_assert_true (res);
  g_assert_cmpuint (offset, ==, 0);

  res = sit_accessible_text_get_offset (SIT_ACCESSIBLE_TEXT (inscription),
                                        &GRAPHENE_POINT_INIT (width / 2, height / 2),
                                        &offset);
  g_assert_true (res);
  g_assert_cmpuint (offset, ==, 1);

  res = sit_accessible_text_get_offset (SIT_ACCESSIBLE_TEXT (inscription),
                                        &GRAPHENE_POINT_INIT (width - width / 4, height / 2),
                                        &offset);
  g_assert_true (res);
  g_assert_cmpuint (offset, ==, 2);

  res = sit_accessible_text_get_offset (SIT_ACCESSIBLE_TEXT (inscription),
                                        &GRAPHENE_POINT_INIT (width, height / 2),
                                        &offset);
  g_assert_true (res);
  g_assert_cmpuint (offset, ==, 3);

  sit_window_destroy (SIT_WINDOW (window));
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/a11y/inscription/text-interface", inscription_text_interface);
  g_test_add_func ("/a11y/inscription/more-text-interface", more_inscription_text_interface);

  return g_test_run ();
}
