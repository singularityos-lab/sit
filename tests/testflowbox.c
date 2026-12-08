/*
 * Copyright (C) 2010 Openismus GmbH
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library; if not, see <http://www.gnu.org/licenses/>.
 */

#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

enum {
  SIMPLE_ITEMS = 0,
  FOCUS_ITEMS,
  WRAPPY_ITEMS,
  IMAGE_ITEMS,
  BUTTON_ITEMS
};

#define INITIAL_HALIGN          SIT_ALIGN_FILL
#define INITIAL_VALIGN          SIT_ALIGN_START
#define INITIAL_MINIMUM_LENGTH  3
#define INITIAL_MAXIMUM_LENGTH  6
#define INITIAL_CSPACING        2
#define INITIAL_RSPACING        2
#define N_ITEMS 1000

static SitFlowBox    *the_flowbox       = NULL;
static int            items_type       = SIMPLE_ITEMS;

static void
populate_flowbox_simple (SitFlowBox *flowbox)
{
  SitWidget *widget, *frame;
  int i;

  for (i = 0; i < N_ITEMS; i++)
    {
      char *text = g_strdup_printf ("Item %02d", i);

      widget = sit_label_new (text);
      frame  = sit_frame_new (NULL);

      sit_frame_set_child (SIT_FRAME (frame), widget);

      g_object_set_data_full (G_OBJECT (frame), "id", (gpointer)g_strdup (text), g_free);
      sit_flow_box_insert (SIT_FLOW_BOX (flowbox), frame, -1);

      g_free (text);
    }
}

static void
populate_flowbox_focus (SitFlowBox *flowbox)
{
  SitWidget *widget, *frame, *box;
  int i;
  gboolean sensitive;

  for (i = 0; i < 200; i++)
    {
      sensitive = TRUE;
      frame = sit_frame_new (NULL);

      box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 6);
      sit_frame_set_child (SIT_FRAME (frame), box);

      widget = sit_label_new ("Label");
      sit_box_append (SIT_BOX (box), widget);

      switch (i % 4)
        {
        case 0:
          widget = sit_entry_new ();
          break;
        case 1:
          widget = sit_button_new_with_label ("Button");
          break;
        case 2:
          widget = sit_label_new ("bla");
          break;
        case 3:
          widget = sit_label_new ("bla");
          sensitive = FALSE;
          break;
        default:
          g_assert_not_reached ();
        }

      sit_box_append (SIT_BOX (box), widget);

      if (i % 5 == 0)
        sit_box_append (SIT_BOX (box), sit_switch_new ());

      sit_flow_box_insert (SIT_FLOW_BOX (flowbox), frame, -1);
      if (!sensitive)
        sit_widget_set_sensitive (sit_widget_get_parent (frame), FALSE);
    }
}

static void
populate_flowbox_buttons (SitFlowBox *flowbox)
{
  SitWidget *widget;
  int i;

  for (i = 0; i < 50; i++)
    {
      widget = sit_button_new_with_label ("Button");
      sit_flow_box_insert (SIT_FLOW_BOX (flowbox), widget, -1);
      widget = sit_widget_get_parent (widget);
      sit_widget_set_can_focus (widget, FALSE);
    }
}

static void
populate_flowbox_wrappy (SitFlowBox *flowbox)
{
  SitWidget *widget, *frame;
  int i;

  const char *strings[] = {
    "These are", "some wrappy label", "texts", "of various", "lengths.",
    "They should always be", "shown", "consecutively. Except it's",
    "hard to say", "where exactly the", "label", "will wrap", "and where exactly",
    "the actual", "container", "will wrap.", "This label is really really really long !",
    "Let's add some more", "labels to the",
    "mix. Just to", "make sure we", "got something to work", "with here."
  };

  for (i = 0; i < G_N_ELEMENTS (strings); i++)
    {
      widget = sit_label_new (strings[i]);
      frame  = sit_frame_new (NULL);

      sit_frame_set_child (SIT_FRAME (frame), widget);

      sit_label_set_wrap (SIT_LABEL (widget), TRUE);
      sit_label_set_wrap_mode (SIT_LABEL (widget), PANGO_WRAP_WORD);
      sit_label_set_width_chars (SIT_LABEL (widget), 10);
      g_object_set_data_full (G_OBJECT (frame), "id", (gpointer)g_strdup (strings[i]), g_free);

      sit_flow_box_insert (SIT_FLOW_BOX (flowbox), frame, -1);
    }
}

static void
populate_flowbox_images (SitFlowBox *flowbox)
{
  SitWidget *widget, *image, *label;
  int i;

  for (i = 0; i < N_ITEMS; i++)
    {
      char *text = g_strdup_printf ("Item %02d", i);

      widget = sit_box_new (SIT_ORIENTATION_VERTICAL, 6);
      sit_widget_set_hexpand (widget, TRUE);

      image = sit_image_new_from_icon_name ("face-wink");
      sit_image_set_icon_size (SIT_IMAGE (image), SIT_ICON_SIZE_LARGE);
      sit_widget_set_hexpand (image, TRUE);
      sit_image_set_pixel_size (SIT_IMAGE (image), 256);

      label = sit_label_new (text);

      sit_box_append (SIT_BOX (widget), image);
      sit_box_append (SIT_BOX (widget), label);

      g_object_set_data_full (G_OBJECT (widget), "id", (gpointer)g_strdup (text), g_free);
      sit_box_append (SIT_BOX (flowbox), widget);

      g_free (text);
    }
}

static void
populate_items (SitFlowBox *flowbox)
{
  SitWidget *child;

  while ((child = sit_widget_get_first_child (SIT_WIDGET (flowbox))))
    sit_flow_box_remove (flowbox, child);

  if (items_type == SIMPLE_ITEMS)
    populate_flowbox_simple (flowbox);
  else if (items_type == FOCUS_ITEMS)
    populate_flowbox_focus (flowbox);
  else if (items_type == WRAPPY_ITEMS)
    populate_flowbox_wrappy (flowbox);
  else if (items_type == IMAGE_ITEMS)
    populate_flowbox_images (flowbox);
  else if (items_type == BUTTON_ITEMS)
    populate_flowbox_buttons (flowbox);
}

static void
horizontal_alignment_changed (SitComboBox   *box,
                              SitFlowBox    *flowbox)
{
  SitAlign alignment = sit_combo_box_get_active (box);

  sit_widget_set_halign (SIT_WIDGET (flowbox), alignment);
}

static void
vertical_alignment_changed (SitComboBox   *box,
                            SitFlowBox    *flowbox)
{
  SitAlign alignment = sit_combo_box_get_active (box);

  sit_widget_set_valign (SIT_WIDGET (flowbox), alignment);
}

static void
orientation_changed (SitComboBox   *box,
                     SitFlowBox *flowbox)
{
  SitOrientation orientation = sit_combo_box_get_active (box);

  sit_orientable_set_orientation (SIT_ORIENTABLE (flowbox), orientation);
}

static void
selection_mode_changed (SitComboBox *box,
                        SitFlowBox  *flowbox)
{
  SitSelectionMode mode = sit_combo_box_get_active (box);

  sit_flow_box_set_selection_mode (flowbox, mode);
}

static void
line_length_changed (SitSpinButton *spin,
                     SitFlowBox *flowbox)
{
  int length = sit_spin_button_get_value_as_int (spin);

  sit_flow_box_set_min_children_per_line (flowbox, length);
}

static void
max_line_length_changed (SitSpinButton *spin,
                         SitFlowBox *flowbox)
{
  int length = sit_spin_button_get_value_as_int (spin);

  sit_flow_box_set_max_children_per_line (flowbox, length);
}

static void
spacing_changed (SitSpinButton *button,
                 gpointer       data)
{
  SitOrientation orientation = GPOINTER_TO_INT (data);
  int            state = sit_spin_button_get_value_as_int (button);

  if (orientation == SIT_ORIENTATION_HORIZONTAL)
    sit_flow_box_set_column_spacing (the_flowbox, state);
  else
    sit_flow_box_set_row_spacing (the_flowbox, state);
}

static void
items_changed (SitComboBox   *box,
               SitFlowBox *flowbox)
{
  items_type = sit_combo_box_get_active (box);

  populate_items (flowbox);
}

static void
homogeneous_toggled (SitCheckButton *button,
                     SitFlowBox     *flowbox)
{
  gboolean state = sit_check_button_get_active (button);

  sit_flow_box_set_homogeneous (flowbox, state);
}

static void
on_child_activated (SitFlowBox *self,
                    SitWidget  *child)
{
  const char *id;
  id = g_object_get_data (G_OBJECT (sit_flow_box_child_get_child (SIT_FLOW_BOX_CHILD (child))), "id");
  g_message ("Child activated %p: %s", child, id);
}

static G_GNUC_UNUSED void
selection_foreach (SitFlowBox      *self,
                   SitFlowBoxChild *child_info,
                   gpointer         data)
{
  const char *id;
  SitWidget *child;

  child = sit_flow_box_child_get_child (child_info);
  id = g_object_get_data (G_OBJECT (child), "id");
  g_message ("Child selected %p: %s", child, id);
}

static void
on_selected_children_changed (SitFlowBox *self)
{
  g_message ("Selection changed");
  //sit_flow_box_selected_foreach (self, selection_foreach, NULL);
}

static gboolean
filter_func (SitFlowBoxChild *child, gpointer user_data)
{
  int index;

  index = sit_flow_box_child_get_index (child);

  return (index % 3) == 0;
}

static void
filter_toggled (SitCheckButton *button,
                SitFlowBox     *flowbox)
{
  gboolean state = sit_check_button_get_active (button);

  if (state)
    sit_flow_box_set_filter_func (flowbox, filter_func, NULL, NULL);
  else
    sit_flow_box_set_filter_func (flowbox, NULL, NULL, NULL);
}

static int
sort_func (SitFlowBoxChild *a,
           SitFlowBoxChild *b,
           gpointer         data)
{
  char *ida, *idb;

  ida = (char *)g_object_get_data (G_OBJECT (sit_flow_box_child_get_child (a)), "id");
  idb = (char *)g_object_get_data (G_OBJECT (sit_flow_box_child_get_child (b)), "id");
  return g_strcmp0 (ida, idb);
}

static void
sort_toggled (SitCheckButton *button,
              SitFlowBox     *flowbox)
{
  gboolean state = sit_check_button_get_active (button);

  if (state)
    sit_flow_box_set_sort_func (flowbox, sort_func, NULL, NULL);
  else
    sit_flow_box_set_sort_func (flowbox, NULL, NULL, NULL);
}

static SitWidget *
create_window (void)
{
  SitWidget *window, *hbox, *vbox, *flowbox_cntl, *items_cntl;
  SitWidget *flowbox, *widget, *expander, *swindow;

  window = sit_window_new ();
  hbox   = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 6);
  vbox   = sit_box_new (SIT_ORIENTATION_VERTICAL, 6);

  sit_window_set_child (SIT_WINDOW (window), hbox);
  sit_box_append (SIT_BOX (hbox), vbox);

  swindow = sit_scrolled_window_new ();
  sit_widget_set_hexpand (swindow, TRUE);
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (swindow),
                                  SIT_POLICY_AUTOMATIC, SIT_POLICY_AUTOMATIC);

  sit_box_append (SIT_BOX (hbox), swindow);

  flowbox = sit_flow_box_new ();
  sit_widget_set_halign (flowbox, SIT_ALIGN_END);
  the_flowbox = (SitFlowBox *)flowbox;
  sit_widget_set_halign (flowbox, INITIAL_HALIGN);
  sit_widget_set_valign (flowbox, INITIAL_VALIGN);
  sit_flow_box_set_column_spacing (SIT_FLOW_BOX (flowbox), INITIAL_CSPACING);
  sit_flow_box_set_row_spacing (SIT_FLOW_BOX (flowbox), INITIAL_RSPACING);
  sit_flow_box_set_min_children_per_line (SIT_FLOW_BOX (flowbox), INITIAL_MINIMUM_LENGTH);
  sit_flow_box_set_max_children_per_line (SIT_FLOW_BOX (flowbox), INITIAL_MAXIMUM_LENGTH);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (swindow), flowbox);

  sit_flow_box_set_hadjustment (SIT_FLOW_BOX (flowbox),
                                sit_scrolled_window_get_hadjustment (SIT_SCROLLED_WINDOW (swindow)));
  sit_flow_box_set_vadjustment (SIT_FLOW_BOX (flowbox),
                                sit_scrolled_window_get_vadjustment (SIT_SCROLLED_WINDOW (swindow)));

  g_signal_connect (flowbox, "child-activated", G_CALLBACK (on_child_activated), NULL);
  g_signal_connect (flowbox, "selected-children-changed", G_CALLBACK (on_selected_children_changed), NULL);

  /* Add Flowbox test control frame */
  expander = sit_expander_new ("Flow Box controls");
  sit_expander_set_expanded (SIT_EXPANDER (expander), TRUE);
  flowbox_cntl = sit_box_new (SIT_ORIENTATION_VERTICAL, 2);
  sit_expander_set_child (SIT_EXPANDER (expander), flowbox_cntl);
  sit_box_append (SIT_BOX (vbox), expander);

  widget = sit_check_button_new_with_label ("Homogeneous");
  sit_check_button_set_active (SIT_CHECK_BUTTON (widget), FALSE);

  sit_widget_set_tooltip_text (widget, "Set whether the items should be displayed at the same size");
  sit_box_append (SIT_BOX (flowbox_cntl), widget);

  g_signal_connect (G_OBJECT (widget), "toggled",
                    G_CALLBACK (homogeneous_toggled), flowbox);

  widget = sit_check_button_new_with_label ("Activate on single click");
  sit_check_button_set_active (SIT_CHECK_BUTTON (widget), FALSE);
  g_object_bind_property (widget, "active",
                          flowbox, "activate-on-single-click",
                          G_BINDING_SYNC_CREATE);
  sit_box_append (SIT_BOX (flowbox_cntl), widget);

  /* Add alignment controls */
  widget = sit_combo_box_text_new ();
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (widget), "Fill");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (widget), "Start");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (widget), "End");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (widget), "Center");
  sit_combo_box_set_active (SIT_COMBO_BOX (widget), INITIAL_HALIGN);

  sit_widget_set_tooltip_text (widget, "Set the horizontal alignment policy");
  sit_box_append (SIT_BOX (flowbox_cntl), widget);

  g_signal_connect (G_OBJECT (widget), "changed",
                    G_CALLBACK (horizontal_alignment_changed), flowbox);

  widget = sit_combo_box_text_new ();
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (widget), "Fill");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (widget), "Start");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (widget), "End");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (widget), "Center");
  sit_combo_box_set_active (SIT_COMBO_BOX (widget), INITIAL_VALIGN);

  sit_widget_set_tooltip_text (widget, "Set the vertical alignment policy");
  sit_box_append (SIT_BOX (flowbox_cntl), widget);

  g_signal_connect (G_OBJECT (widget), "changed",
                    G_CALLBACK (vertical_alignment_changed), flowbox);

  /* Add Orientation control */
  widget = sit_combo_box_text_new ();
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (widget), "Horizontal");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (widget), "Vertical");
  sit_combo_box_set_active (SIT_COMBO_BOX (widget), 0);

  sit_widget_set_tooltip_text (widget, "Set the flowbox orientation");
  sit_box_append (SIT_BOX (flowbox_cntl), widget);

  g_signal_connect (G_OBJECT (widget), "changed",
                    G_CALLBACK (orientation_changed), flowbox);

  /* Add selection mode control */
  widget = sit_combo_box_text_new ();
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (widget), "None");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (widget), "Single");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (widget), "Browse");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (widget), "Multiple");
  sit_combo_box_set_active (SIT_COMBO_BOX (widget), 1);

  sit_widget_set_tooltip_text (widget, "Set the selection mode");
  sit_box_append (SIT_BOX (flowbox_cntl), widget);

  g_signal_connect (G_OBJECT (widget), "changed",
                    G_CALLBACK (selection_mode_changed), flowbox);

  /* Add minimum line length in items control */
  widget = sit_spin_button_new_with_range (1, 10, 1);
  sit_spin_button_set_value (SIT_SPIN_BUTTON (widget), INITIAL_MINIMUM_LENGTH);

  sit_widget_set_tooltip_text (widget, "Set the minimum amount of items per line before wrapping");
  sit_box_append (SIT_BOX (flowbox_cntl), widget);

  g_signal_connect (G_OBJECT (widget), "changed",
                    G_CALLBACK (line_length_changed), flowbox);
  g_signal_connect (G_OBJECT (widget), "value-changed",
                    G_CALLBACK (line_length_changed), flowbox);

  /* Add natural line length in items control */
  widget = sit_spin_button_new_with_range (1, 10, 1);
  sit_spin_button_set_value (SIT_SPIN_BUTTON (widget), INITIAL_MAXIMUM_LENGTH);

  sit_widget_set_tooltip_text (widget, "Set the natural amount of items per line ");
  sit_box_append (SIT_BOX (flowbox_cntl), widget);

  g_signal_connect (G_OBJECT (widget), "changed",
                    G_CALLBACK (max_line_length_changed), flowbox);
  g_signal_connect (G_OBJECT (widget), "value-changed",
                    G_CALLBACK (max_line_length_changed), flowbox);

  /* Add horizontal/vertical spacing controls */
  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 2);

  widget = sit_label_new ("H Spacing");
  sit_box_append (SIT_BOX (hbox), widget);

  widget = sit_spin_button_new_with_range (0, 30, 1);
  sit_spin_button_set_value (SIT_SPIN_BUTTON (widget), INITIAL_CSPACING);

  sit_widget_set_tooltip_text (widget, "Set the horizontal spacing between children");
  sit_box_append (SIT_BOX (hbox), widget);

  g_signal_connect (G_OBJECT (widget), "changed",
                    G_CALLBACK (spacing_changed), GINT_TO_POINTER (SIT_ORIENTATION_HORIZONTAL));
  g_signal_connect (G_OBJECT (widget), "value-changed",
                    G_CALLBACK (spacing_changed), GINT_TO_POINTER (SIT_ORIENTATION_HORIZONTAL));

  sit_box_append (SIT_BOX (flowbox_cntl), hbox);

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 2);

  widget = sit_label_new ("V Spacing");
  sit_box_append (SIT_BOX (hbox), widget);

  widget = sit_spin_button_new_with_range (0, 30, 1);
  sit_spin_button_set_value (SIT_SPIN_BUTTON (widget), INITIAL_RSPACING);

  sit_widget_set_tooltip_text (widget, "Set the vertical spacing between children");
  sit_box_append (SIT_BOX (hbox), widget);

  g_signal_connect (G_OBJECT (widget), "changed",
                    G_CALLBACK (spacing_changed), GINT_TO_POINTER (SIT_ORIENTATION_VERTICAL));
  g_signal_connect (G_OBJECT (widget), "value-changed",
                    G_CALLBACK (spacing_changed), GINT_TO_POINTER (SIT_ORIENTATION_VERTICAL));

  sit_box_append (SIT_BOX (flowbox_cntl), hbox);

  /* filtering and sorting */

  widget = sit_check_button_new_with_label ("Filter");
  sit_check_button_set_active (SIT_CHECK_BUTTON (widget), FALSE);

  sit_widget_set_tooltip_text (widget, "Set whether some items should be filtered out");
  sit_box_append (SIT_BOX (flowbox_cntl), widget);

  g_signal_connect (G_OBJECT (widget), "toggled",
                    G_CALLBACK (filter_toggled), flowbox);

  widget = sit_check_button_new_with_label ("Sort");
  sit_check_button_set_active (SIT_CHECK_BUTTON (widget), FALSE);

  sit_widget_set_tooltip_text (widget, "Set whether items should be sorted");
  sit_box_append (SIT_BOX (flowbox_cntl), widget);

  g_signal_connect (G_OBJECT (widget), "toggled",
                    G_CALLBACK (sort_toggled), flowbox);


  /* Add test items control frame */
  expander = sit_expander_new ("Test item controls");
  sit_expander_set_expanded (SIT_EXPANDER (expander), TRUE);
  items_cntl = sit_box_new (SIT_ORIENTATION_VERTICAL, 2);
  sit_expander_set_child (SIT_EXPANDER (expander), items_cntl);
  sit_box_append (SIT_BOX (vbox), expander);

  /* Add Items control */
  widget = sit_combo_box_text_new ();
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (widget), "Simple");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (widget), "Focus");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (widget), "Wrappy");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (widget), "Images");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (widget), "Buttons");
  sit_combo_box_set_active (SIT_COMBO_BOX (widget), 0);

  sit_widget_set_tooltip_text (widget, "Set the item set to use");
  sit_box_append (SIT_BOX (items_cntl), widget);

  g_signal_connect (G_OBJECT (widget), "changed",
                    G_CALLBACK (items_changed), flowbox);

  populate_items (SIT_FLOW_BOX (flowbox));

  /* This line was added only for the convenience of reproducing
   * a height-for-width inside SitScrolledWindow bug (bug 629778).
   *   -Tristan
   */
  sit_window_set_default_size (SIT_WINDOW (window), 390, -1);

  return window;
}

static void
quit_cb (SitWidget *widget,
         gpointer   data)
{
  gboolean *done = data;

  *done = TRUE;

  g_main_context_wakeup (NULL);
}

int
main (int argc, char *argv[])
{
  SitWidget *window;
  gboolean done = FALSE;

  sit_init ();

  window = create_window ();

  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);

  sit_window_present (SIT_WINDOW (window));

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
