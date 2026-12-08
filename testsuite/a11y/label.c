#include <sit/sit.h>

#include "sit/sitaccessibletextprivate.h"

static void
label_role (void)
{
  SitWidget *label = sit_label_new ("a");

  g_object_ref_sink (label);

  sit_test_accessible_assert_role (SIT_ACCESSIBLE (label), SIT_ACCESSIBLE_ROLE_LABEL);

  g_object_unref (label);
}

static void
label_relations (void)
{
  SitWidget *label = sit_label_new ("a");
  SitWidget *label2 = sit_label_new ("b");
  SitWidget *entry = sit_entry_new ();

  g_object_ref_sink (label);
  g_object_ref_sink (label2);
  g_object_ref_sink (entry);

  sit_test_accessible_assert_relation (SIT_ACCESSIBLE (entry), SIT_ACCESSIBLE_RELATION_LABELLED_BY, NULL);

  sit_widget_add_mnemonic_label (entry, label);

  sit_test_accessible_assert_relation (SIT_ACCESSIBLE (entry), SIT_ACCESSIBLE_RELATION_LABELLED_BY, label, NULL);

  sit_widget_add_mnemonic_label (entry, label2);

  sit_test_accessible_assert_relation (SIT_ACCESSIBLE (entry), SIT_ACCESSIBLE_RELATION_LABELLED_BY, label, label2, NULL);

  g_object_unref (entry);
  g_object_unref (label);
  g_object_unref (label2);
}

static void
label_properties (void)
{
  SitWidget *label = sit_label_new ("a");

  g_object_ref_sink (label);

  sit_label_set_selectable (SIT_LABEL (label), TRUE);

  sit_test_accessible_assert_property (SIT_ACCESSIBLE (label), SIT_ACCESSIBLE_PROPERTY_HAS_POPUP, TRUE);

  sit_label_set_selectable (SIT_LABEL (label), FALSE);

  g_assert_false (sit_test_accessible_has_property (SIT_ACCESSIBLE (label), SIT_ACCESSIBLE_PROPERTY_HAS_POPUP));

  g_object_unref (label);
}

static void
label_text_interface (void)
{
  SitWidget *label = sit_label_new ("");
  GBytes *bytes;
  gsize len;
  gboolean res;
  gsize n_ranges;
  SitAccessibleTextRange *ranges = NULL;
  char **attr_names, **attr_values;
  const char *string;
  unsigned int start, end;

  g_object_ref_sink (label);

  sit_label_set_markup (SIT_LABEL (label), "<markup>a<span underline='single'>b</span>c def</markup>");
  sit_label_set_selectable (SIT_LABEL (label), TRUE);
  sit_label_select_region (SIT_LABEL (label), 1, 2);

  bytes = sit_accessible_text_get_contents (SIT_ACCESSIBLE_TEXT (label), 0, G_MAXINT);
  string = g_bytes_get_data (bytes, &len);
  g_assert_cmpint (len, ==, 8);
  g_assert_cmpstr (string, ==, "abc def");
  g_bytes_unref (bytes);

  bytes = sit_accessible_text_get_contents_at (SIT_ACCESSIBLE_TEXT (label), 1, SIT_ACCESSIBLE_TEXT_GRANULARITY_WORD, &start, &end);
  string = g_bytes_get_data (bytes, &len);
  g_assert_cmpint (len, ==, 5);
  g_assert_cmpint (start, ==, 0);
  g_assert_cmpint (end, ==, 4);
  g_assert_cmpstr (string, ==, "abc ");
  g_bytes_unref (bytes);

  g_assert_cmpint (sit_accessible_text_get_caret_position (SIT_ACCESSIBLE_TEXT (label)), ==, 2);

  res = sit_accessible_text_get_selection (SIT_ACCESSIBLE_TEXT (label), &n_ranges, &ranges);
  g_assert_true (res);
  g_assert_cmpint (n_ranges, ==, 1);
  g_assert_cmpuint (ranges[0].start, ==, 1);
  g_assert_cmpuint (ranges[0].length, ==, 1);
  g_free (ranges);

  // Waiting for the attribute api to be fixed
  res = sit_accessible_text_get_attributes (SIT_ACCESSIBLE_TEXT (label), 1, &n_ranges, &ranges, &attr_names, &attr_values);
  for (int i = 0; i < n_ranges; i++)
    g_print ("%s = %s\n", attr_names[i], attr_values[i]);
  g_assert_true (res);
  g_assert_cmpint (n_ranges, ==, 1);
  g_assert_cmpuint (ranges[0].start, ==, 1);
  g_assert_cmpuint (ranges[0].length, ==, 1);
  g_assert_cmpstr (attr_names[0], ==, SIT_ACCESSIBLE_ATTRIBUTE_UNDERLINE);
  g_assert_cmpstr (attr_values[0], ==, SIT_ACCESSIBLE_ATTRIBUTE_UNDERLINE_SINGLE);
  g_free (ranges);
  g_strfreev (attr_names);
  g_strfreev (attr_values);

  g_object_unref (label);
}

/* Some of the text interface functions require an allocated widget */
static void
more_label_text_interface (void)
{
  SitWidget *window, *label;
  int width, height;
  gboolean res;
  unsigned int offset;

  window = sit_window_new ();
  label = sit_label_new ("AAA");
  sit_widget_set_halign (label, SIT_ALIGN_CENTER);
  sit_widget_set_valign (label, SIT_ALIGN_CENTER);
  sit_window_set_child (SIT_WINDOW (window), label);

  sit_window_present (SIT_WINDOW (window));

  while (sit_widget_get_width (label) == 0)
    g_main_context_iteration (NULL, TRUE);

  width = sit_widget_get_width (label);
  height = sit_widget_get_height (label);
  g_assert_true (width > 0);
  g_assert_true (height > 0);

  res = sit_accessible_text_get_offset (SIT_ACCESSIBLE_TEXT (label),
                                        &GRAPHENE_POINT_INIT (0, height / 2),
                                        &offset);
  g_assert_true (res);
  g_assert_cmpuint (offset, ==, 0);

  res = sit_accessible_text_get_offset (SIT_ACCESSIBLE_TEXT (label),
                                        &GRAPHENE_POINT_INIT (width / 2 - 1, height / 2),
                                        &offset);
  g_assert_true (res);
  g_assert_cmpuint (offset, ==, 1);

  res = sit_accessible_text_get_offset (SIT_ACCESSIBLE_TEXT (label),
                                        &GRAPHENE_POINT_INIT (width - width / 4, height / 2),
                                        &offset);
  g_assert_true (res);
  g_assert_cmpuint (offset, ==, 2);

  res = sit_accessible_text_get_offset (SIT_ACCESSIBLE_TEXT (label),
                                        &GRAPHENE_POINT_INIT (width - width / 12, height / 2),
                                        &offset);
  g_assert_true (res);
  g_assert_cmpuint (offset, ==, 3);

  sit_window_destroy (SIT_WINDOW (window));
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/a11y/label/role", label_role);
  g_test_add_func ("/a11y/label/relations", label_relations);
  g_test_add_func ("/a11y/label/properties", label_properties);
  g_test_add_func ("/a11y/label/text-interface", label_text_interface);
  g_test_add_func ("/a11y/label/more-text-interface", more_label_text_interface);

  return g_test_run ();
}
