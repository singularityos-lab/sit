#include <sit/sit.h>
#include <glib/gstdio.h>

typedef struct {
  SitListBoxRow parent;
  SitWidget *box;
  SitWidget *revealer;
  SitWidget *check;
} SelectableRow;

typedef struct {
  SitListBoxRowClass parent_class;
} SelectableRowClass;

static GType selectable_row_get_type (void);
G_DEFINE_TYPE (SelectableRow, selectable_row, SIT_TYPE_LIST_BOX_ROW)

static void
selectable_row_init (SelectableRow *row)
{
  row->box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);  
  row->revealer = sit_revealer_new ();
  sit_revealer_set_transition_type (SIT_REVEALER (row->revealer), SIT_REVEALER_TRANSITION_TYPE_SLIDE_RIGHT);
  row->check = sit_check_button_new ();
  sit_widget_set_margin_start (row->check, 10);
  sit_widget_set_margin_end (row->check, 10);
  sit_widget_set_margin_top (row->check, 10);
  sit_widget_set_margin_bottom (row->check, 10);

  sit_list_box_row_set_child (SIT_LIST_BOX_ROW (row), row->box);
  sit_box_append (SIT_BOX (row->box), row->revealer);
  sit_revealer_set_child (SIT_REVEALER (row->revealer), row->check);
}

static void
selectable_row_add (SelectableRow *row, SitWidget *child)
{
  sit_box_append (SIT_BOX (row->box), child);
}

static void
update_selectable (SitWidget *widget)
{
  SelectableRow *row = (SelectableRow *)widget;
  SitListBox *list;

  list = SIT_LIST_BOX (sit_widget_get_parent (widget));

  if (sit_list_box_get_selection_mode (list) != SIT_SELECTION_NONE)
    sit_revealer_set_reveal_child (SIT_REVEALER (row->revealer), TRUE);
  else
    sit_revealer_set_reveal_child (SIT_REVEALER (row->revealer), FALSE);
}

static void
update_selected (SitWidget *widget)
{
  SelectableRow *row = (SelectableRow *)widget;

  if (sit_list_box_row_is_selected (SIT_LIST_BOX_ROW (row)))
    {
      sit_check_button_set_active (SIT_CHECK_BUTTON (row->check), TRUE);
      sit_widget_unset_state_flags (widget, SIT_STATE_FLAG_SELECTED);
    }
  else
    sit_check_button_set_active (SIT_CHECK_BUTTON (row->check), FALSE);
}

static void
selectable_row_class_init (SelectableRowClass *class)
{
}

static SitWidget *
selectable_row_new (void)
{
  return SIT_WIDGET (g_object_new (selectable_row_get_type (), NULL));
}

static void
add_row (SitWidget *list, int i)
{
  SitWidget *row;
  SitWidget *label;
  char *text;

  row = selectable_row_new ();
  text = g_strdup_printf ("Docker %d", i);
  label = sit_label_new (text);
  sit_widget_set_halign (label, SIT_ALIGN_START);
  selectable_row_add ((SelectableRow*)row, label);
  g_free (text);

  sit_list_box_insert (SIT_LIST_BOX (list), row, -1);
}

static void
selection_mode_enter (SitButton *button, SitBuilder *builder)
{
  SitWidget *header;
  SitWidget *list;
  SitWidget *headerbutton;
  SitWidget *cancelbutton;
  SitWidget *selectbutton;
  SitWidget *titlestack;
  SitWidget *child;

  header = SIT_WIDGET (sit_builder_get_object (builder, "header"));
  list = SIT_WIDGET (sit_builder_get_object (builder, "list"));
  headerbutton = SIT_WIDGET (sit_builder_get_object (builder, "headerbutton"));
  cancelbutton = SIT_WIDGET (sit_builder_get_object (builder, "cancel-button"));
  selectbutton = SIT_WIDGET (sit_builder_get_object (builder, "select-button"));
  titlestack = SIT_WIDGET (sit_builder_get_object (builder, "titlestack"));
 
  sit_widget_add_css_class (header, "selection-mode");
  sit_header_bar_set_show_title_buttons (SIT_HEADER_BAR (header), FALSE);
  sit_widget_set_visible (headerbutton, FALSE);
  sit_widget_set_visible (selectbutton, FALSE);
  sit_widget_set_visible (cancelbutton, TRUE);
  sit_stack_set_visible_child_name (SIT_STACK (titlestack), "selection");

  sit_list_box_set_activate_on_single_click (SIT_LIST_BOX (list), FALSE);
  sit_list_box_set_selection_mode (SIT_LIST_BOX (list), SIT_SELECTION_MULTIPLE);
  for (child = sit_widget_get_first_child (list);
       child != NULL;
       child = sit_widget_get_next_sibling (child))
    update_selectable (child);
}

static void
selection_mode_leave (SitButton *button, SitBuilder *builder)
{
  SitWidget *header;
  SitWidget *list;
  SitWidget *headerbutton;
  SitWidget *cancelbutton;
  SitWidget *selectbutton;
  SitWidget *titlestack;
  SitWidget *child;

  header = SIT_WIDGET (sit_builder_get_object (builder, "header"));
  list = SIT_WIDGET (sit_builder_get_object (builder, "list"));
  headerbutton = SIT_WIDGET (sit_builder_get_object (builder, "headerbutton"));
  cancelbutton = SIT_WIDGET (sit_builder_get_object (builder, "cancel-button"));
  selectbutton = SIT_WIDGET (sit_builder_get_object (builder, "select-button"));
  titlestack = SIT_WIDGET (sit_builder_get_object (builder, "titlestack"));

  sit_widget_remove_css_class (header, "selection-mode");
  sit_header_bar_set_show_title_buttons (SIT_HEADER_BAR (header), TRUE);
  sit_widget_set_visible (headerbutton, TRUE);
  sit_widget_set_visible (selectbutton, TRUE);
  sit_widget_set_visible (cancelbutton, FALSE);
  sit_stack_set_visible_child_name (SIT_STACK (titlestack), "title");

  sit_list_box_set_activate_on_single_click (SIT_LIST_BOX (list), TRUE);
  sit_list_box_set_selection_mode (SIT_LIST_BOX (list), SIT_SELECTION_NONE);
  for (child = sit_widget_get_first_child (list);
       child != NULL;
       child = sit_widget_get_next_sibling (child))
    update_selectable (child);
}

static void
select_all (GAction *action, GVariant *param, SitWidget *list)
{
  sit_list_box_select_all (SIT_LIST_BOX (list));
}

static void
select_none (GAction *action, GVariant *param, SitWidget *list)
{
  sit_list_box_unselect_all (SIT_LIST_BOX (list));
}

static void
selected_rows_changed (SitListBox *list)
{
  SitWidget *child;

  for (child = sit_widget_get_first_child (SIT_WIDGET (list));
       child != NULL;
       child = sit_widget_get_next_sibling (child))
    update_selected (child);
}

int
main (int argc, char *argv[])
{
  SitBuilder *builder;
  SitWidget *window;
  SitWidget *list;
  SitWidget *button;
  int i;
  GSimpleActionGroup *group;
  GSimpleAction *action;

#ifdef SIT_SRCDIR
  g_chdir (SIT_SRCDIR);
#endif

  sit_init ();

  builder = sit_builder_new_from_file ("selectionmode.ui");
  window = SIT_WIDGET (sit_builder_get_object (builder, "window"));
  list = SIT_WIDGET (sit_builder_get_object (builder, "list"));

  group = g_simple_action_group_new ();
  action = g_simple_action_new ("select-all", NULL);
  g_signal_connect (action, "activate", G_CALLBACK (select_all), list);
  g_action_map_add_action (G_ACTION_MAP (group), G_ACTION (action));

  action = g_simple_action_new ("select-none", NULL);
  g_signal_connect (action, "activate", G_CALLBACK (select_none), list);
  g_action_map_add_action (G_ACTION_MAP (group), G_ACTION (action));

  sit_widget_insert_action_group (window, "win", G_ACTION_GROUP (group));

  for (i = 0; i < 10; i++)
    add_row (list, i);

  button = SIT_WIDGET (sit_builder_get_object (builder, "select-button"));
  g_signal_connect (button, "clicked", G_CALLBACK (selection_mode_enter), builder);
  button = SIT_WIDGET (sit_builder_get_object (builder, "cancel-button"));
  g_signal_connect (button, "clicked", G_CALLBACK (selection_mode_leave), builder);

  g_signal_connect (list, "selected-rows-changed", G_CALLBACK (selected_rows_changed), NULL);

  sit_window_present (SIT_WINDOW (window));
 
  while (TRUE)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
