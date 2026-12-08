/* GTK - The GIMP Toolkit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.Free
 */

/*
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/. 
 */

#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static void
combo_changed_cb (SitWidget *combo,
		  gpointer   data)
{
  SitWidget *label = SIT_WIDGET (data);
  int active;

  active = sit_combo_box_get_active (SIT_COMBO_BOX (combo));
  sit_label_set_ellipsize (SIT_LABEL (label), (PangoEllipsizeMode)active);
}

static void
overlay_draw (SitDrawingArea *da,
              cairo_t        *cr,
              int             width,
              int             height,
              gpointer        data)
{
  SitWidget *widget = SIT_WIDGET (da);
  PangoLayout *layout;
  const double dashes[] = { 6, 18 };
  SitAllocation label_allocation;
  SitRequisition minimum_size, natural_size;
  SitWidget *label = data;
  double x, y;

  cairo_translate (cr, -0.5, -0.5);
  cairo_set_line_width (cr, 1);

  cairo_set_source_rgb (cr, 1, 1, 1);
  cairo_rectangle (cr, 0, 0, width, height);
  cairo_fill (cr);

  sit_widget_translate_coordinates (label, widget, 0, 0, &x, &y);
  layout = sit_widget_create_pango_layout (widget, "");

  sit_widget_get_preferred_size (label, &minimum_size, &natural_size); 

  pango_layout_set_markup (layout,
    "<span color='#c33'>\342\227\217 requisition</span>\n"
    "<span color='#3c3'>\342\227\217 natural size</span>\n"
    "<span color='#33c'>\342\227\217 allocation</span>", -1);

  pango_cairo_show_layout (cr, layout);
  g_object_unref (layout);

  sit_widget_get_allocation (label, &label_allocation);

  cairo_rectangle (cr,
                   x + 0.5 * (label_allocation.width - minimum_size.width),
                   y + 0.5 * (label_allocation.height - minimum_size.height),
                   minimum_size.width, minimum_size.height);
  cairo_set_source_rgb (cr, 0.8, 0.2, 0.2);
  cairo_set_dash (cr, NULL, 0, 0);
  cairo_stroke (cr);

  cairo_rectangle (cr, x, y, label_allocation.width, label_allocation.height);
  cairo_set_source_rgb (cr, 0.2, 0.2, 0.8);
  cairo_set_dash (cr, dashes, 2, 0.5);
  cairo_stroke (cr);

  cairo_rectangle (cr,
                   x + 0.5 * (label_allocation.width - natural_size.width),
                   y + 0.5 * (label_allocation.height - natural_size.height),
                   natural_size.width, natural_size.height);
  cairo_set_source_rgb (cr, 0.2, 0.8, 0.2);
  cairo_set_dash (cr, dashes, 2, 12.5);
  cairo_stroke (cr);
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
  SitWidget *window, *vbox, *label;
  SitWidget *combo, *scale, *overlay, *da;
  gboolean done = FALSE;

  sit_init ();

  window = sit_window_new ();
  sit_window_set_default_size (SIT_WINDOW (window), 400, 300);
  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);

  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 6);
  sit_window_set_child (SIT_WINDOW (window), vbox);

  combo = sit_combo_box_text_new ();
  scale = sit_scale_new_with_range (SIT_ORIENTATION_HORIZONTAL,
                                    0, 360, 1);
  label = sit_label_new ("This label may be ellipsized\nto make it fit.");

  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "NONE");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "START");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "MIDDLE");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "END");
  sit_combo_box_set_active (SIT_COMBO_BOX (combo), 0);

  sit_widget_set_halign (label, SIT_ALIGN_CENTER);
  sit_widget_set_valign (label, SIT_ALIGN_CENTER);

  da = sit_drawing_area_new ();
  sit_drawing_area_set_draw_func (SIT_DRAWING_AREA (da), overlay_draw, label, NULL);

  overlay = sit_overlay_new ();
  sit_overlay_set_child (SIT_OVERLAY (overlay), da);
  sit_widget_set_vexpand (overlay, TRUE);
  sit_overlay_add_overlay (SIT_OVERLAY (overlay), label);

  sit_box_append (SIT_BOX (vbox), combo);
  sit_box_append (SIT_BOX (vbox), scale);
  sit_box_append (SIT_BOX (vbox), overlay);

  g_object_set_data (G_OBJECT (label), "combo", combo);

  g_signal_connect (combo, "changed", G_CALLBACK (combo_changed_cb), label);

  sit_window_present (SIT_WINDOW (window));

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
