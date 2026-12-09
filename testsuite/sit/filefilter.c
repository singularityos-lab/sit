/* SitFileFilter tests
 *
 * Copyright (C) 2021, Red Hat, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include <locale.h>

#include <sit/sit.h>

static void
test_basic (void)
{
  SitFileFilter *filter;

  filter = sit_file_filter_new ();
  sit_file_filter_set_name (filter, "test");
  g_assert_cmpstr (sit_file_filter_get_name (filter), ==, "test");

  g_object_unref (filter);
}

static void
test_pattern (void)
{
  SitFileFilter *filter;
  char *attrs;
  GFileInfo *info;

  filter = sit_file_filter_new ();
  sit_file_filter_add_pattern (filter, "D*.st[xy]");
  attrs = g_strjoinv (",", (char **)sit_file_filter_get_attributes (filter));

  info = g_file_info_new ();

  g_file_info_set_display_name (info, "abracadabra");
  g_assert_false (sit_filter_match (SIT_FILTER (filter), info));

  g_file_info_set_display_name (info, "dro.stx");
  g_assert_false (sit_filter_match (SIT_FILTER (filter), info));

  g_file_info_set_display_name (info, "Dro.sty");
  g_assert_true (sit_filter_match (SIT_FILTER (filter), info));

  g_object_unref (info);
  g_free (attrs);
  g_object_unref (filter);
}

static void
test_suffix (void)
{
  SitFileFilter *filter;
  char *attrs;
  GFileInfo *info;

  filter = sit_file_filter_new ();
  sit_file_filter_add_suffix (filter, "txt");
  attrs = g_strjoinv (",", (char **)sit_file_filter_get_attributes (filter));

  info = g_file_info_new ();

  g_file_info_set_display_name (info, "abracadabra");
  g_assert_false (sit_filter_match (SIT_FILTER (filter), info));

  g_file_info_set_display_name (info, "dro.txt");
  g_assert_true (sit_filter_match (SIT_FILTER (filter), info));

  g_file_info_set_display_name (info, "dro.TXT");
  g_assert_true (sit_filter_match (SIT_FILTER (filter), info));

  g_object_unref (info);
  g_free (attrs);
  g_object_unref (filter);
}

static void
test_mime_type (void)
{
  SitFileFilter *filter;
  char *attrs, *content_type;
  GFileInfo *info;

  filter = sit_file_filter_new ();
  sit_file_filter_add_mime_type (filter, "image/png");
  attrs = g_strjoinv (",", (char **)sit_file_filter_get_attributes (filter));

  info = g_file_info_new ();

  g_file_info_set_display_name (info, "abracadabra");
  content_type = g_content_type_from_mime_type ("text/plain");
  g_file_info_set_content_type (info, content_type);
  g_free (content_type);
  g_assert_false (sit_filter_match (SIT_FILTER (filter), info));

  g_file_info_set_display_name (info, "dro.png");
  content_type = g_content_type_from_mime_type ("image/png");
  g_file_info_set_content_type (info, content_type);
  g_free (content_type);
  g_assert_true (sit_filter_match (SIT_FILTER (filter), info));

  g_file_info_set_display_name (info, "dro.PNG");
  content_type = g_content_type_from_mime_type ("image/png");
  g_file_info_set_content_type (info, content_type);
  g_free (content_type);
  g_assert_true (sit_filter_match (SIT_FILTER (filter), info));

  g_object_unref (info);
  g_free (attrs);
  g_object_unref (filter);
}

static void
test_image_formats (void)
{
  const char *accepted[] = { "image/png", "image/jpeg", "image/tiff", "image/webp",
                             "image/gif", "image/bmp", "image/vnd.microsoft.icon",
                             "image/x-xpixmap", "image/svg+xml" };
  const char *rejected[] = { "text/plain", "application/pdf", "image/x-portable-pixmap" };
  SitFileFilter *filter;
  char *content_type;
  GFileInfo *info;
  GVariant *variant;
  char *name;

  filter = sit_file_filter_new ();
  sit_file_filter_add_image_formats (filter);

  g_assert_true (g_strv_contains (sit_file_filter_get_attributes (filter),
                                  G_FILE_ATTRIBUTE_STANDARD_CONTENT_TYPE));

  info = g_file_info_new ();
  g_file_info_set_display_name (info, "picture");

  for (gsize i = 0; i < G_N_ELEMENTS (accepted); i++)
    {
      content_type = g_content_type_from_mime_type (accepted[i]);
      g_file_info_set_content_type (info, content_type);
      g_free (content_type);
      g_assert_true (sit_filter_match (SIT_FILTER (filter), info));
    }

  for (gsize i = 0; i < G_N_ELEMENTS (rejected); i++)
    {
      content_type = g_content_type_from_mime_type (rejected[i]);
      g_file_info_set_content_type (info, content_type);
      g_free (content_type);
      g_assert_false (sit_filter_match (SIT_FILTER (filter), info));
    }

  variant = sit_file_filter_to_gvariant (filter);
  g_variant_get_child (variant, 0, "s", &name);
  g_assert_cmpstr (name, ==, "Image");
  g_free (name);
  g_variant_unref (variant);

  g_object_unref (info);
  g_object_unref (filter);
}

static void
test_buildable (void)
{
  SitBuilder *builder;
  const char *buffer =
  "<interface>\n"
  "<object class=\"SitFileFilter\" id=\"filter\">\n"
  "<property name=\"name\">Audio Files</property>\n"
  "<mime-types>\n"
  "<mime-type>audio/*</mime-type>\n"
  "</mime-types>\n"
  "</object>\n"
  "</interface>";
  SitFileFilter *filter;
  GVariant *v1, *v2;
  char *s1, *s2;

  builder = sit_builder_new ();
  sit_builder_add_from_string (builder, buffer, strlen (buffer), NULL);
  filter = SIT_FILE_FILTER (sit_builder_get_object (builder, "filter"));

  v1 = sit_file_filter_to_gvariant (filter);
  s1 = g_content_type_from_mime_type ("audio/*");
  s2 = g_strdup_printf ("('Audio Files', [(1, '%s')])", s1);
  v2 = g_variant_parse (NULL, s2, NULL, NULL, NULL);
  g_free (s2);
  g_free (s1);

  s1 = g_variant_print (v1, FALSE);
  s2 = g_variant_print (v2, FALSE);

  g_assert_true (strcmp (s1, s2) == 0);

  g_free (s1);
  g_free (s2);

  g_variant_unref (v1);
  g_variant_unref (v2);

  g_object_unref (builder);
}

static void
test_builder (void)
{
  SitBuilder *builder;
  const char *buffer =
  "<interface>\n"
  "  <object class=\"SitFileFilter\" id=\"filter\">\n"
  "    <property name=\"name\">Audio Files</property>\n"
  "    <property name=\"mime-types\">audio/*</property>\n"
  "    <property name=\"suffixes\">blah</property>\n"
  "    <property name=\"patterns\">*.x\n*.y</property>\n"
  "  </object>\n"
  "</interface>";
  SitFileFilter *filter;
  GVariant *v1, *v2;
  char *s1, *s2;

  builder = sit_builder_new ();
  sit_builder_add_from_string (builder, buffer, strlen (buffer), NULL);
  filter = SIT_FILE_FILTER (sit_builder_get_object (builder, "filter"));

  v1 = sit_file_filter_to_gvariant (filter);
  s1 = g_content_type_from_mime_type ("audio/*");
  s2 = g_strdup_printf ("('Audio Files', [(0, '*.x'), (0, '*.y'), (1, '%s'), (0, '*.[bB][lL][aA][hH]')])", s1);
  v2 = g_variant_parse (NULL, s2, NULL, NULL, NULL);
  g_free (s2);
  g_free (s1);

  s1 = g_variant_print (v1, FALSE);
  s2 = g_variant_print (v2, FALSE);

  g_assert_cmpstr (s1, ==, s2);

  g_free (s1);
  g_free (s2);

  g_variant_unref (v1);
  g_variant_unref (v2);

  g_object_unref (builder);
}

/* Create a filter but don't set a name, then
 * turn it into a GVariant */
static void
test_variant_no_name (void)
{
  SitFileFilter *filter;
  GVariant *variant;

  filter = sit_file_filter_new ();
  variant = sit_file_filter_to_gvariant (filter);
  g_variant_unref (variant);
  g_object_unref (filter);

  filter = sit_file_filter_new ();
  sit_file_filter_add_mime_type (filter, "image/png");
  variant = sit_file_filter_to_gvariant (filter);
  g_variant_unref (variant);
  g_object_unref (filter);

  filter = sit_file_filter_new ();
  sit_file_filter_add_mime_type (filter, "image/png");
  sit_file_filter_add_mime_type (filter, "image/jpeg");
  variant = sit_file_filter_to_gvariant (filter);
  g_variant_unref (variant);
  g_object_unref (filter);

  filter = sit_file_filter_new ();
  sit_file_filter_add_mime_types (filter,
                                  (const char *[3]){"image/png", "image/jpeg", NULL});
  variant = sit_file_filter_to_gvariant (filter);
  g_variant_unref (variant);
  g_object_unref (filter);

  filter = sit_file_filter_new ();
  sit_file_filter_add_suffix (filter, "txt");
  variant = sit_file_filter_to_gvariant (filter);
  g_variant_unref (variant);
  g_object_unref (filter);

  filter = sit_file_filter_new ();
  sit_file_filter_add_suffix (filter, "txt");
  sit_file_filter_add_suffix (filter, "html");
  variant = sit_file_filter_to_gvariant (filter);
  g_variant_unref (variant);
  g_object_unref (filter);

  filter = sit_file_filter_new ();
  sit_file_filter_add_image_formats (filter);
  variant = sit_file_filter_to_gvariant (filter);
  g_variant_unref (variant);
  g_object_unref (filter);

  filter = sit_file_filter_new ();
  sit_file_filter_add_image_formats (filter);
  sit_file_filter_add_image_formats (filter);
  variant = sit_file_filter_to_gvariant (filter);
  g_variant_unref (variant);
  g_object_unref (filter);

  filter = sit_file_filter_new ();
  sit_file_filter_add_pattern (filter, "*.*");
  variant = sit_file_filter_to_gvariant (filter);
  g_variant_unref (variant);
  g_object_unref (filter);

  filter = sit_file_filter_new ();
  sit_file_filter_add_pattern (filter, "*.*");
  sit_file_filter_add_pattern (filter, ".*.*");
  variant = sit_file_filter_to_gvariant (filter);
  g_variant_unref (variant);
  g_object_unref (filter);

  filter = sit_file_filter_new ();
  variant = sit_file_filter_to_gvariant (filter);
  g_variant_unref (variant);
  g_object_unref (filter);

  filter = sit_file_filter_new ();
  sit_file_filter_add_mime_type (filter, "image/png");
  sit_file_filter_add_image_formats (filter);
  sit_file_filter_add_suffix (filter, "txt");
  sit_file_filter_add_pattern (filter, "*.*");
  variant = sit_file_filter_to_gvariant (filter);
  g_variant_unref (variant);
  g_object_unref (filter);

  filter = sit_file_filter_new ();
  sit_file_filter_add_image_formats (filter);
  sit_file_filter_add_suffix (filter, "txt");
  sit_file_filter_add_pattern (filter, "*.*");
  sit_file_filter_add_mime_type (filter, "image/png");
  variant = sit_file_filter_to_gvariant (filter);
  g_variant_unref (variant);
  g_object_unref (filter);

  filter = sit_file_filter_new ();
  sit_file_filter_add_suffix (filter, "txt");
  sit_file_filter_add_pattern (filter, "*.*");
  sit_file_filter_add_mime_type (filter, "image/png");
  sit_file_filter_add_image_formats (filter);
  variant = sit_file_filter_to_gvariant (filter);
  g_variant_unref (variant);
  g_object_unref (filter);
}

int
main (int argc, char *argv[])
{
  (g_test_init) (&argc, &argv, NULL);
  setlocale (LC_ALL, "C");

  g_test_add_func ("/filefilter/basic", test_basic);
  g_test_add_func ("/filefilter/pattern", test_pattern);
  g_test_add_func ("/filefilter/suffix", test_suffix);
  g_test_add_func ("/filefilter/mimetype", test_mime_type);
  g_test_add_func ("/filefilter/image-formats", test_image_formats);
  g_test_add_func ("/filefilter/buildable", test_buildable);
  g_test_add_func ("/filefilter/builder", test_builder);
  g_test_add_func ("/filefilter/variant-no-name", test_variant_no_name);

  return g_test_run ();
}
