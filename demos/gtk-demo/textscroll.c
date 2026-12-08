/* Text View/Automatic Scrolling
 * #Keywords: SitTextView, SitScrolledWindow
 *
 * This example demonstrates how to use the gravity of
 * SitTextMarks to keep a text view scrolled to the bottom
 * while appending text.
 */

#include <sit/sit.h>

/* Scroll to the end of the buffer.
 */
static gboolean
scroll_to_end (SitTextView *textview)
{
  SitTextBuffer *buffer;
  SitTextIter iter;
  SitTextMark *mark;
  char *spaces;
  char *text;
  static int count;

  buffer = sit_text_view_get_buffer (textview);

  /* Get "end" mark. It's located at the end of buffer because
   * of right gravity
   */
  mark = sit_text_buffer_get_mark (buffer, "end");
  sit_text_buffer_get_iter_at_mark (buffer, &iter, mark);

  /* and insert some text at its position, the iter will be
   * revalidated after insertion to point to the end of inserted text
   */
  spaces = g_strnfill (count++, ' ');
  sit_text_buffer_insert (buffer, &iter, "\n", -1);
  sit_text_buffer_insert (buffer, &iter, spaces, -1);
  text = g_strdup_printf ("Scroll to end scroll to end scroll "
                          "to end scroll to end %d", count);
  sit_text_buffer_insert (buffer, &iter, text, -1);
  g_free (spaces);
  g_free (text);

  /* Now scroll the end mark onscreen.
   */
  sit_text_view_scroll_mark_onscreen (textview, mark);

  /* Emulate typewriter behavior, shift to the left if we
   * are far enough to the right.
   */
  if (count > 150)
    count = 0;

  return G_SOURCE_CONTINUE;
}

/* Scroll to the bottom of the buffer.
 */
static gboolean
scroll_to_bottom (SitTextView *textview)
{
  SitTextBuffer *buffer;
  SitTextIter iter;
  SitTextMark *mark;
  char *spaces;
  char *text;
  static int count;

  buffer = sit_text_view_get_buffer (textview);

  /* Get end iterator */
  sit_text_buffer_get_end_iter (buffer, &iter);

  /* and insert some text at it, the iter will be revalidated
   * after insertion to point to the end of inserted text
   */
  spaces = g_strnfill (count++, ' ');
  sit_text_buffer_insert (buffer, &iter, "\n", -1);
  sit_text_buffer_insert (buffer, &iter, spaces, -1);
  text = g_strdup_printf ("Scroll to bottom scroll to bottom scroll "
                          "to bottom scroll to bottom %d", count);
  sit_text_buffer_insert (buffer, &iter, text, -1);
  g_free (spaces);
  g_free (text);

  /* Move the iterator to the beginning of line, so we don't scroll
   * in horizontal direction
   */
  sit_text_iter_set_line_offset (&iter, 0);

  /* and place the mark at iter. the mark will stay there after we
   * insert some text at the end because it has left gravity.
   */
  mark = sit_text_buffer_get_mark (buffer, "scroll");
  sit_text_buffer_move_mark (buffer, mark, &iter);

  /* Scroll the mark onscreen.
   */
  sit_text_view_scroll_mark_onscreen (textview, mark);

  /* Shift text back if we got enough to the right.
   */
  if (count > 40)
    count = 0;

  return G_SOURCE_CONTINUE;
}

static guint
setup_scroll (SitTextView *textview,
              gboolean     to_end)
{
  SitTextBuffer *buffer;
  SitTextIter iter;

  buffer = sit_text_view_get_buffer (textview);
  sit_text_buffer_get_end_iter (buffer, &iter);

  if (to_end)
    {
      /* If we want to scroll to the end, including horizontal scrolling,
       * then we just create a mark with right gravity at the end of the
       * buffer. It will stay at the end unless explicitly moved with
       * sit_text_buffer_move_mark.
       */
      sit_text_buffer_create_mark (buffer, "end", &iter, FALSE);

      /* Add scrolling timeout. */
      return g_timeout_add (50, (GSourceFunc) scroll_to_end, textview);
    }
  else
    {
      /* If we want to scroll to the bottom, but not scroll horizontally,
       * then an end mark won't do the job. Just create a mark so we can
       * use it with sit_text_view_scroll_mark_onscreen, we'll position it
       * explicitly when needed. Use left gravity so the mark stays where
       * we put it after inserting new text.
       */
      sit_text_buffer_create_mark (buffer, "scroll", &iter, TRUE);

      /* Add scrolling timeout. */
      return g_timeout_add (100, (GSourceFunc) scroll_to_bottom, textview);
    }
}

static void
remove_timeout (SitWidget *window,
                gpointer   timeout)
{
  g_source_remove (GPOINTER_TO_UINT (timeout));
}

static void
create_text_view (SitWidget *hbox,
                  gboolean   to_end)
{
  SitWidget *swindow;
  SitWidget *textview;
  guint timeout;

  swindow = sit_scrolled_window_new ();
  sit_box_append (SIT_BOX (hbox), swindow);
  textview = sit_text_view_new ();
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (swindow), textview);

  timeout = setup_scroll (SIT_TEXT_VIEW (textview), to_end);

  /* Remove the timeout in destroy handler, so we don't try to
   * scroll destroyed widget.
   */
  g_signal_connect (textview, "destroy",
                    G_CALLBACK (remove_timeout),
                    GUINT_TO_POINTER (timeout));
}

SitWidget *
do_textscroll (SitWidget *do_widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitWidget *hbox;

      window = sit_window_new ();
      sit_window_set_title (SIT_WINDOW (window), "Automatic Scrolling");
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);
      sit_window_set_default_size (SIT_WINDOW (window), 600, 400);

      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 6);
      sit_box_set_homogeneous (SIT_BOX (hbox), TRUE);
      sit_window_set_child (SIT_WINDOW (window), hbox);

      create_text_view (hbox, TRUE);
      create_text_view (hbox, FALSE);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
