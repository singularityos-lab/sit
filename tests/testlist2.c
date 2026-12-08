#include <sit/sit.h>

static void
row_unrevealed (GObject *revealer, GParamSpec *pspec, gpointer data)
{
  SitWidget *row, *list;

  row = sit_widget_get_parent (SIT_WIDGET (revealer));
  list = sit_widget_get_parent (row);

  sit_list_box_remove (SIT_LIST_BOX (list), row);
}

static void
remove_this_row (SitButton *button, SitWidget *child)
{
  SitWidget *row, *revealer;

  row = sit_widget_get_parent (child);
  revealer = sit_revealer_new ();
  sit_revealer_set_reveal_child (SIT_REVEALER (revealer), TRUE);
  g_object_ref (child);
  sit_box_remove (SIT_BOX (sit_widget_get_parent (child)), child);
  sit_revealer_set_child (SIT_REVEALER (revealer), child);
  g_object_unref (child);
  sit_box_append (SIT_BOX (row), revealer);
  g_signal_connect (revealer, "notify::child-revealed",
                    G_CALLBACK (row_unrevealed), NULL);
  sit_revealer_set_reveal_child (SIT_REVEALER (revealer), FALSE);
}

static SitWidget *create_row (const char *label);

static void
row_revealed (GObject *revealer, GParamSpec *pspec, gpointer data)
{
  SitWidget *row, *child;

  row = sit_widget_get_parent (SIT_WIDGET (revealer));
  child = sit_revealer_get_child (SIT_REVEALER (revealer));
  g_object_ref (child);
  sit_revealer_set_child (SIT_REVEALER (revealer), NULL);

  sit_widget_unparent (SIT_WIDGET (revealer));
  sit_box_append (SIT_BOX (row), child);
  g_object_unref (child);
}

static void
add_row_below (SitButton *button, SitWidget *child)
{
  SitWidget *revealer, *row, *list;
  int index;

  row = sit_widget_get_parent (child);
  index = sit_list_box_row_get_index (SIT_LIST_BOX_ROW (row));
  list = sit_widget_get_parent (row);
  row = create_row ("Extra row");
  revealer = sit_revealer_new ();
  sit_revealer_set_child (SIT_REVEALER (revealer), row);
  g_signal_connect (revealer, "notify::child-revealed",
                    G_CALLBACK (row_revealed), NULL);
  sit_list_box_insert (SIT_LIST_BOX (list), revealer, index + 1);
  sit_revealer_set_reveal_child (SIT_REVEALER (revealer), TRUE);
}

static void
add_separator (SitListBoxRow *row, SitListBoxRow *before, gpointer data)
{
  if (!before)
    return;

  sit_list_box_row_set_header (row, sit_separator_new (SIT_ORIENTATION_HORIZONTAL));
}

static SitWidget *
create_row (const char *text)
{
  SitWidget *row, *label, *button;

  row = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
  label = sit_label_new (text);
  sit_box_append (SIT_BOX (row), label);
  button = sit_button_new_with_label ("x");
  sit_widget_set_hexpand (button, TRUE);
  sit_widget_set_halign (button, SIT_ALIGN_END);
  sit_widget_set_valign (button, SIT_ALIGN_CENTER);
  sit_box_append (SIT_BOX (row), button);
  g_signal_connect (button, "clicked", G_CALLBACK (remove_this_row), row);
  button = sit_button_new_with_label ("+");
  sit_widget_set_valign (button, SIT_ALIGN_CENTER);
  sit_box_append (SIT_BOX (row), button);
  g_signal_connect (button, "clicked", G_CALLBACK (add_row_below), row);

  return row;
}

static void
quit_cb (SitWidget *widget,
         gpointer   data)
{
  gboolean *done = data;

  *done = TRUE;

  g_main_context_wakeup (NULL);
}

int main (int argc, char *argv[])
{
  SitWidget *window, *list, *sw, *row;
  int i;
  char *text;
  gboolean done = FALSE;

  sit_init ();

  window = sit_window_new ();
  sit_window_set_default_size (SIT_WINDOW (window), 300, 300);

  list = sit_list_box_new ();
  sit_list_box_set_selection_mode (SIT_LIST_BOX (list), SIT_SELECTION_NONE);
  sit_list_box_set_header_func (SIT_LIST_BOX (list), add_separator, NULL, NULL);
  sw = sit_scrolled_window_new ();
  sit_window_set_child (SIT_WINDOW (window), sw);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), list);

  for (i = 0; i < 20; i++)
    {
      text = g_strdup_printf ("Row %d", i);
      row = create_row (text);
      sit_list_box_insert (SIT_LIST_BOX (list), row, -1);
    }

  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);
  sit_window_present (SIT_WINDOW (window));

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
