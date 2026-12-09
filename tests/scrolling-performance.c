/* -*- mode: C; c-basic-offset: 2; indent-tabs-mode: nil; -*- */

#include <sit/sit.h>
#include <math.h>

#include "frame-stats.h"

static gboolean resize_window = FALSE;

/* Stub definition of MyTextView which is used in the
 * widget-factory.ui file. We just need this so the
 * test keeps working
 */
typedef struct
{
  SitTextView tv;
} MyTextView;

typedef SitTextViewClass MyTextViewClass;

static GType my_text_view_get_type (void);
G_DEFINE_TYPE (MyTextView, my_text_view, SIT_TYPE_TEXT_VIEW)

static void
my_text_view_init (MyTextView *tv) {}

static void
my_text_view_class_init (MyTextViewClass *tv_class) {}



static SitWidget *
create_widget_factory_content (void)
{
  GError *error = NULL;
  SitBuilder *builder;
  SitWidget *result;

  g_type_ensure (my_text_view_get_type ());
  builder = sit_builder_new ();
  sit_builder_add_from_file (builder, "./testsuite/sit/focus-chain/widget-factory.ui", &error);
  if (error != NULL)
    g_error ("Failed to create widgets: %s", error->message);

  result = SIT_WIDGET (sit_builder_get_object (builder, "box1"));
  g_object_ref (result);
  sit_window_set_child (SIT_WINDOW (sit_widget_get_parent (result)), NULL);
  g_object_unref (builder);

  return result;
}

static void
set_adjustment_to_fraction (SitAdjustment *adjustment,
                            double         fraction)
{
  double upper = sit_adjustment_get_upper (adjustment);
  double lower = sit_adjustment_get_lower (adjustment);
  double page_size = sit_adjustment_get_page_size (adjustment);

  sit_adjustment_set_value (adjustment,
                            (1 - fraction) * lower +
                            fraction * (upper - page_size));
}

static gboolean
scroll_viewport (SitWidget     *viewport,
                 SitFrameClock *frame_clock,
                 gpointer       user_data)
{
  static gint64 start_time;
  gint64 now = sit_frame_clock_get_frame_time (frame_clock);
  double elapsed;
  SitAdjustment *hadjustment, *vadjustment;

  if (start_time == 0)
    start_time = now;

  elapsed = (now - start_time) / 1000000.;

  hadjustment = sit_scrollable_get_hadjustment (SIT_SCROLLABLE (viewport));
  vadjustment = sit_scrollable_get_vadjustment (SIT_SCROLLABLE (viewport));

  set_adjustment_to_fraction (hadjustment, 0.5 + 0.5 * sin (elapsed));
  set_adjustment_to_fraction (vadjustment, 0.5 + 0.5 * cos (elapsed));
  if (resize_window)
    sit_window_set_default_size (SIT_WINDOW (user_data),
                                 800 + 128 * sin (elapsed * 2),
                                 600 + 96 * cos (elapsed * 2));

  return TRUE;
}

static GOptionEntry options[] = {
  { "resize", 0, 0, G_OPTION_ARG_NONE, &resize_window, "Resize the window while scrolling", NULL },
  { NULL }
};

static void
quit_cb (SitWidget *widget,
         gpointer   data)
{
  gboolean *done = data;

  *done = TRUE;

  g_main_context_wakeup (NULL);
}

int
main (int argc, char **argv)
{
  SitWidget *window;
  SitWidget *scrolled_window;
  SitWidget *viewport;
  SitWidget *grid;
  GError *error = NULL;
  int i;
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
  frame_stats_ensure (SIT_WINDOW (window));
  sit_window_set_default_size (SIT_WINDOW (window), 800, 600);

  scrolled_window = sit_scrolled_window_new ();
  sit_window_set_child (SIT_WINDOW (window), scrolled_window);

  viewport = sit_viewport_new (NULL, NULL);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (scrolled_window), viewport);

  grid = sit_grid_new ();
  sit_viewport_set_child (SIT_VIEWPORT (viewport), grid);

  for (i = 0; i < 4; i++)
    {
      SitWidget *content = create_widget_factory_content ();
      sit_grid_attach (SIT_GRID (grid), content,
                       i % 2, i / 2, 1, 1);
      g_object_unref (content);
    }

  sit_widget_add_tick_callback (viewport,
                                scroll_viewport,
                                window,
                                NULL);

  sit_window_present (SIT_WINDOW (window));
  g_signal_connect (window, "destroy",
                    G_CALLBACK (quit_cb), &done);

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
