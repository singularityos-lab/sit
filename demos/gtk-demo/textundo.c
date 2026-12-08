/* Text View/Undo and Redo
 *
 * The SitTextView supports undo and redo through the use of a
 * SitTextBuffer. You can enable or disable undo support using
 * sit_text_buffer_set_enable_undo().
 *
 * Use Control+z to undo and Control+Shift+z or Control+y to
 * redo previously undone operations.
 */

#include <sit/sit.h>
#include <stdlib.h> /* for exit() */

SitWidget *
do_textundo (SitWidget *do_widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitWidget *view;
      SitWidget *sw;
      SitTextBuffer *buffer;
      SitTextIter iter;

      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_default_size (SIT_WINDOW (window), 330, 330);
      sit_window_set_resizable (SIT_WINDOW (window), FALSE);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      sit_window_set_title (SIT_WINDOW (window), "Undo and Redo");

      view = sit_text_view_new ();
      sit_text_view_set_wrap_mode (SIT_TEXT_VIEW (view), SIT_WRAP_WORD);
      sit_text_view_set_pixels_below_lines (SIT_TEXT_VIEW (view), 10);
      sit_text_view_set_left_margin (SIT_TEXT_VIEW (view), 20);
      sit_text_view_set_right_margin (SIT_TEXT_VIEW (view), 20);
      sit_text_view_set_top_margin (SIT_TEXT_VIEW (view), 20);
      sit_text_view_set_bottom_margin (SIT_TEXT_VIEW (view), 20);

      buffer = sit_text_view_get_buffer (SIT_TEXT_VIEW (view));
      sit_text_buffer_set_enable_undo (buffer, TRUE);

      /* this text cannot be undone */
      sit_text_buffer_begin_irreversible_action (buffer);
      sit_text_buffer_get_start_iter (buffer, &iter);
      sit_text_buffer_insert (buffer, &iter,
          "The SitTextView supports undo and redo through the use of a "
          "SitTextBuffer. You can enable or disable undo support using "
          "sit_text_buffer_set_enable_undo().\n"
          "Type to add more text.\n"
          "Use Control+z to undo and Control+Shift+z or Control+y to "
          "redo previously undone operations.",
          -1);
      sit_text_buffer_end_irreversible_action (buffer);

      sw = sit_scrolled_window_new ();
      sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (sw),
                                      SIT_POLICY_AUTOMATIC,
                                      SIT_POLICY_AUTOMATIC);
      sit_window_set_child (SIT_WINDOW (window), sw);
      sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), view);
    }

  if (!sit_widget_get_visible (window))
    {
      sit_widget_set_visible (window, TRUE);
    }
  else
    {
      sit_window_destroy (SIT_WINDOW (window));
      window = NULL;
    }

  return window;
}
