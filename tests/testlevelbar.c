#include <sit/sit.h>

static SitWidget *
create_level_bar (void)
{
  SitWidget *bar;

  bar = sit_level_bar_new ();
  sit_level_bar_set_min_value (SIT_LEVEL_BAR (bar), 0.0);
  sit_level_bar_set_max_value (SIT_LEVEL_BAR (bar), 10.0);

  sit_level_bar_add_offset_value (SIT_LEVEL_BAR (bar),
                                  SIT_LEVEL_BAR_OFFSET_LOW, 1.0);

  sit_level_bar_add_offset_value (SIT_LEVEL_BAR (bar),
                                  SIT_LEVEL_BAR_OFFSET_HIGH, 9.0);

  sit_level_bar_add_offset_value (SIT_LEVEL_BAR (bar),
                                  "full", 10.0);

  sit_level_bar_add_offset_value (SIT_LEVEL_BAR (bar),
                                  "my-offset", 5.0);

  return bar;
}

static void
add_custom_css (void)
{
  SitCssProvider *provider;
  const char data[] =
  "levelbar block.my-offset {"
  "   background: magenta;"
  "}";

  provider = sit_css_provider_new ();
  sit_css_provider_load_from_string (provider, data);
  sit_style_context_add_provider_for_display (sit_display_get_default (),
                                              SIT_STYLE_PROVIDER (provider),
                                              SIT_STYLE_PROVIDER_PRIORITY_APPLICATION);
}

static gboolean
increase_level (gpointer data)
{
  SitLevelBar *bar = data;
  double value;

  value = sit_level_bar_get_value (bar);
  value += 0.1;
  if (value >= sit_level_bar_get_max_value (bar))
    value = sit_level_bar_get_min_value (bar);
  sit_level_bar_set_value (bar, value);

  return G_SOURCE_CONTINUE;
}

static void
toggle (SitSwitch *sw, GParamSpec *pspec, SitLevelBar *bar)
{
  if (sit_switch_get_active (sw))
    sit_level_bar_set_mode (bar, SIT_LEVEL_BAR_MODE_DISCRETE);
  else
    sit_level_bar_set_mode (bar, SIT_LEVEL_BAR_MODE_CONTINUOUS);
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
  SitWidget *box;
  SitWidget *bar;
  SitWidget *box2;
  SitWidget *sw;
  gboolean done = FALSE;

  sit_init ();

  add_custom_css ();

  window = sit_window_new ();
  sit_window_set_default_size (SIT_WINDOW (window), 500, 100);
  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
  sit_widget_set_margin_start (box, 20);
  sit_widget_set_margin_end (box, 20);
  sit_widget_set_margin_top (box, 20);
  sit_widget_set_margin_bottom (box, 20);
  bar = create_level_bar ();
  sit_window_set_child (SIT_WINDOW (window), box);
  sit_box_append (SIT_BOX (box), bar);
  box2 = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
  sit_box_append (SIT_BOX (box), box2);
  sit_box_append (SIT_BOX (box2), sit_label_new ("Discrete"));
  sw = sit_switch_new ();
  sit_box_append (SIT_BOX (box2), sw);
  g_signal_connect (sw, "notify::active", G_CALLBACK (toggle), bar);

  sit_window_present (SIT_WINDOW (window));

  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);

  g_timeout_add (100, increase_level, bar);
  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}

