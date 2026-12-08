/* Stack Sidebar
 *
 * SitStackSidebar provides an automatic sidebar widget to control
 * navigation of a SitStack object. This widget automatically updates
 * its content based on what is presently available in the SitStack
 * object, and using the "title" child property to set the display labels.
 */

#include <glib/gi18n.h>
#include <sit/sit.h>

SitWidget *
do_sidebar (SitWidget *do_widget)
{
  static SitWidget *window = NULL;
  SitWidget *sidebar;
  SitWidget *stack;
  SitWidget *box;
  SitWidget *widget;
  SitWidget *header;
  const char * pages[] = {
    "Welcome to SIT",
    "SitStackSidebar Widget",
    "Automatic navigation",
    "Consistent appearance",
    "Scrolling",
    "Page 6",
    "Page 7",
    "Page 8",
    "Page 9",
    NULL
  };
  const char *c = NULL;
  guint i;

  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_resizable (SIT_WINDOW (window), TRUE);

      header = sit_header_bar_new ();
      sit_window_set_titlebar (SIT_WINDOW(window), header);
      sit_window_set_title (SIT_WINDOW(window), "Stack Sidebar");
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
      sidebar = sit_stack_sidebar_new ();
      sit_box_append (SIT_BOX (box), sidebar);

      stack = sit_stack_new ();
      sit_stack_set_transition_type (SIT_STACK (stack), SIT_STACK_TRANSITION_TYPE_SLIDE_UP_DOWN);
      sit_stack_sidebar_set_stack (SIT_STACK_SIDEBAR (sidebar), SIT_STACK (stack));
      sit_widget_set_hexpand (stack, TRUE);

      sit_box_append (SIT_BOX (box), stack);

      for (i=0; (c = *(pages+i)) != NULL; i++ )
        {
          if (i == 0)
            {
              widget = sit_image_new_from_icon_name ("org.sinty.sit.Demo4");
              sit_widget_add_css_class (widget, "icon-dropshadow");
              sit_image_set_pixel_size (SIT_IMAGE (widget), 256);
            }
          else
            {
              widget = sit_label_new (c);
            }
          sit_stack_add_named (SIT_STACK (stack), widget, c);
          g_object_set (sit_stack_get_page (SIT_STACK (stack), widget), "title", c, NULL);
        }

      sit_window_set_child (SIT_WINDOW (window), box);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
