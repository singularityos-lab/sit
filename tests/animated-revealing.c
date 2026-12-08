/* -*- mode: C; c-basic-offset: 2; indent-tabs-mode: nil; -*- */

#include <sit/sit.h>

#include "frame-stats.h"

double reveal_time = 5;

static GOptionEntry options[] = {
  { "time", 't', 0, G_OPTION_ARG_DOUBLE, &reveal_time, "Reveal time", "SECONDS" },
  { NULL }
};

static void
toggle_reveal (SitRevealer *revealer)
{
  sit_revealer_set_reveal_child (revealer, !sit_revealer_get_reveal_child (revealer));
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
main(int argc, char **argv)
{
  SitWidget *window, *revealer, *grid, *widget;
  SitCssProvider *cssprovider;
  GError *error = NULL;
  guint x, y;
  gboolean done = FALSE;

  GOptionContext *context = g_option_context_new (NULL);
  g_option_context_add_main_entries (context, options, NULL);
  frame_stats_add_options (g_option_context_get_main_group (context));

  if (!g_option_context_parse (context, &argc, &argv, &error))
    {
      g_printerr ("Option parsing failed: %s\n", error->message);
      return 1;
    }

  sit_init ();

  window = sit_window_new ();
  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);
  frame_stats_ensure (SIT_WINDOW (window));

  revealer = sit_revealer_new ();
  sit_widget_set_valign (revealer, SIT_ALIGN_START);
  sit_revealer_set_transition_type (SIT_REVEALER (revealer), SIT_REVEALER_TRANSITION_TYPE_SLIDE_DOWN);
  sit_revealer_set_transition_duration (SIT_REVEALER (revealer), reveal_time * 1000);
  sit_revealer_set_reveal_child (SIT_REVEALER (revealer), TRUE);
  g_signal_connect_after (revealer, "map", G_CALLBACK (toggle_reveal), NULL);
  g_signal_connect_after (revealer, "notify::child-revealed", G_CALLBACK (toggle_reveal), NULL);
  sit_window_set_child (SIT_WINDOW (window), revealer);

  grid = sit_grid_new ();
  sit_revealer_set_child (SIT_REVEALER (revealer), grid);

  cssprovider = sit_css_provider_new ();
  sit_css_provider_load_from_string (cssprovider, "* { padding: 2px; text-shadow: 5px 5px 2px grey; }");
  sit_style_context_add_provider_for_display (sit_display_get_default (),
                                              SIT_STYLE_PROVIDER (cssprovider),
                                              SIT_STYLE_PROVIDER_PRIORITY_APPLICATION);

  for (x = 0; x < 10; x++)
    {
      for (y = 0; y < 20; y++)
        {
          widget = sit_label_new ("Hello World");
          sit_grid_attach (SIT_GRID (grid), widget, x, y, 1, 1);
        }
    }

  sit_window_present (SIT_WINDOW (window));

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
