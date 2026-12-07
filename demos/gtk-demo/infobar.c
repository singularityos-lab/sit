/* Info Bars
 * #Keywords: SitInfoBar
 *
 * Info bar widgets are used to report important messages to the user.
 */

#include <glib/gi18n.h>
#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static void
on_bar_response (SitInfoBar *info_bar,
                 int         response_id,
                 gpointer    user_data)
{
  SitAlertDialog *dialog;
  char *detail;

  if (response_id == SIT_RESPONSE_CLOSE)
    {
      sit_info_bar_set_revealed (info_bar, FALSE);
      return;
    }

  dialog = sit_alert_dialog_new ("You clicked a button on an info bar");
  detail = g_strdup_printf ("Your response has been %d", response_id);
  sit_alert_dialog_set_detail (dialog, detail);
  g_free (detail);
  sit_alert_dialog_show (dialog, SIT_WINDOW (sit_widget_get_root (SIT_WIDGET (info_bar))));
  g_object_unref (dialog);
}

SitWidget *
do_infobar (SitWidget *do_widget)
{
  static SitWidget *window = NULL;
  SitWidget *frame;
  SitWidget *bar;
  SitWidget *vbox;
  SitWidget *label;
  SitWidget *actions;
  SitWidget *button;

  if (!window)
    {
      actions = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
      sit_widget_add_css_class (actions, "linked");

      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_title (SIT_WINDOW (window), "Info Bars");
      sit_window_set_resizable (SIT_WINDOW (window), FALSE);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_widget_set_margin_start (vbox, 8);
      sit_widget_set_margin_end (vbox, 8);
      sit_widget_set_margin_top (vbox, 8);
      sit_widget_set_margin_bottom (vbox, 8);
      sit_window_set_child (SIT_WINDOW (window), vbox);

      bar = sit_info_bar_new ();
      sit_box_append (SIT_BOX (vbox), bar);
      sit_info_bar_set_message_type (SIT_INFO_BAR (bar), SIT_MESSAGE_INFO);
      label = sit_label_new ("This is an info bar with message type SIT_MESSAGE_INFO");
      sit_label_set_wrap (SIT_LABEL (label), TRUE);
      sit_label_set_xalign (SIT_LABEL (label), 0);
      sit_info_bar_add_child (SIT_INFO_BAR (bar), label);

      button = sit_toggle_button_new_with_label ("Message");
      g_object_bind_property (bar, "revealed", button, "active", G_BINDING_BIDIRECTIONAL | G_BINDING_SYNC_CREATE);
      sit_box_append (SIT_BOX (actions), button);

      bar = sit_info_bar_new ();
      sit_box_append (SIT_BOX (vbox), bar);
      sit_info_bar_set_message_type (SIT_INFO_BAR (bar), SIT_MESSAGE_WARNING);
      label = sit_label_new ("This is an info bar with message type SIT_MESSAGE_WARNING");
      sit_label_set_wrap (SIT_LABEL (label), TRUE);
      sit_label_set_xalign (SIT_LABEL (label), 0);
      sit_info_bar_add_child (SIT_INFO_BAR (bar), label);

      button = sit_toggle_button_new_with_label ("Warning");
      g_object_bind_property (bar, "revealed", button, "active", G_BINDING_BIDIRECTIONAL | G_BINDING_SYNC_CREATE);
      sit_box_append (SIT_BOX (actions), button);

      bar = sit_info_bar_new_with_buttons (_("_OK"), SIT_RESPONSE_OK, NULL);
      sit_info_bar_set_show_close_button (SIT_INFO_BAR (bar), TRUE);
      g_signal_connect (bar, "response", G_CALLBACK (on_bar_response), window);
      sit_box_append (SIT_BOX (vbox), bar);
      sit_info_bar_set_message_type (SIT_INFO_BAR (bar), SIT_MESSAGE_QUESTION);
      label = sit_label_new ("This is an info bar with message type SIT_MESSAGE_QUESTION");
      sit_label_set_wrap (SIT_LABEL (label), TRUE);
      sit_label_set_xalign (SIT_LABEL (label), 0);
      sit_info_bar_add_child (SIT_INFO_BAR (bar), label);
      sit_info_bar_set_default_response (SIT_INFO_BAR (bar), SIT_RESPONSE_OK);

      button = sit_toggle_button_new_with_label ("Question");
      g_object_bind_property (bar, "revealed", button, "active", G_BINDING_BIDIRECTIONAL | G_BINDING_SYNC_CREATE);
      sit_box_append (SIT_BOX (actions), button);

      bar = sit_info_bar_new ();
      sit_box_append (SIT_BOX (vbox), bar);
      sit_info_bar_set_message_type (SIT_INFO_BAR (bar), SIT_MESSAGE_ERROR);
      label = sit_label_new ("This is an info bar with message type SIT_MESSAGE_ERROR");
      sit_label_set_wrap (SIT_LABEL (label), TRUE);
      sit_label_set_xalign (SIT_LABEL (label), 0);
      sit_info_bar_add_child (SIT_INFO_BAR (bar), label);

      button = sit_toggle_button_new_with_label ("Error");
      g_object_bind_property (bar, "revealed", button, "active", G_BINDING_BIDIRECTIONAL | G_BINDING_SYNC_CREATE);

      sit_box_append (SIT_BOX (actions), button);

      bar = sit_info_bar_new ();
      sit_box_append (SIT_BOX (vbox), bar);
      sit_info_bar_set_message_type (SIT_INFO_BAR (bar), SIT_MESSAGE_OTHER);
      label = sit_label_new ("This is an info bar with message type SIT_MESSAGE_OTHER");
      sit_label_set_wrap (SIT_LABEL (label), TRUE);
      sit_label_set_xalign (SIT_LABEL (label), 0);
      sit_info_bar_add_child (SIT_INFO_BAR (bar), label);

      button = sit_toggle_button_new_with_label ("Other");
      g_object_bind_property (bar, "revealed", button, "active", G_BINDING_BIDIRECTIONAL | G_BINDING_SYNC_CREATE);
      sit_box_append (SIT_BOX (actions), button);

      frame = sit_frame_new ("An example of different info bars");
      sit_widget_set_margin_top (frame, 8);
      sit_widget_set_margin_bottom (frame, 8);
      sit_box_append (SIT_BOX (vbox), frame);

      sit_widget_set_halign (actions, SIT_ALIGN_CENTER);

      sit_widget_set_margin_start (actions, 8);
      sit_widget_set_margin_end (actions, 8);
      sit_widget_set_margin_top (actions, 8);
      sit_widget_set_margin_bottom (actions, 8);
      sit_frame_set_child (SIT_FRAME (frame), actions);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
