#include <sit/sit.h>

int
main (int argc,
      char ** argv)
{
  SitWidget *window, *revealer, *box, *widget, *entry;

  sit_init ();

  window = sit_window_new ();
  sit_widget_set_size_request (window, 300, 300);

  box = sit_grid_new ();
  sit_window_set_child (SIT_WINDOW (window), box);

  widget = sit_label_new ("Some filler text to avoid\nresizing of the window");
  sit_widget_set_margin_top (widget, 10);
  sit_widget_set_margin_bottom (widget, 10);
  sit_widget_set_margin_start (widget, 10);
  sit_widget_set_margin_end (widget, 10);
  sit_grid_attach (SIT_GRID (box), widget, 1, 1, 1, 1);

  widget = sit_label_new ("Some filler text to avoid\nresizing of the window");
  sit_widget_set_margin_top (widget, 10);
  sit_widget_set_margin_bottom (widget, 10);
  sit_widget_set_margin_start (widget, 10);
  sit_widget_set_margin_end (widget, 10);
  sit_grid_attach (SIT_GRID (box), widget, 4, 4, 1, 1);

  widget = sit_toggle_button_new_with_label ("None");
  sit_grid_attach (SIT_GRID (box), widget, 0, 0, 1, 1);
  revealer = sit_revealer_new ();
  sit_widget_set_halign (revealer, SIT_ALIGN_START);
  sit_widget_set_valign (revealer, SIT_ALIGN_START);
  entry = sit_entry_new ();
  sit_editable_set_text (SIT_EDITABLE (entry), "00000");
  sit_revealer_set_child (SIT_REVEALER (revealer), entry);
  g_object_bind_property (widget, "active", revealer, "reveal-child", 0);
  sit_revealer_set_transition_type (SIT_REVEALER (revealer), SIT_REVEALER_TRANSITION_TYPE_NONE);
  sit_revealer_set_transition_duration (SIT_REVEALER (revealer), 2000);
  sit_grid_attach (SIT_GRID (box), revealer, 1, 0, 1, 1);

  widget = sit_toggle_button_new_with_label ("Fade");
  sit_grid_attach (SIT_GRID (box), widget, 5, 5, 1, 1);
  revealer = sit_revealer_new ();
  sit_widget_set_halign (revealer, SIT_ALIGN_END);
  sit_widget_set_valign (revealer, SIT_ALIGN_END);
  entry = sit_entry_new ();
  sit_editable_set_text (SIT_EDITABLE (entry), "00000");
  sit_revealer_set_child (SIT_REVEALER (revealer), entry);
  g_object_bind_property (widget, "active", revealer, "reveal-child", 0);
  sit_revealer_set_transition_type (SIT_REVEALER (revealer), SIT_REVEALER_TRANSITION_TYPE_CROSSFADE);
  sit_revealer_set_transition_duration (SIT_REVEALER (revealer), 2000);
  sit_grid_attach (SIT_GRID (box), revealer, 4, 5, 1, 1);

  widget = sit_toggle_button_new_with_label ("Slide");
  sit_grid_attach (SIT_GRID (box), widget, 0, 2, 1, 1);
  revealer = sit_revealer_new ();
  sit_widget_set_hexpand (revealer, TRUE);
  sit_widget_set_halign (revealer, SIT_ALIGN_START);
  entry = sit_entry_new ();
  sit_editable_set_text (SIT_EDITABLE (entry), "12345");
  sit_revealer_set_child (SIT_REVEALER (revealer), entry);
  g_object_bind_property (widget, "active", revealer, "reveal-child", 0);
  sit_revealer_set_transition_type (SIT_REVEALER (revealer), SIT_REVEALER_TRANSITION_TYPE_SLIDE_RIGHT);
  sit_revealer_set_transition_duration (SIT_REVEALER (revealer), 2000);
  sit_grid_attach (SIT_GRID (box), revealer, 1, 2, 1, 1);

  widget = sit_toggle_button_new_with_label ("Swing");
  sit_widget_set_valign (widget, SIT_ALIGN_START);
  sit_grid_attach (SIT_GRID (box), widget, 0, 3, 1, 1);
  revealer = sit_revealer_new ();
  sit_widget_set_hexpand (revealer, TRUE);
  sit_widget_set_halign (revealer, SIT_ALIGN_START);
  sit_widget_set_valign (revealer, SIT_ALIGN_START);
  entry = sit_entry_new ();
  sit_editable_set_text (SIT_EDITABLE (entry), "12345");
  sit_revealer_set_child (SIT_REVEALER (revealer), entry);
  g_object_bind_property (widget, "active", revealer, "reveal-child", 0);
  sit_revealer_set_transition_type (SIT_REVEALER (revealer), SIT_REVEALER_TRANSITION_TYPE_SWING_RIGHT);
  sit_revealer_set_transition_duration (SIT_REVEALER (revealer), 2000);
  sit_grid_attach (SIT_GRID (box), revealer, 1, 3, 1, 1);

  widget = sit_toggle_button_new_with_label ("Slide");
  sit_grid_attach (SIT_GRID (box), widget, 2, 0, 1, 1);
  revealer = sit_revealer_new ();
  sit_widget_set_vexpand (revealer, TRUE);
  sit_widget_set_valign (revealer, SIT_ALIGN_START);
  entry = sit_entry_new ();
  sit_editable_set_text (SIT_EDITABLE (entry), "23456");
  sit_revealer_set_child (SIT_REVEALER (revealer), entry);
  g_object_bind_property (widget, "active", revealer, "reveal-child", 0);
  sit_revealer_set_transition_type (SIT_REVEALER (revealer), SIT_REVEALER_TRANSITION_TYPE_SLIDE_DOWN);
  sit_revealer_set_transition_duration (SIT_REVEALER (revealer), 2000);
  sit_grid_attach (SIT_GRID (box), revealer, 2, 1, 1, 1);

  widget = sit_toggle_button_new_with_label ("Swing");
  sit_grid_attach (SIT_GRID (box), widget, 3, 0, 1, 1);
  revealer = sit_revealer_new ();
  sit_widget_set_vexpand (revealer, TRUE);
  sit_widget_set_valign (revealer, SIT_ALIGN_START);
  entry = sit_entry_new ();
  sit_editable_set_text (SIT_EDITABLE (entry), "23456");
  sit_revealer_set_child (SIT_REVEALER (revealer), entry);
  g_object_bind_property (widget, "active", revealer, "reveal-child", 0);
  sit_revealer_set_transition_type (SIT_REVEALER (revealer), SIT_REVEALER_TRANSITION_TYPE_SWING_DOWN);
  sit_revealer_set_transition_duration (SIT_REVEALER (revealer), 2000);
  sit_grid_attach (SIT_GRID (box), revealer, 3, 1, 1, 1);

  widget = sit_toggle_button_new_with_label ("Slide");
  sit_grid_attach (SIT_GRID (box), widget, 5, 2, 1, 1);
  revealer = sit_revealer_new ();
  sit_widget_set_hexpand (revealer, TRUE);
  sit_widget_set_halign (revealer, SIT_ALIGN_END);
  entry = sit_entry_new ();
  sit_editable_set_text (SIT_EDITABLE (entry), "34567");
  sit_revealer_set_child (SIT_REVEALER (revealer), entry);
  g_object_bind_property (widget, "active", revealer, "reveal-child", 0);
  sit_revealer_set_transition_type (SIT_REVEALER (revealer), SIT_REVEALER_TRANSITION_TYPE_SLIDE_LEFT);
  sit_revealer_set_transition_duration (SIT_REVEALER (revealer), 2000);
  sit_grid_attach (SIT_GRID (box), revealer, 4, 2, 1, 1);

  widget = sit_toggle_button_new_with_label ("Swing");
  sit_widget_set_valign (widget, SIT_ALIGN_START);
  sit_grid_attach (SIT_GRID (box), widget, 5, 3, 1, 1);
  revealer = sit_revealer_new ();
  sit_widget_set_hexpand (revealer, TRUE);
  sit_widget_set_halign (revealer, SIT_ALIGN_END);
  sit_widget_set_valign (revealer, SIT_ALIGN_START);
  entry = sit_entry_new ();
  sit_editable_set_text (SIT_EDITABLE (entry), "34567");
  sit_revealer_set_child (SIT_REVEALER (revealer), entry);
  g_object_bind_property (widget, "active", revealer, "reveal-child", 0);
  sit_revealer_set_transition_type (SIT_REVEALER (revealer), SIT_REVEALER_TRANSITION_TYPE_SWING_LEFT);
  sit_revealer_set_transition_duration (SIT_REVEALER (revealer), 2000);
  sit_grid_attach (SIT_GRID (box), revealer, 4, 3, 1, 1);

  widget = sit_toggle_button_new_with_label ("Slide");
  sit_grid_attach (SIT_GRID (box), widget, 2, 5, 1, 1);
  revealer = sit_revealer_new ();
  sit_widget_set_vexpand (revealer, TRUE);
  sit_widget_set_valign (revealer, SIT_ALIGN_END);
  entry = sit_entry_new ();
  sit_editable_set_text (SIT_EDITABLE (entry), "45678");
  sit_revealer_set_child (SIT_REVEALER (revealer), entry);
  g_object_bind_property (widget, "active", revealer, "reveal-child", 0);
  sit_revealer_set_transition_type (SIT_REVEALER (revealer), SIT_REVEALER_TRANSITION_TYPE_SLIDE_UP);
  sit_revealer_set_transition_duration (SIT_REVEALER (revealer), 2000);
  sit_grid_attach (SIT_GRID (box), revealer, 2, 4, 1, 1);

  widget = sit_toggle_button_new_with_label ("Swing");
  sit_grid_attach (SIT_GRID (box), widget, 3, 5, 1, 1);
  revealer = sit_revealer_new ();
  sit_widget_set_vexpand (revealer, TRUE);
  sit_widget_set_valign (revealer, SIT_ALIGN_END);
  entry = sit_entry_new ();
  sit_editable_set_text (SIT_EDITABLE (entry), "45678");
  sit_revealer_set_child (SIT_REVEALER (revealer), entry);
  g_object_bind_property (widget, "active", revealer, "reveal-child", 0);
  sit_revealer_set_transition_type (SIT_REVEALER (revealer), SIT_REVEALER_TRANSITION_TYPE_SWING_UP);
  sit_revealer_set_transition_duration (SIT_REVEALER (revealer), 2000);
  sit_grid_attach (SIT_GRID (box), revealer, 3, 4, 1, 1);

  sit_window_present (SIT_WINDOW (window));
  while (TRUE)
    g_main_context_iteration (NULL, TRUE);

  sit_window_destroy (SIT_WINDOW (window));

  return 0;
}
