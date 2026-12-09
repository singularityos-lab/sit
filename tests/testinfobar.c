#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

typedef enum {
  RESPONSE_UNREVEAL,
} Response;

static void
on_info_bar_response (SitInfoBar *info_bar,
                      int         response_id,
                      void       *user_data)
{
  switch (response_id)
  {
  case SIT_RESPONSE_CLOSE:
    sit_widget_set_visible (SIT_WIDGET (info_bar), FALSE);
    break;

  case RESPONSE_UNREVEAL:
    sit_info_bar_set_revealed (info_bar, FALSE);
    break;

  default:
    g_assert_not_reached ();
  }
}

static void
on_activate (GApplication *application,
             void         *user_data)
{
  SitWidget *box;
  SitWidget *info_bar;
  SitWidget *widget;

  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);

  info_bar = sit_info_bar_new ();
  sit_info_bar_add_child (SIT_INFO_BAR (info_bar),
                          sit_label_new ("Hello!\nI am a SitInfoBar"));

  widget = sit_toggle_button_new_with_label ("Toggle :visible");
  sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (widget), TRUE);
  g_object_bind_property (widget, "active",
                          info_bar, "visible",
                          G_BINDING_SYNC_CREATE | G_BINDING_BIDIRECTIONAL);
  sit_box_append (SIT_BOX (box), widget);

  widget = sit_toggle_button_new_with_label ("Toggle :revealed");
  sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (widget), TRUE);
  g_object_bind_property (widget, "active",
                          info_bar, "revealed",
                          G_BINDING_SYNC_CREATE | G_BINDING_BIDIRECTIONAL);
  sit_box_append (SIT_BOX (box), widget);

  widget = sit_toggle_button_new_with_label ("Toggle :show-close-button");
  sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (widget), TRUE);
  g_object_bind_property (widget, "active",
                          info_bar, "show-close-button",
                          G_BINDING_SYNC_CREATE | G_BINDING_BIDIRECTIONAL);
  sit_box_append (SIT_BOX (box), widget);

  widget = sit_combo_box_text_new ();
  sit_combo_box_text_append (SIT_COMBO_BOX_TEXT (widget),
                             NULL, "SIT_MESSAGE_INFO");
  sit_combo_box_text_append (SIT_COMBO_BOX_TEXT (widget),
                             NULL, "SIT_MESSAGE_WARNING");
  sit_combo_box_text_append (SIT_COMBO_BOX_TEXT (widget),
                             NULL, "SIT_MESSAGE_QUESTION");
  sit_combo_box_text_append (SIT_COMBO_BOX_TEXT (widget),
                             NULL, "SIT_MESSAGE_ERROR");
  sit_combo_box_text_append (SIT_COMBO_BOX_TEXT (widget),
                             NULL, "SIT_MESSAGE_OTHER");
  sit_combo_box_set_active (SIT_COMBO_BOX (widget), 0);
  g_object_bind_property (widget, "active",
                          info_bar, "message-type",
                          G_BINDING_SYNC_CREATE | G_BINDING_BIDIRECTIONAL);
  sit_box_append (SIT_BOX (box), widget);

  sit_box_append (SIT_BOX (box), info_bar);

  widget = sit_button_new_with_label ("Un-reveal");
  sit_info_bar_add_action_widget (SIT_INFO_BAR (info_bar), widget,
                                  RESPONSE_UNREVEAL);

  g_signal_connect (info_bar, "response",
                    G_CALLBACK (on_info_bar_response), widget);

  widget = sit_window_new ();
  sit_window_set_child (SIT_WINDOW (widget), box);
  sit_widget_show (widget);
  sit_application_add_window (SIT_APPLICATION (application),
                              SIT_WINDOW (widget));
}

int
main (int   argc,
      char *argv[])
{
  SitApplication *application;
  int result;

  application = sit_application_new ("org.sinty.sit.test.infobar",
                                     G_APPLICATION_DEFAULT_FLAGS);
  g_signal_connect (application, "activate", G_CALLBACK (on_activate), NULL);

  result = g_application_run (G_APPLICATION (application), argc, argv);
  g_object_unref (application);
  return result;
}
