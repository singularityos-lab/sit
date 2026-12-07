#include <sit/sit.h>

static void
setup_item (SitSignalListItemFactory *self,
            GObject                  *object)
{
  SitListItem *list_item = SIT_LIST_ITEM (object);
  SitWidget *child = sit_label_new ("");

  sit_label_set_xalign (SIT_LABEL (child), 0);
  sit_list_item_set_child (list_item, child);
}

static void
bind_item (SitSignalListItemFactory *self,
           GObject                  *object)
{
  SitListItem *list_item = SIT_LIST_ITEM (object);
  GObject *item = sit_list_item_get_item (list_item);
  SitWidget *child = sit_list_item_get_child (list_item);

  sit_label_set_label (SIT_LABEL (child),
                       sit_string_object_get_string (SIT_STRING_OBJECT (item)));
}

static char *
reverse_word (const char *word)
{
  GString *s = g_string_new ("");
  const char *p;
  gunichar c;
  gboolean capitalize;

  capitalize = g_unichar_isupper (g_utf8_get_char (word));

  p = word + strlen (word);
  while ((p = g_utf8_find_prev_char (word, p)) != NULL)
    {
      c = g_utf8_get_char (p);

      if (s->len == 0 && capitalize)
        c = g_unichar_toupper (c);
      else
        c = g_unichar_tolower (c);

      g_string_append_unichar (s, c);
    }

  return g_string_free (s, FALSE);
}

static void
bind_item_reverse (SitSignalListItemFactory *self,
                   GObject                  *object)
{
  SitListItem *list_item = SIT_LIST_ITEM (object);
  GObject *item = sit_list_item_get_item (list_item);
  SitWidget *child = sit_list_item_get_child (list_item);
  char *word;

  word = reverse_word (sit_string_object_get_string (SIT_STRING_OBJECT (item)));
  sit_label_set_label (SIT_LABEL (child), word);
  g_free (word);
}

static void
setup_header (SitSignalListItemFactory *self,
              GObject                  *object)
{
  SitListHeader *header = SIT_LIST_HEADER (object);
  SitWidget *child = sit_label_new ("");

  sit_label_set_xalign (SIT_LABEL (child), 0);
  sit_list_header_set_child (header, child);
}

static char *
get_first (GObject *this)
{
  const char *s = sit_string_object_get_string (SIT_STRING_OBJECT (this));
  char buffer[6] = { 0, };

  g_unichar_to_utf8 (g_unichar_toupper (g_utf8_get_char (s)), buffer);

  return g_strdup (buffer);
}

static void
bind_header (SitSignalListItemFactory *self,
             GObject                  *object)
{
  SitListHeader *header = SIT_LIST_HEADER (object);
  GObject *item = sit_list_header_get_item (header);
  SitWidget *child = sit_list_header_get_child (header);
  PangoAttrList *attrs;
  char *string;

  string = get_first (item);

  sit_label_set_label (SIT_LABEL (child), string);
  attrs = pango_attr_list_new ();
  pango_attr_list_insert (attrs, pango_attr_scale_new (PANGO_SCALE_X_LARGE));
  pango_attr_list_insert (attrs, pango_attr_weight_new (PANGO_WEIGHT_BOLD));
  sit_label_set_attributes (SIT_LABEL (child), attrs);
  pango_attr_list_unref (attrs);
  g_free (string);
}

static const char *strings[] = {
  "Alpha", "Andromeda", "Anaphylaxis", "Anaheim", "Beer", "Branch", "Botulism", "Banana",
  "Bee", "Crane", "Caldera", "Copper", "Crowd", "Dora", "Dolphin", "Dam", "Ding",
 NULL,
};

gboolean done_reading = FALSE;

static gboolean
dump_sections (gpointer data)
{
  SitSectionModel *model = data;

  if (!done_reading)
    return G_SOURCE_CONTINUE;

  for (unsigned int i = 0; i < g_list_model_get_n_items (G_LIST_MODEL (model)); i++)
    {
      unsigned int s, e;
      sit_section_model_get_section (model, i, &s, &e);
      g_print ("(%u %u)\n", s, e - 1);
      i = e;
    }

  return G_SOURCE_REMOVE;
}


static void
read_lines_cb (GObject      *object,
               GAsyncResult *result,
               gpointer      data)
{
  GBufferedInputStream *stream = G_BUFFERED_INPUT_STREAM (object);
  SitStringList *stringlist = data;
  GError *error = NULL;
  gsize size;
  GPtrArray *lines;
  gssize n_filled;
  const char *buffer, *newline;

  n_filled = g_buffered_input_stream_fill_finish (stream, result, &error);
  if (n_filled < 0)
    {
      g_print ("Could not read data: %s\n", error->message);
      g_clear_error (&error);
      g_object_unref (stringlist);
      return;
    }

  buffer = g_buffered_input_stream_peek_buffer (stream, &size);

  if (n_filled == 0)
    {
      if (size)
        sit_string_list_take (stringlist, g_utf8_make_valid (buffer, size));
      g_object_unref (stringlist);
      done_reading = TRUE;
      return;
    }

  lines = NULL;
  while ((newline = memchr (buffer, '\n', size)))
    {
      if (newline > buffer)
        {
          if (lines == NULL)
            lines = g_ptr_array_new_with_free_func (g_free);
          g_ptr_array_add (lines, g_utf8_make_valid (buffer, newline - buffer));
        }
      if (g_input_stream_skip (G_INPUT_STREAM (stream), newline - buffer + 1, NULL, &error) < 0)
        {
          g_clear_error (&error);
          break;
        }
      buffer = g_buffered_input_stream_peek_buffer (stream, &size);
    }
  if (lines == NULL)
    {
      g_buffered_input_stream_set_buffer_size (stream, g_buffered_input_stream_get_buffer_size (stream) + 4096);
    }
  else
    {
      g_ptr_array_add (lines, NULL);
      sit_string_list_splice (stringlist, g_list_model_get_n_items (G_LIST_MODEL (stringlist)), 0, (const char **) lines->pdata);
      g_ptr_array_free (lines, TRUE);
    }

  g_buffered_input_stream_fill_async (stream, -1, G_PRIORITY_HIGH_IDLE, NULL, read_lines_cb, data);
}

static void
file_is_open_cb (GObject      *file,
                 GAsyncResult *result,
                 gpointer      data)
{
  GError *error = NULL;
  GFileInputStream *file_stream;
  GBufferedInputStream *stream;

  file_stream = g_file_read_finish (G_FILE (file), result, &error);
  if (file_stream == NULL)
    {
      g_print ("Could not open file: %s\n", error->message);
      g_error_free (error);
      g_object_unref (data);
      return;
    }

  stream = G_BUFFERED_INPUT_STREAM (g_buffered_input_stream_new (G_INPUT_STREAM (file_stream)));
  g_buffered_input_stream_fill_async (stream, -1, G_PRIORITY_HIGH_IDLE, NULL, read_lines_cb, data);
  g_object_unref (stream);
}

static void
load_file (SitStringList *list,
           GFile         *file)
{
  sit_string_list_splice (list, 0, g_list_model_get_n_items (G_LIST_MODEL (list)), NULL);
  g_file_read_async (file, G_PRIORITY_HIGH_IDLE, NULL, file_is_open_cb, g_object_ref (list));
}

static void
toggle_cb (SitCheckButton *check, SitWidget *list)
{
  SitListItemFactory *header_factory = NULL;

  if (sit_check_button_get_active (check))
    {
      header_factory = sit_signal_list_item_factory_new ();
      g_signal_connect (header_factory, "setup", G_CALLBACK (setup_header), NULL);
      g_signal_connect (header_factory, "bind", G_CALLBACK (bind_header), NULL);
    }

  g_object_set (list, "header-factory", header_factory, NULL);

  g_clear_object (&header_factory);
}

static void
value_changed_cb (SitAdjustment *adj, gpointer data)
{
  g_print ("horizontal adjustment changed to %f\n",  sit_adjustment_get_value (adj));
}

int
main (int argc, char *argv[])
{
  SitWidget *window;
  SitWidget *sw;
  SitWidget *lv;
  SitWidget *gv;
  SitWidget *cv;
  SitWidget *header;
  SitWidget *toggle;
  SitWidget *switcher;
  SitWidget *stack;
  SitListItemFactory *factory;
  SitExpression *expression;
  SitSortListModel *sortmodel;
  SitSelectionModel *selection;
  SitStringList *stringlist;
  SitAdjustment *adj;
  SitColumnViewColumn *column;

  stringlist = sit_string_list_new (NULL);

 if (argc > 1)
    {
      GFile *file = g_file_new_for_commandline_arg (argv[1]);
      load_file (stringlist, file);
      g_object_unref (file);
    }
  else
    {
      for (int i = 0; strings[i]; i++)
        sit_string_list_append (stringlist, strings[i]);
      done_reading = TRUE;
    }

  sit_init ();

  window = sit_window_new ();
  sit_window_set_default_size (SIT_WINDOW (window), 800, 600);

  header = sit_header_bar_new ();
  sit_window_set_titlebar (SIT_WINDOW (window), header);

  toggle = sit_check_button_new ();
  sit_widget_set_valign (toggle, SIT_ALIGN_CENTER);
  sit_header_bar_pack_start (SIT_HEADER_BAR (header), toggle);

  stack = sit_stack_new ();
  sit_window_set_child (SIT_WINDOW (window), stack);

  switcher = sit_stack_switcher_new ();
  sit_header_bar_set_title_widget (SIT_HEADER_BAR (header), switcher);

  sit_stack_switcher_set_stack (SIT_STACK_SWITCHER (switcher), SIT_STACK (stack));

  expression = sit_property_expression_new (SIT_TYPE_STRING_OBJECT, NULL, "string");
  sortmodel = sit_sort_list_model_new (G_LIST_MODEL (stringlist),
                                       SIT_SORTER (sit_string_sorter_new (expression)));
  expression = sit_cclosure_expression_new (G_TYPE_STRING, NULL, 0, NULL, (GCallback) get_first, NULL, NULL);
  sit_sort_list_model_set_section_sorter (sortmodel, SIT_SORTER (sit_string_sorter_new (expression)));
  selection = SIT_SELECTION_MODEL (sit_no_selection_new (G_LIST_MODEL (sortmodel)));

  /* list */

  sw = sit_scrolled_window_new ();
  sit_stack_add_titled (SIT_STACK (stack), sw, "list", "List");

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_item), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_item), NULL);

  lv = sit_list_view_new (g_object_ref (selection), factory);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), lv);

  g_signal_connect (toggle, "toggled", G_CALLBACK (toggle_cb), lv);

  /* grid */

  sw = sit_scrolled_window_new ();
  sit_stack_add_titled (SIT_STACK (stack), sw, "grid", "Grid");

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_item), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_item), NULL);

  gv = sit_grid_view_new (g_object_ref (selection), factory);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), gv);

  g_signal_connect (toggle, "toggled", G_CALLBACK (toggle_cb), gv);

  sit_grid_view_set_min_columns (SIT_GRID_VIEW (gv), 5);

  adj = sit_scrolled_window_get_hadjustment (SIT_SCROLLED_WINDOW (sw));
  g_signal_connect (adj, "value-changed", G_CALLBACK (value_changed_cb), NULL);

  /* columns */

  sw = sit_scrolled_window_new ();
  sit_stack_add_titled (SIT_STACK (stack), sw, "columns", "Columns");

  cv = sit_column_view_new (g_object_ref (selection));
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), cv);

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_item), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_item), NULL);

  column = sit_column_view_column_new ("Word", factory);
  sit_column_view_append_column (SIT_COLUMN_VIEW (cv), column);
  sit_column_view_column_set_expand (column, TRUE);
  sit_column_view_column_set_resizable (column, TRUE);
  g_object_unref (column);

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_item), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_item_reverse), NULL);

  column = sit_column_view_column_new ("Reverse", factory);
  sit_column_view_append_column (SIT_COLUMN_VIEW (cv), column);
  sit_column_view_column_set_expand (column, TRUE);
  sit_column_view_column_set_resizable (column, TRUE);
  g_object_unref (column);

  g_signal_connect (toggle, "toggled", G_CALLBACK (toggle_cb), cv);

  sit_window_present (SIT_WINDOW (window));

  g_timeout_add (500, dump_sections, selection);

  while (g_list_model_get_n_items (sit_window_get_toplevels ()) > 0)
    g_main_context_iteration (NULL, FALSE);

  g_object_unref (selection);

  return 0;
}
