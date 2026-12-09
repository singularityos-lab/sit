#include <sit/sit.h>

typedef struct
{
  SitApplication parent_instance;
} TestApp;

typedef SitApplicationClass TestAppClass;

static GType test_app_get_type (void);
G_DEFINE_TYPE (TestApp, test_app, SIT_TYPE_APPLICATION)

static SitWidget *create_row (const char *label);

static void
activate_first_row (GSimpleAction *simple,
                    GVariant      *parameter,
                    gpointer       user_data)
{
  const char *text = "First row activated (no parameter action)";

  g_print ("%s\n", text);
  sit_label_set_label (SIT_LABEL (user_data), text);
}

static void
activate_print_string (GSimpleAction *simple,
                       GVariant      *parameter,
                       gpointer       user_data)
{
  const char *text = g_variant_get_string (parameter, NULL);

  g_print ("%s\n", text);
  sit_label_set_label (SIT_LABEL (user_data), text);
}

static void
activate_print_int (GSimpleAction *simple,
                    GVariant      *parameter,
                    gpointer       user_data)
{
  const int value = g_variant_get_int32 (parameter);
  char *text;

  text = g_strdup_printf ("Row %d activated (int action)", value);

  g_print ("%s\n", text);
  sit_label_set_label (SIT_LABEL (user_data), text);
}

static void
row_without_gaction_activated_cb (SitListBox    *list,
                                  SitListBoxRow *row,
                                  gpointer       user_data)
{
  int index = sit_list_box_row_get_index (row);
  char *text;

  text = g_strdup_printf ("Row %d activated (signal based)", index);

  g_print ("%s\n", text);
  sit_label_set_label (SIT_LABEL (user_data), text);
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
  SitWidget *row_content, *label;

  row_content = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);

  label = sit_label_new (text);
  sit_box_append (SIT_BOX (row_content), label);

  return row_content;
}

static void
new_window (GApplication *app)
{
  SitWidget *window, *grid, *sw, *list, *label;
  GSimpleAction *action;

  SitWidget *row_content;
  SitListBoxRow *row;

  int i;
  char *text, *text2;

  window = sit_application_window_new (SIT_APPLICATION (app));
  sit_window_set_default_size (SIT_WINDOW (window), 300, 300);

  /* widget creation */
  grid = sit_grid_new ();
  sit_window_set_child (SIT_WINDOW (window), grid);
  sw = sit_scrolled_window_new ();
  sit_widget_set_hexpand (SIT_WIDGET (sw), true);
  sit_widget_set_vexpand (SIT_WIDGET (sw), true);
  sit_grid_attach (SIT_GRID (grid), sw, 0, 0, 1, 1);

  list = sit_list_box_new ();
  sit_list_box_set_selection_mode (SIT_LIST_BOX (list), SIT_SELECTION_NONE);
  sit_list_box_set_header_func (SIT_LIST_BOX (list), add_separator, NULL, NULL);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), list);

  label = sit_label_new ("No row activated");
  sit_grid_attach (SIT_GRID (grid), label, 0, 1, 1, 1);

  /* no parameter action row */
  action = g_simple_action_new ("first-row-action", NULL);
  g_action_map_add_action (G_ACTION_MAP (window), G_ACTION (action));

  row_content = create_row ("First row (no parameter action)");
  sit_list_box_insert (SIT_LIST_BOX (list), row_content, -1);

  row = sit_list_box_get_row_at_index (SIT_LIST_BOX (list), 0);
  sit_actionable_set_action_name (SIT_ACTIONABLE (row), "win.first-row-action");

  g_signal_connect (action, "activate", (GCallback) activate_first_row, label);

  /* string action rows */
  action = g_simple_action_new ("print-string", G_VARIANT_TYPE_STRING);
  g_action_map_add_action (G_ACTION_MAP (window), G_ACTION (action));

  for (i = 1; i < 3; i++)
    {
      text = g_strdup_printf ("Row %d (string action)", i);
      row_content = create_row (text);
      sit_list_box_insert (SIT_LIST_BOX (list), row_content, -1);

      row = sit_list_box_get_row_at_index (SIT_LIST_BOX (list), i);
      text2 = g_strdup_printf ("Row %d activated (string action)", i);
      sit_actionable_set_action_target (SIT_ACTIONABLE (row), "s", text2);
      sit_actionable_set_action_name (SIT_ACTIONABLE (row), "win.print-string");
    }

  g_signal_connect (action, "activate", (GCallback) activate_print_string, label);

  /* int action rows */
  action = g_simple_action_new ("print-int", G_VARIANT_TYPE_INT32);
  g_action_map_add_action (G_ACTION_MAP (window), G_ACTION (action));

  for (i = 3; i < 5; i++)
    {
      text = g_strdup_printf ("Row %d (int action)", i);
      row_content = create_row (text);
      sit_list_box_insert (SIT_LIST_BOX (list), row_content, -1);

      row = sit_list_box_get_row_at_index (SIT_LIST_BOX (list), i);
      sit_actionable_set_action_target (SIT_ACTIONABLE (row), "i", i);
      sit_actionable_set_action_name (SIT_ACTIONABLE (row), "win.print-int");
    }

  g_signal_connect (action, "activate", (GCallback) activate_print_int, label);

  /* signal based row */
  for (i = 5; i < 7; i++)
    {
      text = g_strdup_printf ("Row %d (signal based)", i);
      row_content = create_row (text);
      sit_list_box_insert (SIT_LIST_BOX (list), row_content, -1);
    }

  g_signal_connect (list, "row-activated",
                    G_CALLBACK (row_without_gaction_activated_cb), label);

  /* let the show begin */
  sit_window_present (SIT_WINDOW (window));
}

static void
test_app_activate (GApplication *application)
{
  new_window (application);
}

static void
test_app_init (TestApp *app)
{
}

static void
test_app_class_init (TestAppClass *class)
{
  G_APPLICATION_CLASS (class)->activate = test_app_activate;
}

static TestApp *
test_app_new (void)
{
  TestApp *test_app;

  g_set_application_name ("Test List 4");

  test_app = g_object_new (test_app_get_type (),
                           "application-id", "org.sinty.sit.testlist4",
                           "flags", G_APPLICATION_DEFAULT_FLAGS,
                           NULL);

  return test_app;
}

int
main (int argc, char **argv)
{
  TestApp *test_app;
  int status;

  test_app = test_app_new ();
  status = g_application_run (G_APPLICATION (test_app), argc, argv);

  g_object_unref (test_app);
  return status;
}
