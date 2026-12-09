/* testadjustsize.c
 * Copyright (C) 2010 Havoc Pennington
 *
 * Author:
 *      Havoc Pennington <hp@pobox.com>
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
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include <sit/sit.h>

static SitWidget *test_window;

enum {
  TEST_WIDGET_LABEL,
  TEST_WIDGET_WRAP_LABEL,
  TEST_WIDGET_IMAGE,
  TEST_WIDGET_BUTTON,
  TEST_WIDGET_LAST
};

static gboolean done = FALSE;
static SitWidget *test_widgets[TEST_WIDGET_LAST];

static SitWidget*
create_image (void)
{
  return sit_image_new_from_icon_name ("document-open");
}

static SitWidget*
create_label (gboolean wrap)
{
  SitWidget *widget;

  widget = sit_label_new ("This is a label, label label label");

  if (wrap)
    sit_label_set_wrap (SIT_LABEL (widget), TRUE);

  return widget;
}

static SitWidget*
create_button (void)
{
  return sit_button_new_with_label ("BUTTON!");
}

static void
quit_cb (SitWidget *widget,
         gpointer   data)
{
  gboolean *is_done = data;

  *is_done = TRUE;

  g_main_context_wakeup (NULL);
}

static void
open_test_window (void)
{
  SitWidget *grid;
  int i;

  test_window = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (test_window), "Tests");

  g_signal_connect (test_window, "destroy", G_CALLBACK (quit_cb), &done);

  sit_window_set_resizable (SIT_WINDOW (test_window), FALSE);

  test_widgets[TEST_WIDGET_IMAGE] = create_image ();
  test_widgets[TEST_WIDGET_LABEL] = create_label (FALSE);
  test_widgets[TEST_WIDGET_WRAP_LABEL] = create_label (TRUE);
  test_widgets[TEST_WIDGET_BUTTON] = create_button ();

  grid = sit_grid_new ();

  sit_window_set_child (SIT_WINDOW (test_window), grid);

  for (i = 0; i < TEST_WIDGET_LAST; ++i)
    {
      sit_grid_attach (SIT_GRID (grid), test_widgets[i], i % 3, i / 3, 1, 1);
    }

  sit_window_present (SIT_WINDOW (test_window));
}

static void
on_set_small_size_requests (SitToggleButton *button,
                            void            *data)
{
  gboolean has_small_size_requests;
  int i;

  has_small_size_requests = sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (button));

  for (i = 0; i < TEST_WIDGET_LAST; ++i)
    {
      sit_widget_set_size_request (test_widgets[i],
                                   has_small_size_requests ? 5 : -1,
                                   has_small_size_requests ? 5 : -1);
    }
}

static void
on_set_large_size_requests (SitToggleButton *button,
                            void            *data)
{
  gboolean has_large_size_requests;
  int i;

  has_large_size_requests = sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (button));

  for (i = 0; i < TEST_WIDGET_LAST; ++i)
    {
      sit_widget_set_size_request (test_widgets[i],
                                   has_large_size_requests ? 200 : -1,
                                   has_large_size_requests ? 200 : -1);
    }
}

static void
open_control_window (void)
{
  SitWidget *window;
  SitWidget *box;
  SitWidget *toggle;

  window = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (window), "Controls");

  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);

  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_window_set_child (SIT_WINDOW (window), box);

  toggle =
    sit_toggle_button_new_with_label ("Set small size requests");
  g_signal_connect (G_OBJECT (toggle),
                    "toggled", G_CALLBACK (on_set_small_size_requests),
                    NULL);
  sit_box_append (SIT_BOX (box), toggle);

  toggle =
    sit_toggle_button_new_with_label ("Set large size requests");
  g_signal_connect (G_OBJECT (toggle),
                    "toggled", G_CALLBACK (on_set_large_size_requests),
                    NULL);
  sit_box_append (SIT_BOX (box), toggle);


  sit_window_present (SIT_WINDOW (window));
}

#define TEST_WIDGET(outer) (sit_overlay_get_child (SIT_OVERLAY (sit_overlay_get_child (SIT_OVERLAY (outer)))))

static SitWidget*
create_widget_visible_border (const char *text)
{
  SitWidget *outer_box;
  SitWidget *inner_box;
  SitWidget *test_widget;
  SitWidget *label;

  outer_box = sit_overlay_new ();
  sit_widget_add_css_class (outer_box, "black-bg");

  inner_box = sit_overlay_new ();
  sit_widget_add_css_class (inner_box, "blue-bg");

  sit_overlay_set_child (SIT_OVERLAY (outer_box), inner_box);


  test_widget = sit_overlay_new ();
  sit_widget_add_css_class (test_widget, "red-bg");

  sit_overlay_set_child (SIT_OVERLAY (inner_box), test_widget);

  label = sit_label_new (text);
  sit_overlay_set_child (SIT_OVERLAY (test_widget), label);

  g_assert (TEST_WIDGET (outer_box) == test_widget);

  return outer_box;
}

static const char*
enum_to_string (GType enum_type,
                int   value)
{
  GEnumValue *v;

  v = g_enum_get_value (g_type_class_peek (enum_type), value);

  return v->value_nick;
}

static SitWidget*
create_aligned (SitAlign halign,
                SitAlign valign)
{
  SitWidget *widget;
  char *label;

  label = g_strdup_printf ("h=%s v=%s",
                           enum_to_string (SIT_TYPE_ALIGN, halign),
                           enum_to_string (SIT_TYPE_ALIGN, valign));

  widget = create_widget_visible_border (label);

  g_object_set (G_OBJECT (TEST_WIDGET (widget)),
                "halign", halign,
                "valign", valign,
                "hexpand", TRUE,
                "vexpand", TRUE,
                NULL);

  return widget;
}

static void
open_alignment_window (void)
{
  SitWidget *grid;
  int i;
  GEnumClass *align_class;

  test_window = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (test_window), "Alignment");

  g_signal_connect (test_window, "destroy", G_CALLBACK (quit_cb), &done);

  sit_window_set_resizable (SIT_WINDOW (test_window), TRUE);
  sit_window_set_default_size (SIT_WINDOW (test_window), 500, 500);

  align_class = g_type_class_peek (SIT_TYPE_ALIGN);

  grid = sit_grid_new ();
  sit_grid_set_row_homogeneous (SIT_GRID (grid), TRUE);
  sit_grid_set_column_homogeneous (SIT_GRID (grid), TRUE);

  sit_window_set_child (SIT_WINDOW (test_window), grid);

  for (i = 0; i < align_class->n_values; ++i)
    {
      int j;
      for (j = 0; j < align_class->n_values; ++j)
        {
          SitWidget *child =
            create_aligned(align_class->values[i].value,
                           align_class->values[j].value);

          sit_grid_attach (SIT_GRID (grid), child, i, j, 1, 1);
        }
    }

  sit_window_present (SIT_WINDOW (test_window));
}

static SitWidget*
create_margined (const char *propname)
{
  SitWidget *widget;

  widget = create_widget_visible_border (propname);

  g_object_set (G_OBJECT (TEST_WIDGET (widget)),
                propname, 15,
                "hexpand", TRUE,
                "vexpand", TRUE,
                NULL);

  return widget;
}

static void
open_margin_window (void)
{
  SitWidget *box;
  int i;
  const char *margins[] = {
    "margin-start",
    "margin-end",
    "margin-top",
    "margin-bottom"
  };

  test_window = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (test_window), "Margin");

  g_signal_connect (test_window, "destroy", G_CALLBACK (quit_cb), &done);

  sit_window_set_resizable (SIT_WINDOW (test_window), TRUE);

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);

  sit_window_set_child (SIT_WINDOW (test_window), box);

  for (i = 0; i < (int) G_N_ELEMENTS (margins); ++i)
    {
      SitWidget *child =
        create_margined(margins[i]);

      sit_box_append (SIT_BOX (box), child);
    }

  sit_window_present (SIT_WINDOW (test_window));
}

static void
open_valigned_label_window (void)
{
  SitWidget *window, *box, *label, *frame;

  window = sit_window_new ();

  g_signal_connect (test_window, "destroy", G_CALLBACK (quit_cb), &done);

  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_window_set_child (SIT_WINDOW (window), box);

  label = sit_label_new ("Both labels expand");
  sit_box_append (SIT_BOX (box), label);

  label = sit_label_new ("Some wrapping text with width-chars = 15 and max-width-chars = 35");
  sit_label_set_wrap  (SIT_LABEL (label), TRUE);
  sit_label_set_width_chars  (SIT_LABEL (label), 15);
  sit_label_set_max_width_chars  (SIT_LABEL (label), 35);

  frame  = sit_frame_new (NULL);
  sit_frame_set_child (SIT_FRAME (frame), label);

  sit_widget_set_valign (frame, SIT_ALIGN_CENTER);
  sit_widget_set_halign (frame, SIT_ALIGN_CENTER);

  sit_box_append (SIT_BOX (box), frame);

  sit_window_present (SIT_WINDOW (window));
}

int
main (int argc, char *argv[])
{
  SitCssProvider *provider;

  sit_init ();

  provider = sit_css_provider_new ();
  sit_css_provider_load_from_string (provider,
    ".black-bg { background-color: black; }"
    ".red-bg { background-color: red; }"
    ".blue-bg { background-color: blue; }");
  sit_style_context_add_provider_for_display (sit_display_get_default (),
                                              SIT_STYLE_PROVIDER (provider),
                                              SIT_STYLE_PROVIDER_PRIORITY_APPLICATION);
  g_object_unref (provider);

  if (g_getenv ("RTL"))
    sit_widget_set_default_direction (SIT_TEXT_DIR_RTL);

  open_test_window ();
  open_control_window ();
  open_alignment_window ();
  open_margin_window ();
  open_valigned_label_window ();

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
