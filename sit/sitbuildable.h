/* GTK - The GIMP Toolkit
 * Copyright (C) 2006-2007 Async Open Source,
 *                         Johan Dahlin <jdahlin@async.com.br>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitbuilder.h>

G_BEGIN_DECLS

#define SIT_TYPE_BUILDABLE            (sit_buildable_get_type ())
#define SIT_BUILDABLE(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_BUILDABLE, SitBuildable))
#define SIT_IS_BUILDABLE(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_BUILDABLE))
#define SIT_BUILDABLE_GET_IFACE(obj)  (G_TYPE_INSTANCE_GET_INTERFACE ((obj), SIT_TYPE_BUILDABLE, SitBuildableIface))

typedef struct _SitBuildable      SitBuildable; /* Dummy typedef */
typedef struct _SitBuildableIface SitBuildableIface;

typedef struct _SitBuildableParseContext      SitBuildableParseContext;
typedef struct _SitBuildableParser SitBuildableParser;

/**
 * SitBuildableParseContext:
 *
 * Provides context for parsing SitBuilder UI files.
 *
 * `SitBuildableParseContext` is an opaque struct.
 */

/**
 * SitBuildableParser:
 * @start_element: function called for open elements
 * @end_element: function called for close elements
 * @text: function called for character data
 * @error: function called on error
 *
 * A sub-parser for `SitBuildable` implementations.
 */
struct _SitBuildableParser
{
  /* Called for open tags <foo bar="baz"> */
  void (*start_element)  (SitBuildableParseContext *context,
                          const char               *element_name,
                          const char              **attribute_names,
                          const char              **attribute_values,
                          gpointer                  user_data,
                          GError                  **error);

  /* Called for close tags </foo> */
  void (*end_element)    (SitBuildableParseContext *context,
                          const char               *element_name,
                          gpointer                  user_data,
                          GError                  **error);

  /* Called for character data */
  /* text is not nul-terminated */
  void (*text)           (SitBuildableParseContext *context,
                          const char               *text,
                          gsize                     text_len,
                          gpointer                  user_data,
                          GError                  **error);

  /* Called on error, including one set by other
   * methods in the vtable. The GError should not be freed.
   */
  void (*error)          (SitBuildableParseContext *context,
                          GError                   *error,
                          gpointer                 user_data);

  /*< private >*/
  gpointer padding[4];
};

/**
 * SitBuildableIface:
 * @g_iface: the parent class
 * @set_id: Stores the id attribute given in the `SitBuilder` UI definition.
 *   `SitWidget` stores the name as object data. Implement this method if your
 *   object has some notion of “ID” and it makes sense to map the XML id
 *   attribute to it.
 * @get_id: The getter corresponding to @set_id. Implement this
 *   if you implement @set_id.
 * @add_child: Adds a child. The @type parameter can be used to
 *   differentiate the kind of child. `SitWidget` implements this
 *   to add event controllers to the widget, `SitNotebook` uses
 *   the @type to distinguish between page labels (of type "page-label")
 *   and normal children.
 * @set_buildable_property: Sets a property of a buildable object.
 *  It is normally not necessary to implement this, g_object_set_property()
 *  is used by default. `SitWindow` implements this to delay showing itself
 *  (i.e. setting the [property@Sit.Widget:visible] property) until the whole
 *  interface is created.
 * @construct_child: Constructs a child of a buildable that has been
 *  specified as “constructor” in the UI definition. This can be used to
 *  reference a widget created in a `<ui>` tag which is outside
 *  of the normal SitBuilder UI definition hierarchy.  A reference to the
 *  constructed object is returned and becomes owned by the caller.
 * @custom_tag_start: Implement this if the buildable needs to parse
 *  content below `<child>`. To handle an element, the implementation
 *  must fill in the @parser and @user_data and return %TRUE.
 *  `SitWidget` implements this to parse accessible attributes specified
 *  in `<accessibility>` elements.
 *  Note that @user_data must be freed in @custom_tag_end or @custom_finished.
 * @custom_tag_end: Called for the end tag of each custom element that is
 *  handled by the buildable (see @custom_tag_start).
 * @custom_finished: Called for each custom tag handled by the buildable
 *  when the builder finishes parsing (see @custom_tag_start)
 * @parser_finished: Called when a builder finishes the parsing
 *  of a UI definition. It is normally not necessary to implement this,
 *  unless you need to perform special cleanup actions. `SitWindow` sets
 *  the `SitWidget:visible` property here.
 * @get_internal_child: Returns an internal child of a buildable.
 *  `SitDialog` implements this to give access to its @vbox, making
 *  it possible to add children to the vbox in a UI definition.
 *  Implement this if the buildable has internal children that may
 *  need to be accessed from a UI definition.
 *
 * Contains methods to let `SitBuilder` construct an object from
 * a `SitBuilder` UI definition.
 */
struct _SitBuildableIface
{
  GTypeInterface g_iface;

  /* virtual table */
  void          (* set_id)                 (SitBuildable       *buildable,
                                            const char         *id);
  const char *  (* get_id)                 (SitBuildable       *buildable);

  /**
   * SitBuildableIface::add_child:
   * @buildable: a `SitBuildable`
   * @builder: a `SitBuilder`
   * @child: child to add
   * @type: (nullable): kind of child or %NULL
   *
   * Adds a child to @buildable. @type is an optional string
   * describing how the child should be added.
   */
  void          (* add_child)              (SitBuildable       *buildable,
                                            SitBuilder         *builder,
                                            GObject            *child,
                                            const char         *type);
  void          (* set_buildable_property) (SitBuildable       *buildable,
                                            SitBuilder         *builder,
                                            const char         *name,
                                            const GValue       *value);
  GObject *     (* construct_child)        (SitBuildable       *buildable,
                                            SitBuilder         *builder,
                                            const char         *name);

  /**
   * SitBuildableIface::custom_tag_start:
   * @buildable: a `SitBuildable`
   * @builder: a `SitBuilder` used to construct this object
   * @child: (nullable): child object or %NULL for non-child tags
   * @tagname: name of tag
   * @parser: (out): a `SitBuildableParser` to fill in
   * @data: (out): return location for user data that will be passed in
   *   to parser functions
   *
   * Called for each unknown element under `<child>`.
   *
   * Returns: %TRUE if an object has a custom implementation, %FALSE
   *   if it doesn't.
   */
  gboolean      (* custom_tag_start)       (SitBuildable       *buildable,
                                            SitBuilder         *builder,
                                            GObject            *child,
                                            const char         *tagname,
                                            SitBuildableParser *parser,
                                            gpointer           *data);
  /**
   * SitBuildableIface::custom_tag_end:
   * @buildable: A `SitBuildable`
   * @builder: `SitBuilder` used to construct this object
   * @child: (nullable): child object or %NULL for non-child tags
   * @tagname: name of tag
   * @data: user data that will be passed in to parser functions
   *
   * Called at the end of each custom element handled by
   * the buildable.
   */
  void          (* custom_tag_end)         (SitBuildable       *buildable,
                                            SitBuilder         *builder,
                                            GObject            *child,
                                            const char         *tagname,
                                            gpointer            data);
   /**
    * SitBuildableIface::custom_finished:
    * @buildable: a `SitBuildable`
    * @builder: a `SitBuilder`
    * @child: (nullable): child object or %NULL for non-child tags
    * @tagname: the name of the tag
    * @data: user data created in custom_tag_start
    *
    * Similar to sit_buildable_parser_finished() but is
    * called once for each custom tag handled by the @buildable.
    */
  void          (* custom_finished)        (SitBuildable       *buildable,
                                            SitBuilder         *builder,
                                            GObject            *child,
                                            const char         *tagname,
                                            gpointer            data);
  void          (* parser_finished)        (SitBuildable       *buildable,
                                            SitBuilder         *builder);

  /**
   * SitBuildableIface::get_internal_child:
   * @buildable: a `SitBuildable`
   * @builder: a `SitBuilder`
   * @childname: name of child
   *
   * Retrieves the internal child called @childname of the @buildable object.
   *
   * Returns: (transfer none): the internal child of the buildable object
   */
  GObject *     (* get_internal_child)     (SitBuildable       *buildable,
                                            SitBuilder         *builder,
                                            const char         *childname);
};


SIT_AVAILABLE_IN_ALL
GType     sit_buildable_get_type               (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
const char * sit_buildable_get_buildable_id    (SitBuildable        *buildable);

SIT_AVAILABLE_IN_ALL
void          sit_buildable_parse_context_push              (SitBuildableParseContext *context,
                                                             const SitBuildableParser *parser,
                                                             gpointer                  user_data);
SIT_AVAILABLE_IN_ALL
gpointer      sit_buildable_parse_context_pop               (SitBuildableParseContext *context);
SIT_AVAILABLE_IN_ALL
const char *  sit_buildable_parse_context_get_element       (SitBuildableParseContext *context);
SIT_AVAILABLE_IN_ALL
GPtrArray    *sit_buildable_parse_context_get_element_stack (SitBuildableParseContext *context);
SIT_AVAILABLE_IN_ALL
void          sit_buildable_parse_context_get_position      (SitBuildableParseContext *context,
                                                             int                      *line_number,
                                                             int                      *char_number);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitBuildable, g_object_unref)

G_END_DECLS

