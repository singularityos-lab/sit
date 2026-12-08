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

#include <sit/sitbuilderscope.h>
#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_BUILDER                 (sit_builder_get_type ())
#define SIT_BUILDER(obj)                 (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_BUILDER, SitBuilder))
#define SIT_BUILDER_CLASS(klass)         (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_BUILDER, SitBuilderClass))
#define SIT_IS_BUILDER(obj)              (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_BUILDER))
#define SIT_IS_BUILDER_CLASS(klass)      (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_BUILDER))
#define SIT_BUILDER_GET_CLASS(obj)       (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_BUILDER, SitBuilderClass))

#define SIT_BUILDER_ERROR                (sit_builder_error_quark ())

typedef struct _SitBuilderClass   SitBuilderClass;

/**
 * SitBuilderError:
 * @SIT_BUILDER_ERROR_INVALID_TYPE_FUNCTION: A type-func attribute didn’t name
 *  a function that returns a `GType`.
 * @SIT_BUILDER_ERROR_UNHANDLED_TAG: The input contained a tag that `SitBuilder`
 *  can’t handle.
 * @SIT_BUILDER_ERROR_MISSING_ATTRIBUTE: An attribute that is required by
 *  `SitBuilder` was missing.
 * @SIT_BUILDER_ERROR_INVALID_ATTRIBUTE: `SitBuilder` found an attribute that
 *  it doesn’t understand.
 * @SIT_BUILDER_ERROR_INVALID_TAG: `SitBuilder` found a tag that
 *  it doesn’t understand.
 * @SIT_BUILDER_ERROR_MISSING_PROPERTY_VALUE: A required property value was
 *  missing.
 * @SIT_BUILDER_ERROR_INVALID_VALUE: `SitBuilder` couldn’t parse
 *  some attribute value.
 * @SIT_BUILDER_ERROR_VERSION_MISMATCH: The input file requires a newer version
 *  of SIT.
 * @SIT_BUILDER_ERROR_DUPLICATE_ID: An object id occurred twice.
 * @SIT_BUILDER_ERROR_OBJECT_TYPE_REFUSED: A specified object type is of the same type or
 *  derived from the type of the composite class being extended with builder XML.
 * @SIT_BUILDER_ERROR_TEMPLATE_MISMATCH: The wrong type was specified in a composite class’s template XML
 * @SIT_BUILDER_ERROR_INVALID_PROPERTY: The specified property is unknown for the object class.
 * @SIT_BUILDER_ERROR_INVALID_SIGNAL: The specified signal is unknown for the object class.
 * @SIT_BUILDER_ERROR_INVALID_ID: An object id is unknown.
 * @SIT_BUILDER_ERROR_INVALID_FUNCTION: A function could not be found. This often happens
 *   when symbols are set to be kept private. Compiling code with -rdynamic or using the
 *   `gmodule-export-2.0` pkgconfig module can fix this problem.
 *
 * Error codes that identify various errors that can occur while using
 * `SitBuilder`.
 */
typedef enum
{
  SIT_BUILDER_ERROR_INVALID_TYPE_FUNCTION,
  SIT_BUILDER_ERROR_UNHANDLED_TAG,
  SIT_BUILDER_ERROR_MISSING_ATTRIBUTE,
  SIT_BUILDER_ERROR_INVALID_ATTRIBUTE,
  SIT_BUILDER_ERROR_INVALID_TAG,
  SIT_BUILDER_ERROR_MISSING_PROPERTY_VALUE,
  SIT_BUILDER_ERROR_INVALID_VALUE,
  SIT_BUILDER_ERROR_VERSION_MISMATCH,
  SIT_BUILDER_ERROR_DUPLICATE_ID,
  SIT_BUILDER_ERROR_OBJECT_TYPE_REFUSED,
  SIT_BUILDER_ERROR_TEMPLATE_MISMATCH,
  SIT_BUILDER_ERROR_INVALID_PROPERTY,
  SIT_BUILDER_ERROR_INVALID_SIGNAL,
  SIT_BUILDER_ERROR_INVALID_ID,
  SIT_BUILDER_ERROR_INVALID_FUNCTION
} SitBuilderError;

SIT_AVAILABLE_IN_ALL
GQuark sit_builder_error_quark (void);

SIT_AVAILABLE_IN_ALL
GType        sit_builder_get_type                (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitBuilder*  sit_builder_new                     (void);

SIT_AVAILABLE_IN_ALL
gboolean     sit_builder_add_from_file           (SitBuilder    *builder,
                                                  const char    *filename,
                                                  GError       **error);
SIT_AVAILABLE_IN_ALL
gboolean     sit_builder_add_from_resource       (SitBuilder    *builder,
                                                  const char    *resource_path,
                                                  GError       **error);
SIT_AVAILABLE_IN_ALL
gboolean     sit_builder_add_from_string         (SitBuilder    *builder,
                                                  const char    *buffer,
                                                  gssize         length,
                                                  GError       **error);
SIT_AVAILABLE_IN_ALL
gboolean     sit_builder_add_objects_from_file   (SitBuilder    *builder,
                                                  const char    *filename,
                                                  const char   **object_ids,
                                                  GError       **error);
SIT_AVAILABLE_IN_ALL
gboolean     sit_builder_add_objects_from_resource(SitBuilder    *builder,
                                                  const char    *resource_path,
                                                  const char   **object_ids,
                                                  GError       **error);
SIT_AVAILABLE_IN_ALL
gboolean     sit_builder_add_objects_from_string (SitBuilder    *builder,
                                                  const char    *buffer,
                                                  gssize         length,
                                                  const char   **object_ids,
                                                  GError       **error);
SIT_AVAILABLE_IN_ALL
GObject*     sit_builder_get_object              (SitBuilder    *builder,
                                                  const char    *name);
SIT_AVAILABLE_IN_ALL
GSList*      sit_builder_get_objects             (SitBuilder    *builder);
SIT_AVAILABLE_IN_ALL
void         sit_builder_expose_object           (SitBuilder    *builder,
                                                  const char    *name,
                                                  GObject       *object);
SIT_AVAILABLE_IN_ALL
GObject *    sit_builder_get_current_object      (SitBuilder    *builder);
SIT_AVAILABLE_IN_ALL
void         sit_builder_set_current_object      (SitBuilder    *builder,
                                                  GObject       *current_object);
SIT_AVAILABLE_IN_ALL
void         sit_builder_set_translation_domain  (SitBuilder   	*builder,
                                                  const char   	*domain);
SIT_AVAILABLE_IN_ALL
const char * sit_builder_get_translation_domain  (SitBuilder   	*builder);
SIT_AVAILABLE_IN_ALL
SitBuilderScope *sit_builder_get_scope           (SitBuilder    *builder);
SIT_AVAILABLE_IN_ALL
void         sit_builder_set_scope               (SitBuilder    *builder,
                                                  SitBuilderScope *scope);
SIT_AVAILABLE_IN_ALL
GType        sit_builder_get_type_from_name      (SitBuilder   	*builder,
                                                  const char   	*type_name);

SIT_AVAILABLE_IN_ALL
gboolean     sit_builder_value_from_string       (SitBuilder    *builder,
						  GParamSpec   	*pspec,
                                                  const char   	*string,
                                                  GValue       	*value,
						  GError       **error);
SIT_AVAILABLE_IN_ALL
gboolean     sit_builder_value_from_string_type  (SitBuilder    *builder,
						  GType        	 type,
                                                  const char   	*string,
                                                  GValue       	*value,
						  GError       **error);
SIT_AVAILABLE_IN_ALL
SitBuilder * sit_builder_new_from_file           (const char    *filename);
SIT_AVAILABLE_IN_ALL
SitBuilder * sit_builder_new_from_resource       (const char    *resource_path);
SIT_AVAILABLE_IN_ALL
SitBuilder * sit_builder_new_from_string         (const char    *string,
                                                  gssize         length);

SIT_AVAILABLE_IN_ALL
GClosure *   sit_builder_create_closure          (SitBuilder    *builder,
                                                  const char    *function_name,
                                                  SitBuilderClosureFlags flags,
                                                  GObject       *object,
                                                  GError       **error);



/**
 * SIT_BUILDER_WARN_INVALID_CHILD_TYPE:
 * @object: the `SitBuildable` on which the warning occurred
 * @type: the unexpected type value
 *
 * This macro should be used to emit a warning about and unexpected @type value
 * in a `SitBuildable` add_child implementation.
 */
#define SIT_BUILDER_WARN_INVALID_CHILD_TYPE(object, type) \
  g_warning ("'%s' is not a valid child type of '%s'", type, g_type_name (G_OBJECT_TYPE (object)))

SIT_AVAILABLE_IN_ALL
gboolean  sit_builder_extend_with_template  (SitBuilder    *builder,
                                             GObject       *object,
                                             GType          template_type,
                                             const char    *buffer,
                                             gssize         length,
                                             GError       **error);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitBuilder, g_object_unref)

G_END_DECLS

