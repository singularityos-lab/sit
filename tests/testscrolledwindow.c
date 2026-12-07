#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static void
horizontal_policy_changed (SitComboBox *combo_box,
			   SitViewport *viewport)
{
  SitScrollablePolicy policy = sit_combo_box_get_active (combo_box);

  sit_scrollable_set_hscroll_policy (SIT_SCROLLABLE (viewport), policy);
}

static void
vertical_policy_changed (SitComboBox *combo_box,
			 SitViewport *viewport)
{
  SitScrollablePolicy policy = sit_combo_box_get_active (combo_box);

  sit_scrollable_set_vscroll_policy (SIT_SCROLLABLE (viewport), policy);
}

static void
content_width_changed (SitSpinButton *spin_button,
                       gpointer       data)
{
  SitScrolledWindow *swindow = data;
  double value;

  value = sit_spin_button_get_value (spin_button);
  sit_scrolled_window_set_min_content_width (swindow, (int)value);
}

static void
content_height_changed (SitSpinButton *spin_button,
                        gpointer       data)
{
  SitScrolledWindow *swindow = data;
  double value;

  value = sit_spin_button_get_value (spin_button);
  sit_scrolled_window_set_min_content_height (swindow, (int)value);
}

static void
kinetic_scrolling_changed (SitToggleButton *toggle_button,
                           gpointer         data)
{
  SitScrolledWindow *swindow = data;
  gboolean enabled = sit_toggle_button_get_active (toggle_button);

  sit_scrolled_window_set_kinetic_scrolling (swindow, enabled);
}

static void
add_row (SitButton  *button,
         SitListBox *listbox)
{
  SitWidget *row;

  row = g_object_new (SIT_TYPE_LIST_BOX_ROW, NULL);
  sit_list_box_row_set_child (SIT_LIST_BOX_ROW (row), sit_label_new ("test"));
  sit_list_box_insert (SIT_LIST_BOX (listbox), row, -1);
}

static void
remove_row (SitButton  *button,
            SitListBox *listbox)
{
  SitWidget *last;

  last = sit_widget_get_last_child (SIT_WIDGET (listbox));
  if (last)
    sit_list_box_remove (SIT_LIST_BOX (listbox), last);
}

static void
scrollable_policy (void)
{
  SitWidget *window, *swindow, *hbox, *vbox, *frame, *cntl, *listbox;
  SitWidget *viewport, *label, *expander, *widget, *popover;

  window = sit_window_new ();
  hbox   = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 2);
  vbox   = sit_box_new (SIT_ORIENTATION_VERTICAL, 6);

  sit_window_set_child (SIT_WINDOW (window), hbox);
  sit_box_append (SIT_BOX (hbox), vbox);

  frame = sit_frame_new ("Scrolled Window");
  sit_widget_set_hexpand (frame, TRUE);
  sit_box_append (SIT_BOX (hbox), frame);

  swindow = sit_scrolled_window_new ();
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (swindow),
                                  SIT_POLICY_AUTOMATIC, SIT_POLICY_AUTOMATIC);

  sit_frame_set_child (SIT_FRAME (frame), swindow);

  viewport = sit_viewport_new (NULL, NULL);
  label = sit_label_new ("Here is a wrapping label with a minimum width-chars of 40 and "
			 "a natural max-width-chars of 100 to demonstrate the usage of "
			 "scrollable widgets \"hscroll-policy\" and \"vscroll-policy\" "
			 "properties. Note also that when playing with the window height, "
			 "one can observe that the vscrollbar disappears as soon as there "
			 "is enough height to fit the content vertically if the window were "
			 "to be allocated a width without a vscrollbar present");

  sit_label_set_wrap (SIT_LABEL (label), TRUE);
  sit_label_set_width_chars  (SIT_LABEL (label), 40);
  sit_label_set_max_width_chars  (SIT_LABEL (label), 100);

  sit_viewport_set_child (SIT_VIEWPORT (viewport), label);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (swindow), viewport);

  /* Add controls here */
  expander = sit_expander_new ("Controls");
  sit_expander_set_expanded (SIT_EXPANDER (expander), TRUE);
  cntl = sit_box_new (SIT_ORIENTATION_VERTICAL, 2);
  sit_expander_set_child (SIT_EXPANDER (expander), cntl);
  sit_box_append (SIT_BOX (vbox), expander);

  /* Add Horizontal policy control here */
  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 2);

  widget = sit_label_new ("hscroll-policy");
  sit_widget_set_hexpand (widget, TRUE);
  sit_box_append (SIT_BOX (hbox), widget);

  widget = sit_combo_box_text_new ();
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (widget), "Minimum");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (widget), "Natural");
  sit_combo_box_set_active (SIT_COMBO_BOX (widget), 0);
  sit_widget_set_hexpand (widget, TRUE);

  sit_box_append (SIT_BOX (hbox), widget);
  sit_box_append (SIT_BOX (cntl), hbox);

  g_signal_connect (G_OBJECT (widget), "changed",
                    G_CALLBACK (horizontal_policy_changed), viewport);

  /* Add Vertical policy control here */
  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 2);

  widget = sit_label_new ("vscroll-policy");
  sit_widget_set_hexpand (widget, TRUE);
  sit_box_append (SIT_BOX (hbox), widget);

  widget = sit_combo_box_text_new ();
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (widget), "Minimum");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (widget), "Natural");
  sit_combo_box_set_active (SIT_COMBO_BOX (widget), 0);
  sit_widget_set_hexpand (widget, TRUE);

  sit_box_append (SIT_BOX (hbox), widget);
  sit_box_append (SIT_BOX (cntl), hbox);

  g_signal_connect (G_OBJECT (widget), "changed",
                    G_CALLBACK (vertical_policy_changed), viewport);

  /* Content size controls */
  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 2);

  widget = sit_label_new ("min-content-width");
  sit_widget_set_hexpand (widget, TRUE);
  sit_box_append (SIT_BOX (hbox), widget);

  widget = sit_spin_button_new_with_range (100.0, 1000.0, 10.0);
  sit_widget_set_hexpand (widget, TRUE);
  sit_box_append (SIT_BOX (hbox), widget);
  sit_box_append (SIT_BOX (cntl), hbox);

  g_signal_connect (G_OBJECT (widget), "value-changed",
                    G_CALLBACK (content_width_changed), swindow);

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 2);

  widget = sit_label_new ("min-content-height");
  sit_widget_set_hexpand (widget, TRUE);
  sit_box_append (SIT_BOX (hbox), widget);

  widget = sit_spin_button_new_with_range (100.0, 1000.0, 10.0);
  sit_widget_set_hexpand (widget, TRUE);
  sit_box_append (SIT_BOX (hbox), widget);
  sit_box_append (SIT_BOX (cntl), hbox);

  g_signal_connect (G_OBJECT (widget), "value-changed",
                    G_CALLBACK (content_height_changed), swindow);

  /* Add Kinetic scrolling control here */
  widget = sit_check_button_new_with_label ("Kinetic scrolling");
  sit_widget_set_hexpand (widget, TRUE);
  sit_box_append (SIT_BOX (cntl), widget);
  g_signal_connect (G_OBJECT (widget), "toggled",
                    G_CALLBACK (kinetic_scrolling_changed), swindow);

  sit_window_present (SIT_WINDOW (window));

  /* Popover */
  popover = sit_popover_new ();

  widget = sit_menu_button_new ();
  sit_menu_button_set_popover (SIT_MENU_BUTTON (widget), popover);
  sit_menu_button_set_label (SIT_MENU_BUTTON (widget), "Popover");
  sit_box_append (SIT_BOX (cntl), widget);

  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 6);
  sit_popover_set_child (SIT_POPOVER (popover), vbox);

  /* Popover's scrolled window */
  swindow = sit_scrolled_window_new ();
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (swindow),
                                  SIT_POLICY_AUTOMATIC, SIT_POLICY_AUTOMATIC);

    sit_box_append (SIT_BOX (vbox), swindow);

  /* Listbox */
  listbox = sit_list_box_new ();
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (swindow), listbox);

  /* Min content */
  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 2);

  widget = sit_label_new ("min-content-width");
  sit_widget_set_hexpand (widget, TRUE);
  sit_box_append (SIT_BOX (hbox), widget);

  widget = sit_spin_button_new_with_range (0.0, 150.0, 10.0);
  sit_widget_set_hexpand (widget, TRUE);
  sit_box_append (SIT_BOX (hbox), widget);

  g_object_bind_property (sit_spin_button_get_adjustment (SIT_SPIN_BUTTON (widget)),
                          "value",
                          swindow,
                          "min-content-width",
                          G_BINDING_DEFAULT | G_BINDING_SYNC_CREATE);

  widget = sit_label_new ("min-content-height");
  sit_widget_set_hexpand (widget, TRUE);
  sit_box_append (SIT_BOX (hbox), widget);


  widget = sit_spin_button_new_with_range (0.0, 150.0, 10.0);
  sit_widget_set_hexpand (widget, TRUE);
  sit_box_append (SIT_BOX (hbox), widget);
  sit_box_append (SIT_BOX (vbox), hbox);

  g_object_bind_property (sit_spin_button_get_adjustment (SIT_SPIN_BUTTON (widget)),
                          "value",
                          swindow,
                          "min-content-height",
                          G_BINDING_DEFAULT | G_BINDING_SYNC_CREATE);

  /* Max content */
  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 2);

  widget = sit_label_new ("max-content-width");
  sit_widget_set_hexpand (widget, TRUE);
  sit_box_append (SIT_BOX (hbox), widget);

  widget = sit_spin_button_new_with_range (250.0, 1000.0, 10.0);
  sit_widget_set_hexpand (widget, TRUE);
  sit_box_append (SIT_BOX (hbox), widget);

  g_object_bind_property (sit_spin_button_get_adjustment (SIT_SPIN_BUTTON (widget)),
                          "value",
                          swindow,
                          "max-content-width",
                          G_BINDING_DEFAULT | G_BINDING_SYNC_CREATE);

  widget = sit_label_new ("max-content-height");
  sit_widget_set_hexpand (widget, TRUE);
  sit_box_append (SIT_BOX (hbox), widget);

  widget = sit_spin_button_new_with_range (250.0, 1000.0, 10.0);
  sit_widget_set_hexpand (widget, TRUE);
  sit_box_append (SIT_BOX (hbox), widget);
  sit_box_append (SIT_BOX (vbox), hbox);

  g_object_bind_property (sit_spin_button_get_adjustment (SIT_SPIN_BUTTON (widget)),
                          "value",
                          swindow,
                          "max-content-height",
                          G_BINDING_DEFAULT | G_BINDING_SYNC_CREATE);

  /* Add and Remove buttons */
  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 2);

  widget = sit_button_new_with_label ("Remove");
  sit_widget_set_hexpand (widget, TRUE);
  sit_box_append (SIT_BOX (hbox), widget);

  g_signal_connect (widget, "clicked",
                    G_CALLBACK (remove_row), listbox);

  widget = sit_button_new_with_label ("Add");
  sit_widget_set_hexpand (widget, TRUE);
  sit_box_append (SIT_BOX (hbox), widget);
  sit_box_append (SIT_BOX (vbox), hbox);

  g_signal_connect (widget, "clicked",
                    G_CALLBACK (add_row), listbox);
}


int
main (int argc, char *argv[])
{
  sit_init ();

  scrollable_policy ();

  while (TRUE)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
