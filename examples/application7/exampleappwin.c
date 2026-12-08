#include <sit/sit.h>

#include "exampleapp.h"
#include "exampleappwin.h"

struct _ExampleAppWindow
{
  SitApplicationWindow parent;

  GSettings *settings;
  SitWidget *stack;
  SitWidget *gears;
  SitWidget *search;
  SitWidget *searchbar;
};

G_DEFINE_TYPE (ExampleAppWindow, example_app_window, SIT_TYPE_APPLICATION_WINDOW)

static void
search_text_changed (SitEntry         *entry,
                     ExampleAppWindow *win)
{
  const char *text;
  SitWidget *tab;
  SitWidget *view;
  SitTextBuffer *buffer;
  SitTextIter start, match_start, match_end;

  text = sit_editable_get_text (SIT_EDITABLE (entry));

  if (text[0] == '\0')
    return;

  tab = sit_stack_get_visible_child (SIT_STACK (win->stack));
  view = sit_scrolled_window_get_child (SIT_SCROLLED_WINDOW (tab));
  buffer = sit_text_view_get_buffer (SIT_TEXT_VIEW (view));

  /* Very simple-minded search implementation */
  sit_text_buffer_get_start_iter (buffer, &start);
  if (sit_text_iter_forward_search (&start, text, SIT_TEXT_SEARCH_CASE_INSENSITIVE,
                                    &match_start, &match_end, NULL))
    {
      sit_text_buffer_select_range (buffer, &match_start, &match_end);
      sit_text_view_scroll_to_iter (SIT_TEXT_VIEW (view), &match_start,
                                    0.0, FALSE, 0.0, 0.0);
    }
}

static void
visible_child_changed (GObject          *stack,
                       GParamSpec       *pspec,
                       ExampleAppWindow *win)
{
  if (sit_widget_in_destruction (SIT_WIDGET (stack)))
    return;

  sit_search_bar_set_search_mode (SIT_SEARCH_BAR (win->searchbar), FALSE);
}

static void
example_app_window_init (ExampleAppWindow *win)
{
  SitBuilder *builder;
  GMenuModel *menu;

  sit_widget_init_template (SIT_WIDGET (win));

  builder = sit_builder_new_from_resource ("/org/sinty/sit/exampleapp/gears-menu.ui");
  menu = G_MENU_MODEL (sit_builder_get_object (builder, "menu"));
  sit_menu_button_set_menu_model (SIT_MENU_BUTTON (win->gears), menu);
  g_object_unref (builder);

  win->settings = g_settings_new ("org.sinty.sit.exampleapp");

  g_settings_bind (win->settings, "transition",
                   win->stack, "transition-type",
                   G_SETTINGS_BIND_DEFAULT);

  g_object_bind_property (win->search, "active",
                          win->searchbar, "search-mode-enabled",
                          G_BINDING_BIDIRECTIONAL);
}

static void
example_app_window_dispose (GObject *object)
{
  ExampleAppWindow *win;

  win = EXAMPLE_APP_WINDOW (object);

  g_clear_object (&win->settings);

  G_OBJECT_CLASS (example_app_window_parent_class)->dispose (object);
}

static void
example_app_window_class_init (ExampleAppWindowClass *class)
{
  G_OBJECT_CLASS (class)->dispose = example_app_window_dispose;

  sit_widget_class_set_template_from_resource (SIT_WIDGET_CLASS (class),
                                               "/org/sinty/sit/exampleapp/window.ui");

  sit_widget_class_bind_template_child (SIT_WIDGET_CLASS (class), ExampleAppWindow, stack);
  sit_widget_class_bind_template_child (SIT_WIDGET_CLASS (class), ExampleAppWindow, gears);
  sit_widget_class_bind_template_child (SIT_WIDGET_CLASS (class), ExampleAppWindow, search);
  sit_widget_class_bind_template_child (SIT_WIDGET_CLASS (class), ExampleAppWindow, searchbar);

  sit_widget_class_bind_template_callback (SIT_WIDGET_CLASS (class), search_text_changed);
  sit_widget_class_bind_template_callback (SIT_WIDGET_CLASS (class), visible_child_changed);
}

ExampleAppWindow *
example_app_window_new (ExampleApp *app)
{
  return g_object_new (EXAMPLE_APP_WINDOW_TYPE, "application", app, NULL);
}

void
example_app_window_open (ExampleAppWindow *win,
                         GFile            *file)
{
  char *basename;
  SitWidget *scrolled, *view;
  char *contents;
  gsize length;
  SitTextBuffer *buffer;
  SitTextTag *tag;
  SitTextIter start_iter, end_iter;

  basename = g_file_get_basename (file);

  scrolled = sit_scrolled_window_new ();
  sit_widget_set_hexpand (scrolled, TRUE);
  sit_widget_set_vexpand (scrolled, TRUE);
  view = sit_text_view_new ();
  sit_text_view_set_editable (SIT_TEXT_VIEW (view), FALSE);
  sit_text_view_set_cursor_visible (SIT_TEXT_VIEW (view), FALSE);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (scrolled), view);
  sit_stack_add_titled (SIT_STACK (win->stack), scrolled, basename, basename);

  buffer = sit_text_view_get_buffer (SIT_TEXT_VIEW (view));

  if (g_file_load_contents (file, NULL, &contents, &length, NULL, NULL))
    {
      sit_text_buffer_set_text (buffer, contents, length);
      g_free (contents);
    }

  tag = sit_text_buffer_create_tag (buffer, NULL, NULL);
  g_settings_bind (win->settings, "font",
                   tag, "font",
                   G_SETTINGS_BIND_DEFAULT);

  sit_text_buffer_get_start_iter (buffer, &start_iter);
  sit_text_buffer_get_end_iter (buffer, &end_iter);
  sit_text_buffer_apply_tag (buffer, tag, &start_iter, &end_iter);

  g_free (basename);

  sit_widget_set_sensitive (win->search, TRUE);
}
