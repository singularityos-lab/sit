#include <stdlib.h>
#include <sit/sit.h>

static void
new_window (GApplication *app,
            GFile        *file)
{
  SitWidget *window, *scrolled, *view, *overlay;
  SitWidget *header;

  window = sit_application_window_new (SIT_APPLICATION (app));
  sit_application_window_set_show_menubar (SIT_APPLICATION_WINDOW (window), TRUE);
  sit_window_set_default_size ((SitWindow*)window, 640, 480);
  sit_window_set_title (SIT_WINDOW (window), "Sunny");
  sit_window_set_icon_name (SIT_WINDOW (window), "weather-clear-symbolic");

  header = sit_header_bar_new ();
  sit_window_set_titlebar (SIT_WINDOW (window), header);

  overlay = sit_overlay_new ();
  sit_window_set_child (SIT_WINDOW (window), overlay);

  scrolled = sit_scrolled_window_new ();
  sit_widget_set_hexpand (scrolled, TRUE);
  sit_widget_set_vexpand (scrolled, TRUE);
  view = sit_text_view_new ();

  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (scrolled), view);
  sit_overlay_set_child (SIT_OVERLAY (overlay), scrolled);

  if (file != NULL)
    {
      char *contents;
      gsize length;

      if (g_file_load_contents (file, NULL, &contents, &length, NULL, NULL))
        {
          SitTextBuffer *buffer;

          buffer = sit_text_view_get_buffer (SIT_TEXT_VIEW (view));
          sit_text_buffer_set_text (buffer, contents, length);
          g_free (contents);
        }
    }

  sit_window_present (SIT_WINDOW (window));
}

static void
activate (GApplication *application)
{
  new_window (application, NULL);
}

static void
open (GApplication  *application,
      GFile        **files,
      int            n_files,
      const char    *hint)
{
  int i;

  for (i = 0; i < n_files; i++)
    new_window (application, files[i]);
}

typedef SitApplication MenuButton;
typedef SitApplicationClass MenuButtonClass;

static GType menu_button_get_type (void);
G_DEFINE_TYPE (MenuButton, menu_button, SIT_TYPE_APPLICATION)

static void
show_about (GSimpleAction *action,
            GVariant      *parameter,
            gpointer       user_data)
{
  sit_show_about_dialog (NULL,
                         "program-name", "Sunny",
                         "title", "About Sunny",
                         "logo-icon-name", "weather-clear-symbolic",
                         "comments", "A cheap Bloatpad clone.",
                         NULL);
}


static void
quit_app (GSimpleAction *action,
          GVariant      *parameter,
          gpointer       user_data)
{
  GList *list, *next;
  SitWindow *win;

  g_print ("Going down...\n");

  list = sit_application_get_windows (SIT_APPLICATION (g_application_get_default ()));
  while (list)
    {
      win = list->data;
      next = list->next;

      sit_window_destroy (SIT_WINDOW (win));

      list = next;
    }
}

static void
new_activated (GSimpleAction *action,
               GVariant      *parameter,
               gpointer       user_data)
{
  GApplication *app = user_data;

  g_application_activate (app);
}

static GActionEntry app_entries[] = {
  { "about", show_about, NULL, NULL, NULL },
  { "quit", quit_app, NULL, NULL, NULL },
  { "new", new_activated, NULL, NULL, NULL }
};

static void
startup (GApplication *application)
{
  SitBuilder *builder;

  G_APPLICATION_CLASS (menu_button_parent_class)->startup (application);

  g_action_map_add_action_entries (G_ACTION_MAP (application), app_entries, G_N_ELEMENTS (app_entries), application);

  if (g_getenv ("APP_MENU_FALLBACK"))
    g_object_set (sit_settings_get_default (), "sit-shell-shows-app-menu", FALSE, NULL);
 
  builder = sit_builder_new ();
  sit_builder_add_from_string (builder,
                               "<interface>"
                               "  <menu id='menubar'>"
                               "    <submenu>"
                               "      <attribute name='label' translatable='yes'>Sunny</attribute>"
                               "      <section>"
                               "        <item>"
                               "          <attribute name='label' translatable='yes'>_New Window</attribute>"
                               "          <attribute name='action'>app.new</attribute>"
                               "        </item>"
                               "        <item>"
                               "          <attribute name='label' translatable='yes'>_About Sunny</attribute>"
                               "          <attribute name='action'>app.about</attribute>"
                               "        </item>"
                               "        <item>"
                               "          <attribute name='label' translatable='yes'>_Quit</attribute>"
                               "          <attribute name='action'>app.quit</attribute>"
                               "          <attribute name='accel'>&lt;Primary&gt;q</attribute>"
                               "        </item>"
                               "      </section>"
                               "    </submenu>"
                               "  </menu>"
                               "</interface>", -1, NULL);
  sit_application_set_menubar (SIT_APPLICATION (application), G_MENU_MODEL (sit_builder_get_object (builder, "menubar")));
  g_object_unref (builder);
}

static void
menu_button_init (MenuButton *app)
{
}

static void
menu_button_class_init (MenuButtonClass *class)
{
  GApplicationClass *application_class = G_APPLICATION_CLASS (class);

  application_class->startup = startup;
  application_class->activate = activate;
  application_class->open = open;
}

static MenuButton *
menu_button_new (void)
{
  return g_object_new (menu_button_get_type (),
                       "application-id", "org.sinty.sit.Test.Sunny",
                       "flags", G_APPLICATION_HANDLES_OPEN,
                       NULL);
}

int
main (int argc, char **argv)
{
  MenuButton *menu_button;
  int status;

  menu_button = menu_button_new ();
  status = g_application_run (G_APPLICATION (menu_button), argc, argv);
  g_object_unref (menu_button);

  return status;
}
