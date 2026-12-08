/* Expander
 *
 * SitExpander allows to provide additional content that is initially hidden.
 * This is also known as "disclosure triangle".
 *
 * This example also shows how to make the window resizable only if the expander
 * is expanded.
 */

#include <glib/gi18n.h>
#include <sit/sit.h>

static SitWidget *window = NULL;

static gboolean
close_request_cb (SitWidget *win, gpointer user_data)
{
  g_assert (window == win);
  sit_window_destroy ((SitWindow *)window);
  window = NULL;
  return TRUE;
}

static void
expander_cb (SitExpander *expander, GParamSpec *pspec, SitWindow *dialog)
{
  sit_window_set_resizable (dialog, sit_expander_get_expanded (expander));
}

SitWidget *
do_expander (SitWidget *do_widget)
{
  SitWidget *toplevel;
  SitWidget *area;
  SitWidget *expander;
  SitWidget *label;
  SitWidget *sw;
  SitWidget *tv;
  SitTextBuffer *buffer;
  SitTextIter start;
  SitTextIter end;
  SitTextTag *tag;
  GdkPaintable *paintable;

  if (!window)
    {
      toplevel = SIT_WIDGET (sit_widget_get_root (do_widget));
      window = sit_window_new ();
      sit_window_set_title (SIT_WINDOW (window), "Expander");
      sit_window_set_transient_for (SIT_WINDOW (window), SIT_WINDOW (toplevel));
      area = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
      sit_widget_set_margin_start (area, 10);
      sit_widget_set_margin_end (area, 10);
      sit_widget_set_margin_top (area, 10);
      sit_widget_set_margin_bottom (area, 10);
      sit_window_set_child (SIT_WINDOW (window), area);
      label = sit_label_new ("<big><b>Something went wrong</b></big>");
      sit_label_set_use_markup (SIT_LABEL (label), TRUE);
      sit_box_append (SIT_BOX (area), label);
      label = sit_label_new ("Here are some more details but not the full story");
      sit_label_set_wrap (SIT_LABEL (label), FALSE);
      sit_widget_set_vexpand (label, FALSE);
      sit_box_append (SIT_BOX (area), label);

      expander = sit_expander_new ("Details:");
      sit_widget_set_vexpand (expander, TRUE);
      sw = sit_scrolled_window_new ();
      sit_scrolled_window_set_min_content_height (SIT_SCROLLED_WINDOW (sw), 100);
      sit_scrolled_window_set_has_frame (SIT_SCROLLED_WINDOW (sw), TRUE);
      sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (sw),
                                      SIT_POLICY_NEVER,
                                      SIT_POLICY_AUTOMATIC);
      sit_scrolled_window_set_propagate_natural_height (SIT_SCROLLED_WINDOW (sw), TRUE);
      sit_widget_set_vexpand (sw, TRUE);

      tv = sit_text_view_new ();

      g_object_set (tv,
                    "left-margin", 10,
                    "right-margin", 10,
                    "top-margin", 10,
                    "bottom-margin", 10,
                    NULL);

      buffer = sit_text_view_get_buffer (SIT_TEXT_VIEW (tv));
      sit_text_view_set_editable (SIT_TEXT_VIEW (tv), FALSE);
      sit_text_view_set_cursor_visible (SIT_TEXT_VIEW (tv), FALSE);
      sit_text_view_set_wrap_mode (SIT_TEXT_VIEW (tv), SIT_WRAP_WORD);
      sit_text_view_set_pixels_above_lines (SIT_TEXT_VIEW (tv), 2);
      sit_text_view_set_pixels_below_lines (SIT_TEXT_VIEW (tv), 2);

      sit_text_buffer_set_text (buffer,
                                "Finally, the full story with all details. "
                                "And all the inside information, including "
                                "error codes, etc etc. Pages of information, "
                                "you might have to scroll down to read it all, "
                                "or even resize the window - it works !\n"
                                "A second paragraph will contain even more "
                                "innuendo, just to make you scroll down or "
                                "resize the window.\n"
                                "Do it already!\n", -1);

      sit_text_buffer_get_end_iter (buffer, &start);
      paintable = GDK_PAINTABLE (gdk_texture_new_from_resource ("/cursors/images/sit_logo_cursor.png"));
      sit_text_buffer_insert_paintable (buffer, &start, paintable);
      g_object_unref (paintable);
      sit_text_iter_backward_char (&start);

      sit_text_buffer_get_end_iter (buffer, &end);
      tag = sit_text_buffer_create_tag (buffer, NULL,
                                        "pixels-above-lines", 200,
                                        "justification", SIT_JUSTIFY_RIGHT,
                                        NULL);
      sit_text_buffer_apply_tag (buffer, tag, &start, &end);

      sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), tv);
      sit_expander_set_child (SIT_EXPANDER (expander), sw);
      sit_box_append (SIT_BOX (area), expander);
      g_signal_connect (expander, "notify::expanded",
                        G_CALLBACK (expander_cb), window);

      g_signal_connect (window, "close-request", G_CALLBACK (close_request_cb), NULL);
  }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
