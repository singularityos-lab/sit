#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static void
unset_title (SitWidget *window)
{
  SitWidget *box;

  g_assert (SIT_IS_WINDOW (window));

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_widget_hide (box);

  sit_window_set_titlebar (SIT_WINDOW (window), box);
}

static void
load_css (SitWidget  *widget,
          const char *css)
{
  SitCssProvider *provider;
  SitStyleContext *context;

  context = sit_widget_get_style_context (widget);

  provider = sit_css_provider_new ();
  sit_css_provider_load_from_data (provider, css, -1);
  sit_style_context_add_provider (context, SIT_STYLE_PROVIDER (provider), 800);
}

static void
create_regular (SitApplication *app)
{
  SitWidget *window, *label;

  window = sit_application_window_new (app);
  sit_window_set_title (SIT_WINDOW (window), "Regular window");

  label = sit_label_new ("This window has no titlebar set");
  sit_label_set_wrap (SIT_LABEL (label), TRUE);
  sit_window_set_child (SIT_WINDOW (window), label);

  sit_window_present (SIT_WINDOW (window));
}

static void
create_headerbar_as_titlebar (SitApplication *app)
{
  SitWidget *window, *header, *label;

  window = sit_application_window_new (app);
  sit_window_set_title (SIT_WINDOW (window), "Headerbar as titlebar");

  header = sit_header_bar_new ();
  sit_window_set_titlebar (SIT_WINDOW (window), header);

  label = sit_label_new ("This window has a headerbar set as a titlebar");
  sit_label_set_wrap (SIT_LABEL (label), TRUE);
  sit_window_set_child (SIT_WINDOW (window), label);

  sit_window_present (SIT_WINDOW (window));
}

static void
create_headerbar_inside_window (SitApplication *app)
{
  SitWidget *window, *box, *header, *label;

  window = sit_application_window_new (app);
  sit_window_set_title (SIT_WINDOW (window), "Headerbar inside window");
  unset_title (window);

  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_window_set_child (SIT_WINDOW (window), box);

  header = sit_header_bar_new ();
  sit_box_append (SIT_BOX (box), header);

  label = sit_label_new ("This window has a headerbar inside the window and no titlebar");
  sit_label_set_wrap (SIT_LABEL (label), TRUE);
  sit_widget_set_vexpand (label, TRUE);
  sit_box_append (SIT_BOX (box), label);

  sit_window_present (SIT_WINDOW (window));
}

static void
create_headerbar_overlay (SitApplication *app)
{
  SitWidget *window, *overlay, *sw, *box, *header, *label;

  window = sit_application_window_new (app);
  sit_window_set_title (SIT_WINDOW (window), "Headerbar overlaying content");
  unset_title (window);

  overlay = sit_overlay_new ();
  sit_window_set_child (SIT_WINDOW (window), overlay);

  header = sit_header_bar_new ();
  sit_widget_set_valign (header, SIT_ALIGN_START);
  sit_overlay_add_overlay (SIT_OVERLAY (overlay), header);
  load_css (header, "headerbar { background: alpha(shade(@theme_bg_color, .9), .8); }");

  sw = sit_scrolled_window_new ();
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (sw), SIT_POLICY_NEVER, SIT_POLICY_AUTOMATIC);
  sit_widget_set_size_request (sw, 300, 250);
  sit_overlay_set_child (SIT_OVERLAY (overlay), sw);

  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 12);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), box);
  sit_widget_set_size_request (sw, 300, 250);

  label = sit_label_new ("Lorem ipsum dolor sit amet, consectetur adipiscing elit. "
                         "Nulla innn urna ac dui malesuada ornare. Nullam dictum "
                         "tempor mi et tincidunt. Aliquam metus nulla, auctor "
                         "vitae pulvinar nec, egestas at mi. Class aptent taciti "
                         "sociosqu ad litora torquent per conubia nostra, per "
                         "inceptos himenaeos. Aliquam sagittis, tellus congue "
                         "cursus congue, diam massa mollis enim, sit amet gravida "
                         "magna turpis egestas sapien. Aenean vel molestie nunc. "
                         "In hac habitasse platea dictumst. Suspendisse lacinia"
                         "mi eu ipsum vestibulum in venenatis enim commodo. "
                         "Vivamus non malesuada ligula.");
  sit_label_set_wrap (SIT_LABEL (label), TRUE);
  sit_box_append (SIT_BOX (box), label);

  label = sit_label_new ("This window has a headerbar inside an overlay, so the text is visible underneath it");
  sit_label_set_wrap (SIT_LABEL (label), TRUE);
  sit_widget_set_vexpand (label, TRUE);
  sit_box_append (SIT_BOX (box), label);

  sit_window_present (SIT_WINDOW (window));
}

static void
create_hiding_headerbar (SitApplication *app)
{
  SitWidget *window, *box, *revealer, *header, *label, *hbox, *toggle;

  window = sit_application_window_new (app);
  sit_window_set_title (SIT_WINDOW (window), "Hiding headerbar");
  unset_title (window);

  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_window_set_child (SIT_WINDOW (window), box);

  revealer = sit_revealer_new ();
  sit_box_append (SIT_BOX (box), revealer);

  header = sit_header_bar_new ();
  sit_revealer_set_child (SIT_REVEALER (revealer), header);

  label = sit_label_new ("This window's headerbar can be shown and hidden with animation");
  sit_label_set_wrap (SIT_LABEL (label), TRUE);
  sit_widget_set_vexpand (label, TRUE);
  sit_box_append (SIT_BOX (box), label);

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 12);
  sit_widget_set_halign (hbox, SIT_ALIGN_CENTER);
  sit_widget_set_margin_top (hbox, 12);
  sit_widget_set_margin_bottom (hbox, 12);
  sit_widget_set_margin_start (hbox, 12);
  sit_widget_set_margin_end (hbox, 12);
  sit_box_append (SIT_BOX (box), hbox);

  toggle = sit_switch_new ();
  sit_switch_set_active (SIT_SWITCH (toggle), TRUE);
  sit_box_append (SIT_BOX (hbox), toggle);
  g_object_bind_property (toggle, "active",
                          revealer, "reveal-child",
                          G_BINDING_SYNC_CREATE);

  label = sit_label_new ("Show headerbar");
  sit_box_append (SIT_BOX (hbox), label);

  sit_window_present (SIT_WINDOW (window));
}

static void
create_fake_headerbar (SitApplication *app)
{
  SitWidget *window, *handle, *box, *center_box, *controls, *label;

  window = sit_application_window_new (app);
  sit_window_set_title (SIT_WINDOW (window), "Fake headerbar");
  unset_title (window);

  handle = sit_window_handle_new ();
  sit_window_set_child (SIT_WINDOW (window), handle);

  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_window_handle_set_child (SIT_WINDOW_HANDLE (handle), box);

  center_box = sit_center_box_new ();
  sit_box_append (SIT_BOX (box), center_box);

  label = sit_label_new ("Fake headerbar");
  sit_center_box_set_center_widget (SIT_CENTER_BOX (center_box), label);

  controls = sit_window_controls_new (SIT_PACK_START);
  sit_center_box_set_start_widget (SIT_CENTER_BOX (center_box), controls);

  controls = sit_window_controls_new (SIT_PACK_END);
  sit_center_box_set_end_widget (SIT_CENTER_BOX (center_box), controls);

  label = sit_label_new ("This window's titlebar is just a centerbox with a label and window controls.\nThe whole window is draggable.");
  sit_label_set_wrap (SIT_LABEL (label), TRUE);
  sit_widget_set_vexpand (label, TRUE);
  sit_box_append (SIT_BOX (box), label);

  sit_window_present (SIT_WINDOW (window));
}

/* split headerbar  */

static void
split_decorations (SitSettings *settings,
                   GParamSpec  *pspec,
                   SitBuilder  *builder)
{
  SitWidget *sheader, *mheader;
  char *layout, *p1, *p2;
  char **p;

  sheader = (SitWidget *)sit_builder_get_object (builder, "sidebar-header");
  mheader = (SitWidget *)sit_builder_get_object (builder, "main-header");

  g_object_get (settings, "sit-decoration-layout", &layout, NULL);

  p = g_strsplit (layout, ":", -1);

  p1 = g_strconcat ("", p[0], ":", NULL);

  if (g_strv_length (p) >= 2)
    p2 = g_strconcat (":", p[1], NULL);
  else
    p2 = g_strdup ("");

  sit_header_bar_set_decoration_layout (SIT_HEADER_BAR (sheader), p1);
  sit_header_bar_set_decoration_layout (SIT_HEADER_BAR (mheader), p2);
 
  g_free (p1);
  g_free (p2);
  g_strfreev (p);
  g_free (layout);
}


static void
create_split_headerbar (SitApplication *app)
{
  SitBuilder *builder;
  SitSettings *settings;
  SitWidget *win;
  SitWidget *entry;
  SitWidget *check;
  SitWidget *header;
  const char *ui = "tests/testsplitheaders.ui";

  if (!g_file_test (ui, G_FILE_TEST_EXISTS))
    {
      g_warning ("Can't find %s", ui);
      return;
    }

  builder = sit_builder_new_from_file (ui);

  win = (SitWidget *)sit_builder_get_object (builder, "window");
  sit_window_set_application (SIT_WINDOW (win), app);

  settings = sit_widget_get_settings (win);

  g_signal_connect (settings, "notify::sit-decoration-layout",
                    G_CALLBACK (split_decorations), builder);
  split_decorations (settings, NULL, builder);

  entry = (SitWidget *)sit_builder_get_object (builder, "layout-entry");
  g_object_bind_property (settings, "sit-decoration-layout",
                          entry, "text",
                          G_BINDING_BIDIRECTIONAL|G_BINDING_SYNC_CREATE);
  check = (SitWidget *)sit_builder_get_object (builder, "decorations");
  header = (SitWidget *)sit_builder_get_object (builder, "sidebar-header");
  g_object_bind_property (check, "active",
                          header, "show-title-buttons",
                          G_BINDING_DEFAULT);
  header = (SitWidget *)sit_builder_get_object (builder, "main-header");
  g_object_bind_property (check, "active",
                          header, "show-title-buttons",
			  G_BINDING_DEFAULT);
  sit_window_present (SIT_WINDOW (win));
}

/* stacked headers */

static void
back_to_main (SitButton *button,
              SitWidget *win)
{
  SitWidget *header_stack;
  SitWidget *page_stack;

  header_stack = SIT_WIDGET (g_object_get_data (G_OBJECT (win), "header-stack"));
  page_stack = SIT_WIDGET (g_object_get_data (G_OBJECT (win), "page-stack"));

  sit_stack_set_visible_child_name (SIT_STACK (header_stack), "main");
  sit_stack_set_visible_child_name (SIT_STACK (page_stack), "page1");
}

static void
go_to_secondary (SitButton *button,
                 SitWidget *win)
{
  SitWidget *header_stack;
  SitWidget *page_stack;

  header_stack = SIT_WIDGET (g_object_get_data (G_OBJECT (win), "header-stack"));
  page_stack = SIT_WIDGET (g_object_get_data (G_OBJECT (win), "page-stack"));

  sit_stack_set_visible_child_name (SIT_STACK (header_stack), "secondary");
  sit_stack_set_visible_child_name (SIT_STACK (page_stack), "secondary");
}

static void
create_stacked_headerbar (SitApplication *app)
{
  SitBuilder *builder;
  SitWidget *win;
  SitWidget *new_btn;
  SitWidget *back_btn;
  SitWidget *header_stack;
  SitWidget *page_stack;
  const char *ui = "tests/teststackedheaders.ui";

  if (!g_file_test (ui, G_FILE_TEST_EXISTS))
    {
      g_warning ("Can't find %s", ui);
      return;
    }

  builder = sit_builder_new ();
  sit_builder_add_from_file (builder, ui, NULL);

  win = (SitWidget *)sit_builder_get_object (builder, "window");
  sit_window_set_application (SIT_WINDOW (win), app);

  header_stack = (SitWidget *)sit_builder_get_object (builder, "header_stack");
  page_stack = (SitWidget *)sit_builder_get_object (builder, "page_stack");

  g_object_set_data (G_OBJECT (win), "header-stack", header_stack);
  g_object_set_data (G_OBJECT (win), "page-stack", page_stack);

  new_btn = (SitWidget *)sit_builder_get_object (builder, "new_btn");
  back_btn = (SitWidget *)sit_builder_get_object (builder, "back_btn");

  g_signal_connect (new_btn, "clicked", G_CALLBACK (go_to_secondary), win);
  g_signal_connect (back_btn, "clicked", G_CALLBACK (back_to_main), win);

  sit_window_present (SIT_WINDOW (win));
}

/* controls */
static void
create_controls (SitApplication *app)
{
  SitBuilder *builder;
  SitWidget *win;
  const char *ui = "tests/testheadercontrols.ui";

  if (!g_file_test (ui, G_FILE_TEST_EXISTS))
    {
      g_warning ("Can't find %s", ui);
      return;
    }

  builder = sit_builder_new_from_file (ui);

  win = (SitWidget *)sit_builder_get_object (builder, "window");
  sit_window_set_application (SIT_WINDOW (win), app);

  sit_window_present (SIT_WINDOW (win));
}

/* technorama */

static const char css[] =
 ".main.background { "
 " background-image: linear-gradient(to bottom, red, blue);"
 " border-width: 0px; "
 "}"
 ".titlebar.backdrop { "
 " background-image: none; "
 " background-color: @bg_color; "
 " border-radius: 10px 10px 0px 0px; "
 "}"
 ".titlebar { "
 " background-image: linear-gradient(to bottom, white, @bg_color);"
 " border-radius: 10px 10px 0px 0px; "
 "}";

static void
on_bookmark_clicked (SitButton *button, gpointer data)
{
  SitWindow *window = SIT_WINDOW (data);
  SitWidget *chooser;

  chooser = sit_file_chooser_dialog_new ("File Chooser Test",
                                         window,
                                         SIT_FILE_CHOOSER_ACTION_OPEN,
                                         "_Close",
                                         SIT_RESPONSE_CLOSE,
                                         NULL);

  g_signal_connect (chooser, "response",
                    G_CALLBACK (sit_window_destroy), NULL);

  sit_window_present (SIT_WINDOW (chooser));
}

static void
toggle_fullscreen (SitButton *button, gpointer data)
{
  SitWidget *window = SIT_WIDGET (data);
  static gboolean fullscreen = FALSE;

  if (fullscreen)
    {
      sit_window_unfullscreen (SIT_WINDOW (window));
      fullscreen = FALSE;
    }
  else
    {
      sit_window_fullscreen (SIT_WINDOW (window));
      fullscreen = TRUE;
    }
}

static void
change_header (SitButton *button, gpointer data)
{
  SitWidget *window = SIT_WIDGET (data);
  SitWidget *label;
  SitWidget *widget;
  SitWidget *header;

  if (button && sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (button)))
    {
      header = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
      sit_widget_add_css_class (header, "titlebar");
      sit_widget_add_css_class (header, "header-bar");
      sit_widget_set_margin_start (header, 10);
      sit_widget_set_margin_end (header, 10);
      sit_widget_set_margin_top (header, 10);
      sit_widget_set_margin_bottom (header, 10);
      label = sit_label_new ("Label");
      sit_box_append (SIT_BOX (header), label);
      widget = sit_level_bar_new ();
      sit_level_bar_set_value (SIT_LEVEL_BAR (widget), 0.4);
      sit_widget_set_hexpand (widget, TRUE);
      sit_box_append (SIT_BOX (header), widget);
    }
  else
    {
      header = sit_header_bar_new ();
      sit_widget_add_css_class (header, "titlebar");

      widget = sit_button_new_with_label ("_Close");
      sit_button_set_use_underline (SIT_BUTTON (widget), TRUE);
      sit_widget_add_css_class (widget, "suggested-action");
      g_signal_connect_swapped (widget, "clicked", G_CALLBACK (sit_window_destroy), window);

      sit_header_bar_pack_end (SIT_HEADER_BAR (header), widget);

      widget= sit_button_new_from_icon_name ("bookmark-new-symbolic");
      g_signal_connect (widget, "clicked", G_CALLBACK (on_bookmark_clicked), window);

      sit_header_bar_pack_start (SIT_HEADER_BAR (header), widget);
    }

  sit_window_set_titlebar (SIT_WINDOW (window), header);
}

static void
create_technorama (SitApplication *app)
{
  SitWidget *window;
  SitWidget *box;
  SitWidget *footer;
  SitWidget *button;
  SitWidget *content;
  SitCssProvider *provider;

  window = sit_window_new ();
  sit_window_set_application (SIT_WINDOW (window), app);

  sit_widget_add_css_class (window, "main");

  provider = sit_css_provider_new ();
  sit_css_provider_load_from_data (provider, css, -1);
  sit_style_context_add_provider_for_display (sit_widget_get_display (window),
                                              SIT_STYLE_PROVIDER (provider),
                                              SIT_STYLE_PROVIDER_PRIORITY_USER);


  change_header (NULL, window);

  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_window_set_child (SIT_WINDOW (window), box);

  content = sit_image_new_from_icon_name ("start-here-symbolic");
  sit_image_set_pixel_size (SIT_IMAGE (content), 512);
  sit_widget_set_vexpand (content, TRUE);

  sit_box_append (SIT_BOX (box), content);

  footer = sit_action_bar_new ();
  sit_action_bar_set_center_widget (SIT_ACTION_BAR (footer), sit_check_button_new_with_label ("Middle"));
  button = sit_toggle_button_new_with_label ("Custom");
  g_signal_connect (button, "clicked", G_CALLBACK (change_header), window);
  sit_action_bar_pack_start (SIT_ACTION_BAR (footer), button);
  button = sit_button_new_with_label ("Fullscreen");
  sit_action_bar_pack_end (SIT_ACTION_BAR (footer), button);
  g_signal_connect (button, "clicked", G_CALLBACK (toggle_fullscreen), window);
  sit_box_append (SIT_BOX (box), footer);
  sit_window_present (SIT_WINDOW (window));
}

struct {
  const char *name;
  void (*cb) (SitApplication *app);
} buttons[] =
{
    { "Regular window", create_regular },
    { "Headerbar as titlebar", create_headerbar_as_titlebar },
    { "Headerbar inside window", create_headerbar_inside_window },
    { "Headerbar overlaying content", create_headerbar_overlay },
    { "Hiding headerbar", create_hiding_headerbar },
    { "Fake headerbar", create_fake_headerbar },
    { "Split headerbar", create_split_headerbar },
    { "Stacked headerbar", create_stacked_headerbar },
    { "Headerbar with controls", create_controls },
    { "Technorama", create_technorama },
};
int n_buttons = sizeof (buttons) / sizeof (buttons[0]);

static void
app_activate_cb (SitApplication *app)
{
  SitWidget *window, *box;
  int i;

  window = sit_application_window_new (app);
  sit_window_set_title (SIT_WINDOW (window), "Headerbar test");

  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_widget_set_halign (box, SIT_ALIGN_CENTER);
  sit_widget_set_valign (box, SIT_ALIGN_CENTER);
  sit_widget_add_css_class (box, "linked");
  sit_window_set_child (SIT_WINDOW (window), box);

  for (i = 0; i < n_buttons; i++)
    {
      SitWidget *btn;

      btn = sit_button_new_with_label (buttons[i].name);
      g_signal_connect_object (btn,
                               "clicked",
                               G_CALLBACK (buttons[i].cb),
                               app,
                               G_CONNECT_SWAPPED);
      sit_box_append (SIT_BOX (box), btn);
    }

  sit_window_present (SIT_WINDOW (window));
}

int
main (int    argc,
      char **argv)
{
  SitApplication *app;

  app = sit_application_new ("org.sinty.sit.Test.headerbar2", 0);

  g_signal_connect (app,
                    "activate",
                    G_CALLBACK (app_activate_cb),
                    NULL);

  g_application_run (G_APPLICATION (app), argc, argv);

  return 0;
}
