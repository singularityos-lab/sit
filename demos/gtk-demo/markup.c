/* Text View/Markup
 * #Keywords: SitTextView
 *
 * SitTextBuffer lets you define your own tags that can influence
 * text formatting in a variety of ways. In this example, we show
 * that SitTextBuffer can load Pango markup and automatically generate
 * suitable tags.
 */

#include <sit/sit.h>

static SitWidget *stack;
static SitWidget *view;
static SitWidget *view2;

static void
source_toggled (SitCheckButton *button)
{
  if (sit_check_button_get_active (button))
    sit_stack_set_visible_child_name (SIT_STACK (stack), "source");
  else
    {
      SitTextBuffer *buffer;
      SitTextIter start, end;
      char *markup;

      buffer = sit_text_view_get_buffer (SIT_TEXT_VIEW (view2));
      sit_text_buffer_get_bounds (buffer, &start, &end);
      markup = sit_text_buffer_get_text (buffer, &start, &end, FALSE);

      buffer = sit_text_view_get_buffer (SIT_TEXT_VIEW (view));
      sit_text_buffer_get_bounds (buffer, &start, &end);
      sit_text_buffer_begin_irreversible_action (buffer);
      sit_text_buffer_delete (buffer, &start, &end);
      sit_text_buffer_insert_markup (buffer, &start, markup, -1);
      sit_text_buffer_end_irreversible_action (buffer);
      g_free (markup);

      sit_stack_set_visible_child_name (SIT_STACK (stack), "formatted");
    }
}

SitWidget *
do_markup (SitWidget *do_widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitWidget *sw;
      SitTextBuffer *buffer;
      SitTextIter iter;
      GBytes *bytes;
      const char *markup;
      SitWidget *header;
      SitWidget *show_source;

      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_default_size (SIT_WINDOW (window), 600, 680);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      stack = sit_stack_new ();
      sit_window_set_child (SIT_WINDOW (window), stack);

      show_source = sit_check_button_new_with_label ("Source");
      sit_widget_set_valign (show_source, SIT_ALIGN_CENTER);
      g_signal_connect (show_source, "toggled", G_CALLBACK (source_toggled), stack);

      header = sit_header_bar_new ();
      sit_header_bar_pack_start (SIT_HEADER_BAR (header), show_source);
      sit_window_set_titlebar (SIT_WINDOW (window), header);

      sit_window_set_title (SIT_WINDOW (window), "Markup");

      view = sit_text_view_new ();
      sit_text_view_set_editable (SIT_TEXT_VIEW (view), FALSE);
      sit_text_view_set_wrap_mode (SIT_TEXT_VIEW (view), SIT_WRAP_WORD_CHAR);
      sit_text_view_set_left_margin (SIT_TEXT_VIEW (view), 10);
      sit_text_view_set_right_margin (SIT_TEXT_VIEW (view), 10);

      sw = sit_scrolled_window_new ();
      sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (sw),
                                      SIT_POLICY_AUTOMATIC,
                                      SIT_POLICY_AUTOMATIC);
      sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), view);

      sit_stack_add_named (SIT_STACK (stack), sw, "formatted");

      view2 = sit_text_view_new ();
      sit_text_view_set_wrap_mode (SIT_TEXT_VIEW (view2), SIT_WRAP_WORD);
      sit_text_view_set_left_margin (SIT_TEXT_VIEW (view2), 10);
      sit_text_view_set_right_margin (SIT_TEXT_VIEW (view2), 10);

      sw = sit_scrolled_window_new ();
      sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (sw),
                                      SIT_POLICY_AUTOMATIC,
                                      SIT_POLICY_AUTOMATIC);
      sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), view2);

      sit_stack_add_named (SIT_STACK (stack), sw, "source");

      bytes = g_resources_lookup_data ("/markup/markup.txt", 0, NULL);
      markup = (const char *)g_bytes_get_data (bytes, NULL);

      buffer = sit_text_view_get_buffer (SIT_TEXT_VIEW (view));
      sit_text_buffer_get_start_iter (buffer, &iter);
      sit_text_buffer_begin_irreversible_action (buffer);
      sit_text_buffer_insert_markup (buffer, &iter, markup, -1);
      sit_text_buffer_end_irreversible_action (buffer);

      buffer = sit_text_view_get_buffer (SIT_TEXT_VIEW (view2));
      sit_text_buffer_get_start_iter (buffer, &iter);
      sit_text_buffer_begin_irreversible_action (buffer);
      sit_text_buffer_insert (buffer, &iter, markup, -1);
      sit_text_buffer_end_irreversible_action (buffer);

      g_bytes_unref (bytes);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
