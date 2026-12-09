#include <sit/sit.h>

static int
sort_list (SitListBoxRow *row1,
           SitListBoxRow *row2,
           gpointer       data)
{
  SitWidget *label1, *label2;
  int n1, n2;
  int *count = data;

  (*count)++;

  label1 = sit_list_box_row_get_child (row1);
  n1 = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (label1), "data"));

  label2 = sit_list_box_row_get_child (row2);
  n2 = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (label2), "data"));

  return (n1 - n2);
}

static void
check_sorted (SitListBox *list)
{
  SitWidget *row, *label;
  int res[100];
  int index, value;
  int n_rows = 0;
  int i;

  for (row = sit_widget_get_first_child (SIT_WIDGET (list));
       row != NULL;
       row = sit_widget_get_next_sibling (row))
    {
      if (!SIT_IS_LIST_BOX_ROW (row))
        continue;

      index = sit_list_box_row_get_index (SIT_LIST_BOX_ROW (row));
      label = sit_list_box_row_get_child (SIT_LIST_BOX_ROW (row));
      value = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (label), "data"));
      res[index] = value;
      n_rows++;
    }

  for (i = 1; i < n_rows; i++)
    g_assert_cmpint (res[i - 1], <=, res[i]);
}

static void
test_sort (void)
{
  SitListBox *list;
  SitListBoxRow *row;
  SitWidget *label;
  int i, r;
  char *s;
  int count;

  list = SIT_LIST_BOX (sit_list_box_new ());
  g_object_ref_sink (list);

  for (i = 0; i < 100; i++)
    {
      r = g_test_rand_int_range (0, 1000);
      s = g_strdup_printf ("%d: %d", i, r);
      label = sit_label_new (s);
      g_object_set_data (G_OBJECT (label), "data", GINT_TO_POINTER (r));
      g_free (s);
      sit_list_box_insert (SIT_LIST_BOX (list), label, -1);
    }

  count = 0;
  sit_list_box_set_sort_func (list, sort_list, &count, NULL);
  g_assert_cmpint (count, >, 0);

  check_sorted (list);

  count = 0;
  sit_list_box_invalidate_sort (list);
  g_assert_cmpint (count, >, 0);

  count = 0;
  row = sit_list_box_get_row_at_index (list, 0);
  sit_list_box_row_changed (row);
  g_assert_cmpint (count, >, 0);

  g_object_unref (list);
}

static SitListBoxRow *callback_row;

static void
on_row_selected (SitListBox    *list_box,
                 SitListBoxRow *row,
                 gpointer       data)
{
  int *i = data;

  (*i)++;

  callback_row = row;
}

static void
test_selection (void)
{
  SitListBox *list;
  SitListBoxRow *row, *row2;
  SitWidget *label;
  int i;
  char *s;
  int count;
  int index;

  list = SIT_LIST_BOX (sit_list_box_new ());
  g_object_ref_sink (list);

  g_assert_cmpint (sit_list_box_get_selection_mode (list), ==, SIT_SELECTION_SINGLE);
  g_assert_null (sit_list_box_get_selected_row (list));

  for (i = 0; i < 100; i++)
    {
      s = g_strdup_printf ("%d", i);
      label = sit_label_new (s);
      g_object_set_data (G_OBJECT (label), "data", GINT_TO_POINTER (i));
      g_free (s);
      sit_list_box_insert (SIT_LIST_BOX (list), label, -1);
    }

  count = 0;
  g_signal_connect (list, "row-selected",
                    G_CALLBACK (on_row_selected),
                    &count);

  row = sit_list_box_get_row_at_index (list, 20);
  g_assert_false (sit_list_box_row_is_selected (row));
  sit_list_box_select_row (list, row);
  g_assert_true (sit_list_box_row_is_selected (row));
  g_assert_true (callback_row == row);
  g_assert_cmpint (count, ==, 1);
  row2 = sit_list_box_get_selected_row (list);
  g_assert_true (row2 == row);
  sit_list_box_unselect_all (list);
  row2 = sit_list_box_get_selected_row (list);
  g_assert_null (row2);
  sit_list_box_select_row (list, row);
  row2 = sit_list_box_get_selected_row (list);
  g_assert_true (row2 == row);

  sit_list_box_set_selection_mode (list, SIT_SELECTION_BROWSE);
  sit_list_box_remove (SIT_LIST_BOX (list), SIT_WIDGET (row));
  g_assert_null (callback_row);
  g_assert_cmpint (count, ==, 4);
  row2 = sit_list_box_get_selected_row (list);
  g_assert_null (row2);

  row = sit_list_box_get_row_at_index (list, 20);
  sit_list_box_select_row (list, row);
  g_assert_true (sit_list_box_row_is_selected (row));
  g_assert_true (callback_row == row);
  g_assert_cmpint (count, ==, 5);

  sit_list_box_set_selection_mode (list, SIT_SELECTION_NONE);
  g_assert_false (sit_list_box_row_is_selected (row));
  g_assert_null (callback_row);
  g_assert_cmpint (count, ==, 6);
  row2 = sit_list_box_get_selected_row (list);
  g_assert_null (row2);

  row = sit_list_box_get_row_at_index (list, 20);
  index = sit_list_box_row_get_index (row);
  g_assert_cmpint (index, ==, 20);

  row = SIT_LIST_BOX_ROW (sit_list_box_row_new ());
  g_object_ref_sink (row);
  index = sit_list_box_row_get_index (row);
  g_assert_cmpint (index, ==, -1);
  g_object_unref (row);

  g_object_unref (list);
}

static void
on_selected_rows_changed (SitListBox *box, gpointer data)
{
  int *i = data;

  (*i)++;
}

static void
test_multi_selection (void)
{
  SitListBox *list;
  GList *l;
  SitListBoxRow *row, *row2;
  SitWidget *label;
  int i;
  char *s;
  int count;

  list = SIT_LIST_BOX (sit_list_box_new ());
  g_object_ref_sink (list);

  g_assert_cmpint (sit_list_box_get_selection_mode (list), ==, SIT_SELECTION_SINGLE);
  g_assert_null (sit_list_box_get_selected_rows (list));

  sit_list_box_set_selection_mode (list, SIT_SELECTION_MULTIPLE);

  for (i = 0; i < 100; i++)
    {
      s = g_strdup_printf ("%d", i);
      label = sit_label_new (s);
      g_object_set_data (G_OBJECT (label), "data", GINT_TO_POINTER (i));
      g_free (s);
      sit_list_box_insert (SIT_LIST_BOX (list), label, -1);
    }

  count = 0;
  g_signal_connect (list, "selected-rows-changed",
                    G_CALLBACK (on_selected_rows_changed),
                    &count);

  row = sit_list_box_get_row_at_index (list, 20);

  sit_list_box_select_all (list);
  g_assert_cmpint (count, ==, 1);
  l = sit_list_box_get_selected_rows (list);
  g_assert_cmpint (g_list_length (l), ==, 100);
  g_list_free (l);
  g_assert_true (sit_list_box_row_is_selected (row));

  sit_list_box_unselect_all (list);
  g_assert_cmpint (count, ==, 2);
  l = sit_list_box_get_selected_rows (list);
  g_assert_null (l);
  g_assert_false (sit_list_box_row_is_selected (row));

  sit_list_box_select_row (list, row);
  g_assert_true (sit_list_box_row_is_selected (row));
  g_assert_cmpint (count, ==, 3);
  l = sit_list_box_get_selected_rows (list);
  g_assert_cmpint (g_list_length (l), ==, 1);
  g_assert_true (l->data == row);
  g_list_free (l);

  row2 = sit_list_box_get_row_at_index (list, 40);
  g_assert_false (sit_list_box_row_is_selected (row2));
  sit_list_box_select_row (list, row2);
  g_assert_true (sit_list_box_row_is_selected (row2));
  g_assert_cmpint (count, ==, 4);
  l = sit_list_box_get_selected_rows (list);
  g_assert_cmpint (g_list_length (l), ==, 2);
  g_assert_true (l->data == row);
  g_assert_true (l->next->data == row2);
  g_list_free (l);

  sit_list_box_unselect_row (list, row);
  g_assert_false (sit_list_box_row_is_selected (row));
  g_assert_cmpint (count, ==, 5);
  l = sit_list_box_get_selected_rows (list);
  g_assert_cmpint (g_list_length (l), ==, 1);
  g_assert_true (l->data == row2);
  g_list_free (l);

  g_object_unref (list);
}

static gboolean
filter_func (SitListBoxRow *row,
             gpointer       data)
{
  int *count = data;
  SitWidget *child;
  int i;

  (*count)++;

  child = sit_list_box_row_get_child (row);
  i = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (child), "data"));

  return (i % 2) == 0;
}

static void
check_filtered (SitListBox *list)
{
  int count;
  SitWidget *row;

  count = 0;
  for (row = sit_widget_get_first_child (SIT_WIDGET (list));
       row != NULL;
       row = sit_widget_get_next_sibling (row))
    {
      if (!SIT_IS_LIST_BOX_ROW (row))
        continue;

      if (sit_widget_get_child_visible (row))
        count++;
    }
  g_assert_cmpint (count, ==, 50);
}

static void
test_filter (void)
{
  SitListBox *list;
  SitListBoxRow *row;
  int i;
  char *s;
  SitWidget *label;
  int count;

  list = SIT_LIST_BOX (sit_list_box_new ());
  g_object_ref_sink (list);

  g_assert_cmpint (sit_list_box_get_selection_mode (list), ==, SIT_SELECTION_SINGLE);
  g_assert_null (sit_list_box_get_selected_row (list));

  for (i = 0; i < 100; i++)
    {
      s = g_strdup_printf ("%d", i);
      label = sit_label_new (s);
      g_object_set_data (G_OBJECT (label), "data", GINT_TO_POINTER (i));
      g_free (s);
      sit_list_box_insert (SIT_LIST_BOX (list), label, -1);
    }

  count = 0;
  sit_list_box_set_filter_func (list, filter_func, &count, NULL);
  g_assert_cmpint (count, >, 0);

  check_filtered (list);

  count = 0;
  sit_list_box_invalidate_filter (list);
  g_assert_cmpint (count, >, 0);

  count = 0;
  row = sit_list_box_get_row_at_index (list, 0);
  sit_list_box_row_changed (row);
  g_assert_cmpint (count, >, 0);

  g_object_unref (list);
}

static void
header_func (SitListBoxRow *row,
             SitListBoxRow *before,
             gpointer       data)
{
  SitWidget *child;
  int i;
  int *count = data;
  SitWidget *header;
  char *s;

  (*count)++;

  child = sit_list_box_row_get_child (row);
  i = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (child), "data"));

  if (i % 2 == 0)
    {
      s = g_strdup_printf ("Header %d", i);
      header = sit_label_new (s);
      g_free (s);
    }
  else
    header = NULL;

  sit_list_box_row_set_header (row, header);
}

static void
check_headers (SitListBox *list)
{
  int count;
  SitWidget *row;

  count = 0;
  for (row = sit_widget_get_first_child (SIT_WIDGET (list));
       row != NULL;
       row = sit_widget_get_next_sibling (row))
    {
      if (!SIT_IS_LIST_BOX_ROW (row))
        continue;

      if (sit_list_box_row_get_header (SIT_LIST_BOX_ROW (row)) != NULL)
        count++;
    }
  g_assert_cmpint (count, ==, 50);
}

static void
test_header (void)
{
  SitListBox *list;
  SitListBoxRow *row;
  int i;
  char *s;
  SitWidget *label;
  int count;

  list = SIT_LIST_BOX (sit_list_box_new ());
  g_object_ref_sink (list);

  g_assert_cmpint (sit_list_box_get_selection_mode (list), ==, SIT_SELECTION_SINGLE);
  g_assert_null (sit_list_box_get_selected_row (list));

  for (i = 0; i < 100; i++)
    {
      s = g_strdup_printf ("%d", i);
      label = sit_label_new (s);
      g_object_set_data (G_OBJECT (label), "data", GINT_TO_POINTER (i));
      g_free (s);
      sit_list_box_insert (SIT_LIST_BOX (list), label, -1);
    }

  count = 0;
  sit_list_box_set_header_func (list, header_func, &count, NULL);
  g_assert_cmpint (count, >, 0);

  check_headers (list);

  count = 0;
  sit_list_box_invalidate_headers (list);
  g_assert_cmpint (count, >, 0);

  count = 0;
  row = sit_list_box_get_row_at_index (list, 0);
  sit_list_box_row_changed (row);
  g_assert_cmpint (count, >, 0);

  g_object_unref (list);
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv);

  g_test_add_func ("/listbox/sort", test_sort);
  g_test_add_func ("/listbox/selection", test_selection);
  g_test_add_func ("/listbox/multi-selection", test_multi_selection);
  g_test_add_func ("/listbox/filter", test_filter);
  g_test_add_func ("/listbox/header", test_header);

  return g_test_run ();
}
