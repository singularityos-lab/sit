#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static SitContentProvider *
prepare (SitDragSource *source,
         double         x,
         double         y,
         SitWidget     *row)
{
  return sit_content_provider_new_typed (SIT_TYPE_LIST_BOX_ROW, row);
}

static void
drag_begin (SitDragSource *source,
            SitDragOperation       *drag,
            SitWidget      *widget)
{
  SitWidget *row;
  SitAllocation alloc;
  SitPaintable *paintable;
  double x, y;

  row = sit_widget_get_ancestor (widget, SIT_TYPE_LIST_BOX_ROW);
  sit_widget_get_allocation (row, &alloc);

  paintable = sit_widget_paintable_new (row);
  sit_widget_translate_coordinates (widget, row, 0, 0, &x, &y);
  sit_drag_source_set_icon (source, paintable, -x, -y);

  g_object_unref (paintable);
}

static gboolean
drag_drop (SitDropTarget *dest,
           const GValue  *value,
           double         x,
           double         y,
           gpointer       data)
{
  SitWidget *target = data;
  SitWidget *source;
  int pos;

  source = g_value_get_object (value);
  if (source == NULL)
    return FALSE;

  pos = sit_list_box_row_get_index (SIT_LIST_BOX_ROW (target));
  if (source == target)
    return FALSE;

  g_object_ref (source);
  sit_box_remove (SIT_BOX (sit_widget_get_parent (source)), source);
  sit_list_box_insert (SIT_LIST_BOX (sit_widget_get_parent (target)), source, pos);
  g_object_unref (source);

  return TRUE;
}

static SitWidget *
create_row (const char *text)
{
  SitWidget *row, *box, *label, *image;
  SitDragSource *source;
  SitDropTarget *dest;

  row = sit_list_box_row_new (); 
  image = sit_image_new_from_icon_name ("open-menu-symbolic");
  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
  g_object_set (box, "margin-start", 10, "margin-end", 10, NULL);
  label = sit_label_new (text);
  sit_list_box_row_set_child (SIT_LIST_BOX_ROW (row), box);
  sit_widget_set_hexpand (label, TRUE);
  sit_box_append (SIT_BOX (box), label);
  sit_box_append (SIT_BOX (box), image);

  source = sit_drag_source_new ();
  sit_drag_source_set_actions (source, SIT_ACTION_MOVE);
  g_signal_connect (source, "drag-begin", G_CALLBACK (drag_begin), image);
  g_signal_connect (source, "prepare", G_CALLBACK (prepare), row);
  sit_widget_add_controller (image, SIT_EVENT_CONTROLLER (source));

  dest = sit_drop_target_new (SIT_TYPE_LIST_BOX_ROW, SIT_ACTION_MOVE);
  g_signal_connect (dest, "drop", G_CALLBACK (drag_drop), row);
  sit_widget_add_controller (SIT_WIDGET (row), SIT_EVENT_CONTROLLER (dest));

  return row;
}

static void
on_row_activated (SitListBox *self,
                  SitWidget  *child)
{
  const char *id;
  id = g_object_get_data (G_OBJECT (sit_list_box_row_get_child (SIT_LIST_BOX_ROW (child))), "id");
  g_message ("Row activated %p: %s", child, id);
}

static void
on_selected_children_changed (SitListBox *self)
{
  g_message ("Selection changed");
}

static void
selection_mode_changed (SitComboBox *combo, gpointer data)
{
  SitListBox *list = data;

  sit_list_box_set_selection_mode (list, sit_combo_box_get_active (combo));
}

static const char *css =
  ".during-dnd { "
  "  background: white; "
  "  border: 1px solid black; "
  "}";

int
main (int argc, char *argv[])
{
  SitWidget *window, *list, *sw, *row;
  SitWidget *hbox, *vbox, *combo, *button;
  int i;
  char *text;
  SitCssProvider *provider;

  sit_init ();

  provider = sit_css_provider_new ();
  sit_css_provider_load_from_data (provider, css, -1);
  sit_style_context_add_provider_for_display (sit_display_get_default (), SIT_STYLE_PROVIDER (provider), 800);
  window = sit_window_new ();
  sit_window_set_default_size (SIT_WINDOW (window), -1, 300);

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 12);
  sit_window_set_child (SIT_WINDOW (window), hbox);
  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 6);
  sit_widget_set_margin_start (vbox, 12);
  sit_widget_set_margin_end (vbox, 12);
  sit_widget_set_margin_top (vbox, 12);
  sit_widget_set_margin_bottom (vbox, 12);
  sit_box_append (SIT_BOX (hbox), vbox);

  list = sit_list_box_new ();
  sit_list_box_set_selection_mode (SIT_LIST_BOX (list), SIT_SELECTION_NONE);

  g_signal_connect (list, "row-activated", G_CALLBACK (on_row_activated), NULL);
  g_signal_connect (list, "selected-rows-changed", G_CALLBACK (on_selected_children_changed), NULL);

  sw = sit_scrolled_window_new ();
  sit_widget_set_hexpand (sw, TRUE);
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (sw), SIT_POLICY_NEVER, SIT_POLICY_ALWAYS);
  sit_box_append (SIT_BOX (hbox), sw);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), list);

  button = sit_check_button_new_with_label ("Activate on single click");
  g_object_bind_property (list, "activate-on-single-click",
                          button, "active",
                          G_BINDING_BIDIRECTIONAL | G_BINDING_SYNC_CREATE);
  sit_box_append (SIT_BOX (vbox), button);

  combo = sit_combo_box_text_new ();
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "None");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "Single");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "Browse");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "Multiple");
  g_signal_connect (combo, "changed", G_CALLBACK (selection_mode_changed), list);
  sit_box_append (SIT_BOX (vbox), combo);
  sit_combo_box_set_active (SIT_COMBO_BOX (combo), sit_list_box_get_selection_mode (SIT_LIST_BOX (list)));

  for (i = 0; i < 20; i++)
    {
      text = g_strdup_printf ("Row %d", i);
      row = create_row (text);
      sit_list_box_insert (SIT_LIST_BOX (list), row, -1);
    }

  sit_window_present (SIT_WINDOW (window));

  while (TRUE)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
