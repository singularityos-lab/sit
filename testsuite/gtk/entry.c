/* GTK - The GIMP Toolkit
 * Copyright (C) 2011 Red Hat, Inc.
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

#include <sit/sit.h>

static int serial = 0;

typedef struct {
  int serial;
  int count;
  int start;
  int end;
  char *text;
  char *new_text;
  int position;
  int length;
} EntryData;

static void
notify (SitEditable *editable, GParamSpec *pspec, EntryData *data)
{
  data->serial = serial++;
  data->count++;
  data->text = sit_editable_get_chars (editable, 0, -1);
  sit_editable_get_selection_bounds (editable, &data->start, &data->end);

#if 0
  g_print ("notify::%s\n", pspec->name);
  g_print ("\ttext: %s\n", data->text);
  g_print ("\tstart: %d\n", data->start);
  g_print ("\tend: %d\n", data->end);
#endif
}

static void
insert_text (SitEditable *editable,
             const char *new_text,
             int          new_text_length,
             int         *position,
             EntryData   *data)
{
  data->serial = serial++;
  data->count++;
  data->text = sit_editable_get_chars (editable, 0, -1);
  sit_editable_get_selection_bounds (editable, &data->start, &data->end);
  data->new_text = g_strdup (new_text);
  data->position = *position;
  data->length = new_text_length;

#if 0
  g_print ("insert-text \"%s\", %d\n", new_text, *position);
  g_print ("\ttext: %s\n", data->text);
  g_print ("\tstart: %d\n", data->start);
  g_print ("\tend: %d\n", data->end);
#endif
}

static void
delete_text (SitEditable *editable,
             int          start_pos,
             int          end_pos,
             EntryData   *data)
{
  data->serial = serial++;
  data->count++;
  data->text = sit_editable_get_chars (editable, 0, -1);
  sit_editable_get_selection_bounds (editable, &data->start, &data->end);
  data->position = start_pos;
  data->length = end_pos - start_pos;

#if 0
  g_print ("delete-text %d %d\n", start_pos, end_pos);
  g_print ("\ttext: %s\n", data->text);
  g_print ("\tstart: %d\n", data->start);
  g_print ("\tend: %d\n", data->end);
#endif
}

static void
changed (SitEditable *editable,
         EntryData   *data)
{
  data->serial = serial++;
  data->count++;
  data->text = sit_editable_get_chars (editable, 0, -1);
  sit_editable_get_selection_bounds (editable, &data->start, &data->end);

#if 0
  g_print ("changed\n");
  g_print ("\ttext: %s\n", data->text);
  g_print ("\tstart: %d\n", data->start);
  g_print ("\tend: %d\n", data->end);
#endif
}

static void
test_insert (void)
{
  SitWidget *entry;
  int pos;
  EntryData data1;
  EntryData data2;
  EntryData data3;
  EntryData data4;
  EntryData data5;
  EntryData data6;

  entry = sit_entry_new ();
  g_object_ref_sink (entry);

  sit_editable_set_text (SIT_EDITABLE (entry), "bar");
  sit_editable_set_position (SIT_EDITABLE (entry), -1);
  pos = sit_editable_get_position (SIT_EDITABLE (entry));
  g_assert_cmpint (pos, ==, 3);

  data1.count = 0;
  data2.count = 0;
  data3.count = 0;
  data4.count = 0;
  data5.count = 0;
  data6.count = 0;
  g_signal_connect (entry, "notify::cursor-position",
                    G_CALLBACK (notify), &data1);
  g_signal_connect (entry, "notify::selection-bound",
                    G_CALLBACK (notify), &data2);
  g_signal_connect (entry, "notify::text",
                    G_CALLBACK (notify), &data3);
  g_signal_connect (entry, "insert-text",
                    G_CALLBACK (insert_text), &data4);
  g_signal_connect (entry, "delete-text",
                    G_CALLBACK (delete_text), &data5);
  g_signal_connect (entry, "changed",
                    G_CALLBACK (changed), &data6);

  pos = 0;
  sit_editable_insert_text (SIT_EDITABLE (entry), "foo", -1, &pos);
  g_assert_cmpint (pos, ==, 3);

  pos = sit_editable_get_position (SIT_EDITABLE (entry));
  g_assert_cmpint (pos, ==, 6);

  /* Check that notification for ::text, ::cursor-position and
   * ::selection-bound happens in a consistent state after the
   * change.
   */
  g_assert_cmpint (data1.count, ==, 1);
  g_assert_cmpint (data1.start, ==, 6);
  g_assert_cmpint (data1.end, ==, 6);
  g_assert_cmpstr (data1.text, ==, "foobar");
  g_free (data1.text);

  g_assert_cmpint (data2.count, ==, 1);
  g_assert_cmpint (data2.start, ==, 6);
  g_assert_cmpint (data2.end, ==, 6);
  g_assert_cmpstr (data2.text, ==, "foobar");
  g_free (data2.text);

  g_assert_cmpint (data3.count, ==, 1);
  g_assert_cmpint (data3.start, ==, 6);
  g_assert_cmpint (data3.end, ==, 6);
  g_assert_cmpstr (data3.text, ==, "foobar");
  g_free (data3.text);

  /* Check that ::insert-text sees the state _before_ the insertion */
  g_assert_cmpint (data4.count, ==, 1);
  g_assert_cmpint (data4.start, ==, 3);
  g_assert_cmpint (data4.end, ==, 3);
  g_assert_cmpstr (data4.text, ==, "bar");
  g_assert_cmpint (data4.position, ==, 0);
  g_assert_cmpint (data4.length, ==, 3);
  g_assert_cmpstr (data4.new_text, ==, "foo");
  g_free (data4.text);
  g_free (data4.new_text);

  /* no deletion here */
  g_assert_cmpint (data5.count, ==, 0);

  /* Check that ::changed sees the post-change state */
  g_assert_cmpint (data6.count, ==, 1);
  g_assert_cmpint (data6.start, ==, 6);
  g_assert_cmpint (data6.end, ==, 6);
  g_assert_cmpstr (data6.text, ==, "foobar");
  g_free (data6.text);

  /* Now check ordering: ::insert-text comes before ::notify */
  g_assert_cmpint (data4.serial, <, data1.serial);
  g_assert_cmpint (data4.serial, <, data2.serial);
  g_assert_cmpint (data4.serial, <, data3.serial);

  /* ... and ::changed comes after ::notify */
  g_assert_cmpint (data6.serial, >, data1.serial);
  g_assert_cmpint (data6.serial, >, data2.serial);
  g_assert_cmpint (data6.serial, >, data3.serial);

  g_object_unref (entry);
}

static void
test_delete (void)
{
  SitWidget *entry;
  int pos;
  EntryData data1;
  EntryData data2;
  EntryData data3;
  EntryData data4;
  EntryData data5;
  EntryData data6;

  entry = sit_entry_new ();
  g_object_ref_sink (entry);

  sit_editable_set_text (SIT_EDITABLE (entry), "foobar");
  sit_editable_set_position (SIT_EDITABLE (entry), -1);
  pos = sit_editable_get_position (SIT_EDITABLE (entry));
  g_assert_cmpint (pos, ==, 6);

  data1.count = 0;
  data2.count = 0;
  data3.count = 0;
  data4.count = 0;
  data5.count = 0;
  data6.count = 0;
  g_signal_connect (entry, "notify::cursor-position",
                    G_CALLBACK (notify), &data1);
  g_signal_connect (entry, "notify::selection-bound",
                    G_CALLBACK (notify), &data2);
  g_signal_connect (entry, "notify::text",
                    G_CALLBACK (notify), &data3);
  g_signal_connect (entry, "insert-text",
                    G_CALLBACK (insert_text), &data4);
  g_signal_connect (entry, "delete-text",
                    G_CALLBACK (delete_text), &data5);
  g_signal_connect (entry, "changed",
                    G_CALLBACK (changed), &data6);

  sit_editable_delete_text (SIT_EDITABLE (entry), 0, 3);

  pos = sit_editable_get_position (SIT_EDITABLE (entry));
  g_assert_cmpint (pos, ==, 3);

  /* Check that notification for ::text, ::cursor-position and
   * ::selection-bound happens in a consistent state after the
   * change.
   */
  g_assert_cmpint (data1.count, ==, 1);
  g_assert_cmpint (data1.start, ==, 3);
  g_assert_cmpint (data1.end, ==, 3);
  g_assert_cmpstr (data1.text, ==, "bar");
  g_free (data1.text);

  g_assert_cmpint (data2.count, ==, 1);
  g_assert_cmpint (data2.start, ==, 3);
  g_assert_cmpint (data2.end, ==, 3);
  g_assert_cmpstr (data2.text, ==, "bar");
  g_free (data2.text);

  g_assert_cmpint (data3.count, ==, 1);
  g_assert_cmpint (data3.start, ==, 3);
  g_assert_cmpint (data3.end, ==, 3);
  g_assert_cmpstr (data3.text, ==, "bar");
  g_free (data3.text);

  /* no insertion here */
  g_assert_cmpint (data4.count, ==, 0);

  /* Check that ::delete-text sees the state _before_ the insertion */
  g_assert_cmpint (data5.count, ==, 1);
  g_assert_cmpint (data5.start, ==, 6);
  g_assert_cmpint (data5.end, ==, 6);
  g_assert_cmpstr (data5.text, ==, "foobar");
  g_assert_cmpint (data5.position, ==, 0);
  g_assert_cmpint (data5.length, ==, 3);
  g_free (data5.text);

  /* Check that ::changed sees the post-change state */
  g_assert_cmpint (data6.count, ==, 1);
  g_assert_cmpint (data6.start, ==, 3);
  g_assert_cmpint (data6.end, ==, 3);
  g_assert_cmpstr (data6.text, ==, "bar");
  g_free (data6.text);

  /* Now check ordering: ::delete-text comes before ::notify */
  g_assert_cmpint (data5.serial, <, data1.serial);
  g_assert_cmpint (data5.serial, <, data2.serial);
  g_assert_cmpint (data5.serial, <, data3.serial);

  /* ... and ::changed comes after ::notify */
  g_assert_cmpint (data6.serial, >, data1.serial);
  g_assert_cmpint (data6.serial, >, data2.serial);
  g_assert_cmpint (data6.serial, >, data3.serial);
  g_object_unref (entry);
}

static void
test_editable (void)
{
  SitWidget *entry;
  int start, end;
  gboolean res;
  char *text;

  entry = sit_entry_new ();
  g_object_ref_sink (entry);

  res = sit_editable_get_selection_bounds (SIT_EDITABLE (entry), &start, &end);
  g_assert_false (res);
  g_assert_cmpint (start, ==, end);

  text = sit_editable_get_chars (SIT_EDITABLE (entry), start, end);
  g_assert_nonnull (text);
  g_assert_cmpstr (text, ==, "");
  g_free (text);

  sit_editable_set_text (SIT_EDITABLE (entry), "ABC");
  sit_editable_select_region (SIT_EDITABLE (entry), 1, 2);

  res = sit_editable_get_selection_bounds (SIT_EDITABLE (entry), &start, &end);
  g_assert_true (res);
  g_assert_cmpint (start, ==, 1);
  g_assert_cmpint (end, ==, 2);

  text = sit_editable_get_chars (SIT_EDITABLE (entry), start, end);
  g_assert_nonnull (text);
  g_assert_cmpstr (text, ==, "B");
  g_free (text);

  g_object_unref (entry);
}


static void
test_completion_prefix (gconstpointer data)
{
  SitWidget *entry;
  SitEntryCompletion *completion;
  SitListStore *store;
  char *prefix;
  int mode = GPOINTER_TO_INT (data);

  entry = sit_entry_new ();
  g_object_ref_sink (entry);
  completion = sit_entry_completion_new ();
  sit_entry_completion_set_popup_completion (completion, FALSE);
  sit_entry_set_completion (SIT_ENTRY (entry), completion);
  sit_editable_set_text (SIT_EDITABLE (entry), "fo");
  store = sit_list_store_new (1, G_TYPE_STRING);
  if (mode != 0)
    sit_entry_completion_set_text_column (completion, 0);
  if (mode >= 2)
    sit_entry_completion_set_model (completion, SIT_TREE_MODEL (store));
  if (mode == 3)
    sit_entry_completion_set_model (completion, NULL);
  if (mode == 4)
    {
      sit_list_store_insert_with_values (store, NULL, -1, 0, "foobar", -1);
      sit_list_store_insert_with_values (store, NULL, -1, 0, "foobaz", -1);
    }
  if (mode == 5)
    {
      sit_list_store_insert_with_values (store, NULL, -1, 0, "fo\303\251", -1);
      sit_list_store_insert_with_values (store, NULL, -1, 0, "fo\303\252", -1);
    }

  sit_entry_completion_complete (completion);
  prefix = sit_entry_completion_compute_prefix (completion, "fo");
  g_assert_cmpstr (prefix, ==, mode == 4 ? "fooba" : mode == 5 ? "fo" : NULL);
  if (prefix != NULL)
    g_assert_true (g_utf8_validate (prefix, -1, NULL));

  g_free (prefix);
  g_object_unref (store);
  g_object_unref (completion);
  g_object_unref (entry);
}

static void
test_completion_detached_idle (gconstpointer data)
{
  SitWidget *entry;
  SitEntryCompletion *completion;
  SitListStore *store;
  int pos = 0;

  entry = sit_entry_new ();
  g_object_ref_sink (entry);
  completion = sit_entry_completion_new ();
  store = sit_list_store_new (1, G_TYPE_STRING);
  sit_list_store_insert_with_values (store, NULL, -1, 0, "foobar", -1);
  sit_entry_completion_set_text_column (completion, 0);
  sit_entry_completion_set_popup_completion (completion, FALSE);
  sit_entry_completion_set_inline_completion (completion, TRUE);
  sit_entry_set_completion (SIT_ENTRY (entry), completion);
  if (GPOINTER_TO_INT (data))
    sit_entry_completion_set_model (completion, SIT_TREE_MODEL (store));

  sit_editable_insert_text (SIT_EDITABLE (entry), "fo", -1, &pos);
  sit_entry_completion_set_model (completion, NULL);
  while (g_main_context_pending (NULL))
    g_main_context_iteration (NULL, FALSE);
  g_assert_cmpstr (sit_editable_get_text (SIT_EDITABLE (entry)), ==, "fo");

  sit_entry_completion_insert_prefix (completion);
  g_assert_cmpstr (sit_editable_get_text (SIT_EDITABLE (entry)), ==, "fo");
  sit_entry_completion_set_model (completion, SIT_TREE_MODEL (store));
  sit_entry_completion_complete (completion);
  sit_entry_completion_insert_prefix (completion);
  g_assert_cmpstr (sit_editable_get_text (SIT_EDITABLE (entry)), ==, "foobar");

  g_object_unref (store);
  g_object_unref (completion);
  g_object_unref (entry);
}

int
main (int   argc,
      char *argv[])
{
  sit_test_init (&argc, &argv);

  g_test_add_func ("/entry/delete", test_delete);
  g_test_add_func ("/entry/insert", test_insert);
  g_test_add_func ("/entry/editable", test_editable);

  g_test_add_data_func ("/entry/completion/default-column", GINT_TO_POINTER (0), test_completion_prefix);
  g_test_add_data_func ("/entry/completion/missing-model", GINT_TO_POINTER (1), test_completion_prefix);
  g_test_add_data_func ("/entry/completion/empty-model", GINT_TO_POINTER (2), test_completion_prefix);
  g_test_add_data_func ("/entry/completion/detached-model", GINT_TO_POINTER (3), test_completion_prefix);
  g_test_add_data_func ("/entry/completion/prefix", GINT_TO_POINTER (4), test_completion_prefix);
  g_test_add_data_func ("/entry/completion/utf8-prefix", GINT_TO_POINTER (5), test_completion_prefix);
  g_test_add_data_func ("/entry/completion/missing-idle", GINT_TO_POINTER (0), test_completion_detached_idle);
  g_test_add_data_func ("/entry/completion/detached-idle", GINT_TO_POINTER (1), test_completion_detached_idle);

  return g_test_run();
}
