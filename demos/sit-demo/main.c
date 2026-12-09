/* SIT Demo
 *
 * SIT Demo is a collection of useful examples to demonstrate
 * SIT widgets and features. It is a useful example in itself.
 *
 * You can select examples in the sidebar or search for them by
 * typing a search term. Double-clicking or hitting the “Run” button
 * will run the demo. The source code and other resources used in the
 * demo are shown in this area.
 *
 * You can also use the SIT Inspector, available from the menu on the
 * top right, to poke at the running demos, and see how they are put
 * together.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include <sit/sit.h>
#include <gmodule.h>
#include <glib/gstdio.h>
#include <glib/gi18n.h>

#include "demos.h"
#include "fontify.h"

#include "profile_conf.h"

static SitWidget *info_view;
static SitWidget *source_view;

static char *current_file = NULL;

static SitWidget *notebook;
static SitSingleSelection *selection;
static SitWidget *toplevel;
static SitWidget *search_bar;
static SitWidget *search_entry;
static char **search_needle;

typedef struct _SitDemo SitDemo;
struct _SitDemo
{
  GObject parent_instance;

  const char *name;
  const char *title;
  const char **keywords;
  const char *filename;
  GDoDemoFunc func;
  GListModel *children_model;
};

enum {
  PROP_0,
  PROP_FILENAME,
  PROP_NAME,
  PROP_TITLE,
  PROP_KEYWORDS,

  N_PROPS
};

# define SIT_TYPE_DEMO (sit_demo_get_type ())
G_DECLARE_FINAL_TYPE (SitDemo, sit_demo, SIT, DEMO, GObject);

G_DEFINE_TYPE (SitDemo, sit_demo, G_TYPE_OBJECT);
static GParamSpec *properties[N_PROPS] = { NULL, };

static void
sit_demo_get_property (GObject    *object,
                       guint       property_id,
                       GValue     *value,
                       GParamSpec *pspec)
{
  SitDemo *self = SIT_DEMO (object);

  switch (property_id)
    {
    case PROP_FILENAME:
      g_value_set_string (value, self->filename);
      break;

    case PROP_NAME:
      g_value_set_string (value, self->name);
      break;

    case PROP_TITLE:
      g_value_set_string (value, self->title);
      break;

    case PROP_KEYWORDS:
      g_value_set_boxed (value, self->keywords);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void sit_demo_class_init (SitDemoClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  gobject_class->get_property = sit_demo_get_property;

  properties[PROP_FILENAME] =
    g_param_spec_string ("filename",
                         "filename",
                         "filename",
                         NULL,
                         G_PARAM_READABLE);
  properties[PROP_NAME] =
    g_param_spec_string ("name",
                         "name",
                         "name",
                         NULL,
                         G_PARAM_READABLE);
  properties[PROP_TITLE] =
    g_param_spec_string ("title",
                         "title",
                         "title",
                         NULL,
                         G_PARAM_READABLE);
  properties[PROP_KEYWORDS] =
    g_param_spec_string ("keywords",
                         "keywords",
                         "keywords",
                         NULL,
                         G_PARAM_READABLE);

  g_object_class_install_properties (gobject_class, N_PROPS, properties);
}

static void sit_demo_init (SitDemo *self)
{
}

typedef struct _CallbackData CallbackData;
struct _CallbackData
{
  SitTreeModel *model;
  SitTreePath *path;
};

static gboolean
sit_demo_run (SitDemo   *self,
              SitWidget *window)
{
  SitWidget *result;

  if (!self->func)
    return FALSE;

  result = self->func (window);
  if (result == NULL)
    return FALSE;

  return TRUE;
}

static void
activate_about (GSimpleAction *action,
                GVariant      *parameter,
                gpointer       user_data)
{
  SitApplication *app = user_data;
  char *version;
  char *os_name;
  char *os_version;
  GString *s;
  GFile *logo_file;
  SitIconPaintable *logo;

  s = g_string_new ("");

  os_name = g_get_os_info (G_OS_INFO_KEY_NAME);
  os_version = g_get_os_info (G_OS_INFO_KEY_VERSION_ID);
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
  g_string_append_printf (s, "\nA link can appear here: <http://www.gtk.org>");

  version = g_strdup_printf ("%s%s%s\nRunning against SIT %d.%d.%d",
                             PACKAGE_VERSION,
                             g_strcmp0 (PROFILE, "devel") == 0 ? "-" : "",
                             g_strcmp0 (PROFILE, "devel") == 0 ? VCS_TAG : "",
                             sit_get_major_version (),
                             sit_get_minor_version (),
                             sit_get_micro_version ());

  logo_file = g_file_new_for_uri ("resource:///org/sinty/sit/Demo4/icons/scalable/apps/org.sinty.sit.Demo4.svg");
  logo = sit_icon_paintable_new_for_file (logo_file, 64, 1);
  sit_show_about_dialog (SIT_WINDOW (sit_application_get_active_window (app)),
                         "program-name", g_strcmp0 (PROFILE, "devel") == 0
                                         ? "SIT Demo (Development)"
                                         : "SIT Demo",
                         "version", version,
                         "copyright", "© 1997—2024 The SIT Team",
                         "license-type", SIT_LICENSE_LGPL_2_1,
                         "website", "http://www.gtk.org",
                         "comments", "Program to demonstrate SIT widgets",
                         "authors", (const char *[]) { "The SIT Team", NULL },
                         "logo", logo,
                         "title", "About SIT Demo",
                         "system-information", s->str,
                         NULL);
  g_object_unref (logo);
  g_object_unref (logo_file);

  g_string_free (s, TRUE);
  g_free (version);
  g_free (os_name);
  g_free (os_version);
}

static void
activate_quit (GSimpleAction *action,
               GVariant      *parameter,
               gpointer       user_data)
{
  SitApplication *app = user_data;
  SitWidget *win;
  GList *list, *next;

  list = sit_application_get_windows (app);
  while (list)
    {
      win = list->data;
      next = list->next;

      sit_window_destroy (SIT_WINDOW (win));

      list = next;
    }
}

static void
activate_inspector (GSimpleAction *action,
                    GVariant      *parameter,
                    gpointer       user_data)
{
  sit_window_set_interactive_debugging (TRUE);
}

static void
activate_run (GSimpleAction *action,
              GVariant      *parameter,
              gpointer       window)
{
  SitTreeListRow *row = sit_single_selection_get_selected_item (selection);
  SitDemo *demo = sit_tree_list_row_get_item (row);

  sit_demo_run (demo, window);
}

static SitWidget *
display_image (const char *format,
               const char *resource,
               SitWidget  *label)
{
  SitWidget *sw, *image;

  image = sit_picture_new_for_resource (resource);
  sit_widget_set_halign (image, SIT_ALIGN_CENTER);
  sit_widget_set_valign (image, SIT_ALIGN_CENTER);
  sw = sit_scrolled_window_new ();
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), image);

  sit_accessible_update_relation (SIT_ACCESSIBLE (image),
                                  SIT_ACCESSIBLE_RELATION_LABELLED_BY, label, NULL,
                                  -1);

  return sw;
}

static SitWidget *
display_images (const char *format,
                const char *resource_dir,
                SitWidget  *label)
{
  char **resources;
  SitWidget *grid;
  SitWidget *sw;
  SitWidget *widget;
  guint i;

  resources = g_resources_enumerate_children (resource_dir, 0, NULL);
  if (resources == NULL)
    return NULL;

  sw = sit_scrolled_window_new ();
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (sw),
                                  SIT_POLICY_NEVER,
                                  SIT_POLICY_AUTOMATIC);
  grid = sit_flow_box_new ();
  sit_flow_box_set_selection_mode (SIT_FLOW_BOX (grid), SIT_SELECTION_NONE);
  sit_widget_set_valign (grid, SIT_ALIGN_START);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), grid);

  for (i = 0; resources[i]; i++)
    {
      char *resource_name;
      SitWidget *box;
      SitWidget *image_label;

      resource_name = g_strconcat (resource_dir, "/", resources[i], NULL);

      image_label = sit_label_new (resources[i]);
      widget = display_image (NULL, resource_name, image_label);
      box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_box_append (SIT_BOX (box), widget);
      sit_box_append (SIT_BOX (box), image_label);
      sit_flow_box_insert (SIT_FLOW_BOX (grid), box, -1);

      g_free (resource_name);
    }

  g_strfreev (resources);

  sit_label_set_label (SIT_LABEL (label), "Images");

  sit_accessible_update_relation (SIT_ACCESSIBLE (grid),
                                  SIT_ACCESSIBLE_RELATION_LABELLED_BY, label, NULL,
                                  -1);

  return sw;
}

static SitWidget *
display_text (const char *format,
              const char *resource,
              SitWidget  *label)
{
  SitTextBuffer *buffer;
  SitWidget *textview, *sw;
  GBytes *bytes;
  const char *text;
  gsize len;

  bytes = g_resources_lookup_data (resource, 0, NULL);
  g_assert (bytes);
  text = g_bytes_get_data (bytes, &len);
  g_assert (g_utf8_validate (text, len, NULL));

  textview = sit_text_view_new ();
  sit_text_view_set_left_margin (SIT_TEXT_VIEW (textview), 20);
  sit_text_view_set_right_margin (SIT_TEXT_VIEW (textview), 20);
  sit_text_view_set_top_margin (SIT_TEXT_VIEW (textview), 20);
  sit_text_view_set_bottom_margin (SIT_TEXT_VIEW (textview), 20);
  sit_text_view_set_editable (SIT_TEXT_VIEW (textview), FALSE);
  sit_text_view_set_cursor_visible (SIT_TEXT_VIEW (textview), FALSE);
  /* Make it a bit nicer for text. */
  sit_text_view_set_wrap_mode (SIT_TEXT_VIEW (textview), SIT_WRAP_WORD);
  sit_text_view_set_pixels_above_lines (SIT_TEXT_VIEW (textview), 2);
  sit_text_view_set_pixels_below_lines (SIT_TEXT_VIEW (textview), 2);
  sit_text_view_set_monospace (SIT_TEXT_VIEW (textview), TRUE);

  buffer = sit_text_buffer_new (NULL);
  sit_text_buffer_set_text (buffer, text, len);
  g_bytes_unref (bytes);

  if (format)
    fontify (format, buffer);

  sit_text_view_set_buffer (SIT_TEXT_VIEW (textview), buffer);

  sit_accessible_update_relation (SIT_ACCESSIBLE (textview),
                                  SIT_ACCESSIBLE_RELATION_LABELLED_BY, label, NULL,
                                  -1);

  sw = sit_scrolled_window_new ();
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (sw),
                                  SIT_POLICY_AUTOMATIC,
                                  SIT_POLICY_AUTOMATIC);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), textview);

  return sw;
}

static SitWidget *
display_video (const char *format,
               const char *resource,
               SitWidget  *label)
{
  SitWidget *video;

  video = sit_video_new_for_resource (resource);
  sit_video_set_loop (SIT_VIDEO (video), TRUE);

  sit_accessible_update_relation (SIT_ACCESSIBLE (video),
                                  SIT_ACCESSIBLE_RELATION_LABELLED_BY, label, NULL,
                                  -1);

  return video;
}

static SitWidget *
display_nothing (const char *resource)
{
  SitWidget *widget;
  char *str;

  str = g_strdup_printf ("The contents of the resource at '%s' cannot be displayed", resource);
  widget = sit_label_new (str);
  sit_label_set_wrap (SIT_LABEL (widget), TRUE);

  g_free (str);

  return widget;
}

static struct {
  const char *extension;
  const char *format;
  SitWidget * (* display_func) (const char *format,
                                const char *resource,
                                SitWidget  *label);
} display_funcs[] = {
  { ".gif", NULL, display_image },
  { ".jpg", NULL, display_image },
  { ".png", NULL, display_image },
  { ".svg", NULL, display_image },
  { ".c", "c", display_text },
  { ".css", "css", display_text },
  { ".glsl", NULL, display_text },
  { ".h", "c", display_text },
  { ".txt", NULL, display_text },
  { ".ui", "xml", display_text },
  { ".webm", NULL, display_video },
  { "images/", NULL, display_images }
};

static void
add_data_tab (const char *demoname)
{
  char *resource_dir, *resource_name;
  char **resources;
  SitWidget *widget, *label;
  guint i, j;

  resource_dir = g_strconcat ("/", demoname, NULL);
  resources = g_resources_enumerate_children (resource_dir, 0, NULL);
  if (resources == NULL)
    {
      g_free (resource_dir);
      return;
    }

  for (i = 0; resources[i]; i++)
    {
      resource_name = g_strconcat (resource_dir, "/", resources[i], NULL);

      for (j = 0; j < G_N_ELEMENTS (display_funcs); j++)
        {
          if (g_str_has_suffix (resource_name, display_funcs[j].extension))
            break;
        }

      label = sit_label_new (resources[i]);

      if (j < G_N_ELEMENTS (display_funcs))
        widget = display_funcs[j].display_func (display_funcs[j].format,
                                                resource_name,
                                                label);
      else
        widget = display_nothing (resource_name);

      sit_notebook_append_page (SIT_NOTEBOOK (notebook), widget, label);
      g_object_set (sit_notebook_get_page (SIT_NOTEBOOK (notebook), widget),
                    "tab-expand", FALSE,
                    NULL);

      g_free (resource_name);
    }

  g_strfreev (resources);
  g_free (resource_dir);
}

static void
remove_data_tabs (void)
{
  int i;

  for (i = sit_notebook_get_n_pages (SIT_NOTEBOOK (notebook)) - 1; i > 1; i--)
    sit_notebook_remove_page (SIT_NOTEBOOK (notebook), i);
}

void
load_file (const char *demoname,
           const char *filename)
{
  SitTextBuffer *info_buffer, *source_buffer;
  SitTextIter start, end;
  char *resource_filename;
  GError *err = NULL;
  int state = 0;
  gboolean in_para = 0;
  char **lines;
  GBytes *bytes;
  int i;

  if (!g_strcmp0 (current_file, filename))
    return;

  remove_data_tabs ();

  add_data_tab (demoname);

  g_free (current_file);
  current_file = g_strdup (filename);

  info_buffer = sit_text_buffer_new (NULL);
  sit_text_buffer_create_tag (info_buffer, "title",
                              "size", 18 * 1024,
                              "pixels-below-lines", 10,
                              NULL);

  source_buffer = sit_text_buffer_new (NULL);

  sit_text_buffer_begin_irreversible_action (info_buffer);
  sit_text_buffer_begin_irreversible_action (source_buffer);

  resource_filename = g_strconcat ("/sources/", filename, NULL);
  bytes = g_resources_lookup_data (resource_filename, 0, &err);
  g_free (resource_filename);

  if (bytes == NULL)
    {
      g_warning ("Cannot open source for %s: %s", filename, err->message);
      g_error_free (err);
      return;
    }

  lines = g_strsplit (g_bytes_get_data (bytes, NULL), "\n", -1);
  g_bytes_unref (bytes);

  sit_text_buffer_get_iter_at_offset (info_buffer, &start, 0);
  for (i = 0; lines[i] != NULL; i++)
    {
      char *p;
      char *q;
      char *r;

      /* Make sure \r is stripped at the end for the poor windows people */
      lines[i] = g_strchomp (lines[i]);

      p = lines[i];
      switch (state)
        {
        case 0:
          /* Reading title */
          while (*p == '/' || *p == '*' || g_ascii_isspace (*p))
            p++;
          r = p;
          while (*r != '\0')
            {
              while (*r != '/' && *r != ':' && *r != '\0')
                r++;
              if (*r == '/')
                {
                  r++;
                  p = r;
                }
              if (r[0] == ':' && r[1] == ':')
                *r = '\0';
            }
          q = p + strlen (p);
          while (q > p && g_ascii_isspace (*(q - 1)))
            q--;


          if (q > p)
            {
              int len_chars = g_utf8_pointer_to_offset (p, q);

              end = start;

              g_assert (strlen (p) >= q - p);
              sit_text_buffer_insert (info_buffer, &end, p, q - p);
              start = end;

              sit_text_iter_backward_chars (&start, len_chars);
              sit_text_buffer_apply_tag_by_name (info_buffer, "title", &start, &end);

              start = end;

              while (*p && *p != '\n') p++;

              state++;
            }
          break;

        case 1:
          /* Reading body of info section */
          while (g_ascii_isspace (*p))
            p++;
          if (*p == '*' && *(p + 1) == '/')
            {
              sit_text_buffer_get_iter_at_offset (source_buffer, &start, 0);
              state++;
            }
          else
            {
              int len;

              while (*p == '*' || g_ascii_isspace (*p))
                p++;

              len = strlen (p);
              while (g_ascii_isspace (*(p + len - 1)))
                len--;

              if (*p == '#')
                break;

              if (len > 0)
                {
                  if (in_para)
                    sit_text_buffer_insert (info_buffer, &start, " ", 1);

                  g_assert (strlen (p) >= len);
                  sit_text_buffer_insert (info_buffer, &start, p, len);
                  in_para = 1;
                }
              else
                {
                  sit_text_buffer_insert (info_buffer, &start, "\n", 1);
                  in_para = 0;
                }
            }
          break;

        case 2:
          /* Skipping blank lines */
          while (g_ascii_isspace (*p))
            p++;

          if (!*p)
            break;

          p = lines[i];
          state++;
          G_GNUC_FALLTHROUGH;

        case 3:
          /* Reading program body */
          sit_text_buffer_insert (source_buffer, &start, p, -1);
          if (lines[i+1] != NULL)
            sit_text_buffer_insert (source_buffer, &start, "\n", 1);
          break;

        default:
          g_assert_not_reached ();
        }
    }

  g_strfreev (lines);

  fontify ("c", source_buffer);

  sit_text_buffer_end_irreversible_action (source_buffer);
  sit_text_view_set_buffer (SIT_TEXT_VIEW (source_view), source_buffer);
  g_object_unref (source_buffer);

  sit_text_buffer_end_irreversible_action (info_buffer);
  sit_text_view_set_buffer (SIT_TEXT_VIEW (info_view), info_buffer);
  g_object_unref (info_buffer);
}

static void
activate_cb (SitWidget *widget,
             guint      position,
             gpointer   window)
{
  GListModel *model = G_LIST_MODEL (sit_list_view_get_model (SIT_LIST_VIEW (widget)));
  SitTreeListRow *row = g_list_model_get_item (model, position);
  SitDemo *demo = sit_tree_list_row_get_item (row);

  sit_demo_run (demo, window);

  g_object_unref (row);
}

static void
selection_cb (SitSingleSelection *sel,
              GParamSpec         *pspec,
              gpointer            user_data)
{
  SitTreeListRow *row = sit_single_selection_get_selected_item (sel);
  SitDemo *demo;
  GAction *action;

  sit_widget_set_sensitive (SIT_WIDGET (notebook), !!row);

  if (!row)
    {
      sit_window_set_title (SIT_WINDOW (toplevel), "No match");

      return;
    }

  demo = sit_tree_list_row_get_item (row);

  if (demo->filename)
    load_file (demo->name, demo->filename);

  action = g_action_map_lookup_action (G_ACTION_MAP (toplevel), "run");
  g_simple_action_set_enabled (G_SIMPLE_ACTION (action), demo->func != NULL);

  sit_window_set_title (SIT_WINDOW (toplevel), demo->title);
}

static gboolean
filter_demo (SitDemo *demo)
{
  int i;

  /* Show only if the name matches every needle */
  for (i = 0; search_needle[i]; i++)
    {
      if (!demo->title)
        return FALSE;

      if (g_str_match_string (search_needle[i], demo->title, TRUE))
        continue;

      if (demo->keywords)
        {
          int j;
          gboolean found = FALSE;

          for (j = 0; !found && demo->keywords[j]; j++)
            {
              if (strstr (demo->keywords[j], search_needle[i]))
                found = TRUE;
            }

          if (found)
            continue;
        }

      return FALSE;
    }

  return TRUE;
}

static gboolean
demo_filter_by_name (gpointer item,
                     gpointer user_data)
{
  SitTreeListRow *row = item;
  GListModel *children;
  SitDemo *demo;
  guint i, n;
  SitTreeListRow *parent;

  /* Show all items if search is empty */
  if (!search_needle || !search_needle[0] || !*search_needle[0])
    return TRUE;

  g_assert (SIT_IS_TREE_LIST_ROW (row));
  g_assert (SIT_IS_FILTER_LIST_MODEL (user_data));

  /* Show a row if itself of any parent matches */
  for (parent = row; parent; parent = sit_tree_list_row_get_parent (parent))
    {
      demo = sit_tree_list_row_get_item (parent);
      g_assert (SIT_IS_DEMO (demo));

      if (filter_demo (demo))
        return TRUE;
    }

  /* Show a row if any child matches */
  children = sit_tree_list_row_get_children (row);
  if (children)
    {
      n = g_list_model_get_n_items (children);
      for (i = 0; i < n; i++)
        {
          demo = g_list_model_get_item (children, i);
          g_assert (SIT_IS_DEMO (demo));

          if (filter_demo (demo))
            {
              g_object_unref (demo);
              return TRUE;
            }
          g_object_unref (demo);
        }
    }

  return FALSE;
}

static void
demo_search_changed_cb (SitSearchEntry *entry,
                        SitFilter      *filter)
{
  const char *text;

  g_assert (SIT_IS_SEARCH_ENTRY (entry));
  g_assert (SIT_IS_FILTER (filter));

  text = sit_editable_get_text (SIT_EDITABLE (entry));

  g_clear_pointer (&search_needle, g_strfreev);

  if (text && *text)
    search_needle = g_str_tokenize_and_fold (text, NULL, NULL);

  sit_filter_changed (filter, SIT_FILTER_CHANGE_DIFFERENT);
}

static gboolean
demo_can_run (SitWidget  *window,
              const char *name)
{
  return TRUE;
}

static GListModel *
create_demo_model (SitWidget *window)
{
  GListStore *store = g_list_store_new (SIT_TYPE_DEMO);
  DemoData *demo = sit_demos;
  SitDemo *d;

  sit_widget_realize (window);

  d = SIT_DEMO (g_object_new (SIT_TYPE_DEMO, NULL));
  d->name = "main";
  d->title = "SIT Demo";
  d->keywords = NULL;
  d->filename = "main.c";
  d->func = NULL;

  g_list_store_append (store, d);

  while (demo->title)
    {
       DemoData *children = demo->children;

      if (demo_can_run (window, demo->name))
        {
          d = SIT_DEMO (g_object_new (SIT_TYPE_DEMO, NULL));

          d->name = demo->name;
          d->title = demo->title;
          d->keywords = demo->keywords;
          d->filename = demo->filename;
          d->func = demo->func;

          g_list_store_append (store, d);
        }

      if (children)
        {
          d->children_model = G_LIST_MODEL (g_list_store_new (SIT_TYPE_DEMO));

          while (children->title)
            {
              if (demo_can_run (window, children->name))
                {
                  SitDemo *child = SIT_DEMO (g_object_new (SIT_TYPE_DEMO, NULL));

                  child->name = children->name;
                  child->title = children->title;
                  child->keywords = children->keywords;
                  child->filename = children->filename;
                  child->func = children->func;

                  g_list_store_append (G_LIST_STORE (d->children_model), child);
                }

              children++;
            }
        }

      demo++;
    }

  return G_LIST_MODEL (store);
}

static GListModel *
get_child_model (gpointer item,
                 gpointer user_data)
{
  SitDemo *demo = item;

  if (demo->children_model)
    return g_object_ref (G_LIST_MODEL (demo->children_model));

  return NULL;
}

static void
clear_search (SitSearchBar *bar)
{
  if (!sit_search_bar_get_search_mode (bar))
    {
      SitWidget *entry = sit_search_bar_get_child (SIT_SEARCH_BAR (bar));
      sit_editable_set_text (SIT_EDITABLE (entry), "");
    }
}

static void
search_results_update (GObject    *filter_model,
                       GParamSpec *pspec,
                       SitEntry   *entry)
{
  gsize n_items = g_list_model_get_n_items (G_LIST_MODEL (filter_model));

  if (strlen (sit_editable_get_text (SIT_EDITABLE (entry))) > 0)
    {
      char *text;

      if (n_items > 0)
        text = g_strdup_printf (ngettext ("%ld search result", "%ld search results", (long) n_items), (long) n_items);
      else
        text = g_strdup (_("No search results"));

      sit_accessible_update_property (SIT_ACCESSIBLE (entry),
                                      SIT_ACCESSIBLE_PROPERTY_DESCRIPTION, text,
                                      -1);

      g_free (text);
    }
  else
    {
      sit_accessible_reset_property (SIT_ACCESSIBLE (entry), SIT_ACCESSIBLE_PROPERTY_DESCRIPTION);
    }
}

static SitWindow *
create_window (SitApplication *app)
{
  SitBuilder *builder;
  GListModel *listmodel;
  SitTreeListModel *treemodel;
  SitWidget *window, *listview;
  SitFilterListModel *filter_model;
  SitFilter *filter;
  GSimpleAction *action;

  builder = sit_builder_new_from_resource ("/ui/main.ui");

  window = (SitWidget *) sit_builder_get_object (builder, "window");

  sit_application_add_window (app, SIT_WINDOW (window));

  if (g_strcmp0 (PROFILE, "devel") == 0)
    sit_widget_add_css_class (window, "devel");

  action = g_simple_action_new ("run", NULL);
  g_signal_connect (action, "activate", G_CALLBACK (activate_run), window);
  g_action_map_add_action (G_ACTION_MAP (window), G_ACTION (action));

  g_clear_pointer (&current_file, g_free);
  notebook = SIT_WIDGET (sit_builder_get_object (builder, "notebook"));

  info_view = SIT_WIDGET (sit_builder_get_object (builder, "info-textview"));
  source_view = SIT_WIDGET (sit_builder_get_object (builder, "source-textview"));
  toplevel = SIT_WIDGET (window);
  listview = SIT_WIDGET (sit_builder_get_object (builder, "listview"));
  g_signal_connect (listview, "activate", G_CALLBACK (activate_cb), window);
  search_bar = SIT_WIDGET (sit_builder_get_object (builder, "searchbar"));
  g_signal_connect (search_bar, "notify::search-mode-enabled", G_CALLBACK (clear_search), NULL);

  listmodel = create_demo_model (window);
  treemodel = sit_tree_list_model_new (G_LIST_MODEL (listmodel),
                                       FALSE,
                                       TRUE,
                                       get_child_model,
                                       NULL,
                                       NULL);
  filter_model = sit_filter_list_model_new (G_LIST_MODEL (treemodel), NULL);
  filter = SIT_FILTER (sit_custom_filter_new (demo_filter_by_name, filter_model, NULL));
  sit_filter_list_model_set_filter (filter_model, filter);
  g_object_unref (filter);

  search_entry = SIT_WIDGET (sit_builder_get_object (builder, "search-entry"));
  g_signal_connect (search_entry, "search-changed", G_CALLBACK (demo_search_changed_cb), filter);
  g_signal_connect (filter_model, "notify::n-items", G_CALLBACK (search_results_update), search_entry);

  selection = sit_single_selection_new (G_LIST_MODEL (filter_model));
  g_signal_connect (selection, "notify::selected-item", G_CALLBACK (selection_cb), NULL);
  sit_list_view_set_model (SIT_LIST_VIEW (listview), SIT_SELECTION_MODEL (selection));

  selection_cb (selection, NULL, NULL);
  g_object_unref (selection);

  g_object_unref (builder);

  return SIT_WINDOW (window);
}

static void
activate (GApplication *gapp)
{
  SitApplication *app = SIT_APPLICATION (gapp);
  GList *list;
  SitWindow *window;

  list = sit_application_get_windows (app);
  if (list)
    window = list->data;
  else
    window = create_window (app);

  sit_window_present (window);
}

static gboolean
auto_quit (gpointer data)
{
  g_application_quit (G_APPLICATION (data));
  return G_SOURCE_REMOVE;
}

static void
list_demos (void)
{
  DemoData *d, *c;

  d = sit_demos;

  while (d->title)
    {
      c = d->children;
      if (d->name)
        g_print ("%s\n", d->name);
      d++;
      while (c && c->title)
        {
          if (c->name)
            g_print ("%s\n", c->name);
          c++;
        }
    }
}

static int
command_line (GApplication            *app,
              GApplicationCommandLine *cmdline)
{
  GVariantDict *options;
  const char *name = NULL;
  gboolean autoquit = FALSE;
  gboolean list = FALSE;
  DemoData *d, *c;
  GDoDemoFunc func = 0;
  SitWidget *window, *demo;

  options = g_application_command_line_get_options_dict (cmdline);
  g_variant_dict_lookup (options, "run", "&s", &name);
  g_variant_dict_lookup (options, "autoquit", "b", &autoquit);
  g_variant_dict_lookup (options, "list", "b", &list);

  if (autoquit)
    g_timeout_add_seconds (1, auto_quit, app);

  if (!name && !list)
    {
      g_application_activate (app);
      return 0;
    }

  create_window (SIT_APPLICATION (app));

  if (list)
    {
      list_demos ();
      g_application_quit (app);
      return 0;
    }

  window = sit_application_get_windows (SIT_APPLICATION (app))->data;

  if (name == NULL)
    goto out;

  d = sit_demos;

  while (d->title)
    {
      c = d->children;
      if (g_strcmp0 (d->name, name) == 0)
        {
          func = d->func;
          goto out;
        }
      d++;
      while (c && c->title)
        {
          if (g_strcmp0 (c->name, name) == 0)
            {
              func = c->func;
              goto out;
            }
          c++;
        }
    }

out:
  if (func)
    {
      demo = (func) (window);

      sit_window_set_transient_for (SIT_WINDOW (demo), SIT_WINDOW (window));
      sit_widget_set_visible (window, FALSE);

      g_signal_connect_swapped (G_OBJECT (demo), "destroy", G_CALLBACK (g_application_quit), app);
    }

  return 0;
}

G_MODULE_EXPORT
int
main (int argc, char **argv)
{
  SitApplication *app;
  static GActionEntry app_entries[] = {
    { "about", activate_about, NULL, NULL, NULL },
    { "quit", activate_quit, NULL, NULL, NULL },
    { "inspector", activate_inspector, NULL, NULL, NULL },
  };
  struct {
    const char *action_and_target;
    const char *accelerators[2];
  } accels[] = {
    { "app.about", { "F1", NULL } },
    { "app.quit", { "<Control>q", NULL } },
  };
  int i;
  char version[80];

  sit_init ();

  app = sit_application_new ("org.sinty.sit.Demo4", G_APPLICATION_NON_UNIQUE|G_APPLICATION_HANDLES_COMMAND_LINE);

  g_snprintf (version, sizeof (version), "%s%s%s\n",
              PACKAGE_VERSION,
              g_strcmp0 (PROFILE, "devel") == 0 ? "-" : "",
              g_strcmp0 (PROFILE, "devel") == 0 ? VCS_TAG : "");

  g_application_set_version (G_APPLICATION (app), version);

  g_action_map_add_action_entries (G_ACTION_MAP (app),
                                   app_entries, G_N_ELEMENTS (app_entries),
                                   app);

  for (i = 0; i < G_N_ELEMENTS (accels); i++)
    sit_application_set_accels_for_action (app, accels[i].action_and_target, accels[i].accelerators);

  g_application_add_main_option (G_APPLICATION (app), "run", 0, 0, G_OPTION_ARG_STRING, "Run an example", "EXAMPLE");
  g_application_add_main_option (G_APPLICATION (app), "list", 0, 0, G_OPTION_ARG_NONE, "List examples", NULL);
  g_application_add_main_option (G_APPLICATION (app), "autoquit", 0, 0, G_OPTION_ARG_NONE, "Quit after a delay", NULL);

  g_signal_connect (app, "command-line", G_CALLBACK (command_line), NULL);
  g_signal_connect (app, "activate", G_CALLBACK (activate), NULL);

  g_application_run (G_APPLICATION (app), argc, argv);

  return 0;
}
