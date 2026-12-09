/* Text View/Hypertext
 * #Keywords: SitTextView, SitTextBuffer
 *
 * Usually, tags modify the appearance of text in the view, e.g. making it
 * bold or colored or underlined. But tags are not restricted to appearance.
 * They can also affect the behavior of mouse and key presses, as this demo
 * shows.
 *
 * We also demonstrate adding other things to a text view, such as
 * clickable icons and widgets which can also replace a character
 * (try copying the ghost text).
 */

#include <sit/sit.h>
#include <sit/display/sitkeysyms.h>

/* Inserts a piece of text into the buffer, giving it the usual
 * appearance of a hyperlink in a web browser: blue and underlined.
 * Additionally, attaches some data on the tag, to make it recognizable
 * as a link.
 */
static void
insert_link (SitTextBuffer *buffer,
             SitTextIter   *iter,
             const char    *text,
             int            page)
{
  SitTextTag *tag;

  tag = sit_text_buffer_create_tag (buffer, NULL,
                                    "foreground", "blue",
                                    "underline", PANGO_UNDERLINE_SINGLE,
                                    NULL);
  g_object_set_data (G_OBJECT (tag), "page", GINT_TO_POINTER (page));
  sit_text_buffer_insert_with_tags (buffer, iter, text, -1, tag, NULL);
}

/* Quick-and-dirty text-to-speech for a single word. If you don't hear
 * anything, you are missing espeak-ng on your system.
 */
static void
say_word (SitGestureClick *gesture,
          guint            n_press,
          double           x,
          double           y,
          const char      *word)
{
  const char *argv[3];

  argv[0] = "espeak-ng";
  argv[1] = word;
  argv[2] = NULL;

  g_spawn_async (NULL, (char **)argv, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, NULL, NULL);
}

/* Fills the buffer with text and interspersed links. In any real
 * hypertext app, this method would parse a file to identify the links.
 */
static void
show_page (SitTextView *text_view,
           int          page)
{
  SitTextBuffer *buffer;
  SitTextIter iter, start;
  SitTextMark *mark;
  SitWidget *child;
  SitTextChildAnchor *anchor;
  SitEventController *controller;
  SitTextTag *bold, *mono, *nobreaks;

  buffer = sit_text_view_get_buffer (text_view);

  bold = sit_text_buffer_create_tag (buffer, NULL,
                                     "weight", PANGO_WEIGHT_BOLD,
                                     "scale", PANGO_SCALE_X_LARGE,
                                     NULL);
  mono = sit_text_buffer_create_tag (buffer, NULL,
                                     "family", "monospace",
                                     NULL);
  nobreaks = sit_text_buffer_create_tag (buffer, NULL,
                                         "allow-breaks", FALSE,
                                         NULL);

  sit_text_buffer_set_text (buffer, "", 0);
  sit_text_buffer_get_iter_at_offset (buffer, &iter, 0);
  sit_text_buffer_begin_irreversible_action (buffer);
  if (page == 1)
    {
      SitIconPaintable *icon;
      SitIconTheme *theme;

      sit_text_buffer_insert (buffer, &iter, "Some text to show that simple ", -1);
      insert_link (buffer, &iter, "hypertext", 3);
      sit_text_buffer_insert (buffer, &iter, " can easily be realized with ", -1);
      insert_link (buffer, &iter, "tags", 2);
      sit_text_buffer_insert (buffer, &iter, ".\n", -1);
      sit_text_buffer_insert (buffer, &iter, "Of course you can also embed Emoji 😋, ", -1);
      sit_text_buffer_insert (buffer, &iter, "icons ", -1);

      theme = sit_icon_theme_get_for_display (sit_widget_get_display (SIT_WIDGET (text_view)));
      icon = sit_icon_theme_lookup_icon (theme,
                                         "view-conceal-symbolic",
                                         NULL,
                                         16,
                                         1,
                                         SIT_TEXT_DIR_LTR,
                                         0);
      sit_text_buffer_insert_paintable (buffer, &iter, SIT_PAINTABLE (icon));
      g_object_unref (icon);
      sit_text_buffer_insert (buffer, &iter, ", or even widgets ", -1);
      anchor = sit_text_buffer_create_child_anchor (buffer, &iter);
      child = sit_level_bar_new_for_interval (0, 100);
      sit_level_bar_set_value (SIT_LEVEL_BAR (child), 50);
      sit_widget_set_size_request (child, 100, -1);
      sit_text_view_add_child_at_anchor (text_view, child, anchor);
      sit_text_buffer_insert (buffer, &iter, " and labels with ", -1);
      anchor = sit_text_child_anchor_new_with_replacement ("👻");
      sit_text_buffer_insert_child_anchor (buffer, &iter, anchor);
      child = sit_label_new ("ghost");
      sit_text_view_add_child_at_anchor (text_view, child, anchor);
      sit_text_buffer_insert (buffer, &iter, " text.", -1);
    }
  else if (page == 2)
    {
      mark = sit_text_buffer_create_mark (buffer, "mark", &iter, TRUE);

      sit_text_buffer_insert_with_tags (buffer, &iter, "tag", -1, bold, NULL);
      sit_text_buffer_insert (buffer, &iter, " /", -1);

      sit_text_buffer_get_iter_at_mark (buffer, &start, mark);
      sit_text_buffer_apply_tag (buffer, nobreaks, &start, &iter);
      sit_text_buffer_insert (buffer, &iter, " ", -1);

      sit_text_buffer_move_mark (buffer, mark, &iter);
      sit_text_buffer_insert_with_tags (buffer, &iter, "tag", -1, mono, NULL);
      sit_text_buffer_insert (buffer, &iter, " /", -1);

      sit_text_buffer_get_iter_at_mark (buffer, &start, mark);
      sit_text_buffer_apply_tag (buffer, nobreaks, &start, &iter);
      sit_text_buffer_insert (buffer, &iter, " ", -1);

      anchor = sit_text_buffer_create_child_anchor (buffer, &iter);
      child = sit_image_new_from_icon_name ("audio-volume-high-symbolic");
      sit_widget_set_cursor_from_name (child, "pointer");
      controller = SIT_EVENT_CONTROLLER (sit_gesture_click_new ());
      g_signal_connect (controller, "pressed", G_CALLBACK (say_word), (gpointer)"tag");
      sit_widget_add_controller (child, controller);
      sit_text_view_add_child_at_anchor (text_view, child, anchor);

      sit_text_buffer_insert (buffer, &iter, "\n"
          "An attribute that can be applied to some range of text. For example, "
          "a tag might be called “bold” and make the text inside the tag bold.\n"
          "However, the tag concept is more general than that; "
          "tags don't have to affect appearance. They can instead affect the "
          "behavior of mouse and key presses, “lock” a range of text so the "
          "user can't edit it, or countless other things.\n", -1);
      insert_link (buffer, &iter, "Go back", 1);

      sit_text_buffer_delete_mark (buffer, mark);
    }
  else if (page == 3)
    {
      mark = sit_text_buffer_create_mark (buffer, "mark", &iter, TRUE);

      sit_text_buffer_insert_with_tags (buffer, &iter, "hypertext", -1, bold, NULL);
      sit_text_buffer_insert (buffer, &iter, " /", -1);

      sit_text_buffer_get_iter_at_mark (buffer, &start, mark);
      sit_text_buffer_apply_tag (buffer, nobreaks, &start, &iter);
      sit_text_buffer_insert (buffer, &iter, " ", -1);

      sit_text_buffer_move_mark (buffer, mark, &iter);
      sit_text_buffer_insert_with_tags (buffer, &iter, "ˈhaɪ pərˌtɛkst", -1, mono, NULL);
      sit_text_buffer_insert (buffer, &iter, " /", -1);
      sit_text_buffer_get_iter_at_mark (buffer, &start, mark);
      sit_text_buffer_apply_tag (buffer, nobreaks, &start, &iter);
      sit_text_buffer_insert (buffer, &iter, " ", -1);

      anchor = sit_text_buffer_create_child_anchor (buffer, &iter);
      child = sit_image_new_from_icon_name ("audio-volume-high-symbolic");
      sit_widget_set_cursor_from_name (child, "pointer");
      controller = SIT_EVENT_CONTROLLER (sit_gesture_click_new ());
      g_signal_connect (controller, "pressed", G_CALLBACK (say_word), (gpointer)"hypertext");
      sit_widget_add_controller (child, controller);
      sit_text_view_add_child_at_anchor (text_view, child, anchor);

      sit_text_buffer_insert (buffer, &iter, "\n"
          "Machine-readable text that is not sequential but is organized "
          "so that related items of information are connected.\n", -1);
      insert_link (buffer, &iter, "Go back", 1);

      sit_text_buffer_delete_mark (buffer, mark);
    }
  sit_text_buffer_end_irreversible_action (buffer);
}

/* Looks at all tags covering the position of iter in the text view,
 * and if one of them is a link, follow it by showing the page identified
 * by the data attached to it.
 */
static void
follow_if_link (SitWidget   *text_view,
                SitTextIter *iter)
{
  GSList *tags = NULL, *tagp = NULL;

  tags = sit_text_iter_get_tags (iter);
  for (tagp = tags;  tagp != NULL;  tagp = tagp->next)
    {
      SitTextTag *tag = tagp->data;
      int page = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (tag), "page"));

      if (page != 0)
        {
          show_page (SIT_TEXT_VIEW (text_view), page);
          break;
        }
    }

  if (tags)
    g_slist_free (tags);
}

/* Links can be activated by pressing Enter.
 */
static gboolean
key_pressed (SitEventController *controller,
             guint               keyval,
             guint               keycode,
             SitModifierType     modifiers,
             SitWidget          *text_view)
{
  SitTextIter iter;
  SitTextBuffer *buffer;

  switch (keyval)
    {
      case SIT_KEY_Return:
      case SIT_KEY_KP_Enter:
        buffer = sit_text_view_get_buffer (SIT_TEXT_VIEW (text_view));
        sit_text_buffer_get_iter_at_mark (buffer, &iter,
                                          sit_text_buffer_get_insert (buffer));
        follow_if_link (text_view, &iter);
        break;

      default:
        break;
    }

  return SIT_EVENT_PROPAGATE;
}

static void set_cursor_if_appropriate (SitTextView *text_view,
                                       int          x,
                                       int          y);

static void
released_cb (SitGestureClick *gesture,
             guint            n_press,
             double           x,
             double           y,
             SitWidget       *text_view)
{
  SitTextIter start, end, iter;
  SitTextBuffer *buffer;
  int tx, ty;

  if (sit_gesture_single_get_button (SIT_GESTURE_SINGLE (gesture)) > 1)
    return;

  sit_text_view_window_to_buffer_coords (SIT_TEXT_VIEW (text_view),
                                         SIT_TEXT_WINDOW_WIDGET,
                                         x, y, &tx, &ty);

  buffer = sit_text_view_get_buffer (SIT_TEXT_VIEW (text_view));

  /* we shouldn't follow a link if the user has selected something */
  sit_text_buffer_get_selection_bounds (buffer, &start, &end);
  if (sit_text_iter_get_offset (&start) != sit_text_iter_get_offset (&end))
    return;

  if (sit_text_view_get_iter_at_location (SIT_TEXT_VIEW (text_view), &iter, tx, ty))
    follow_if_link (text_view, &iter);
}

static void
motion_cb (SitEventControllerMotion *controller,
           double                    x,
           double                    y,
           SitTextView              *text_view)
{
  int tx, ty;

  sit_text_view_window_to_buffer_coords (text_view,
                                         SIT_TEXT_WINDOW_WIDGET,
                                         x, y, &tx, &ty);

  set_cursor_if_appropriate (text_view, tx, ty);
}

static gboolean hovering_over_link = FALSE;

/* Looks at all tags covering the position (x, y) in the text view,
 * and if one of them is a link, change the cursor to the "hands" cursor
 * typically used by web browsers.
 */
static void
set_cursor_if_appropriate (SitTextView *text_view,
                           int          x,
                           int          y)
{
  GSList *tags = NULL, *tagp = NULL;
  SitTextIter iter;
  gboolean hovering = FALSE;

  if (sit_text_view_get_iter_at_location (text_view, &iter, x, y))
    {
      tags = sit_text_iter_get_tags (&iter);
      for (tagp = tags;  tagp != NULL;  tagp = tagp->next)
        {
          SitTextTag *tag = tagp->data;
          int page = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (tag), "page"));

          if (page != 0)
            {
              hovering = TRUE;
              break;
            }
        }
    }

  if (hovering != hovering_over_link)
    {
      hovering_over_link = hovering;

      if (hovering_over_link)
        sit_widget_set_cursor_from_name (SIT_WIDGET (text_view), "pointer");
      else
        sit_widget_set_cursor_from_name (SIT_WIDGET (text_view), "text");
    }

  if (tags)
    g_slist_free (tags);
}

SitWidget *
do_hypertext (SitWidget *do_widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitWidget *view;
      SitWidget *sw;
      SitTextBuffer *buffer;
      SitEventController *controller;

      window = sit_window_new ();
      sit_window_set_title (SIT_WINDOW (window), "Hypertext");
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_default_size (SIT_WINDOW (window), 330, 330);
      sit_window_set_resizable (SIT_WINDOW (window), FALSE);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      view = sit_text_view_new ();
      sit_text_view_set_wrap_mode (SIT_TEXT_VIEW (view), SIT_WRAP_WORD);
      sit_text_view_set_top_margin (SIT_TEXT_VIEW (view), 20);
      sit_text_view_set_bottom_margin (SIT_TEXT_VIEW (view), 20);
      sit_text_view_set_left_margin (SIT_TEXT_VIEW (view), 20);
      sit_text_view_set_right_margin (SIT_TEXT_VIEW (view), 20);
      sit_text_view_set_pixels_below_lines (SIT_TEXT_VIEW (view), 10);
      controller = sit_event_controller_key_new ();
      g_signal_connect (controller, "key-pressed", G_CALLBACK (key_pressed), view);
      sit_widget_add_controller (view, controller);

      controller = SIT_EVENT_CONTROLLER (sit_gesture_click_new ());
      g_signal_connect (controller, "released",
                        G_CALLBACK (released_cb), view);
      sit_widget_add_controller (view, controller);

      controller = sit_event_controller_motion_new ();
      g_signal_connect (controller, "motion",
                        G_CALLBACK (motion_cb), view);
      sit_widget_add_controller (view, controller);

      buffer = sit_text_view_get_buffer (SIT_TEXT_VIEW (view));
      sit_text_buffer_set_enable_undo (buffer, TRUE);

      sw = sit_scrolled_window_new ();
      sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (sw),
                                      SIT_POLICY_NEVER,
                                      SIT_POLICY_AUTOMATIC);
      sit_window_set_child (SIT_WINDOW (window), sw);
      sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), view);

      show_page (SIT_TEXT_VIEW (view), 1);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
