#include <sit/sit.h>

#include <string.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

typedef struct _Row Row;
typedef struct _RowClass RowClass;

struct _Row
{
  SitListBoxRow parent_instance;
  SitWidget *label;
  int sort_id;
};

struct _RowClass
{
  SitListBoxRowClass parent_class;
};

const char *css =
  "list row {"
  " border-width: 1px;"
  " border-style: solid;"
  " border-color: blue;"
  "}"
  "list row:hover {"
  "background-color: green;"
  "}"
  "list row:active {"
  "background-color: red;"
  "}";

static GType row_get_type (void);
G_DEFINE_TYPE (Row, row, SIT_TYPE_LIST_BOX_ROW)

static void
row_init (Row *row)
{
}

static void
row_class_init (RowClass *class)
{
}

static SitWidget *
row_new (const char * text, int sort_id) {
  Row *row;

  row = g_object_new (row_get_type (), NULL);
  if (text != NULL)
    {
      row->label = sit_label_new (text);
      sit_list_box_row_set_child (SIT_LIST_BOX_ROW (row), row->label);
    }
  row->sort_id = sort_id;

  return SIT_WIDGET (row);
}


static void
update_header_cb (Row *row, Row *before, gpointer data)
{
  SitWidget *hbox, *l, *b;

  if (before == NULL ||
      (row->label != NULL &&
       strcmp (sit_label_get_text (SIT_LABEL (row->label)), "blah3") == 0))
    {
      /* Create header if needed */
      if (sit_list_box_row_get_header (SIT_LIST_BOX_ROW (row)) == NULL)
        {
          hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
          l = sit_label_new ("Header");
          sit_box_append (SIT_BOX (hbox), l);
          b = sit_button_new_with_label ("button");
          sit_box_append (SIT_BOX (hbox), b);
          sit_list_box_row_set_header (SIT_LIST_BOX_ROW (row), hbox);
      }

      hbox = sit_list_box_row_get_header(SIT_LIST_BOX_ROW (row));

      l = sit_widget_get_first_child (hbox);
      sit_label_set_text (SIT_LABEL (l), g_strdup_printf ("Header %d", row->sort_id));
    }
  else
    {
      sit_list_box_row_set_header(SIT_LIST_BOX_ROW (row), NULL);
    }
}

static int
sort_cb (Row *a, Row *b, gpointer data)
{
  return a->sort_id - b->sort_id;
}

static int
reverse_sort_cb (Row *a, Row *b, gpointer data)
{
  return b->sort_id - a->sort_id;
}

static gboolean
filter_cb (Row *row, gpointer data)
{
  const char *text;

  if (row->label != NULL)
    {
      text = sit_label_get_text (SIT_LABEL (row->label));
      return strcmp (text, "blah3") != 0;
    }

  return TRUE;
}

static void
row_activated_cb (SitListBox *list_box,
                  SitListBoxRow *row)
{
  g_print ("activated row %p\n", row);
}

static void
row_selected_cb (SitListBox *list_box,
                 SitListBoxRow *row)
{
  g_print ("selected row %p\n", row);
}

static void
sort_clicked_cb (SitButton *button,
                 gpointer data)
{
  SitListBox *list = data;

  sit_list_box_set_sort_func (list, (SitListBoxSortFunc)sort_cb, NULL, NULL);
}

static void
reverse_sort_clicked_cb (SitButton *button,
                         gpointer data)
{
  SitListBox *list = data;

  sit_list_box_set_sort_func (list, (SitListBoxSortFunc)reverse_sort_cb, NULL, NULL);
}

static void
filter_clicked_cb (SitButton *button,
                   gpointer data)
{
  SitListBox *list = data;

  sit_list_box_set_filter_func (list, (SitListBoxFilterFunc)filter_cb, NULL, NULL);
}

static void
unfilter_clicked_cb (SitButton *button,
                   gpointer data)
{
  SitListBox *list = data;

  sit_list_box_set_filter_func (list, NULL, NULL, NULL);
}

static void
change_clicked_cb (SitButton *button,
                   gpointer data)
{
  Row *row = data;

  if (strcmp (sit_label_get_text (SIT_LABEL (row->label)), "blah3") == 0)
    {
      sit_label_set_text (SIT_LABEL (row->label), "blah5");
      row->sort_id = 5;
    }
  else
    {
      sit_label_set_text (SIT_LABEL (row->label), "blah3");
      row->sort_id = 3;
    }
  sit_list_box_row_changed (SIT_LIST_BOX_ROW (row));
}

static void
add_clicked_cb (SitButton *button,
                gpointer data)
{
  SitListBox *list = data;
  SitWidget *new_row;
  static int new_button_nr = 1;

  new_row = row_new( g_strdup_printf ("blah2 new %d", new_button_nr), new_button_nr);
  sit_list_box_insert (SIT_LIST_BOX (list), new_row, -1);
  new_button_nr++;
}

static void
separate_clicked_cb (SitButton *button,
                     gpointer data)
{
  SitListBox *list = data;

  sit_list_box_set_header_func (list, (SitListBoxUpdateHeaderFunc)update_header_cb, NULL, NULL);
}

static void
unseparate_clicked_cb (SitButton *button,
                       gpointer data)
{
  SitListBox *list = data;

  sit_list_box_set_header_func (list, NULL, NULL, NULL);
}

static void
visibility_clicked_cb (SitButton *button,
                       gpointer data)
{
  SitWidget *row = data;

  sit_widget_set_visible (row, !sit_widget_get_visible (row));
}

static void
selection_mode_changed (SitComboBox *combo, gpointer data)
{
  SitListBox *list = data;

  sit_list_box_set_selection_mode (list, sit_combo_box_get_active (combo));
}

static void
single_click_clicked (SitButton *check, gpointer data)
{
  SitListBox *list = data;

  g_print ("single: %d\n", sit_check_button_get_active (SIT_CHECK_BUTTON (check)));
  sit_list_box_set_activate_on_single_click (list, sit_check_button_get_active (SIT_CHECK_BUTTON (check)));
}

int
main (int argc, char *argv[])
{
  SitCssProvider *provider;
  SitWidget *window, *hbox, *vbox, *list, *row, *row3, *row_vbox, *row_hbox, *l;
  SitWidget *check, *button, *combo, *scrolled;

  sit_init ();

  window = sit_window_new ();
  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_window_set_child (SIT_WINDOW (window), hbox);

  provider = sit_css_provider_new ();
  sit_css_provider_load_from_data (provider, css, -1);
  sit_style_context_add_provider_for_display (sit_widget_get_display (window),
                                              SIT_STYLE_PROVIDER (provider),
                                              SIT_STYLE_PROVIDER_PRIORITY_USER);


  list = sit_list_box_new ();

  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_box_append (SIT_BOX (hbox), vbox);

  combo = sit_combo_box_text_new ();
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo),
                                  "SIT_SELECTION_NONE");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo),
                                  "SIT_SELECTION_SINGLE");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo),
                                  "SIT_SELECTION_BROWSE");
  g_signal_connect (combo, "changed", G_CALLBACK (selection_mode_changed), list);
  sit_box_append (SIT_BOX (vbox), combo);
  sit_combo_box_set_active (SIT_COMBO_BOX (combo), sit_list_box_get_selection_mode (SIT_LIST_BOX (list)));
  check = sit_check_button_new_with_label ("single click mode");
  sit_check_button_set_active (SIT_CHECK_BUTTON (check), sit_list_box_get_activate_on_single_click (SIT_LIST_BOX (list)));
  g_signal_connect (check, "toggled", G_CALLBACK (single_click_clicked), list);
  sit_box_append (SIT_BOX (vbox), check);

  scrolled = sit_scrolled_window_new ();
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (scrolled), SIT_POLICY_NEVER, SIT_POLICY_AUTOMATIC);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (scrolled), list);
  sit_box_append (SIT_BOX (hbox), scrolled);

  g_signal_connect (list, "row-activated", G_CALLBACK (row_activated_cb), NULL);
  g_signal_connect (list, "row-selected", G_CALLBACK (row_selected_cb), NULL);

  row = row_new ("blah4", 4);
  sit_list_box_insert (SIT_LIST_BOX (list), row, -1);
  row3 = row = row_new ("blah3", 3);
  sit_list_box_insert (SIT_LIST_BOX (list), row, -1);
  row = row_new ("blah1", 1);
  sit_list_box_insert (SIT_LIST_BOX (list), row, -1);
  row = row_new ("blah2", 2);
  sit_list_box_insert (SIT_LIST_BOX (list), row, -1);

  row = row_new (NULL, 0);
  row_vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  row_hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  l = sit_label_new ("da box for da man");
  sit_box_append (SIT_BOX (row_hbox), l);
  check = sit_check_button_new ();
  sit_box_append (SIT_BOX (row_hbox), check);
  button = sit_button_new_with_label ("ya!");
  sit_box_append (SIT_BOX (row_hbox), button);
  sit_box_append (SIT_BOX (row_vbox), row_hbox);
  check = sit_check_button_new ();
  sit_box_append (SIT_BOX (row_vbox), check);
  sit_list_box_row_set_child (SIT_LIST_BOX_ROW (row), row_vbox);
  sit_list_box_insert (SIT_LIST_BOX (list), row, -1);

  row = row_new (NULL, 0);
  button = sit_button_new_with_label ("focusable row");
  sit_widget_set_hexpand (button, FALSE);
  sit_widget_set_halign (button, SIT_ALIGN_START);
  sit_list_box_row_set_child (SIT_LIST_BOX_ROW (row), button);
  sit_list_box_insert (SIT_LIST_BOX (list), row, -1);

  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_box_append (SIT_BOX (hbox), vbox);

  button = sit_button_new_with_label ("sort");
  sit_box_append (SIT_BOX (vbox), button);
  g_signal_connect (button, "clicked", G_CALLBACK (sort_clicked_cb), list);

  button = sit_button_new_with_label ("reverse");
  sit_box_append (SIT_BOX (vbox), button);
  g_signal_connect (button, "clicked", G_CALLBACK (reverse_sort_clicked_cb), list);

  button = sit_button_new_with_label ("change");
  sit_box_append (SIT_BOX (vbox), button);
  g_signal_connect (button, "clicked", G_CALLBACK (change_clicked_cb), row3);

  button = sit_button_new_with_label ("filter");
  sit_box_append (SIT_BOX (vbox), button);
  g_signal_connect (button, "clicked", G_CALLBACK (filter_clicked_cb), list);

  button = sit_button_new_with_label ("unfilter");
  sit_box_append (SIT_BOX (vbox), button);
  g_signal_connect (button, "clicked", G_CALLBACK (unfilter_clicked_cb), list);

  button = sit_button_new_with_label ("add");
  sit_box_append (SIT_BOX (vbox), button);
  g_signal_connect (button, "clicked", G_CALLBACK (add_clicked_cb), list);

  button = sit_button_new_with_label ("separate");
  sit_box_append (SIT_BOX (vbox), button);
  g_signal_connect (button, "clicked", G_CALLBACK (separate_clicked_cb), list);

  button = sit_button_new_with_label ("unseparate");
  sit_box_append (SIT_BOX (vbox), button);
  g_signal_connect (button, "clicked", G_CALLBACK (unseparate_clicked_cb), list);

  button = sit_button_new_with_label ("visibility");
  sit_box_append (SIT_BOX (vbox), button);
  g_signal_connect (button, "clicked", G_CALLBACK (visibility_clicked_cb), row3);

  sit_window_present (SIT_WINDOW (window));

  while (TRUE)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
