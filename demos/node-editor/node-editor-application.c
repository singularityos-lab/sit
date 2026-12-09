/*
 * Copyright © 2019 Benjamin Otte
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#include "config.h"

#include <glib/gstdio.h>

#include "node-editor-application.h"

#include "node-editor-window.h"

#include "profile_conf.h"

static const char *css =
"textview.editor {"
"  color: rgb(192, 197, 206);"
"  caret-color: currentColor;"
"}"
"textview.editor > text {"
"  background-color: rgb(43, 48, 59);"
"}"
;

struct _NodeEditorApplication
{
  SitApplication parent;
};

struct _NodeEditorApplicationClass
{
  SitApplicationClass parent_class;
};

G_DEFINE_TYPE(NodeEditorApplication, node_editor_application, SIT_TYPE_APPLICATION);

static void
node_editor_application_init (NodeEditorApplication *app)
{
}

static void
activate_about (GSimpleAction *action,
                GVariant      *parameter,
                gpointer       user_data)
{
  SitApplication *app = user_data;
  char *version;
  GString *s;
  SitRenderer *sit_renderer;
  const char *renderer;
  char *os_name;
  char *os_version;
  SitWidget *dialog;
  GFile *logo_file;
  SitIconPaintable *logo;

  os_name = g_get_os_info (G_OS_INFO_KEY_NAME);
  os_version = g_get_os_info (G_OS_INFO_KEY_VERSION_ID);
  s = g_string_new ("");
  if (os_name && os_version)
    g_string_append_printf (s, "OS\t%s %s\n\n", os_name, os_version);

  g_string_append (s, "System libraries\n");
  g_string_append_printf (s, "\tGLib\t%d.%d.%d\n",
                          glib_major_version,
                          glib_minor_version,
                          glib_micro_version);
  g_string_append_printf (s, "\tPango\t%s\n",
                          pango_version_string ());
  g_string_append_printf (s, "\tSIT \t%d.%d.%d\n",
                          sit_get_major_version (),
                          sit_get_minor_version (),
                          sit_get_micro_version ());

  sit_renderer = sit_native_get_renderer (SIT_NATIVE (sit_application_get_active_window (app)));
  if (strcmp (G_OBJECT_TYPE_NAME (sit_renderer), "SitVulkanRenderer") == 0)
    renderer = "Vulkan";
  else if (strcmp (G_OBJECT_TYPE_NAME (sit_renderer), "SitGLRenderer") == 0)
    renderer = "OpenGL";
  else if (strcmp (G_OBJECT_TYPE_NAME (sit_renderer), "SitCairoRenderer") == 0)
    renderer = "Cairo";
  else
    renderer = "Unknown";

  g_string_append_printf (s, "\nRenderer\n\t%s", renderer);

  version = g_strdup_printf ("%s%s%s\nRunning against SIT %d.%d.%d",
                             PACKAGE_VERSION,
                             g_strcmp0 (PROFILE, "devel") == 0 ? "-" : "",
                             g_strcmp0 (PROFILE, "devel") == 0 ? VCS_TAG : "",
                             sit_get_major_version (),
                             sit_get_minor_version (),
                             sit_get_micro_version ());

  logo_file = g_file_new_for_uri ("resource:///org/sinty/sit/node-editor/icons/apps/org.sinty.sit.NodeEditor.svg");
  logo = sit_icon_paintable_new_for_file (logo_file, 64, 1);
  dialog = g_object_new (SIT_TYPE_ABOUT_DIALOG,
                         "transient-for", sit_application_get_active_window (app),
                         "program-name", g_strcmp0 (PROFILE, "devel") == 0
                                         ? "SIT Node Editor (Development)"
                                         : "SIT Node Editor",
                         "version", version,
                         "copyright", "© 2019—2024 The SIT Team",
                         "license-type", SIT_LICENSE_LGPL_2_1,
                         "website", "http://www.gtk.org",
                         "comments", "Program to test SIT rendering",
                         "authors", (const char *[]){ "Benjamin Otte", "Timm Bäder", NULL},
                         "logo", logo,
                         "title", "About SIT Node Editor",
                         "system-information", s->str,
                         NULL);
  g_object_unref (logo);
  g_object_unref (logo_file);

  sit_about_dialog_add_credit_section (SIT_ABOUT_DIALOG (dialog),
                                       "Artwork by", (const char *[]) { "Jakub Steiner", NULL });
  sit_about_dialog_add_credit_section (SIT_ABOUT_DIALOG (dialog),
                                       "Maintained by", (const char *[]) { "The SIT Team", NULL });


  sit_window_present (SIT_WINDOW (dialog));

  g_string_free (s, TRUE);
  g_free (version);
  g_free (os_name);
  g_free (os_version);
}

static void
activate_quit (GSimpleAction *action,
               GVariant      *parameter,
               gpointer       data)
{
  g_application_quit (G_APPLICATION (data));
}

static void
activate_inspector (GSimpleAction *action,
                    GVariant      *parameter,
                    gpointer       user_data)
{
  sit_window_set_interactive_debugging (TRUE);
}

static void
activate_help (GSimpleAction *action,
               GVariant      *parameter,
               gpointer       user_data)
{
  SitBuilder *builder;
  SitWidget *window;
  SitTextBuffer *buffer;
  GBytes *bytes;
  const char *text;
  gsize len;

  builder = sit_builder_new ();
  sit_builder_add_from_resource (builder, "/org/sinty/sit/node-editor/help-window.ui", NULL);
  window = SIT_WIDGET (sit_builder_get_object (builder, "window"));
  buffer = SIT_TEXT_BUFFER (sit_builder_get_object (builder, "buffer"));

  bytes = g_resources_lookup_data ("/org/sinty/sit/node-editor/node-format.md",
                                   G_RESOURCE_LOOKUP_FLAGS_NONE,
                                   NULL);
  text = g_bytes_get_data (bytes, &len);
  sit_text_buffer_set_text (buffer, text, len);
  g_bytes_unref (bytes);

  sit_window_present (SIT_WINDOW (window));
  g_object_unref (builder);
}

static GActionEntry app_entries[] =
{
  { "about", activate_about, NULL, NULL, NULL },
  { "quit", activate_quit, NULL, NULL, NULL },
  { "inspector", activate_inspector, NULL, NULL, NULL },
  { "help", activate_help, NULL, NULL, NULL },
};

static void
node_editor_application_startup (GApplication *app)
{
  const char *help_accels[2] = { "F1", NULL };
  const char *quit_accels[2] = { "<Ctrl>Q", NULL };
  const char *open_accels[2] = { "<Ctrl>O", NULL };
  SitCssProvider *provider;

  G_APPLICATION_CLASS (node_editor_application_parent_class)->startup (app);

  g_action_map_add_action_entries (G_ACTION_MAP (app),
                                   app_entries, G_N_ELEMENTS (app_entries),
                                   app);
  sit_application_set_accels_for_action (SIT_APPLICATION (app), "app.help", help_accels);
  sit_application_set_accels_for_action (SIT_APPLICATION (app), "app.quit", quit_accels);
  sit_application_set_accels_for_action (SIT_APPLICATION (app), "win.open", open_accels);


  provider = sit_css_provider_new ();
  sit_css_provider_load_from_string (provider, css);
  sit_style_context_add_provider_for_display (sit_display_get_default (),
                                              SIT_STYLE_PROVIDER (provider),
                                              SIT_STYLE_PROVIDER_PRIORITY_APPLICATION);
}

static NodeEditorWindow *
create_window (SitApplication *app)
{
  NodeEditorWindow *win;

  win = node_editor_window_new (NODE_EDITOR_APPLICATION (app));

  if (g_strcmp0 (PROFILE, "devel") == 0)
    sit_widget_add_css_class (SIT_WIDGET (win), "devel");

  return win;
}

static void
node_editor_application_activate (GApplication *app)
{
  GList *list;
  NodeEditorWindow *win;

  list = sit_application_get_windows (SIT_APPLICATION (app));
  if (list)
    win = list->data;
  else
    win = create_window (SIT_APPLICATION (app));

  sit_window_present (SIT_WINDOW (win));
}

static void
node_editor_application_open (GApplication  *app,
                              GFile        **files,
                              int            n_files,
                              const char    *hint)
{
  NodeEditorWindow *win;
  int i;

  for (i = 0; i < n_files; i++)
    {
      win = create_window (SIT_APPLICATION (app));
      node_editor_window_load (win, files[i]);
      sit_window_present (SIT_WINDOW (win));
    }
}

static void
node_editor_application_class_init (NodeEditorApplicationClass *class)
{
  GApplicationClass *application_class = G_APPLICATION_CLASS (class);

  application_class->startup = node_editor_application_startup;
  application_class->open = node_editor_application_open;
  application_class->activate = node_editor_application_activate;
}

static int
local_options (GApplication *app,
               GVariantDict *options,
               gpointer      data)
{
  gboolean reset = FALSE;

  g_variant_dict_lookup (options, "reset", "b", &reset);

  if (reset)
    {
      char *path;

      path = get_autosave_path ("-unsafe");
      g_remove (path);
      g_free (path);
      path = get_autosave_path (NULL);
      g_remove (path);
      g_free (path);
    }

  return -1;
}


NodeEditorApplication *
node_editor_application_new (void)
{
  NodeEditorApplication *app;
  char version[80];

  g_snprintf (version, sizeof (version), "%s%s%s\n",
              PACKAGE_VERSION,
              g_strcmp0 (PROFILE, "devel") == 0 ? "-" : "",
              g_strcmp0 (PROFILE, "devel") == 0 ? VCS_TAG : "");

  app = g_object_new (NODE_EDITOR_APPLICATION_TYPE,
                      "application-id", "org.sinty.sit.NodeEditor",
                      "flags", G_APPLICATION_HANDLES_OPEN | G_APPLICATION_NON_UNIQUE,
                      "version", version,
                      NULL);

  g_application_add_main_option (G_APPLICATION (app), "reset", 0, 0,G_OPTION_ARG_NONE, "Remove autosave content", NULL);

  g_signal_connect (app, "handle-local-options", G_CALLBACK (local_options), NULL);

  return app;
}
