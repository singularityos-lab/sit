/* Text View/Tabs
 *
 * SitTextView can position text at fixed positions, using tabs.
 * Tabs can specify alignment, and also allow aligning numbers
 * on the decimal point.
 *
 * The example here has three tabs, with left, numeric and right
 * alignment.
 */

#include <sit/sit.h>
#include <sit/display/sitkeysyms.h>

SitWidget *
do_tabs (SitWidget *do_widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitWidget *view;
      SitWidget *sw;
      SitTextBuffer *buffer;
      PangoTabArray *tabs;

      window = sit_window_new ();
      sit_window_set_title (SIT_WINDOW (window), "Tabs");
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_default_size (SIT_WINDOW (window), 330, 130);
      sit_window_set_resizable (SIT_WINDOW (window), FALSE);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      view = sit_text_view_new ();
      sit_text_view_set_wrap_mode (SIT_TEXT_VIEW (view), SIT_WRAP_WORD);
      sit_text_view_set_top_margin (SIT_TEXT_VIEW (view), 20);
      sit_text_view_set_bottom_margin (SIT_TEXT_VIEW (view), 20);
      sit_text_view_set_left_margin (SIT_TEXT_VIEW (view), 20);
      sit_text_view_set_right_margin (SIT_TEXT_VIEW (view), 20);

      tabs = pango_tab_array_new (3, TRUE);
      pango_tab_array_set_tab (tabs, 0, PANGO_TAB_LEFT, 0);
      pango_tab_array_set_tab (tabs, 1, PANGO_TAB_DECIMAL, 150);
      pango_tab_array_set_decimal_point (tabs, 1, '.');
      pango_tab_array_set_tab (tabs, 2, PANGO_TAB_RIGHT, 290);
      sit_text_view_set_tabs (SIT_TEXT_VIEW (view), tabs);
      pango_tab_array_free (tabs);

      buffer = sit_text_view_get_buffer (SIT_TEXT_VIEW (view));
      sit_text_buffer_set_text (buffer, "one\t2.0\tthree\nfour\t5.555\tsix\nseven\t88.88\tnine", -1);

      sw = sit_scrolled_window_new ();
      sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (sw),
                                      SIT_POLICY_NEVER,
                                      SIT_POLICY_AUTOMATIC);
      sit_window_set_child (SIT_WINDOW (window), sw);
      sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), view);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
