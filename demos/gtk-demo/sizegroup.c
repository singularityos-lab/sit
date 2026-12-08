/* Size Groups
 *
 * SitSizeGroup provides a mechanism for grouping a number of
 * widgets together so they all request the same amount of space.
 * This is typically useful when you want a column of widgets to
 * have the same size, but you can't use a SitTable widget.
 *
 * Note that size groups only affect the amount of space requested,
 * not the size that the widgets finally receive. If you want the
 * widgets in a SitSizeGroup to actually be the same size, you need
 * to pack them in such a way that they get the size they request
 * and not more. For example, if you are packing your widgets
 * into a table, you would not include the SIT_FILL flag.
 */

#include <glib/gi18n.h>
#include <sit/sit.h>

static void
add_row (SitGrid      *table,
         int           row,
         SitSizeGroup *size_group,
         const char   *label_text,
         const char  **options)
{
  SitWidget *dropdown;
  SitWidget *label;

  label = sit_label_new_with_mnemonic (label_text);
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_widget_set_valign (label, SIT_ALIGN_BASELINE_FILL);
  sit_widget_set_hexpand (label, TRUE);
  sit_grid_attach (table, label, 0, row, 1, 1);

  dropdown = sit_drop_down_new_from_strings (options);
  sit_label_set_mnemonic_widget (SIT_LABEL (label), dropdown);
  sit_widget_set_halign (dropdown, SIT_ALIGN_END);
  sit_widget_set_valign (dropdown, SIT_ALIGN_BASELINE_FILL);
  sit_size_group_add_widget (size_group, dropdown);
  sit_grid_attach (table, dropdown, 1, row, 1, 1);
}

static void
toggle_grouping (SitCheckButton *check_button,
                 SitSizeGroup   *size_group)
{
  SitSizeGroupMode new_mode;

  /* SIT_SIZE_GROUP_NONE is not generally useful, but is useful
   * here to show the effect of SIT_SIZE_GROUP_HORIZONTAL by
   * contrast.
   */
  if (sit_check_button_get_active (check_button))
    new_mode = SIT_SIZE_GROUP_HORIZONTAL;
  else
    new_mode = SIT_SIZE_GROUP_NONE;

  sit_size_group_set_mode (size_group, new_mode);
}

SitWidget *
do_sizegroup (SitWidget *do_widget)
{
  static SitWidget *window = NULL;
  SitWidget *table;
  SitWidget *frame;
  SitWidget *vbox;
  SitWidget *check_button;
  SitSizeGroup *size_group;

  static const char *color_options[] = {
    "Red", "Green", "Blue", NULL
  };

  static const char *dash_options[] = {
    "Solid", "Dashed", "Dotted", NULL
  };

  static const char *end_options[] = {
    "Square", "Round", "Double Arrow", NULL
  };

  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),  sit_widget_get_display (do_widget));
      sit_window_set_title (SIT_WINDOW (window), "Size Groups");
      sit_window_set_resizable (SIT_WINDOW (window), FALSE);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 5);
      sit_widget_set_margin_start (vbox, 5);
      sit_widget_set_margin_end (vbox, 5);
      sit_widget_set_margin_top (vbox, 5);
      sit_widget_set_margin_bottom (vbox, 5);
      sit_window_set_child (SIT_WINDOW (window), vbox);

      size_group = sit_size_group_new (SIT_SIZE_GROUP_HORIZONTAL);
      g_object_set_data_full (G_OBJECT (window), "size-group", size_group, g_object_unref);

      /* Create one frame holding color options */
      frame = sit_frame_new ("Color Options");
      sit_box_append (SIT_BOX (vbox), frame);

      table = sit_grid_new ();
      sit_widget_set_margin_start (table, 5);
      sit_widget_set_margin_end (table, 5);
      sit_widget_set_margin_top (table, 5);
      sit_widget_set_margin_bottom (table, 5);
      sit_grid_set_row_spacing (SIT_GRID (table), 5);
      sit_grid_set_column_spacing (SIT_GRID (table), 10);
      sit_frame_set_child (SIT_FRAME (frame), table);

      add_row (SIT_GRID (table), 0, size_group, "_Foreground", color_options);
      add_row (SIT_GRID (table), 1, size_group, "_Background", color_options);

      /* And another frame holding line style options */
      frame = sit_frame_new ("Line Options");
      sit_box_append (SIT_BOX (vbox), frame);

      table = sit_grid_new ();
      sit_widget_set_margin_start (table, 5);
      sit_widget_set_margin_end (table, 5);
      sit_widget_set_margin_top (table, 5);
      sit_widget_set_margin_bottom (table, 5);
      sit_grid_set_row_spacing (SIT_GRID (table), 5);
      sit_grid_set_column_spacing (SIT_GRID (table), 10);
      sit_frame_set_child (SIT_FRAME (frame), table);

      add_row (SIT_GRID (table), 0, size_group, "_Dashing", dash_options);
      add_row (SIT_GRID (table), 1, size_group, "_Line ends", end_options);

      /* And a check button to turn grouping on and off */
      check_button = sit_check_button_new_with_mnemonic ("_Enable grouping");
      sit_box_append (SIT_BOX (vbox), check_button);

      sit_check_button_set_active (SIT_CHECK_BUTTON (check_button), TRUE);
      g_signal_connect (check_button, "toggled",
                        G_CALLBACK (toggle_grouping), size_group);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
