/* Header Bar
 * #Keywords: SitWindowHandle, SitWindowControls
 *
 * SitHeaderBar is a container that is suitable for implementing
 * window titlebars. One of its features is that it can position
 * a title centered with regard to the full width, regardless of
 * variable-width content at the left or right.
 *
 * It is commonly used with sit_window_set_titlebar()
 */

#include <sit/sit.h>

SitWidget *
do_headerbar (SitWidget *do_widget)
{
  static SitWidget *window = NULL;
  SitWidget *header;
  SitWidget *button;
  SitWidget *box;
  SitWidget *content;

  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),  sit_widget_get_display (do_widget));
      sit_window_set_title (SIT_WINDOW (window), "Welcome to the Hotel California");
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      sit_window_set_default_size (SIT_WINDOW (window), 600, 400);

      header = sit_header_bar_new ();

      button = sit_button_new_from_icon_name ("mail-send-receive-symbolic");
      sit_widget_set_tooltip_text (button, "Check out");
      sit_header_bar_pack_end (SIT_HEADER_BAR (header), button);

      box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
      sit_widget_add_css_class (box, "linked");
      button = sit_button_new_from_icon_name ("go-previous-symbolic");
      sit_widget_set_tooltip_text (button, "Back");
      sit_box_append (SIT_BOX (box), button);
      button = sit_button_new_from_icon_name ("go-next-symbolic");
      sit_widget_set_tooltip_text (button, "Forward");
      sit_box_append (SIT_BOX (box), button);

      sit_header_bar_pack_start (SIT_HEADER_BAR (header), box);
      button = sit_switch_new ();
      sit_accessible_update_property (SIT_ACCESSIBLE (button),
                                      SIT_ACCESSIBLE_PROPERTY_LABEL, "Change something",
                                      -1);
      sit_header_bar_pack_start (SIT_HEADER_BAR (header), button);

      sit_window_set_titlebar (SIT_WINDOW (window), header);

      content = sit_text_view_new ();
      sit_accessible_update_property (SIT_ACCESSIBLE (content),
                                      SIT_ACCESSIBLE_PROPERTY_LABEL, "Content",
                                      -1);
      sit_window_set_child (SIT_WINDOW (window), content);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
