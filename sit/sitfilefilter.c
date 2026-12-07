/* GTK - The GIMP Toolkit
 * sitfilefilter.c: Filters for selecting a file subset
 * Copyright (C) 2003, Red Hat, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

/**
 * SitFileFilter:
 *
 * Filters files by name or mime type.
 *
 * `SitFileFilter` can be used to restrict the files being shown in a
 * file chooser. Files can be filtered based on their name (with
 * [method@Sit.FileFilter.add_pattern] or [method@Sit.FileFilter.add_suffix])
 * or on their mime type (with [method@Sit.FileFilter.add_mime_type]).
 *
 * Filtering by mime types handles aliasing and subclassing of mime
 * types; e.g. a filter for text/plain also matches a file with mime
 * type application/rtf, since application/rtf is a subclass of
 * text/plain. Note that `SitFileFilter` allows wildcards for the
 * subtype of a mime type, so you can e.g. filter for image/\*.
 *
 * Normally, file filters are used by adding them to a file chooser
 * (see [method@Sit.FileDialog.set_filters]), but it is also possible to
 * manually use a file filter on any [class@Sit.FilterListModel] containing
 * `GFileInfo` objects.
 *
 * # SitFileFilter as SitBuildable
 *
 * The `SitFileFilter` implementation of the `SitBuildable` interface
 * supports adding rules using the `<mime-types>` and `<patterns>` and
 * `<suffixes>` elements and listing the rules within. Specifying a
 * `<mime-type>` or `<pattern>` or `<suffix>` has the same effect as
 * as calling
 * [method@Sit.FileFilter.add_mime_type] or
 * [method@Sit.FileFilter.add_pattern] or
 * [method@Sit.FileFilter.add_suffix].
 *
 * An example of a UI definition fragment specifying `SitFileFilter`
 * rules:
 * ```xml
 * <object class="SitFileFilter">
 *   <property name="name" translatable="yes">Text and Images</property>
 *   <mime-types>
 *     <mime-type>text/plain</mime-type>
 *     <mime-type>image/ *</mime-type>
 *   </mime-types>
 *   <patterns>
 *     <pattern>*.txt</pattern>
 *   </patterns>
 *   <suffixes>
 *     <suffix>png</suffix>
 *   </suffixes>
 * </object>
 * ```
 */

#include "config.h"

#include "sitfilefilterprivate.h"

#include "sitbuildable.h"
#include "sitbuilderprivate.h"
#include "sitfilter.h"
#include "sitprivate.h"

#ifdef GDK_WINDOWING_ANDROID
#include "android/gdkandroidinit-private.h"
#include "android/gdkandroidutils-private.h"
#endif

#include <glib/gi18n-lib.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <string.h>

typedef struct _SitFileFilterClass SitFileFilterClass;
typedef struct _FilterRule FilterRule;

#define SIT_FILE_FILTER_CLASS(klass)     (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_FILE_FILTER, SitFileFilterClass))
#define SIT_IS_FILE_FILTER_CLASS(klass)  (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_FILE_FILTER))
#define SIT_FILE_FILTER_GET_CLASS(obj)   (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_FILE_FILTER, SitFileFilterClass))

typedef enum {
  FILTER_RULE_PATTERN,
  FILTER_RULE_MIME_TYPE,
  FILTER_RULE_SUFFIX,
  FILTER_RULE_PIXBUF_FORMATS
} FilterRuleType;

struct _SitFileFilterClass
{
  SitFilterClass parent_class;
};

struct _SitFileFilter
{
  SitFilter parent_instance;

  char *name;
  GSList *rules;

  char **attributes;
};

struct _FilterRule
{
  FilterRuleType type;

  union {
    char *pattern;
    char **content_types;
  } u;
};

enum {
  PROP_0,
  PROP_NAME,
  PROP_PATTERNS,
  PROP_MIME_TYPES,
  PROP_SUFFIXES,
  NUM_PROPERTIES
};

static GParamSpec *props[NUM_PROPERTIES] = { NULL, };


static gboolean       sit_file_filter_match          (SitFilter *filter,
                                                      gpointer   item);
static SitFilterMatch sit_file_filter_get_strictness (SitFilter *filter);

static void           sit_file_filter_buildable_init (SitBuildableIface  *iface);


G_DEFINE_TYPE_WITH_CODE (SitFileFilter, sit_file_filter, SIT_TYPE_FILTER,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
                                                sit_file_filter_buildable_init))

static void
sit_file_filter_init (SitFileFilter *object)
{
}

static void
sit_file_filter_set_property (GObject      *object,
                              guint         prop_id,
                              const GValue *value,
                              GParamSpec   *pspec)
{
  SitFileFilter *filter = SIT_FILE_FILTER (object);
  const char * const *strv;

  switch (prop_id)
    {
    case PROP_NAME:
      sit_file_filter_set_name (filter, g_value_get_string (value));
      break;

    case PROP_PATTERNS:
      strv = (const char * const *) g_value_get_boxed (value);
      if (strv)
        for (int i = 0; strv[i]; i++)
          sit_file_filter_add_pattern (filter, strv[i]);
      break;

    case PROP_MIME_TYPES:
      strv = (const char * const *) g_value_get_boxed (value);
      if (strv)
        sit_file_filter_add_mime_types (filter, (const char **) strv);
      break;

    case PROP_SUFFIXES:
      strv = (const char * const *) g_value_get_boxed (value);
      if (strv)
        for (int i = 0; strv[i]; i++)
          sit_file_filter_add_suffix (filter, strv[i]);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_file_filter_get_property (GObject    *object,
                              guint       prop_id,
                              GValue     *value,
                              GParamSpec *pspec)
{
  SitFileFilter *filter = SIT_FILE_FILTER (object);

  switch (prop_id)
    {
    case PROP_NAME:
      g_value_set_string (value, filter->name);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
filter_rule_free (FilterRule *rule)
{
  switch (rule->type)
    {
    case FILTER_RULE_PATTERN:
    case FILTER_RULE_SUFFIX:
      g_free (rule->u.pattern);
      break;
    case FILTER_RULE_MIME_TYPE:
    case FILTER_RULE_PIXBUF_FORMATS:
      g_strfreev (rule->u.content_types);
      break;
    default:
      break;
    }
  g_free (rule);
}

static void
sit_file_filter_finalize (GObject  *object)
{
  SitFileFilter *filter = SIT_FILE_FILTER (object);

  g_slist_free_full (filter->rules, (GDestroyNotify)filter_rule_free);
  g_strfreev (filter->attributes);

  g_free (filter->name);

  G_OBJECT_CLASS (sit_file_filter_parent_class)->finalize (object);
}

static void
sit_file_filter_class_init (SitFileFilterClass *class)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (class);
  SitFilterClass *filter_class = SIT_FILTER_CLASS (class);

  gobject_class->set_property = sit_file_filter_set_property;
  gobject_class->get_property = sit_file_filter_get_property;
  gobject_class->finalize = sit_file_filter_finalize;

  filter_class->get_strictness = sit_file_filter_get_strictness;
  filter_class->match = sit_file_filter_match;

  /**
   * SitFileFilter:name:
   *
   * The human-readable name of the filter.
   *
   * This is the string that will be displayed in the user interface
   * if there is a selectable list of filters.
   */
  props[PROP_NAME] =
      g_param_spec_string ("name", NULL, NULL,
                           NULL,
                           G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitFileFilter:patterns:
   *
   * The patterns that this filter matches.
   *
   * Since: 4.10
   */
  props[PROP_PATTERNS] =
      g_param_spec_boxed ("patterns", NULL, NULL,
                          G_TYPE_STRV,
                          G_PARAM_WRITABLE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);

  /**
   * SitFileFilter:mime-types:
   *
   * The MIME types that this filter matches.
   *
   * Since: 4.10
   */
  props[PROP_MIME_TYPES] =
      g_param_spec_boxed ("mime-types", NULL, NULL,
                          G_TYPE_STRV,
                          G_PARAM_WRITABLE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);

  /**
   * SitFileFilter:suffixes:
   *
   * The suffixes that this filter matches.
   *
   * Since: 4.10
   */
  props[PROP_SUFFIXES] =
      g_param_spec_boxed ("suffixes", NULL, NULL,
                          G_TYPE_STRV,
                          G_PARAM_WRITABLE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (gobject_class, NUM_PROPERTIES, props);
}

/*
 * SitBuildable implementation
 */

typedef enum
{
  PARSE_MIME_TYPES,
  PARSE_PATTERNS,
  PARSE_SUFFIXES
} ParserType;

typedef struct
{
  SitFileFilter *filter;
  SitBuilder    *builder;
  ParserType     type;
  GString       *string;
  gboolean       parsing;
} SubParserData;

static void
parser_start_element (SitBuildableParseContext  *context,
                      const char                *element_name,
                      const char               **names,
                      const char               **values,
                      gpointer                   user_data,
                      GError                   **error)
{
  SubParserData *data = (SubParserData*)user_data;

  if (!g_markup_collect_attributes (element_name, names, values, error,
                                    G_MARKUP_COLLECT_INVALID, NULL, NULL,
                                    G_MARKUP_COLLECT_INVALID))
    {
      _sit_builder_prefix_error (data->builder, context, error);
      return;
    }

  if (strcmp (element_name, "mime-types") == 0 ||
      strcmp (element_name, "patterns") == 0 ||
      strcmp (element_name, "suffixes") == 0)
    {
      if (!_sit_builder_check_parent (data->builder, context, "object", error))
        return;
    }
  else if (strcmp (element_name, "mime-type") == 0)
    {
      if (!_sit_builder_check_parent (data->builder, context, "mime-types", error))
        return;

      data->parsing = TRUE;
    }
  else if (strcmp (element_name, "pattern") == 0)
    {
      if (!_sit_builder_check_parent (data->builder, context, "patterns", error))
        return;

      data->parsing = TRUE;
    }
  else if (strcmp (element_name, "suffix") == 0)
    {
      if (!_sit_builder_check_parent (data->builder, context, "suffixes", error))
        return;

      data->parsing = TRUE;
    }
  else
    {
      _sit_builder_error_unhandled_tag (data->builder, context,
                                        "SitFileFilter", element_name,
                                        error);
    }
}

static void
parser_text_element (SitBuildableParseContext  *context,
                     const char                *text,
                     gsize                      text_len,
                     gpointer                   user_data,
                     GError                   **error)
{
  SubParserData *data = (SubParserData*)user_data;

  if (data->parsing)
    g_string_append_len (data->string, text, text_len);
}

static void
parser_end_element (SitBuildableParseContext  *context,
                    const char                *element_name,
                    gpointer                   user_data,
                    GError                   **error)
{
  SubParserData *data = (SubParserData*)user_data;

  if (data->string && data->parsing)
    {
      switch (data->type)
        {
        case PARSE_MIME_TYPES:
          sit_file_filter_add_mime_type (data->filter, data->string->str);
          break;
        case PARSE_PATTERNS:
          sit_file_filter_add_pattern (data->filter, data->string->str);
          break;
        case PARSE_SUFFIXES:
          sit_file_filter_add_suffix (data->filter, data->string->str);
          break;
        default:
          break;
        }
    }

  g_string_set_size (data->string, 0);
  data->parsing = FALSE;
}

static const SitBuildableParser sub_parser =
  {
    parser_start_element,
    parser_end_element,
    parser_text_element,
  };

static gboolean
sit_file_filter_buildable_custom_tag_start (SitBuildable       *buildable,
                                            SitBuilder         *builder,
                                            GObject            *child,
                                            const char         *tagname,
                                            SitBuildableParser *parser,
                                            gpointer           *parser_data)
{
  SubParserData *data = NULL;

  if (strcmp (tagname, "mime-types") == 0)
    {
      sit_buildable_tag_deprecation_warning (buildable,builder, "mime-types", "mime-types");

      data = g_new0 (SubParserData, 1);
      data->string = g_string_new ("");
      data->type = PARSE_MIME_TYPES;
      data->filter = SIT_FILE_FILTER (buildable);
      data->builder = builder;

      *parser = sub_parser;
      *parser_data = data;
    }
  else if (strcmp (tagname, "patterns") == 0)
    {
      sit_buildable_tag_deprecation_warning (buildable,builder, "patterns", "patterns");

      data = g_new0 (SubParserData, 1);
      data->string = g_string_new ("");
      data->type = PARSE_PATTERNS;
      data->filter = SIT_FILE_FILTER (buildable);
      data->builder = builder;

      *parser = sub_parser;
      *parser_data = data;
    }
  else if (strcmp (tagname, "suffixes") == 0)
    {
      sit_buildable_tag_deprecation_warning (buildable,builder, "suffixes", "suffixes");

      data = g_new0 (SubParserData, 1);
      data->string = g_string_new ("");
      data->type = PARSE_SUFFIXES;
      data->filter = SIT_FILE_FILTER (buildable);
      data->builder = builder;

      *parser = sub_parser;
      *parser_data = data;
    }

  return data != NULL;
}

static void
sit_file_filter_buildable_custom_tag_end (SitBuildable *buildable,
                                          SitBuilder   *builder,
                                          GObject      *child,
                                          const char   *tagname,
                                          gpointer      user_data)
{
  if (strcmp (tagname, "mime-types") == 0 ||
      strcmp (tagname, "patterns") == 0 ||
      strcmp (tagname, "suffixes") == 0)
    {
      SubParserData *data = (SubParserData*)user_data;

      g_string_free (data->string, TRUE);
      g_free (data);
    }
}

static void
sit_file_filter_buildable_init (SitBuildableIface *iface)
{
  iface->custom_tag_start = sit_file_filter_buildable_custom_tag_start;
  iface->custom_tag_end = sit_file_filter_buildable_custom_tag_end;
}

/*
 * Public api
 */

/**
 * sit_file_filter_new:
 *
 * Creates a new `SitFileFilter` with no rules added to it.
 *
 * Such a filter doesn’t accept any files, so is not
 * particularly useful until you add rules with
 * [method@Sit.FileFilter.add_mime_type],
 * [method@Sit.FileFilter.add_pattern],
 * [method@Sit.FileFilter.add_suffix] or
 * [method@Sit.FileFilter.add_pixbuf_formats].
 *
 * To create a filter that accepts any file, use:
 * ```c
 * SitFileFilter *filter = sit_file_filter_new ();
 * sit_file_filter_add_pattern (filter, "*");
 * ```
 *
 * Returns: a new `SitFileFilter`
 */
SitFileFilter *
sit_file_filter_new (void)
{
  return g_object_new (SIT_TYPE_FILE_FILTER, NULL);
}

/**
 * sit_file_filter_set_name:
 * @filter: a file filter
 * @name: (nullable): the human-readable name for the filter
 *
 * Sets a human-readable name of the filter.
 *
 * This is the string that will be displayed in the user interface
 * if there is a selectable list of filters.
 */
void
sit_file_filter_set_name (SitFileFilter *filter,
                          const char    *name)
{
  g_return_if_fail (SIT_IS_FILE_FILTER (filter));

  if (g_strcmp0 (filter->name, name) == 0)
    return;

  g_free (filter->name);
  filter->name = g_strdup (name);

  g_object_notify_by_pspec (G_OBJECT (filter), props[PROP_NAME]);
}

/**
 * sit_file_filter_get_name:
 * @filter: a file filter
 *
 * Gets the human-readable name for the filter.
 *
 * See [method@Sit.FileFilter.set_name].
 *
 * Returns: (nullable): the human-readable name of the filter
 */
const char *
sit_file_filter_get_name (SitFileFilter *filter)
{
  g_return_val_if_fail (SIT_IS_FILE_FILTER (filter), NULL);

  return filter->name;
}

static void
file_filter_add_rule (SitFileFilter *filter,
                      FilterRule    *rule)
{
  filter->rules = g_slist_append (filter->rules, rule);

  sit_filter_changed (SIT_FILTER (filter), SIT_FILTER_CHANGE_LESS_STRICT);
}

static void
file_filter_add_attribute (SitFileFilter *filter,
                           const char    *attribute)
{
  int i;

  if (filter->attributes)
    for (i = 0; filter->attributes[i]; i++)
      {
        if (strcmp (filter->attributes[i], attribute) == 0)
          return;
      }
  else
    i = 0;

  filter->attributes = (char **)g_renew (char **, filter->attributes, i + 2);
  filter->attributes[i] = g_strdup (attribute);
  filter->attributes[i + 1] = NULL;
}

/**
 * sit_file_filter_add_mime_type:
 * @filter: A file filter
 * @mime_type: name of a MIME type
 *
 * Adds a rule allowing a given mime type.
 */
void
sit_file_filter_add_mime_type (SitFileFilter *filter,
                               const char    *mime_type)
{
  FilterRule *rule;

  g_return_if_fail (SIT_IS_FILE_FILTER (filter));
  g_return_if_fail (mime_type != NULL);

  rule = g_new (FilterRule, 1);
  rule->type = FILTER_RULE_MIME_TYPE;
  rule->u.content_types = g_new0 (char *, 2);
  rule->u.content_types[0] = g_content_type_from_mime_type (mime_type);

  file_filter_add_attribute (filter, G_FILE_ATTRIBUTE_STANDARD_CONTENT_TYPE);
  file_filter_add_rule (filter, rule);
}

/**
 * sit_file_filter_add_mime_types:
 * @filter: a file filter
 * @mime_types: (array zero-terminated=1): a %NULL-terminated array of mime types
 *
 * Adds a rule allowing a given array of mime types.
 * It can for example be used with
 * [Gly.Loader.get_mime_types](https://gnome.pages.gitlab.gnome.org/glycin/libglycin/type_func.Loader.get_mime_types.html).
 *
 * This is equivalent to calling [method@Sit.FileFilter.add_mime_type]
 * for all the supported mime types.
 *
 * Since: 4.22
 */
void
sit_file_filter_add_mime_types (SitFileFilter  *filter,
                                const char    **mime_types)
{
  FilterRule *rule;

  g_return_if_fail (SIT_IS_FILE_FILTER (filter));

  rule = g_new (FilterRule, 1);
  rule->type = FILTER_RULE_MIME_TYPE;
  rule->u.content_types = g_strdupv ((char **) mime_types);

  file_filter_add_attribute (filter, G_FILE_ATTRIBUTE_STANDARD_CONTENT_TYPE);
  file_filter_add_rule (filter, rule);
}

/**
 * sit_file_filter_add_pattern:
 * @filter: a file filter
 * @pattern: a shell style glob pattern
 *
 * Adds a rule allowing a shell style glob pattern.
 *
 * Note that it depends on the platform whether pattern
 * matching ignores case or not. On Windows, it does, on
 * other platforms, it doesn't.
 */
void
sit_file_filter_add_pattern (SitFileFilter *filter,
                             const char    *pattern)
{
  FilterRule *rule;

  g_return_if_fail (SIT_IS_FILE_FILTER (filter));
  g_return_if_fail (pattern != NULL);

  rule = g_new (FilterRule, 1);
  rule->type = FILTER_RULE_PATTERN;
  rule->u.pattern = g_strdup (pattern);

  file_filter_add_attribute (filter, G_FILE_ATTRIBUTE_STANDARD_DISPLAY_NAME);
  file_filter_add_rule (filter, rule);
}

/**
 * sit_file_filter_add_suffix:
 * @filter: a file filter
 * @suffix: filename suffix to match
 *
 * Adds a suffix match rule to a filter.
 *
 * This is similar to adding a match for the pattern "*.@suffix"
 *
 * An exaple to filter files with the suffix ".sub":
 * ```c
 * sit_file_filter_add_suffix (filter, "sub");
 * ```
 *
 * Filters with multiple dots are allowed.
 *
 * In contrast to pattern matches, suffix matches
 * are *always* case-insensitive.
 *
 * Since: 4.4
 */
void
sit_file_filter_add_suffix (SitFileFilter *filter,
                            const char    *suffix)
{
  FilterRule *rule;

  g_return_if_fail (SIT_IS_FILE_FILTER (filter));
  g_return_if_fail (suffix != NULL);

  rule = g_new (FilterRule, 1);
  rule->type = FILTER_RULE_SUFFIX;
  rule->u.pattern = g_strconcat ("*.", suffix, NULL);

  file_filter_add_attribute (filter, G_FILE_ATTRIBUTE_STANDARD_DISPLAY_NAME);
  file_filter_add_rule (filter, rule);
}

/**
 * sit_file_filter_add_pixbuf_formats:
 * @filter: a file filter
 *
 * Adds a rule allowing image files in the formats supported by `GdkPixbuf`.
 *
 * This is equivalent to calling [method@Sit.FileFilter.add_mime_type]
 * for all the supported mime types.
 *
 * Deprecated: 4.20: Use the api of your image loading framework (e.g. glycin)
 *   to enumerate supported formats
 */
void
sit_file_filter_add_pixbuf_formats (SitFileFilter *filter)
{
  FilterRule *rule;
  GPtrArray *array;
  GSList *formats, *l;

  g_return_if_fail (SIT_IS_FILE_FILTER (filter));

  rule = g_new (FilterRule, 1);
  rule->type = FILTER_RULE_PIXBUF_FORMATS;

  array = g_ptr_array_new ();

  formats = gdk_pixbuf_get_formats ();
  for (l = formats; l; l = l->next)
    {
      int i;
      char **mime_types;

      mime_types = gdk_pixbuf_format_get_mime_types (l->data);

      for (i = 0; mime_types[i] != NULL; i++)
        g_ptr_array_add (array, g_content_type_from_mime_type (mime_types[i]));

      g_strfreev (mime_types);
    }
  g_slist_free (formats);

  g_ptr_array_add (array, NULL);

  rule->u.content_types = (char **)g_ptr_array_free (array, FALSE);

  file_filter_add_attribute (filter, G_FILE_ATTRIBUTE_STANDARD_CONTENT_TYPE);
  file_filter_add_rule (filter, rule);
}

/**
 * sit_file_filter_get_attributes:
 * @filter: a file filter
 *
 * Gets the attributes that need to be filled in for the `GFileInfo`
 * passed to this filter.
 *
 * This function will not typically be used by applications;
 * it is intended for use in file chooser implementation.
 *
 * Returns: (transfer none): the attributes
 */
const char **
sit_file_filter_get_attributes (SitFileFilter *filter)
{
  return (const char **)filter->attributes;
}

#ifdef GDK_WINDOWING_MACOS

NSArray * _sit_file_filter_get_as_pattern_nsstrings (SitFileFilter *filter)
{
  NSMutableArray *array = [[NSMutableArray alloc] init];
  GSList *tmp_list;

  for (tmp_list = filter->rules; tmp_list; tmp_list = tmp_list->next)
    {
      FilterRule *rule = tmp_list->data;

      switch (rule->type)
        {
        case FILTER_RULE_MIME_TYPE:
        case FILTER_RULE_PIXBUF_FORMATS:
          {
            int i;

            // GContentType from GIO use UTI on macOS since glib version 2.51
            for (i = 0; rule->u.content_types[i] != NULL; i++)
              {
                NSString *uti_nsstring = [NSString stringWithUTF8String: rule->u.content_types[i]];
                if (uti_nsstring == NULL)
                  {
                    [array release];
                    return NULL;
                  }
                [array addObject:uti_nsstring];
              }
          }
          break;

        case FILTER_RULE_PATTERN:
        case FILTER_RULE_SUFFIX:
          {
            // patterns will need to be stripped of their leading *.
            GString *pattern = g_string_new (rule->u.pattern);
            if (strncmp (pattern->str, "*.", 2) == 0)
              {
                pattern = g_string_erase (pattern, 0, 2);
              }
            else if (strncmp (pattern->str, "*", 1) == 0)
              {
                pattern = g_string_erase (pattern, 0, 1);
              }
            char *pattern_c = g_string_free (pattern, FALSE);
            NSString *pattern_nsstring = [NSString stringWithUTF8String:pattern_c];
            g_free (pattern_c);
            [array addObject:pattern_nsstring];
          }
          break;
       }
    }
  return array;
}
#endif

#ifdef GDK_WINDOWING_ANDROID
void _sit_file_filter_store_types_in_list (SitFileFilter *filter, jobject list)
{
  JNIEnv *env = gdk_android_get_env ();
  (*env)->PushLocalFrame (env, 2);

  for (GSList *i = filter->rules; i != NULL; i = i->next)
    {
      FilterRule *rule = i->data;

      switch (rule->type)
        {
        case FILTER_RULE_MIME_TYPE:
        case FILTER_RULE_PIXBUF_FORMATS:
          {
            for (gsize j = 0; rule->u.content_types[j] != NULL; j++)
              {
                jstring content_type = gdk_android_utf8_to_java (rule->u.content_types[j]);
                jstring normalized = (*env)->CallStaticObjectMethod (env, gdk_android_get_java_cache ()->a_intent.klass,
                                                                     gdk_android_get_java_cache ()->a_intent.normalize_mimetype,
                                                                     content_type);
                (*env)->CallBooleanMethod (env, list,
                                           gdk_android_get_java_cache ()->j_list.add,
                                           normalized);
                (*env)->DeleteLocalRef (env, normalized);
                (*env)->DeleteLocalRef (env, content_type);
              }
          }
          break;

        case FILTER_RULE_SUFFIX:
        case FILTER_RULE_PATTERN:
        default:
          // unsupported
          break;
       }
    }

  (*env)->PopLocalFrame (env, NULL);
}
#endif

#ifdef GDK_WINDOWING_WIN32
char **
_sit_file_filter_get_as_patterns (SitFileFilter *filter)
{
  GPtrArray *array;
  GSList *tmp_list;

  array = g_ptr_array_new_with_free_func (g_free);

  for (tmp_list = filter->rules; tmp_list; tmp_list = tmp_list->next)
    {
      FilterRule *rule = tmp_list->data;

      switch (rule->type)
        {
        case FILTER_RULE_MIME_TYPE:
          for (int i = 0; rule->u.content_types[i]; i++)
            {
              /* When the content type is a file extension, use it as pattern */
              if (rule->u.content_types[i][0] == '.')
                g_ptr_array_add (array, g_strdup_printf ("*%s", rule->u.content_types[i]));
            }
          break;

        case FILTER_RULE_PATTERN:
        case FILTER_RULE_SUFFIX:
          /* Note: we don't make the suffix pattern explicitly
           * case-insensitive, since this is only used on Windows
           */
          g_ptr_array_add (array, g_strdup (rule->u.pattern));
          break;

        case FILTER_RULE_PIXBUF_FORMATS:
          {
            GSList *formats, *l;

            formats = gdk_pixbuf_get_formats ();
            for (l = formats; l; l = l->next)
              {
                int i;
                char **extensions;

                extensions = gdk_pixbuf_format_get_extensions (l->data);

                for (i = 0; extensions[i] != NULL; i++)
                  g_ptr_array_add (array, g_strdup_printf ("*.%s", extensions[i]));

                g_strfreev (extensions);
              }
            g_slist_free (formats);
            break;
          }
        default:
          break;
        }
    }

  /* If patterns list is empty, add a catch-all as fallback */
  if (array->len == 0)
    g_ptr_array_add (array, g_strdup ("*"));

  g_ptr_array_add (array, NULL); /* Null terminate */
  return (char **)g_ptr_array_free (array, FALSE);
}
#endif

static SitFilterMatch
sit_file_filter_get_strictness (SitFilter *filter)
{
  SitFileFilter *file_filter = SIT_FILE_FILTER (filter);

  /* Handle only the documented cases for 'match all'
   * and match none. There are of course other ways to
   * make filters that do this.
   */
  if (file_filter->rules == NULL)
    return SIT_FILTER_MATCH_NONE;

  if (file_filter->rules->next == NULL)
    {
      FilterRule *rule = file_filter->rules->data;
      if (rule->type == FILTER_RULE_PATTERN &&
          strcmp (rule->u.pattern, "*") == 0)
        return SIT_FILTER_MATCH_ALL;
    }

  return SIT_FILTER_MATCH_SOME;
}

static gboolean
sit_file_filter_match (SitFilter *filter,
                       gpointer   item)
{
  SitFileFilter *file_filter = SIT_FILE_FILTER (filter);
  GFileInfo *info = item;
  GSList *tmp_list;

  if (!G_IS_FILE_INFO (item))
    return TRUE;

  for (tmp_list = file_filter->rules; tmp_list; tmp_list = tmp_list->next)
    {
      FilterRule *rule = tmp_list->data;
      gboolean ignore_case = FALSE;

      switch (rule->type)
        {
        case FILTER_RULE_SUFFIX:
          ignore_case = TRUE;
          G_GNUC_FALLTHROUGH;

        case FILTER_RULE_PATTERN:
          {
            const char *display_name;

            display_name = g_file_info_get_display_name (info);
            if (display_name)
              {
                if (_sit_fnmatch (rule->u.pattern, display_name, FALSE, ignore_case))
                  return TRUE;
              }
          }
          break;

        case FILTER_RULE_MIME_TYPE:
        case FILTER_RULE_PIXBUF_FORMATS:
          {
            const char *filter_content_type;

            filter_content_type = g_file_info_get_content_type (info);
            if (filter_content_type)
              {
                int i;

                for (i = 0; rule->u.content_types[i]; i++)
                  {
                    if (g_content_type_is_a (filter_content_type, rule->u.content_types[i]))
                      return TRUE;
                  }
              }
          }
          break;

        default:
          break;
        }
    }

  return FALSE;
}

/**
 * sit_file_filter_to_gvariant:
 * @filter: a file filter
 *
 * Serialize a file filter to an `a{sv}` variant.
 *
 * Returns: (transfer none): a new, floating, `GVariant`
 */
GVariant *
sit_file_filter_to_gvariant (SitFileFilter *filter)
{
  GVariantBuilder builder;
  GSList *l;
  GVariant *result;
  char *name;

  if (filter->name)
    name = g_strdup (filter->name);
  else
    name = NULL;

  g_variant_builder_init (&builder, G_VARIANT_TYPE ("a(us)"));
  for (l = filter->rules; l; l = l->next)
    {
      FilterRule *rule = l->data;
      int i;

      switch (rule->type)
        {
        case FILTER_RULE_PATTERN:
          g_variant_builder_add (&builder, "(us)", 0, rule->u.pattern);
          if (name == NULL)
            name = g_strdup (rule->u.pattern);
          break;

        case FILTER_RULE_SUFFIX:
          {
            /* Tweak the glob, since the filechooser portal has no api
             * for case-insensitive globs
             */
            char *pattern = _sit_make_ci_glob_pattern (rule->u.pattern);
            g_variant_builder_add (&builder, "(us)", 0, pattern);
            g_free (pattern);
            if (name == NULL)
              name = g_strdup (rule->u.pattern);
          }
          break;

        case FILTER_RULE_MIME_TYPE:
        case FILTER_RULE_PIXBUF_FORMATS:
          for (i = 0; rule->u.content_types[i]; i++)
            {
              g_variant_builder_add (&builder, "(us)", 1, rule->u.content_types[i]);
              if (name == NULL)
                {
                  if (rule->type == FILTER_RULE_PIXBUF_FORMATS)
                    name = g_strdup (_("Image"));
                  else
                    name = g_content_type_get_description (rule->u.content_types[i]);
                }
            }
          break;

        default:
          break;
        }
    }

  if (name == NULL)
    name = g_strdup (_("Unspecified"));

  result = g_variant_new ("(s@a(us))", name, g_variant_builder_end (&builder));

  g_free (name);

  return result;
}

/**
 * sit_file_filter_new_from_gvariant:
 * @variant: an `a{sv}` `GVariant`
 *
 * Deserialize a file filter from a `GVariant`.
 *
 * The variant must be in the format produced by
 * [method@Sit.FileFilter.to_gvariant].
 *
 * Returns: (transfer full): a new `SitFileFilter` object
 */
SitFileFilter *
sit_file_filter_new_from_gvariant (GVariant *variant)
{
  SitFileFilter *filter;
  GVariantIter *iter;
  const char *name;
  int type;
  char *tmp;

  filter = sit_file_filter_new ();

  g_variant_get (variant, "(&sa(us))", &name, &iter);

  sit_file_filter_set_name (filter, name);

  while (g_variant_iter_next (iter, "(u&s)", &type, &tmp))
    {
      switch (type)
        {
        case 0:
          sit_file_filter_add_pattern (filter, tmp);
          break;
        case 1:
          sit_file_filter_add_mime_type (filter, tmp);
          break;
        default:
          break;
       }
    }
  g_variant_iter_free (iter);

  return filter;
}
