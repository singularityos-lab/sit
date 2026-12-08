/* Layout Manager/Transition
 * #Keywords: SitLayoutManager
 *
 * This demo shows a simple example of a custom layout manager
 * and a widget using it. The layout manager places the children
 * of the widget in a grid or a circle.
 *
 * The widget is animating the transition between the two layouts.
 *
 * Click to start the transition.
 */

#include <sit/sit.h>

#include "demowidget.h"
#include "demochild.h"


SitWidget *
do_layoutmanager (SitWidget *parent)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitWidget *widget;
      SitWidget *child;
      const char *color[] = {
        "red", "orange", "yellow", "green",
        "blue", "grey", "magenta", "lime",
        "yellow", "firebrick", "aqua", "purple",
        "tomato", "pink", "thistle", "maroon"
      };
      int i;

      window = sit_window_new ();
      sit_window_set_title (SIT_WINDOW (window), "Layout Manager — Transition");
      sit_window_set_default_size (SIT_WINDOW (window), 600, 600);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      widget = demo_widget_new ();

      for (i = 0; i < 16; i++)
        {
          child = demo_child_new (color[i]);
          sit_widget_set_margin_start (child, 4);
          sit_widget_set_margin_end (child, 4);
          sit_widget_set_margin_top (child, 4);
          sit_widget_set_margin_bottom (child, 4);
          demo_widget_add_child (DEMO_WIDGET (widget), child);
        }

      sit_window_set_child (SIT_WINDOW (window), widget);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;

}
