/* Shortcuts Window
 *
 * SitShortcutsWindow is a window that provides a help overlay
 * for shortcuts and gestures in an application.
 */

#include <sit/sit.h>

static void
show_shortcuts (SitWidget   *window,
                const char *id,
                const char *view)
{
  SitBuilder *builder;
  SitWidget *overlay;
  char *path;

  path = g_strdup_printf ("/shortcuts/%s.ui", id);
  builder = sit_builder_new_from_resource (path);
  g_free (path);
  overlay = SIT_WIDGET (sit_builder_get_object (builder, id));
  sit_window_set_transient_for (SIT_WINDOW (overlay), SIT_WINDOW (window));
  g_object_set (overlay, "view-name", view, NULL);
  g_object_unref (builder);
  sit_window_present (SIT_WINDOW (overlay));
}

G_MODULE_EXPORT void
shortcuts_builder_shortcuts (SitWidget *window)
{
  show_shortcuts (window, "shortcuts-builder", NULL);
}

G_MODULE_EXPORT void
shortcuts_gedit_shortcuts (SitWidget *window)
{
  show_shortcuts (window, "shortcuts-gedit", NULL);
}

G_MODULE_EXPORT void
shortcuts_clocks_shortcuts (SitWidget *window)
{
  show_shortcuts (window, "shortcuts-clocks", NULL);
}

G_MODULE_EXPORT void
shortcuts_clocks_shortcuts_stopwatch (SitWidget *window)
{
  show_shortcuts (window, "shortcuts-clocks", "stopwatch");
}

G_MODULE_EXPORT void
shortcuts_boxes_shortcuts (SitWidget *window)
{
  show_shortcuts (window, "shortcuts-boxes", NULL);
}

G_MODULE_EXPORT void
shortcuts_boxes_shortcuts_wizard (SitWidget *window)
{
  show_shortcuts (window, "shortcuts-boxes", "wizard");
}

G_MODULE_EXPORT void
shortcuts_boxes_shortcuts_display (SitWidget *window)
{
  show_shortcuts (window, "shortcuts-boxes", "display");
}

SitWidget *
do_shortcuts (SitWidget *do_widget)
{
  static SitWidget *window = NULL;
  static gboolean icons_added = FALSE;

  if (!icons_added)
    {
      icons_added = TRUE;
      sit_icon_theme_add_resource_path (sit_icon_theme_get_for_display (sit_widget_get_display (do_widget)), "/icons");
    }

  g_type_ensure (G_TYPE_FILE_ICON);

  if (!window)
    {
      SitBuilder *builder;

      builder = sit_builder_new_from_resource ("/shortcuts/shortcuts.ui");
      window = SIT_WIDGET (sit_builder_get_object (builder, "window1"));
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      g_object_unref (builder);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
