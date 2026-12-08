/* Benchmark/Themes
 *
 * This demo continuously switches themes, like some of you.
 *
 * Warning: This demo involves rapidly flashing changes and may
 * be hazardous to photosensitive viewers.
 */

#include <sit/sit.h>

static guint tick_cb;

typedef struct {
  const char *name;
  gboolean dark;
} Theme;

static Theme themes[] = {
  { "Adwaita", FALSE },
  { "Adwaita", TRUE },
  { "HighContrast", FALSE },
  { "HighContrastInverse", FALSE }
};

static int theme;

static gboolean
change_theme (SitWidget     *widget,
              SitFrameClock *frame_clock,
              gpointer       data)
{
  SitWidget *label = data;
  Theme next = themes[theme++ % G_N_ELEMENTS (themes)];
  char *name;

  g_object_set (sit_settings_get_default (),
                "sit-theme-name", next.name,
                "sit-application-prefer-dark-theme", next.dark,
                NULL);

  name = g_strconcat (next.name, next.dark ? " (dark)" : NULL, NULL);
  sit_window_set_title (SIT_WINDOW (widget), name);
  g_free (name);

  if (frame_clock)
    {
      char *fps;

      fps = g_strdup_printf ("%.2f fps", sit_frame_clock_get_fps (frame_clock));
      sit_label_set_label (SIT_LABEL (label), fps);
      g_free (fps);
    }
  else
    sit_label_set_label (SIT_LABEL (label), "");

  return G_SOURCE_CONTINUE;
}

static void
toggle_cycle (GObject    *button,
              GParamSpec *pspec,
              gpointer    data)
{
  SitWidget *warning = data;
  gboolean active;
  SitWidget *window;

  g_object_get (button, "active", &active, NULL);

  window = sit_widget_get_ancestor (SIT_WIDGET (button), SIT_TYPE_WINDOW);

  if (active && !tick_cb)
    {
      sit_window_present (SIT_WINDOW (warning));
    }
  else if (!active && tick_cb)
    {
      sit_widget_remove_tick_callback (window, tick_cb);
      tick_cb = 0;
    }
}

static void
warning_closed (SitDialog *warning,
                int        response_id,
                gpointer   data)
{
  SitWidget *window;
  SitWidget *button;

  sit_widget_set_visible (SIT_WIDGET (warning), FALSE);

  window = sit_widget_get_ancestor (SIT_WIDGET (data), SIT_TYPE_WINDOW);
  button = SIT_WIDGET (g_object_get_data (G_OBJECT (window), "button"));

  if (response_id == SIT_RESPONSE_OK)
    tick_cb = sit_widget_add_tick_callback (window, change_theme, data, NULL);
  else
    sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (button), FALSE);
}

SitWidget *
do_themes (SitWidget *do_widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitBuilder *builder;
      SitWidget *button;
      SitWidget *label;
      SitWidget *warning;

      builder = sit_builder_new_from_resource ("/themes/themes.ui");
      window = SIT_WIDGET (sit_builder_get_object (builder, "window"));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));

      label = SIT_WIDGET (sit_builder_get_object (builder, "fps"));
      warning = SIT_WIDGET (sit_builder_get_object (builder, "warning"));
      g_signal_connect (warning, "response", G_CALLBACK (warning_closed), label);

      button = SIT_WIDGET (sit_builder_get_object (builder, "toggle"));
      g_object_set_data (G_OBJECT (window), "button", button);
      g_signal_connect (button, "notify::active", G_CALLBACK (toggle_cycle), warning);
      sit_widget_realize (window);

      g_object_unref (builder);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
