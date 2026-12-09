#include <sit/sit.h>
#include <locale.h>

#include "sit/display/siteventsprivate.h"

#include "../sit/sittextprivate.h"
#include "../sit/sittextviewprivate.h"

static void
test_text_surrounding (void)
{
  SitWidget *widget;
  SitEventController *controller;
  SitIMContext *context;
  gboolean ret;
  char *text;
  int cursor_pos, selection_bound;

  widget = sit_text_new ();
  controller = sit_text_get_key_controller (SIT_TEXT (widget));
  context = sit_event_controller_key_get_im_context (SIT_EVENT_CONTROLLER_KEY (controller));

  sit_editable_set_text (SIT_EDITABLE (widget), "abcd");
  sit_editable_set_position (SIT_EDITABLE (widget), 2);

  ret = sit_im_context_get_surrounding_with_selection (context,
                                                       &text,
                                                       &cursor_pos,
                                                       &selection_bound);

  g_assert_true (ret);
  g_assert_cmpstr (text, ==, "abcd");
  g_assert_cmpint (cursor_pos, ==, 2);
  g_assert_cmpint (selection_bound, ==, 2);

  g_free (text);

  ret = sit_im_context_delete_surrounding (context, -1, 1);
  g_assert_true (ret);

  g_assert_cmpstr (sit_editable_get_text (SIT_EDITABLE (widget)), ==, "acd");
  g_assert_cmpint (sit_editable_get_position (SIT_EDITABLE (widget)), ==, 1);

  ret = sit_im_context_delete_surrounding (context, 1, 1);
  g_assert_true (ret);

  g_assert_cmpstr (sit_editable_get_text (SIT_EDITABLE (widget)), ==, "ac");
  g_assert_cmpint (sit_editable_get_position (SIT_EDITABLE (widget)), ==, 1);

  sit_editable_set_text (SIT_EDITABLE (widget), "abcd");
  sit_editable_select_region (SIT_EDITABLE (widget), 4, 2);

  ret = sit_im_context_get_surrounding_with_selection (context,
                                                       &text,
                                                       &cursor_pos,
                                                       &selection_bound);

  g_assert_true (ret);
  g_assert_cmpstr (text, ==, "abcd");
  g_assert_cmpint (cursor_pos, ==, 2);
  g_assert_cmpint (selection_bound, ==, 4);

  g_free (text);

  g_object_ref_sink (widget);
  g_object_unref (widget);
}

static void
test_textview_surrounding (void)
{
  SitWidget *widget;
  SitEventController *controller;
  SitIMContext *context;
  SitTextBuffer *buffer;
  SitTextIter iter;
  SitTextIter start, end;
  SitTextIter bound, insert;
  gboolean ret;
  char *text;
  int anchor_pos, cursor_pos;

  widget = sit_text_view_new ();
  controller = sit_text_view_get_key_controller (SIT_TEXT_VIEW (widget));
  context = sit_event_controller_key_get_im_context (SIT_EVENT_CONTROLLER_KEY (controller));

  buffer = sit_text_view_get_buffer (SIT_TEXT_VIEW (widget));
  sit_text_buffer_set_text (buffer, "abcd\nefgh\nijkl", -1);
  sit_text_buffer_get_iter_at_line_offset (buffer, &iter, 1, 2);
  sit_text_buffer_place_cursor (buffer, &iter);

  ret = sit_im_context_get_surrounding_with_selection (context,
                                                       &text,
                                                       &cursor_pos,
                                                       &anchor_pos);

  g_assert_true (ret);
  g_assert_cmpstr (text, ==, "abcd\nefgh\nijkl");
  g_assert_cmpint (cursor_pos, ==, 7);
  g_assert_cmpint (anchor_pos, ==, 7);

  g_free (text);

  ret = sit_im_context_delete_surrounding (context, -1, 1);
  g_assert_true (ret);

  sit_text_buffer_get_bounds (buffer, &start, &end);
  text = sit_text_buffer_get_text (buffer, &start, &end, FALSE);
  g_assert_cmpstr (text, ==, "abcd\negh\nijkl");
  g_free (text);
  sit_text_buffer_get_selection_bounds (buffer, &start, &end);
  g_assert_cmpint (sit_text_iter_get_line (&start), ==, 1);
  g_assert_cmpint (sit_text_iter_get_line_offset (&start), ==, 1);

  ret = sit_im_context_delete_surrounding (context, 1, 1);
  g_assert_true (ret);

  sit_text_buffer_get_bounds (buffer, &start, &end);
  text = sit_text_buffer_get_text (buffer, &start, &end, FALSE);
  g_assert_cmpstr (text, ==, "abcd\neg\nijkl");
  g_free (text);
  sit_text_buffer_get_selection_bounds (buffer, &start, &end);
  g_assert_cmpint (sit_text_iter_get_line (&start), ==, 1);
  g_assert_cmpint (sit_text_iter_get_line_offset (&start), ==, 1);

  buffer = sit_text_view_get_buffer (SIT_TEXT_VIEW (widget));
  sit_text_buffer_set_text (buffer, "ab cd\nef gh\nijkl", -1);
  sit_text_buffer_get_iter_at_line_offset (buffer, &bound, 1, 4);
  sit_text_buffer_get_iter_at_line_offset (buffer, &insert, 2, 2);
  sit_text_buffer_select_range (buffer, &insert, &bound);

  ret = sit_im_context_get_surrounding_with_selection (context,
                                                       &text,
                                                       &cursor_pos,
                                                       &anchor_pos);

  g_assert_true (ret);
  g_assert_cmpstr (text, ==, "cd\nef gh\nijkl");
  g_assert_cmpint (anchor_pos, ==, 7);
  g_assert_cmpint (cursor_pos, ==, 11);

  g_free (text);

  g_object_ref_sink (widget);
  g_object_unref (widget);
}

static void
collect_commit (SitIMContext *context,
                const char   *text,
                GString      *committed)
{
  g_string_append (committed, text);
}

static void
filter_compose_key (SitIMContext *context,
                    SitSurface   *surface,
                    guint         keyval)
{
  SitTranslatedKey translated = { .keyval = keyval };
  SitDevice *keyboard = sit_seat_get_keyboard (sit_display_get_default_seat (sit_surface_get_display (surface)));
  SitEvent *event = sit_key_event_new (SIT_KEY_PRESS, surface, keyboard, 0, 0, 0,
                                       FALSE, &translated, &translated, NULL);

  g_assert_true (sit_im_context_filter_keypress (context, event));
  sit_event_unref (event);
}

static void
test_simple_focus_out (void)
{
  SitWidget *window = sit_window_new ();
  SitWidget *view = sit_text_view_new ();
  SitIMContext *context = sit_im_context_simple_new ();
  GString *committed = g_string_new (NULL);
  SitSurface *surface;
  char *preedit;
  PangoAttrList *attrs;
  int cursor;

  sit_window_set_child (SIT_WINDOW (window), view);
  sit_widget_realize (window);
  surface = sit_native_get_surface (SIT_NATIVE (window));
  sit_im_context_set_client_widget (context, view);
  g_signal_connect (context, "commit", G_CALLBACK (collect_commit), committed);
  sit_im_context_focus_in (context);

  filter_compose_key (context, surface, SIT_KEY_Multi_key);
  filter_compose_key (context, surface, SIT_KEY_apostrophe);
  filter_compose_key (context, surface, SIT_KEY_e);
  g_assert_cmpstr (committed->str, ==, "é");
  g_string_set_size (committed, 0);

  filter_compose_key (context, surface, SIT_KEY_Multi_key);
  filter_compose_key (context, surface, SIT_KEY_apostrophe);
  sit_im_context_get_preedit_string (context, &preedit, &attrs, &cursor);
  g_assert_cmpstr (preedit, !=, "");
  g_free (preedit);
  pango_attr_list_unref (attrs);

  sit_im_context_focus_out (context);
  sit_im_context_get_preedit_string (context, &preedit, &attrs, &cursor);
  g_assert_cmpstr (preedit, ==, "");
  g_assert_cmpint (cursor, ==, 0);
  g_assert_cmpstr (committed->str, ==, "");
  g_free (preedit);
  pango_attr_list_unref (attrs);

  sit_im_context_focus_out (context);
  sit_im_context_focus_in (context);
  filter_compose_key (context, surface, SIT_KEY_e);
  g_assert_cmpstr (committed->str, ==, "e");

  sit_im_context_set_client_widget (context, NULL);
  g_object_unref (context);
  g_string_free (committed, TRUE);
  sit_window_destroy (SIT_WINDOW (window));
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_object_set (sit_settings_get_default (), "sit-im-module", "sit-im-context-simple", NULL);

  g_test_add_func ("/im-context/text-surrounding", test_text_surrounding);
  g_test_add_func ("/im-context/textview-surrounding", test_textview_surrounding);

  g_test_add_func ("/im-context/simple-focus-out", test_simple_focus_out);

  return g_test_run ();
}
