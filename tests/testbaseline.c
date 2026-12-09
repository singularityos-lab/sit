/*
 * Copyright (C) 2006 Nokia Corporation.
 * Author: Xan Lopez <xan.lopez@nokia.com>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public License
 * version 2.1 as published by the Free Software Foundation.
 *
 * This library is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static const char *baseline_pos_str[] = {
  "BASELINE_POSITION_TOP",
  "BASELINE_POSITION_CENTER",
  "BASELINE_POSITION_BOTTOM"
};

static void
baseline_row_value_changed (SitSpinButton *spin_button,
			    SitGrid *grid)
{
  int row = sit_spin_button_get_value_as_int (spin_button);

  sit_grid_set_baseline_row (grid, row);
}

static void
homogeneous_changed (SitToggleButton *toggle_button,
		    SitGrid *grid)
{
  sit_grid_set_row_homogeneous (grid, sit_toggle_button_get_active (toggle_button));
}

static void
baseline_position_changed (SitComboBox *combo,
			   SitBox *hbox)
{
  int i = sit_combo_box_get_active (combo);

  sit_box_set_baseline_position (hbox, i);
}

static void
image_size_value_changed (SitSpinButton *spin_button,
			  SitImage *image)
{
  int size = sit_spin_button_get_value_as_int (spin_button);

  sit_image_set_pixel_size (SIT_IMAGE (image), size);
}

static void
set_font_size (SitWidget *widget, int size)
{
  const char *class[3] = { "small-font", "medium-font", "large-font" };

  sit_widget_add_css_class (widget, class[size]);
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
main (int    argc,
      char **argv)
{
  SitWidget *window, *label, *entry, *button, *grid, *notebook;
  SitWidget *vbox, *hbox, *grid_hbox, *spin, *spin2, *toggle, *combo, *image;
  SitAdjustment *adjustment;
  int i, j;
  SitCssProvider *provider;
  gboolean done = FALSE;
  SitWidget *group = NULL;

  sit_init ();

  provider = sit_css_provider_new ();
  sit_css_provider_load_from_data (provider,
    ".small-font { font-size: 5px; }"
    ".medium-font { font-size: 10px; }"
    ".large-font { font-size: 15px; }", -1);
  sit_style_context_add_provider_for_display (sit_display_get_default (),
                                              SIT_STYLE_PROVIDER (provider),
                                              SIT_STYLE_PROVIDER_PRIORITY_APPLICATION);
  g_object_unref (provider);
  window = sit_window_new ();
  g_signal_connect (G_OBJECT (window), "destroy", G_CALLBACK (quit_cb), &done);

  notebook = sit_notebook_new ();
  sit_window_set_child (SIT_WINDOW (window), notebook);

  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 5);
  sit_notebook_append_page (SIT_NOTEBOOK (notebook),
			    vbox, sit_label_new ("hboxes"));

  for (j = 0; j < 2; j++)
    {
      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
      sit_box_append (SIT_BOX (vbox), hbox);

      const char *aligns_names[] = { "FILL", "BASELINE" };
      SitAlign aligns[] = { SIT_ALIGN_FILL, SIT_ALIGN_BASELINE_FILL};

      label = sit_label_new (aligns_names[j]);
      sit_box_append (SIT_BOX (hbox), label);

      for (i = 0; i < 3; i++) {
	label = sit_label_new ("│XYyj,Ö...");

        set_font_size (label, i);

	sit_widget_set_valign (label, aligns[j]);

	sit_box_append (SIT_BOX (hbox), label);
      }

      for (i = 0; i < 3; i++) {
	entry = sit_entry_new ();
	sit_editable_set_text (SIT_EDITABLE (entry), "│XYyj,Ö...");

        set_font_size (entry, i);

	sit_widget_set_valign (entry, aligns[j]);

	sit_box_append (SIT_BOX (hbox), entry);
      }

      spin = sit_spin_button_new (NULL, 0, 1);
      sit_orientable_set_orientation (SIT_ORIENTABLE (spin), SIT_ORIENTATION_VERTICAL);
      sit_widget_set_valign (spin, aligns[j]);
      sit_box_append (SIT_BOX (hbox), spin);

      spin = sit_spin_button_new (NULL, 0, 1);
      sit_widget_set_valign (spin, aligns[j]);
      sit_box_append (SIT_BOX (hbox), spin);
    }

  grid_hbox = hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
  sit_box_append (SIT_BOX (vbox), hbox);

  combo = sit_combo_box_text_new ();
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), baseline_pos_str[0]);
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), baseline_pos_str[1]);
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), baseline_pos_str[2]);
  sit_combo_box_set_active (SIT_COMBO_BOX (combo), 1);
  sit_box_append (SIT_BOX (hbox), combo);

  for (j = 0; j < 2; j++)
    {
      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
      sit_box_append (SIT_BOX (vbox), hbox);

      g_signal_connect (G_OBJECT (combo), "changed",
			G_CALLBACK (baseline_position_changed), hbox);

      if (j == 0)
	label = sit_label_new ("Baseline:");
      else
	label = sit_label_new ("Normal:");
      sit_box_append (SIT_BOX (hbox), label);

      for (i = 0; i < 3; i++)
	{
	  button = sit_button_new_with_label ("│Xyj,Ö");

          set_font_size (button, i);

	  if (j == 0)
	    sit_widget_set_valign (button, SIT_ALIGN_BASELINE_FILL);

	  sit_box_append (SIT_BOX (hbox), button);
	}

      for (i = 0; i < 3; i++)
	{
          SitWidget *box = sit_box_new (SIT_ORIENTATION_HORIZONTAL,  6);
          button = sit_button_new ();

          sit_box_append (SIT_BOX (box), sit_label_new ("│Xyj,Ö"));
          sit_box_append (SIT_BOX (box), sit_image_new_from_icon_name ("face-sad"));
          sit_button_set_child (SIT_BUTTON (button), box);

          set_font_size (button, i);

	  if (j == 0)
	    sit_widget_set_valign (button, SIT_ALIGN_BASELINE_FILL);

	  sit_box_append (SIT_BOX (hbox), button);
	}

      image = sit_image_new_from_icon_name ("face-sad");
      sit_image_set_pixel_size (SIT_IMAGE (image), 34);
      if (j == 0)
	sit_widget_set_valign (image, SIT_ALIGN_BASELINE_FILL);
      sit_box_append (SIT_BOX (hbox), image);

      button = sit_toggle_button_new_with_label ("│Xyj,Ö");
      if (j == 0)
	sit_widget_set_valign (button, SIT_ALIGN_BASELINE_FILL);
      sit_box_append (SIT_BOX (hbox), button);

      button = sit_toggle_button_new_with_label ("│Xyj,Ö");
      if (j == 0)
	sit_widget_set_valign (button, SIT_ALIGN_BASELINE_FILL);
      sit_box_append (SIT_BOX (hbox), button);

      button = sit_check_button_new_with_label ("│Xyj,Ö");
      if (j == 0)
	sit_widget_set_valign (button, SIT_ALIGN_BASELINE_FILL);
      sit_box_append (SIT_BOX (hbox), button);

      button = sit_check_button_new_with_label ("│Xyj,Ö");
      if (j == 0)
	sit_widget_set_valign (button, SIT_ALIGN_BASELINE_FILL);
      sit_box_append (SIT_BOX (hbox), button);
      if (group == NULL)
        {
          group = button;
          sit_check_button_set_active (SIT_CHECK_BUTTON (button), TRUE);
        }
      else
        sit_check_button_set_group (SIT_CHECK_BUTTON (button),
                                    SIT_CHECK_BUTTON (group));
    }


  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_notebook_append_page (SIT_NOTEBOOK (notebook),
			    vbox, sit_label_new ("grid"));

  grid_hbox = hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
  sit_box_append (SIT_BOX (vbox), hbox);

  label = sit_label_new ("Align me:");
  sit_widget_set_valign (label, SIT_ALIGN_BASELINE_FILL);

  sit_box_append (SIT_BOX (hbox), label);

  grid = sit_grid_new ();
  sit_widget_set_valign (grid, SIT_ALIGN_BASELINE_FILL);
  sit_grid_set_column_spacing (SIT_GRID (grid), 8);
  sit_grid_set_row_spacing (SIT_GRID (grid), 8);

  for (j = 0; j < 4; j++)
    {
      const char *labels[] = { "Normal:", "Baseline (top):", "Baseline (center):", "Baseline (bottom):"};
      label = sit_label_new (labels[j]);

      sit_grid_attach (SIT_GRID (grid),
		       label,
		       0, j,
		       1, 1);
      sit_widget_set_vexpand (label, TRUE);

      if (j != 0)
	sit_grid_set_row_baseline_position (SIT_GRID (grid),
					    j, (SitBaselinePosition)(j-1));

      for (i = 0; i < 3; i++)
	{
	  label = sit_label_new ("Xyjg,Ö.");

          set_font_size (label, i);

	  if (j != 0)
	    sit_widget_set_valign (label, SIT_ALIGN_BASELINE_FILL);

	  sit_grid_attach (SIT_GRID (grid),
			   label,
			   i+1, j,
			   1, 1);
	}

      for (i = 0; i < 3; i++)
	{
          SitWidget *box = sit_box_new (SIT_ORIENTATION_HORIZONTAL,  6);
          button = sit_button_new ();

          sit_box_append (SIT_BOX (box), sit_label_new ("│Xyj,Ö"));
          sit_box_append (SIT_BOX (box), sit_image_new_from_icon_name ("face-sad"));
          sit_button_set_child (SIT_BUTTON (button), box);

          set_font_size (button, i);

	  if (j != 0)
	    sit_widget_set_valign (button, SIT_ALIGN_BASELINE_FILL);

	  sit_grid_attach (SIT_GRID (grid),
			   button,
			   i+4, j,
			   1, 1);
	}

    }

  sit_box_append (SIT_BOX (hbox), grid);

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
  sit_box_append (SIT_BOX (vbox), hbox);

  adjustment = sit_adjustment_new (0.0, -1.0, 5.0, 1.0, 1.0, 0.0);
  spin = sit_spin_button_new (adjustment, 1.0, 0);
  g_signal_connect (spin, "value-changed", (GCallback)baseline_row_value_changed, grid);
  sit_box_append (SIT_BOX (hbox), spin);

  toggle = sit_toggle_button_new_with_label ("Homogeneous");
  g_signal_connect (toggle, "toggled", (GCallback)homogeneous_changed, grid);
  sit_box_append (SIT_BOX (hbox), toggle);

  combo = sit_combo_box_text_new ();
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), baseline_pos_str[0]);
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), baseline_pos_str[1]);
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), baseline_pos_str[2]);
  sit_combo_box_set_active (SIT_COMBO_BOX (combo), 1);
  g_signal_connect (G_OBJECT (combo), "changed",
		    G_CALLBACK (baseline_position_changed), grid_hbox);
  sit_box_append (SIT_BOX (hbox), combo);

  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_notebook_append_page (SIT_NOTEBOOK (notebook),
			    vbox, sit_label_new ("button box"));

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
  sit_box_append (SIT_BOX (vbox), hbox);

  adjustment = sit_adjustment_new (34.0, 1.0, 64.0, 1.0, 1.0, 0.0);
  spin = sit_spin_button_new (adjustment, 1.0, 0);
  sit_box_append (SIT_BOX (hbox), spin);

  adjustment = sit_adjustment_new (16.0, 1.0, 64.0, 1.0, 1.0, 0.0);
  spin2 = sit_spin_button_new (adjustment, 1.0, 0);
  sit_box_append (SIT_BOX (hbox), spin2);

  for (j = 0; j < 3; j++)
    {
      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
      sit_box_append (SIT_BOX (vbox), hbox);

      sit_box_set_baseline_position (SIT_BOX (hbox), j);

      label = sit_label_new (baseline_pos_str[j]);
      sit_box_append (SIT_BOX (hbox), label);
      sit_widget_set_vexpand (label, TRUE);

      image = sit_image_new_from_icon_name ("face-sad");
      sit_image_set_pixel_size (SIT_IMAGE (image), 34);
      sit_box_append (SIT_BOX (hbox), image);

      g_signal_connect (spin, "value-changed", (GCallback)image_size_value_changed, image);

      for (i = 0; i < 3; i++)
	{
	  button = sit_button_new_with_label ("│Xyj,Ö");

          set_font_size (button, i);

	  if (i != 0)
	    sit_widget_set_valign (button, SIT_ALIGN_BASELINE_FILL);

	  sit_box_append (SIT_BOX (hbox), button);
	}

      for (i = 0; i < 3; i++)
	{
          SitWidget *box = sit_box_new (SIT_ORIENTATION_HORIZONTAL,  6);
          button = sit_button_new ();

          sit_box_append (SIT_BOX (box), sit_label_new ("│Xyj,Ö"));
          image = sit_image_new_from_icon_name ("face-sad");
          sit_image_set_pixel_size (SIT_IMAGE (image), 16);
          sit_box_append (SIT_BOX (box), image);
          sit_button_set_child (SIT_BUTTON (button), box);

	  if (i == 0)
	    g_signal_connect (spin2, "value-changed", (GCallback)image_size_value_changed, image);

          set_font_size (button, i);

	  sit_widget_set_valign (button, SIT_ALIGN_BASELINE_FILL);

	  sit_box_append (SIT_BOX (hbox), button);
	}
    }

  sit_window_present (SIT_WINDOW (window));

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
