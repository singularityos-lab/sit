/* Written by Florian Muellner
 * https://bugzilla.gnome.org/show_bug.cgi?id=761760
 */

#include <sit/sit.h>

static void
on_activate (GApplication *app,
             gpointer      data)
{
  static SitWidget *window = NULL;

  if (window == NULL)
    {
      SitWidget *header, *sidebar_toggle, *animation_switch;
      SitWidget *hbox, *revealer, *sidebar, *img;

      window = sit_application_window_new (SIT_APPLICATION (app));
      sit_window_set_default_size (SIT_WINDOW (window), 400, 300);

      /* titlebar */
      header = sit_header_bar_new ();
      sit_window_set_titlebar (SIT_WINDOW (window), header);

      sidebar_toggle = sit_toggle_button_new_with_label ("Show Sidebar");
      sit_header_bar_pack_start (SIT_HEADER_BAR (header), sidebar_toggle);

      animation_switch = sit_switch_new ();
      sit_widget_set_valign (animation_switch, SIT_ALIGN_CENTER);
      sit_header_bar_pack_end (SIT_HEADER_BAR (header), animation_switch);
      sit_header_bar_pack_end (SIT_HEADER_BAR (header),
                               sit_label_new ("Animations"));

      /* content */
      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
      sit_window_set_child (SIT_WINDOW (window), hbox);

      revealer = sit_revealer_new ();
      sit_revealer_set_transition_type (SIT_REVEALER (revealer),
                                        SIT_REVEALER_TRANSITION_TYPE_SLIDE_LEFT);
      sit_box_append (SIT_BOX (hbox), revealer);

      sidebar = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_widget_set_size_request (sidebar, 150, -1);
      sit_widget_add_css_class (sidebar, "sidebar");
      sit_revealer_set_child (SIT_REVEALER (revealer), sidebar);

      img = sit_image_new ();
      g_object_set (img, "icon-name", "face-smile-symbolic",
                         "pixel-size", 128,
                         "hexpand", TRUE,
                         "halign", SIT_ALIGN_CENTER,
                         "valign", SIT_ALIGN_CENTER,
                         NULL);
      sit_box_append (SIT_BOX (hbox), img);

      g_object_bind_property (sidebar_toggle, "active",
                              revealer, "reveal-child",
                              G_BINDING_SYNC_CREATE);
      g_object_bind_property (sit_settings_get_default(), "sit-enable-animations",
                              animation_switch, "active",
                              G_BINDING_SYNC_CREATE | G_BINDING_BIDIRECTIONAL);
                              
    }
  sit_window_present (SIT_WINDOW (window));
}

int
main (int argc, char *argv[])
{
  SitApplication *app = sit_application_new ("org.sinty.sit.fmuellner.Revealer", 0);

  g_signal_connect (app, "activate", G_CALLBACK (on_activate), NULL);

  return g_application_run (G_APPLICATION (app), argc, argv);
}

