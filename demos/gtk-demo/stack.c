/* Stack
 *
 * SitStack is a container that shows a single child at a time,
 * with nice transitions when the visible child changes.
 *
 * SitStackSwitcher adds buttons to control which child is visible.
 */

#include <sit/sit.h>

SitWidget *
do_stack (SitWidget *do_widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitBuilder *builder;

      builder = sit_builder_new_from_resource ("/stack/stack.ui");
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
