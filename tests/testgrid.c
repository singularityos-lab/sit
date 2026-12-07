#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static SitWidget *
oriented_test_widget (const char *label, const char *color)
{
  SitWidget *box;
  SitWidget *widget;
  SitCssProvider *provider;
  char *data;

  widget = sit_label_new (label);
  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  provider = sit_css_provider_new ();
  data = g_strdup_printf ("box { background: %s; }", color);
  sit_css_provider_load_from_data (provider, data, -1);
  sit_style_context_add_provider (sit_widget_get_style_context (box),
                                  SIT_STYLE_PROVIDER (provider),
                                  SIT_STYLE_PROVIDER_PRIORITY_APPLICATION);
  g_free (data);
  g_object_unref (provider);
  sit_box_append (SIT_BOX (box), widget);

  return box;
}

static SitWidget *
test_widget (const char *label, const char *color)
{
  return oriented_test_widget (label, color);
}

static SitOrientation o;

static void
toggle_orientation (SitGestureClick *gesture,
                    guint            n_press,
                    double           x,
                    double           y,
                    SitGrid         *grid)
{
  o = 1 - o;
  sit_orientable_set_orientation (SIT_ORIENTABLE (grid), o);
}

static void
simple_grid (void)
{
  SitWidget *window;
  SitWidget *grid;
  SitWidget *test1, *test2, *test3, *test4, *test5, *test6;
  SitGesture *gesture;

  window = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (window), "Orientation");
  grid = sit_grid_new ();
  sit_window_set_child (SIT_WINDOW (window), grid);

  gesture = sit_gesture_click_new ();
  g_signal_connect (gesture, "pressed", G_CALLBACK (toggle_orientation), grid);
  sit_widget_add_controller (window, SIT_EVENT_CONTROLLER (gesture));

  sit_grid_set_column_spacing (SIT_GRID (grid), 5);
  sit_grid_set_row_spacing (SIT_GRID (grid), 5);
  test1 = test_widget ("1", "red");
  sit_grid_attach (SIT_GRID (grid), test1, 0, 0, 1, 1);
  test2 = test_widget ("2", "green");
  sit_grid_attach (SIT_GRID (grid), test2, 1, 0, 1, 1);
  test3 = test_widget ("3", "blue");
  sit_grid_attach (SIT_GRID (grid), test3, 2, 0, 1, 1);
  test4 = test_widget ("4", "green");
  sit_grid_attach (SIT_GRID (grid), test4, 0, 1, 1, 1);
  sit_widget_set_vexpand (test4, TRUE);
  test5 = test_widget ("5", "blue");
  sit_grid_attach_next_to (SIT_GRID (grid), test5, test4, SIT_POS_RIGHT, 2, 1);
  test6 = test_widget ("6", "yellow");
  sit_grid_attach (SIT_GRID (grid), test6, -1, 0, 1, 2);
  sit_widget_set_hexpand (test6, TRUE);

  g_assert (sit_grid_get_child_at (SIT_GRID (grid), 0, -1) == NULL);
  g_assert (sit_grid_get_child_at (SIT_GRID (grid), 0, 0) == test1);
  g_assert (sit_grid_get_child_at (SIT_GRID (grid), 1, 0) == test2);
  g_assert (sit_grid_get_child_at (SIT_GRID (grid), 0, 1) == test4);
  g_assert (sit_grid_get_child_at (SIT_GRID (grid), -1, 0) == test6);
  g_assert (sit_grid_get_child_at (SIT_GRID (grid), -1, 1) == test6);
  g_assert (sit_grid_get_child_at (SIT_GRID (grid), -1, 2) == NULL);
  sit_window_present (SIT_WINDOW (window));
}

static void
text_grid (void)
{
  SitWidget *window;
  SitWidget *grid;
  SitWidget *paned1;
  SitWidget *box;
  SitWidget *label;

  window = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (window), "Height-for-Width");
  paned1 = sit_paned_new (SIT_ORIENTATION_HORIZONTAL);
  sit_window_set_child (SIT_WINDOW (window), paned1);

  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_paned_set_start_child (SIT_PANED (paned1), box);
  sit_paned_set_resize_start_child (SIT_PANED (paned1), TRUE);
  sit_paned_set_shrink_start_child (SIT_PANED (paned1), FALSE);
  sit_paned_set_end_child (SIT_PANED (paned1), sit_label_new ("Space"));
  sit_paned_set_resize_end_child (SIT_PANED (paned1), TRUE);
  sit_paned_set_shrink_end_child (SIT_PANED (paned1), FALSE);

  grid = sit_grid_new ();
  sit_orientable_set_orientation (SIT_ORIENTABLE (grid), SIT_ORIENTATION_VERTICAL);
  sit_box_append (SIT_BOX (box), sit_label_new ("Above"));
  sit_box_append (SIT_BOX (box), sit_separator_new (SIT_ORIENTATION_HORIZONTAL));
  sit_box_append (SIT_BOX (box), grid);
  sit_box_append (SIT_BOX (box), sit_separator_new (SIT_ORIENTATION_HORIZONTAL));
  sit_box_append (SIT_BOX (box), sit_label_new ("Below"));

  label = sit_label_new ("Some text that may wrap if it has to");
  sit_label_set_width_chars (SIT_LABEL (label), 10);
  sit_label_set_wrap (SIT_LABEL (label), TRUE);
  sit_grid_attach (SIT_GRID (grid), label, 0, 0, 1, 1);

  sit_grid_attach (SIT_GRID (grid), test_widget ("1", "red"), 1, 0, 1, 1);
  sit_grid_attach (SIT_GRID (grid), test_widget ("2", "blue"), 0, 1, 1, 1);

  label = sit_label_new ("Some text that may wrap if it has to");
  sit_label_set_ellipsize (SIT_LABEL (label), PANGO_ELLIPSIZE_END);
  sit_label_set_width_chars (SIT_LABEL (label), 10);
  sit_grid_attach (SIT_GRID (grid), label, 1, 1, 1, 1);

  sit_window_present (SIT_WINDOW (window));
}

static void
box_comparison (void)
{
  SitWidget *window;
  SitWidget *vbox;
  SitWidget *box;
  SitWidget *label;
  SitWidget *grid;

  window = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (window), "Grid vs. Box");
  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 5);
  sit_window_set_child (SIT_WINDOW (window), vbox);

  sit_box_append (SIT_BOX (vbox), sit_label_new ("Above"));
  sit_box_append (SIT_BOX (vbox), sit_separator_new (SIT_ORIENTATION_HORIZONTAL));

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_box_append (SIT_BOX (vbox), box);

  sit_box_append (SIT_BOX (box), test_widget ("1", "white"));

  label = sit_label_new ("Some ellipsizing text");
  sit_label_set_ellipsize (SIT_LABEL (label), PANGO_ELLIPSIZE_END);
  sit_label_set_width_chars (SIT_LABEL (label), 10);
  sit_box_append (SIT_BOX (box), label);

  sit_box_append (SIT_BOX (box), test_widget ("2", "green"));

  label = sit_label_new ("Some text that may wrap if needed");
  sit_label_set_wrap (SIT_LABEL (label), TRUE);
  sit_label_set_width_chars (SIT_LABEL (label), 10);
  sit_box_append (SIT_BOX (box), label);

  sit_box_append (SIT_BOX (box), test_widget ("3", "red"));

  grid = sit_grid_new ();
  sit_orientable_set_orientation (SIT_ORIENTABLE (grid), SIT_ORIENTATION_VERTICAL);
  sit_box_append (SIT_BOX (vbox), sit_separator_new (SIT_ORIENTATION_HORIZONTAL));
  sit_box_append (SIT_BOX (vbox), grid);

  sit_grid_attach (SIT_GRID (grid), test_widget ("1", "white"), 0, 0, 1, 1);

  label = sit_label_new ("Some ellipsizing text");
  sit_label_set_ellipsize (SIT_LABEL (label), PANGO_ELLIPSIZE_END);
  sit_label_set_width_chars (SIT_LABEL (label), 10);
  sit_grid_attach (SIT_GRID (grid), label, 1, 0, 1, 1);
  sit_widget_set_hexpand (label, TRUE);

  sit_grid_attach (SIT_GRID (grid), test_widget ("2", "green"), 2, 0, 1, 1);

  label = sit_label_new ("Some text that may wrap if needed");
  sit_label_set_wrap (SIT_LABEL (label), TRUE);
  sit_label_set_width_chars (SIT_LABEL (label), 10);
  sit_grid_attach (SIT_GRID (grid), label, 3, 0, 1, 1);
  sit_widget_set_hexpand (label, TRUE);

  sit_grid_attach (SIT_GRID (grid), test_widget ("3", "red"), 4, 0, 1, 1);

  sit_box_append (SIT_BOX (vbox), sit_separator_new (SIT_ORIENTATION_HORIZONTAL));
  sit_box_append (SIT_BOX (vbox), sit_label_new ("Below"));

  sit_window_present (SIT_WINDOW (window));
}

static void
empty_line (void)
{
  SitWidget *window;
  SitWidget *grid;
  SitWidget *child;

  window = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (window), "Empty row");
  grid = sit_grid_new ();
  sit_window_set_child (SIT_WINDOW (window), grid);

  sit_grid_set_row_spacing (SIT_GRID (grid), 10);
  sit_grid_set_column_spacing (SIT_GRID (grid), 10);

  child = test_widget ("(0, 0)", "red");
  sit_grid_attach (SIT_GRID (grid), child, 0, 0, 1, 1);
  sit_widget_set_hexpand (child, TRUE);
  sit_widget_set_vexpand (child, TRUE);

  sit_grid_attach (SIT_GRID (grid), test_widget ("(0, 1)", "blue"), 0, 1, 1, 1);

  sit_grid_attach (SIT_GRID (grid), test_widget ("(10, 0)", "green"), 10, 0, 1, 1);
  sit_grid_attach (SIT_GRID (grid), test_widget ("(10, 1)", "magenta"), 10, 1, 1, 1);

  sit_window_present (SIT_WINDOW (window));
}

static void
empty_grid (void)
{
  SitWidget *window;
  SitWidget *grid;
  SitWidget *child;

  window = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (window), "Empty grid");
  grid = sit_grid_new ();
  sit_window_set_child (SIT_WINDOW (window), grid);

  sit_grid_set_row_spacing (SIT_GRID (grid), 10);
  sit_grid_set_column_spacing (SIT_GRID (grid), 10);
  sit_grid_set_row_homogeneous (SIT_GRID (grid), TRUE);

  child = test_widget ("(0, 0)", "red");
  sit_grid_attach (SIT_GRID (grid), child, 0, 0, 1, 1);
  sit_widget_set_hexpand (child, TRUE);
  sit_widget_set_vexpand (child, TRUE);

  sit_window_present (SIT_WINDOW (window));
  sit_widget_hide (child);
}

static void
scrolling (void)
{
  SitWidget *window;
  SitWidget *sw;
  SitWidget *viewport;
  SitWidget *grid;
  SitWidget *child;
  int i;

  window = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (window), "Scrolling");
  sw = sit_scrolled_window_new ();
  viewport = sit_viewport_new (NULL, NULL);
  grid = sit_grid_new ();

  sit_window_set_child (SIT_WINDOW (window), sw);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), viewport);
  sit_viewport_set_child (SIT_VIEWPORT (viewport), grid);

  child = oriented_test_widget ("#800080", "#800080");
  sit_grid_attach (SIT_GRID (grid), child, 0, 0, 1, 1);
  sit_widget_set_hexpand (child, TRUE);
  sit_widget_set_vexpand (child, TRUE);

  for (i = 1; i < 16; i++)
    {
      char *color;
      color = g_strdup_printf ("#%02x00%02x", 128 + 8*i, 128 - 8*i);
      child = test_widget (color, color);
      sit_grid_attach (SIT_GRID (grid), child, 0, i, i + 1, 1);
      sit_widget_set_hexpand (child, TRUE);
      g_free (color);
    }

  for (i = 1; i < 16; i++)
    {
      char *color;
      color = g_strdup_printf ("#%02x00%02x", 128 - 8*i, 128 + 8*i);
      child = oriented_test_widget (color, color);
      sit_grid_attach (SIT_GRID (grid), child, i, 0, 1, i);
      sit_widget_set_vexpand (child, TRUE);
      g_free (color);
    }

  sit_window_present (SIT_WINDOW (window));
}

static void
insert_cb (SitButton *button, SitWidget *window)
{
  SitGrid *g, *g1, *g2, *g3, *g4;
  SitWidget *child;
  gboolean inserted;

  g = SIT_GRID (sit_window_get_child (SIT_WINDOW (window)));
  g1 = SIT_GRID (sit_grid_get_child_at (g, 0, 0));
  g2 = SIT_GRID (sit_grid_get_child_at (g, 1, 0));
  g3 = SIT_GRID (sit_grid_get_child_at (g, 0, 1));
  g4 = SIT_GRID (sit_grid_get_child_at (g, 1, 1));

  inserted = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (button), "inserted"));

  if (inserted)
    {
      sit_grid_remove_row (g1, 1);
      sit_grid_remove_column (g2, 1);
      sit_grid_remove_row (g3, 1);
      sit_grid_remove_column (g4, 1);
    }
  else
    {
      sit_grid_insert_row (g1, 1);
      sit_grid_attach (g1, test_widget ("(0, 1)", "red"), 0, 1, 1, 1);
      sit_grid_attach (g1, test_widget ("(2, 1)", "red"), 2, 1, 1, 1);

      sit_grid_insert_column (g2, 1);
      sit_grid_attach (g2, test_widget ("(1, 0)", "red"), 1, 0, 1, 1);
      sit_grid_attach (g2, test_widget ("(1, 2)", "red"), 1, 2, 1, 1);

      child = sit_grid_get_child_at (g3, 0, 0);
      sit_grid_insert_next_to (g3, child, SIT_POS_BOTTOM);
      sit_grid_attach (g3, test_widget ("(0, 1)", "red"), 0, 1, 1, 1);
      sit_grid_attach (g3, test_widget ("(2, 1)", "red"), 2, 1, 1, 1);

      child = sit_grid_get_child_at (g4, 0, 0);
      sit_grid_insert_next_to (g4, child, SIT_POS_RIGHT);
      sit_grid_attach (g4, test_widget ("(1, 0)", "red"), 1, 0, 1, 1);
      sit_grid_attach (g4, test_widget ("(1, 2)", "red"), 1, 2, 1, 1);
    }

  sit_button_set_label (button, inserted ? "Insert" : "Remove");
  g_object_set_data (G_OBJECT (button), "inserted", GINT_TO_POINTER (!inserted));
}

static void
insert (void)
{
  SitWidget *window;
  SitWidget *g;
  SitWidget *grid;
  SitWidget *child;
  SitWidget *button;

  window = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (window), "Insertion / Removal");

  g = sit_grid_new ();
  sit_grid_set_row_spacing (SIT_GRID (g), 10);
  sit_grid_set_column_spacing (SIT_GRID (g), 10);
  sit_window_set_child (SIT_WINDOW (window), g);

  grid = sit_grid_new ();
  sit_grid_attach (SIT_GRID (g), grid, 0, 0, 1, 1);

  sit_grid_attach (SIT_GRID (grid), test_widget ("(0, 0)", "blue"), 0, 0, 1, 1);
  sit_grid_attach (SIT_GRID (grid), test_widget ("(0, 1)", "blue"), 0, 1, 1, 1);
  sit_grid_attach (SIT_GRID (grid), test_widget ("(1, 0)", "green"), 1, 0, 1, 2);
  sit_grid_attach (SIT_GRID (grid), test_widget ("(2, 0)", "yellow"), 2, 0, 1, 1);
  sit_grid_attach (SIT_GRID (grid), test_widget ("(2, 1)", "yellow"), 2, 1, 1, 1);

  grid = sit_grid_new ();
  sit_grid_attach (SIT_GRID (g), grid, 1, 0, 1, 1);

  sit_grid_attach (SIT_GRID (grid), test_widget ("(0, 0)", "blue"), 0, 0, 1, 1);
  sit_grid_attach (SIT_GRID (grid), test_widget ("(1, 0)", "blue"), 1, 0, 1, 1);
  sit_grid_attach (SIT_GRID (grid), test_widget ("(0, 1)", "green"), 0, 1, 2, 1);
  sit_grid_attach (SIT_GRID (grid), test_widget ("(0, 2)", "yellow"), 0, 2, 1, 1);
  sit_grid_attach (SIT_GRID (grid), test_widget ("(1, 2)", "yellow"), 1, 2, 1, 1);

  grid = sit_grid_new ();
  sit_grid_attach (SIT_GRID (g), grid, 0, 1, 1, 1);

  child = test_widget ("(0, 0)", "blue");
  sit_grid_attach (SIT_GRID (grid), child, 0, 0, 1, 1);
  sit_grid_attach (SIT_GRID (grid), test_widget ("(0, 1)", "blue"), 0, 1, 1, 1);
  sit_grid_attach (SIT_GRID (grid), test_widget ("(1, 0)", "green"), 1, 0, 1, 2);
  sit_grid_attach (SIT_GRID (grid), test_widget ("(2, 0)", "yellow"), 2, 0, 1, 1);
  sit_grid_attach (SIT_GRID (grid), test_widget ("(2, 1)", "yellow"), 2, 1, 1, 1);

  grid = sit_grid_new ();
  sit_grid_attach (SIT_GRID (g), grid, 1, 1, 1, 1);

  child = test_widget ("(0, 0)", "blue");
  sit_grid_attach (SIT_GRID (grid), child, 0, 0, 1, 1);
  sit_grid_attach (SIT_GRID (grid), test_widget ("(1, 0)", "blue"), 1, 0, 1, 1);
  sit_grid_attach (SIT_GRID (grid), test_widget ("(0, 1)", "green"), 0, 1, 2, 1);
  sit_grid_attach (SIT_GRID (grid), test_widget ("(0, 2)", "yellow"), 0, 2, 1, 1);
  sit_grid_attach (SIT_GRID (grid), test_widget ("(1, 2)", "yellow"), 1, 2, 1, 1);

  button = sit_button_new_with_label ("Insert");
  g_signal_connect (button, "clicked", G_CALLBACK (insert_cb), window);
  sit_grid_attach (SIT_GRID (g), button, 0, 2, 2, 1);

  sit_window_present (SIT_WINDOW (window));
}

static void
spanning_grid (void)
{
  SitWidget *window;
  SitWidget *g;
  SitWidget *c;

  /* inspired by bug 698660
   * the row/column that are empty except for the spanning
   * child need to stay collapsed
   */

  window = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (window), "Spanning");

  g = sit_grid_new ();
  sit_window_set_child (SIT_WINDOW (window), g);

  c = test_widget ("0", "blue");
  sit_widget_set_hexpand (c, TRUE);
  sit_grid_attach (SIT_GRID (g), c, 0, 4, 4, 1);

  c = test_widget ("1", "green");
  sit_widget_set_vexpand (c, TRUE);
  sit_grid_attach (SIT_GRID (g), c, 4, 0, 1, 4);

  c = test_widget ("2", "red");
  sit_widget_set_hexpand (c, TRUE);
  sit_widget_set_vexpand (c, TRUE);
  sit_grid_attach (SIT_GRID (g), c, 3, 3, 1, 1);

  c = test_widget ("3", "yellow");
  sit_grid_attach (SIT_GRID (g), c, 0, 3, 2, 1);

  c = test_widget ("4", "orange");
  sit_grid_attach (SIT_GRID (g), c, 3, 0, 1, 2);

  c = test_widget ("5", "purple");
  sit_grid_attach (SIT_GRID (g), c, 1, 1, 1, 1);

  c = test_widget ("6", "white");
  sit_grid_attach (SIT_GRID (g), c, 0, 1, 1, 1);

  c = test_widget ("7", "cyan");
  sit_grid_attach (SIT_GRID (g), c, 1, 0, 1, 1);

  sit_window_present (SIT_WINDOW (window));
}

int
main (int argc, char *argv[])
{
  sit_init ();

  if (g_getenv ("RTL"))
    sit_widget_set_default_direction (SIT_TEXT_DIR_RTL);

  simple_grid ();
  text_grid ();
  box_comparison ();
  empty_line ();
  scrolling ();
  insert ();
  empty_grid ();
  spanning_grid ();

  while (TRUE)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
