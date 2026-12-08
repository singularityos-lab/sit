/* Theming/Style Classes
 *
 * SIT uses CSS for theming. Style classes can be associated
 * with widgets to inform the theme about intended rendering.
 *
 * This demo shows some common examples where theming features
 * of SIT are used for certain effects: primary toolbars
 * and linked buttons.
 */

#include <sit/sit.h>

static SitWidget *window = NULL;

SitWidget *
do_theming_style_classes (SitWidget *do_widget)
{
  SitWidget *grid;
  SitBuilder *builder;

  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_title (SIT_WINDOW (window), "Style Classes");
      sit_window_set_resizable (SIT_WINDOW (window), FALSE);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      builder = sit_builder_new_from_resource ("/theming_style_classes/theming.ui");

      grid = (SitWidget *)sit_builder_get_object (builder, "grid");
      sit_window_set_child (SIT_WINDOW (window), grid);
      g_object_unref (builder);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
