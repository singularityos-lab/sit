#include <sit/sit.h>
#include "sit/sitmodelbuttonprivate.h"

static void
on_action_beep (GSimpleAction *action,
                GVariant      *parameter,
                void          *user_data)
{
  SitDisplay *display = sit_display_get_default ();
  sit_display_beep (display);
}

static void
on_application_activate (GApplication *gapplication,
                         void         *user_data)
{
  SitApplication *application = SIT_APPLICATION (gapplication);
  SitCssProvider *css_provider = sit_css_provider_new ();
  SitDisplay *display = sit_display_get_default ();

  GSimpleAction *action;
  SitWidget *box;
  GIcon *gicon;
  SitWidget *model_button;
  SitWidget *widget;

  sit_css_provider_load_from_data (css_provider,
    "window > box { padding: 0.5em; }"
    "window > box > * { margin: 0.5em; }"
    /* :iconic == FALSE */
    "modelbutton > check { background: red; }"
    "modelbutton > radio { background: green; }"
    "modelbutton > arrow { background: blue; }"
    /* :iconic == TRUE */
    "button.model { background: yellow; }"
    , -1);
  g_assert (SIT_IS_DISPLAY (display));
  sit_style_context_add_provider_for_display (display,
                                              SIT_STYLE_PROVIDER (css_provider),
                                              SIT_STYLE_PROVIDER_PRIORITY_APPLICATION);

  action = g_simple_action_new ("beep", NULL);
  g_signal_connect (action, "activate", G_CALLBACK (on_action_beep), NULL);
  g_action_map_add_action (G_ACTION_MAP (application), G_ACTION (action));

  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);

  gicon = g_themed_icon_new ("face-smile");

  model_button = g_object_new (g_type_from_name ("SitModelButton"),
                               "action-name", "app.beep",
                               "text", "It’s-a-me! ModelButton",
                               "icon", gicon,
                               NULL);
  sit_box_append (SIT_BOX (box), model_button);

  g_object_unref (gicon);

  widget = sit_combo_box_text_new ();
  sit_combo_box_text_append (SIT_COMBO_BOX_TEXT (widget),
                             NULL, "SIT_BUTTON_ROLE_NORMAL");
  sit_combo_box_text_append (SIT_COMBO_BOX_TEXT (widget),
                             NULL, "SIT_BUTTON_ROLE_CHECK");
  sit_combo_box_text_append (SIT_COMBO_BOX_TEXT (widget),
                             NULL, "SIT_BUTTON_ROLE_RADIO");
  sit_combo_box_set_active (SIT_COMBO_BOX (widget), 0);
  g_object_bind_property (widget, "active",
                          model_button, "role",
                          G_BINDING_SYNC_CREATE | G_BINDING_BIDIRECTIONAL);
  sit_box_append (SIT_BOX (box), widget);

  widget = sit_toggle_button_new_with_label (":iconic");
  g_object_bind_property (widget, "active",
                          model_button, "iconic",
                          G_BINDING_SYNC_CREATE | G_BINDING_BIDIRECTIONAL);
  sit_box_append (SIT_BOX (box), widget);

  widget = sit_window_new ();
  sit_box_append (SIT_BOX (widget), box);
  sit_window_present (SIT_WINDOW (widget))
  sit_application_add_window (SIT_APPLICATION (application), SIT_WINDOW (widget));
}

int
main (int   argc,
      char *argv[])
{
  SitApplication *application = sit_application_new ("org.sinty.sit.test.modelbutton",
                                                     G_APPLICATION_DEFAULT_FLAGS);
  int result;

  g_signal_connect (application, "activate",
                    G_CALLBACK (on_application_activate), NULL);

  result = g_application_run (G_APPLICATION (application), argc, argv);
  g_object_unref (application);
  return result;
}
