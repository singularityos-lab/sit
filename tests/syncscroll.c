#include <sit/sit.h>

static void
fill_text_view (SitWidget *tv, const char *text)
{
  int i;
  GString *s;

  s = g_string_new ("");
  for (i = 0; i < 200; i++)
    g_string_append_printf (s, "%s %d\n", text, i);

  sit_text_buffer_set_text (sit_text_view_get_buffer (SIT_TEXT_VIEW (tv)),
                            g_string_free (s, FALSE), -1); 
}

int
main (int argc, char *argv[])
{
  SitWidget *win, *box, *tv, *sw, *sb;
  SitAdjustment *adj;

  sit_init ();

  win = sit_window_new ();
  sit_window_set_default_size (SIT_WINDOW (win), 640, 480);

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 5);
  sit_window_set_child (SIT_WINDOW (win), box);

  sw = sit_scrolled_window_new ();
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (sw),
                                  SIT_POLICY_NEVER,
                                  SIT_POLICY_EXTERNAL);
  sit_widget_set_hexpand (sw, TRUE);
  sit_box_append (SIT_BOX (box), sw);
  tv = sit_text_view_new ();
  fill_text_view (tv, "Left");
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), tv);

  adj = sit_scrolled_window_get_vadjustment (SIT_SCROLLED_WINDOW (sw));

  sw = sit_scrolled_window_new ();
  sit_scrolled_window_set_vadjustment (SIT_SCROLLED_WINDOW (sw), adj);
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (sw),
                                  SIT_POLICY_NEVER,
                                  SIT_POLICY_EXTERNAL);
  sit_widget_set_hexpand (sw, TRUE);
  sit_box_append (SIT_BOX (box), sw);
  tv = sit_text_view_new ();
  fill_text_view (tv, "Middle");
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), tv);

  sw = sit_scrolled_window_new ();
  sit_scrolled_window_set_vadjustment (SIT_SCROLLED_WINDOW (sw), adj);
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (sw),
                                  SIT_POLICY_NEVER,
                                  SIT_POLICY_EXTERNAL);
  sit_widget_set_hexpand (sw, TRUE);
  sit_box_append (SIT_BOX (box), sw);
  tv = sit_text_view_new ();
  fill_text_view (tv, "Right");
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), tv);

  sb = sit_scrollbar_new (SIT_ORIENTATION_VERTICAL, adj);

  sit_box_append (SIT_BOX (box), sb);

  sit_window_present (SIT_WINDOW (win));

  while (TRUE)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
