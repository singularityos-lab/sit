/* Path/Path Explorer
 *
 * This demo lets you explore some of the features of SitPath.
 */

#include <glib/gi18n.h>
#include <sit/sit.h>

#include "range-editor.h"
#include "path_explorer.h"

static gboolean
text_to_path (GBinding     *binding,
              const GValue *from,
              GValue       *to,
              gpointer      user_data)
{
  const char *text;
  SitPath *path;

  text = g_value_get_string (from);
  path = sit_path_parse (text);
  g_value_take_boxed (to, path);

  return TRUE;
}

static gboolean
path_to_text (GBinding     *binding,
              const GValue *from,
              GValue       *to,
              gpointer      user_data)
{
  SitPath *path;
  char *text;

  path = g_value_get_boxed (from);
  text = sit_path_to_string (path);
  g_value_take_string (to, text);

  return TRUE;
}

SitWidget *
do_path_explorer_demo (SitWidget *do_widget)
{
  static SitWidget *window = NULL;
  static SitCssProvider *css_provider = NULL;

  if (!css_provider)
    {
      css_provider = sit_css_provider_new ();
      sit_css_provider_load_from_resource (css_provider, "/path_explorer_demo/path_explorer_demo.css");

      sit_style_context_add_provider_for_display (sit_display_get_default (),
                                                  SIT_STYLE_PROVIDER (css_provider),
                                                  SIT_STYLE_PROVIDER_PRIORITY_APPLICATION);
    }

  if (!window)
    {
      SitBuilder *builder;
      PathExplorer *demo;
      SitWidget *entry;
      GError *error = NULL;

      g_type_ensure (path_explorer_get_type ());
      g_type_ensure (range_editor_get_type ());

      builder = sit_builder_new ();

      sit_builder_add_from_resource (builder, "/path_explorer_demo/path_explorer_demo.ui", &error);
      if (error)
        g_error ("%s", error->message);

      window = SIT_WIDGET (sit_builder_get_object (builder, "window"));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      demo = PATH_EXPLORER (sit_builder_get_object (builder, "demo"));
      entry = SIT_WIDGET (sit_builder_get_object (builder, "entry"));
      g_object_bind_property_full (demo, "path",
                                   entry, "text",
                                   G_BINDING_BIDIRECTIONAL|G_BINDING_SYNC_CREATE,
                                   path_to_text,
                                   text_to_path,
                                   NULL, NULL);

      g_object_unref (builder);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
