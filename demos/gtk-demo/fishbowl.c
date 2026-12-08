/* Benchmark/Fishbowl
 *
 * This demo models the fishbowl demos seen on the web in a GTK way.
 * It's also a neat little tool to see how fast your computer (or
 * your GTK version) is.
 */

#include <sit/sit.h>

#include "gtkfishbowl.h"
#include "gtkgears.h"

#include "nodewidget.h"
#include "graphwidget.h"

const char *const css =
".blurred-button {"
"  box-shadow: 0px 0px 5px 10px rgba(0, 0, 0, 0.5);"
"}"
"";

char **icon_names = NULL;
gsize n_icon_names = 0;

static void
init_icon_names (SitIconTheme *theme)
{
  if (icon_names)
    return;

  icon_names = sit_icon_theme_get_icon_names (theme);
  n_icon_names = g_strv_length (icon_names);
}

/* Can't be static because it's also used in iconscroll.c */
SitWidget *
create_icon_by_id (gsize icon_index)
{
  SitWidget *image;

  image = sit_image_new ();

  init_icon_names (sit_icon_theme_get_for_display (sit_widget_get_display (image)));

  icon_index %= n_icon_names;

  sit_image_set_icon_size (SIT_IMAGE (image), SIT_ICON_SIZE_LARGE);
  sit_image_set_from_icon_name (SIT_IMAGE (image), icon_names[icon_index]);

  return image;
}

static SitWidget *
create_icon (void)
{
  gsize n;

  if (n_icon_names == 0)
    n = 0;
  else
    n = g_random_int_range (0, n_icon_names);

  return create_icon_by_id (n);
}

extern SitWidget *create_symbolic (void);
extern SitWidget *create_svg (void);

static SitWidget *
create_button (void)
{
  return sit_button_new_with_label ("Button");
}

static SitWidget *
create_blurred_button (void)
{
  SitWidget *w = sit_button_new ();

  sit_widget_add_css_class (w, "blurred-button");

  return w;
}

static SitWidget *
create_font_button (void)
{
  return sit_font_dialog_button_new (sit_font_dialog_new ());
}

static SitWidget *
create_level_bar (void)
{
  SitWidget *w = sit_level_bar_new_for_interval (0, 100);

  sit_level_bar_set_value (SIT_LEVEL_BAR (w), 50);

  /* Force them to be a bit larger */
  sit_widget_set_size_request (w, 200, -1);

  return w;
}

static SitWidget *
create_spinner (void)
{
  SitWidget *w = sit_spinner_new ();

  sit_spinner_start (SIT_SPINNER (w));

  return w;
}

static SitWidget *
create_spinbutton (void)
{
  SitWidget *w = sit_spin_button_new_with_range (0, 10, 1);

  return w;
}

static SitWidget *
create_label (void)
{
  SitWidget *w = sit_label_new ("Lorem ipsum dolor sit amet, consetetur sadipscing elitr, sed diam nonumy eirmod tempor invidunt ut labore et dolore magna aliquyam erat, sed diam voluptua.");

  sit_label_set_wrap (SIT_LABEL (w), TRUE);
  sit_label_set_max_width_chars (SIT_LABEL (w), 100);

  return w;
}

static SitWidget *
create_video (void)
{
  SitWidget *w = sit_video_new ();

  sit_widget_set_size_request (w, 64, 64);
  sit_video_set_loop (SIT_VIDEO (w), TRUE);
  sit_video_set_autoplay (SIT_VIDEO (w), TRUE);
  sit_video_set_resource (SIT_VIDEO (w), "/images/gtk-logo.webm");

  return w;
}

static SitWidget *
create_gears (void)
{
  SitWidget *w = sit_gears_new ();

  sit_widget_set_size_request (w, 100, 100);

  return w;
}

static SitWidget *
create_switch (void)
{
  SitWidget *w = sit_switch_new ();

  sit_switch_set_state (SIT_SWITCH (w), TRUE);

  return w;
}

static void
mapped (SitWidget *w)
{
  sit_menu_button_popup (SIT_MENU_BUTTON (w));
}

static SitWidget *
create_menu_button (void)
{
  SitWidget *w = sit_menu_button_new ();
  SitWidget *popover = sit_popover_new ();

  sit_popover_set_child (SIT_POPOVER (popover), sit_button_new_with_label ("Hey!"));
  sit_popover_set_autohide (SIT_POPOVER (popover), FALSE);
  sit_menu_button_set_popover (SIT_MENU_BUTTON (w), popover);
  g_signal_connect (w, "map", G_CALLBACK (mapped), NULL);

  return w;
}

static SitWidget *
create_tiger (void)
{
  return node_widget_new ("/fishbowl/tiger.node");
}

static SitWidget *
create_graph (void)
{
  return graph_widget_new ();
}

static const struct {
  const char *name;
  SitWidget * (* create_func) (void);
  gboolean    (* check) (SitFishbowl *fb);
} widget_types[] = {
  { "Icon",       create_icon,           NULL },
  { "Button",     create_button,         NULL },
  { "Blurbutton", create_blurred_button, NULL },
  { "Fontbutton", create_font_button,    NULL },
  { "Levelbar",   create_level_bar,      NULL },
  { "Label",      create_label,          NULL },
  { "Spinner",    create_spinner,        NULL },
  { "Spinbutton", create_spinbutton,     NULL },
  { "Video",      create_video,          NULL },
  { "Gears",      create_gears,          NULL },
  { "Switch",     create_switch,         NULL },
  { "Menubutton", create_menu_button,    NULL },
  { "Tiger",      create_tiger,          NULL },
  { "Graph",      create_graph,          NULL },
  { "Symbolic",   create_symbolic,       NULL },
  { "SVG",        create_svg,            NULL },
};

static int selected_widget_type = -1;
static const int N_WIDGET_TYPES = G_N_ELEMENTS (widget_types);

static gboolean
set_widget_type (SitFishbowl *fishbowl,
                 int          widget_type_index)
{
  SitWidget *window;

  if (widget_type_index == selected_widget_type)
    return TRUE;

  if (widget_types[widget_type_index].check != NULL &&
      !widget_types[widget_type_index].check (fishbowl))
    return FALSE;

  selected_widget_type = widget_type_index;

  sit_fishbowl_set_creation_func (fishbowl,
                                  widget_types[selected_widget_type].create_func);

  window = SIT_WIDGET (sit_widget_get_root (SIT_WIDGET (fishbowl)));
  sit_window_set_title (SIT_WINDOW (window),
                        widget_types[selected_widget_type].name);

  return TRUE;
}

G_MODULE_EXPORT void
fishbowl_next_button_clicked_cb (SitButton *source,
                                 gpointer   user_data)
{
  SitFishbowl *fishbowl = user_data;
  int new_index = selected_widget_type;

  do
    {
      if (new_index + 1 >= N_WIDGET_TYPES)
        new_index = 0;
      else
        new_index = new_index + 1;

    }
  while (!set_widget_type (fishbowl, new_index));
}

G_MODULE_EXPORT void
fishbowl_prev_button_clicked_cb (SitButton *source,
                                 gpointer   user_data)
{
  SitFishbowl *fishbowl = user_data;
  int new_index = selected_widget_type;

  do
    {
      if (new_index - 1 < 0)
        new_index = N_WIDGET_TYPES - 1;
      else
        new_index = new_index - 1;

    }

  while (!set_widget_type (fishbowl, new_index));
}

G_MODULE_EXPORT void
fishbowl_changes_toggled_cb (SitToggleButton *button,
                             gpointer         user_data)
{
  GFile *file;
  GdkPaintable *paintable;
  SitWidget *image;

  if (sit_toggle_button_get_active (button))
    file = g_file_new_for_uri ("resource:///org/gtk/libgtk/icons/changes-prevent-symbolic.svg");
  else
    file = g_file_new_for_uri ("resource:///org/gtk/libgtk/icons/changes-allow-symbolic.svg");

  paintable = GDK_PAINTABLE (sit_icon_paintable_new_for_file (file, 16, 1));
  image = sit_button_get_child (SIT_BUTTON (button));
  sit_image_set_from_paintable (SIT_IMAGE (image), paintable);
  g_object_unref (paintable);
  g_object_unref (file);
}

G_MODULE_EXPORT char *
format_header_cb (GObject *object,
                  guint    count,
                  double   fps)
{
  return g_strdup_printf ("%u Icons, %.2f fps", count, fps);
}

SitWidget *
do_fishbowl (SitWidget *do_widget)
{
  static SitWidget *window = NULL;
  static SitCssProvider *provider = NULL;

  if (provider == NULL)
    {
      provider = sit_css_provider_new ();
      sit_css_provider_load_from_string (provider, css);
      sit_style_context_add_provider_for_display (gdk_display_get_default (),
                                                  SIT_STYLE_PROVIDER (provider),
                                                  SIT_STYLE_PROVIDER_PRIORITY_APPLICATION);
    }

  if (!window)
    {
      SitBuilder *builder;
      SitBuilderScope *scope;
      SitWidget *bowl;

      g_type_ensure (SIT_TYPE_FISHBOWL);

      scope = sit_builder_cscope_new ();
      sit_builder_cscope_add_callback (SIT_BUILDER_CSCOPE (scope), fishbowl_prev_button_clicked_cb);
      sit_builder_cscope_add_callback (SIT_BUILDER_CSCOPE (scope), fishbowl_next_button_clicked_cb);
      sit_builder_cscope_add_callback (SIT_BUILDER_CSCOPE (scope), fishbowl_changes_toggled_cb);
      sit_builder_cscope_add_callback (SIT_BUILDER_CSCOPE (scope), format_header_cb);

      builder = sit_builder_new ();
      sit_builder_set_scope (builder, scope);
      sit_builder_add_from_resource (builder, "/fishbowl/fishbowl.ui", NULL);
      window = SIT_WIDGET (sit_builder_get_object (builder, "window"));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      bowl = SIT_WIDGET (sit_builder_get_object (builder, "bowl"));
      selected_widget_type = -1;
      set_widget_type (SIT_FISHBOWL (bowl), 0);
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));

      sit_widget_realize (window);
      g_object_unref (builder);
      g_object_unref (scope);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
