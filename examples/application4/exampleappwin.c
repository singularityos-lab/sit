#include <sit/sit.h>

#include "exampleapp.h"
#include "exampleappwin.h"

struct _ExampleAppWindow
{
  SitApplicationWindow parent;

  SitWidget *stack;
  SitWidget *gears;
};

G_DEFINE_TYPE (ExampleAppWindow, example_app_window, SIT_TYPE_APPLICATION_WINDOW)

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
}

static void
example_app_window_class_init (ExampleAppWindowClass *class)
{
  sit_widget_class_set_template_from_resource (SIT_WIDGET_CLASS (class),
                                               "/org/sinty/sit/exampleapp/window.ui");
  sit_widget_class_bind_template_child (SIT_WIDGET_CLASS (class), ExampleAppWindow, stack);
  sit_widget_class_bind_template_child (SIT_WIDGET_CLASS (class), ExampleAppWindow, gears);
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

  basename = g_file_get_basename (file);

  scrolled = sit_scrolled_window_new ();
  sit_widget_set_hexpand (scrolled, TRUE);
  sit_widget_set_vexpand (scrolled, TRUE);
  view = sit_text_view_new ();
  sit_text_view_set_editable (SIT_TEXT_VIEW (view), FALSE);
  sit_text_view_set_cursor_visible (SIT_TEXT_VIEW (view), FALSE);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (scrolled), view);
  sit_stack_add_titled (SIT_STACK (win->stack), scrolled, basename, basename);

  if (g_file_load_contents (file, NULL, &contents, &length, NULL, NULL))
    {
      SitTextBuffer *buffer;

      buffer = sit_text_view_get_buffer (SIT_TEXT_VIEW (view));
      sit_text_buffer_set_text (buffer, contents, length);
      g_free (contents);
    }

  g_free (basename);
}
