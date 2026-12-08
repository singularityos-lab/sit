/* sitaccessiblevalue.c: Accessible value
 *
 * Copyright 2020  GNOME Foundation
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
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
 * License along with this library; if not, see <http://www.gnu.org/licenses/>.
 */

/*< private >
 * SitAccessibleValue:
 *
 * SitAccessibleValue is a reference counted, generic container for values used
 * to represent the state and properties of a `SitAccessible` implementation.
 *
 * There are two kinds of accessible value types:
 *
 *  - hard coded, static values; GTK owns them, and their contents, and are
 *    guaranteed to exist for the duration of the application's life time
 *  - dynamic values; the accessible state owns the value and their contents,
 *    and they can be allocated and freed
 *
 * Typically, the former type of values is used for boolean, tristate, and
 * token value; the latter is used for numbers, strings, and token lists.
 *
 * For more information on the types of values, see the [WAI-ARIA](https://www.w3.org/WAI/PF/aria/states_and_properties#propcharacteristic_value)
 * reference.
 */

#include "config.h"

#include "sitaccessiblevalueprivate.h"

#include "sitaccessible.h"
#include "sitbuilderprivate.h"
#include "sitenums.h"
#include "sittypebuiltins.h"

#include <math.h>
#include <float.h>
#include <errno.h>

G_DEFINE_QUARK (gtk-accessible-value-error-quark, sit_accessible_value_error)

G_DEFINE_BOXED_TYPE (SitAccessibleValue, sit_accessible_value,
                     sit_accessible_value_ref,
                     sit_accessible_value_unref)

/*< private >
 * sit_accessible_value_alloc:
 * @value_class: a `SitAccessibleValueClass` structure
 *
 * Allocates a new `SitAccessibleValue` subclass using @value_class as the
 * type definition.
 *
 * Returns: (transfer full): the newly allocated `SitAccessibleValue`
 */
SitAccessibleValue *
sit_accessible_value_alloc (const SitAccessibleValueClass *value_class)
{
  g_return_val_if_fail (value_class != NULL, NULL);
  g_return_val_if_fail (value_class->instance_size >= sizeof (SitAccessibleValue), NULL);

  SitAccessibleValue *res = g_malloc0 (value_class->instance_size);

  /* We do not use grefcount, here, because we want to have statically
   * allocated SitAccessibleValue subclasses, and those cannot be initialized
   * with g_ref_count_init()
   */
  res->ref_count = 1;
  res->value_class = value_class;

  if (res->value_class->init != NULL)
    res->value_class->init (res);

  return res;
}

/*< private >
 * sit_accessible_value_ref:
 * @self: a `SitAccessibleValue`
 *
 * Acquires a reference on the given `SitAccessibleValue`.
 *
 * Returns: (transfer full): the value, with an additional reference
 */
SitAccessibleValue *
sit_accessible_value_ref (SitAccessibleValue *self)
{
  g_return_val_if_fail (self != NULL, NULL);

  self->ref_count += 1;

  return self;
}

/*< private >
 * sit_accessible_value_unref:
 * @self: (transfer full): a `SitAccessibleValue`
 *
 * Releases a reference on the given `SitAccessibleValue`.
 */
void
sit_accessible_value_unref (SitAccessibleValue *self)
{
  g_return_if_fail (self != NULL);

  self->ref_count -= 1;
  if (self->ref_count == 0)
    {
      if (self->value_class->finalize != NULL)
        self->value_class->finalize (self);

      g_free (self);
    }
}

/*< private >
 * sit_accessible_value_print:
 * @self: a `SitAccessibleValue`
 * @buffer: a `GString`
 *
 * Prints the contents of a `SitAccessibleValue` into the given @buffer.
 */
void
sit_accessible_value_print (const SitAccessibleValue *self,
                            GString                  *buffer)
{
  g_return_if_fail (self != NULL);
  g_return_if_fail (buffer != NULL);

  if (self->value_class->print != NULL)
    self->value_class->print (self, buffer);
}

/*< private >
 * sit_accessible_value_to_string:
 * @self: a `SitAccessibleValue`
 *
 * Fills a string with the contents of the given `SitAccessibleValue`.
 *
 * Returns: (transfer full): a string with the contents of the value
 */
char *
sit_accessible_value_to_string (const SitAccessibleValue *self)
{
  g_return_val_if_fail (self != NULL, NULL);

  GString *buffer = g_string_new (NULL);

  sit_accessible_value_print (self, buffer);

  return g_string_free (buffer, FALSE);
}

/*< private >
 * sit_accessible_value_equal:
 * @value_a: (nullable): the first `SitAccessibleValue`
 * @value_b: (nullable): the second `SitAccessibleValue`
 *
 * Checks whether @value_a and @value_b are equal.
 *
 * This function is %NULL-safe.
 *
 * Returns: %TRUE if the given `SitAccessibleValue` instances are equal,
 *   and %FALSE otherwise
 */
gboolean
sit_accessible_value_equal (const SitAccessibleValue *value_a,
                            const SitAccessibleValue *value_b)
{
  if (value_a == value_b)
    return TRUE;

  if (value_a == NULL || value_b == NULL)
    return FALSE;

  if (value_a->value_class != value_b->value_class)
    return FALSE;

  if (value_a->value_class->equal == NULL)
    return FALSE;

  return value_a->value_class->equal (value_a, value_b);
}

/* {{{ Basic allocated types */

typedef struct {
  SitAccessibleValue parent;

  int value;
} SitIntAccessibleValue;

static gboolean
sit_int_accessible_value_equal (const SitAccessibleValue *value_a,
                                const SitAccessibleValue *value_b)
{
  const SitIntAccessibleValue *self_a = (SitIntAccessibleValue *) value_a;
  const SitIntAccessibleValue *self_b = (SitIntAccessibleValue *) value_b;

  return self_a->value == self_b->value;
}

static void
sit_int_accessible_value_print (const SitAccessibleValue *value,
                                GString                  *buffer)
{
  const SitIntAccessibleValue *self = (SitIntAccessibleValue *) value;

  g_string_append_printf (buffer, "%d", self->value);
}

static const SitAccessibleValueClass SIT_INT_ACCESSIBLE_VALUE = {
  .type = SIT_ACCESSIBLE_VALUE_TYPE_INTEGER,
  .type_name = "SitIntAccessibleValue",
  .instance_size = sizeof (SitIntAccessibleValue),
  .equal = sit_int_accessible_value_equal,
  .print = sit_int_accessible_value_print,
};

SitAccessibleValue *
sit_int_accessible_value_new (int value)
{
  SitAccessibleValue *res = sit_accessible_value_alloc (&SIT_INT_ACCESSIBLE_VALUE);

  /* XXX: Possible optimization: statically allocate the first N values
   *      and hand out references to them, instead of dynamically
   *      allocating a new SitAccessibleValue instance. Needs some profiling
   *      to figure out the common integer values used by large applications
   */
  SitIntAccessibleValue *self = (SitIntAccessibleValue *) res;
  self->value = value;

  return res;
}

int
sit_int_accessible_value_get (const SitAccessibleValue *value)
{
  SitIntAccessibleValue *self = (SitIntAccessibleValue *) value;

  g_return_val_if_fail (value != NULL, 0);
  g_return_val_if_fail (value->value_class == &SIT_INT_ACCESSIBLE_VALUE, 0);

  return self->value;
}

typedef struct {
  SitAccessibleValue parent;

  double value;
} SitNumberAccessibleValue;

static gboolean
sit_number_accessible_value_equal (const SitAccessibleValue *value_a,
                                   const SitAccessibleValue *value_b)
{
  const SitNumberAccessibleValue *self_a = (SitNumberAccessibleValue *) value_a;
  const SitNumberAccessibleValue *self_b = (SitNumberAccessibleValue *) value_b;

  return G_APPROX_VALUE (self_a->value, self_b->value, 0.001);
}

static void
sit_number_accessible_value_print (const SitAccessibleValue *value,
                                   GString                  *buffer)
{
  const SitNumberAccessibleValue *self = (SitNumberAccessibleValue *) value;

  g_string_append_printf (buffer, "%g", self->value);
}

static const SitAccessibleValueClass SIT_NUMBER_ACCESSIBLE_VALUE = {
  .type = SIT_ACCESSIBLE_VALUE_TYPE_NUMBER,
  .type_name = "SitNumberAccessibleValue",
  .instance_size = sizeof (SitNumberAccessibleValue),
  .equal = sit_number_accessible_value_equal,
  .print = sit_number_accessible_value_print,
};

SitAccessibleValue *
sit_number_accessible_value_new (double value)
{
  SitAccessibleValue *res = sit_accessible_value_alloc (&SIT_NUMBER_ACCESSIBLE_VALUE);

  SitNumberAccessibleValue *self = (SitNumberAccessibleValue *) res;
  self->value = value;

  return res;
}

double
sit_number_accessible_value_get (const SitAccessibleValue *value)
{
  SitNumberAccessibleValue *self = (SitNumberAccessibleValue *) value;

  g_return_val_if_fail (value != NULL, 0);
  g_return_val_if_fail (value->value_class == &SIT_NUMBER_ACCESSIBLE_VALUE, 0);

  return self->value;
}

typedef struct {
  SitAccessibleValue parent;

  char *value;
  gsize length;
} SitStringAccessibleValue;

static void
sit_string_accessible_value_finalize (SitAccessibleValue *value)
{
  SitStringAccessibleValue *self = (SitStringAccessibleValue *) value;

  g_free (self->value);
}

static gboolean
sit_string_accessible_value_equal (const SitAccessibleValue *value_a,
                                   const SitAccessibleValue *value_b)
{
  const SitStringAccessibleValue *self_a = (SitStringAccessibleValue *) value_a;
  const SitStringAccessibleValue *self_b = (SitStringAccessibleValue *) value_b;

  if (self_a->length != self_b->length)
    return FALSE;

  return g_strcmp0 (self_a->value, self_b->value) == 0;
}

static void
sit_string_accessible_value_print (const SitAccessibleValue *value,
                                   GString                  *buffer)
{
  const SitStringAccessibleValue *self = (SitStringAccessibleValue *) value;

  g_string_append (buffer, self->value);
}

static const SitAccessibleValueClass SIT_STRING_ACCESSIBLE_VALUE = {
  .type = SIT_ACCESSIBLE_VALUE_TYPE_STRING,
  .type_name = "SitStringAccessibleValue",
  .instance_size = sizeof (SitStringAccessibleValue),
  .finalize = sit_string_accessible_value_finalize,
  .equal = sit_string_accessible_value_equal,
  .print = sit_string_accessible_value_print,
};

SitAccessibleValue *
sit_string_accessible_value_new (const char *str)
{
  SitAccessibleValue *res = sit_accessible_value_alloc (&SIT_STRING_ACCESSIBLE_VALUE);

  SitStringAccessibleValue *self = (SitStringAccessibleValue *) res;

  self->value = g_strdup (str);
  self->length = strlen (str);

  return res;
}

const char *
sit_string_accessible_value_get (const SitAccessibleValue *value)
{
  SitStringAccessibleValue *self = (SitStringAccessibleValue *) value;

  g_return_val_if_fail (value != NULL, 0);
  g_return_val_if_fail (value->value_class == &SIT_STRING_ACCESSIBLE_VALUE, 0);

  return self->value;
}

typedef struct {
  SitAccessibleValue parent;

  SitAccessible *ref;
} SitReferenceAccessibleValue;

static void
remove_weak_ref (gpointer  data,
                 GObject  *old_reference)
{
  SitReferenceAccessibleValue *self = data;

  self->ref = NULL;
}

static void
sit_reference_accessible_value_finalize (SitAccessibleValue *value)
{
  SitReferenceAccessibleValue *self = (SitReferenceAccessibleValue *) value;

  if (self->ref != NULL)
    g_object_weak_unref (G_OBJECT (self->ref), remove_weak_ref, self);
}

static gboolean
sit_reference_accessible_value_equal (const SitAccessibleValue *value_a,
                                      const SitAccessibleValue *value_b)
{
  const SitReferenceAccessibleValue *self_a = (SitReferenceAccessibleValue *) value_a;
  const SitReferenceAccessibleValue *self_b = (SitReferenceAccessibleValue *) value_b;

  return self_a->ref == self_b->ref;
}

static void
sit_reference_accessible_value_print (const SitAccessibleValue *value,
                                      GString                  *buffer)
{
  const SitReferenceAccessibleValue *self = (SitReferenceAccessibleValue *) value;

  if (self->ref != NULL)
    {
      g_string_append_printf (buffer, "%s<%p>",
                              G_OBJECT_TYPE_NAME (self->ref),
                              self->ref);
    }
  else
    {
      g_string_append (buffer, "<null>");
    }
}

static const SitAccessibleValueClass SIT_REFERENCE_ACCESSIBLE_VALUE = {
  .type = SIT_ACCESSIBLE_VALUE_TYPE_REFERENCE,
  .type_name = "SitReferenceAccessibleValue",
  .instance_size = sizeof (SitReferenceAccessibleValue),
  .finalize = sit_reference_accessible_value_finalize,
  .equal = sit_reference_accessible_value_equal,
  .print = sit_reference_accessible_value_print,
};

SitAccessibleValue *
sit_reference_accessible_value_new (SitAccessible *ref)
{
  g_return_val_if_fail (SIT_IS_ACCESSIBLE (ref), NULL);

  SitAccessibleValue *res = sit_accessible_value_alloc (&SIT_REFERENCE_ACCESSIBLE_VALUE);

  SitReferenceAccessibleValue *self = (SitReferenceAccessibleValue *) res;

  self->ref = ref;
  g_object_weak_ref (G_OBJECT (self->ref), remove_weak_ref, self);

  return res;
}

SitAccessible *
sit_reference_accessible_value_get (const SitAccessibleValue *value)
{
  SitReferenceAccessibleValue *self = (SitReferenceAccessibleValue *) value;

  g_return_val_if_fail (value != NULL, 0);
  g_return_val_if_fail (value->value_class == &SIT_REFERENCE_ACCESSIBLE_VALUE, 0);

  return self->ref;
}

typedef struct {
  SitAccessibleValue parent;

  GList *refs;
} SitReferenceListAccessibleValue;

static void
remove_weak_ref_from_list (gpointer  data,
                           GObject  *old_reference)
{
  SitReferenceListAccessibleValue *self = data;

  GList *item = g_list_find (self->refs, old_reference);

  if (item != NULL)
    {
      self->refs = g_list_remove_link (self->refs, item);
      g_list_free (item);
    }
}

static void
sit_reference_list_accessible_value_finalize (SitAccessibleValue *value)
{
  SitReferenceListAccessibleValue *self = (SitReferenceListAccessibleValue *) value;

  for (GList *l = self->refs; l != NULL; l = l->next)
    {
      if (l->data != NULL)
        g_object_weak_unref (G_OBJECT (l->data), remove_weak_ref_from_list, self);
    }

  g_list_free (self->refs);
}

static gboolean
sit_reference_list_accessible_value_equal (const SitAccessibleValue *value_a,
                                           const SitAccessibleValue *value_b)
{
  const SitReferenceListAccessibleValue *self_a = (SitReferenceListAccessibleValue *) value_a;
  const SitReferenceListAccessibleValue *self_b = (SitReferenceListAccessibleValue *) value_b;

  if (g_list_length (self_a->refs) != g_list_length (self_b->refs))
    return FALSE;

  for (GList *l = self_a->refs; l != NULL; l = l->next)
    {
      if (g_list_find (self_b->refs, l->data) == NULL)
        return FALSE;
    }

  return TRUE;
}

static void
sit_reference_list_accessible_value_print (const SitAccessibleValue *value,
                                           GString                  *buffer)
{
  const SitReferenceListAccessibleValue *self = (SitReferenceListAccessibleValue *) value;

  if (self->refs == NULL)
    {
      g_string_append (buffer, "<null>");
      return;
    }

  for (GList *l = self->refs; l != NULL; l = l->next)
    {
      g_string_append_printf (buffer, "%s<%p>",
                              G_OBJECT_TYPE_NAME (l->data),
                              l->data);
    }
}

static const SitAccessibleValueClass SIT_REFERENCE_LIST_ACCESSIBLE_VALUE = {
  .type = SIT_ACCESSIBLE_VALUE_TYPE_REFERENCE_LIST,
  .type_name = "SitReferenceListAccessibleValue",
  .instance_size = sizeof (SitReferenceListAccessibleValue),
  .finalize = sit_reference_list_accessible_value_finalize,
  .equal = sit_reference_list_accessible_value_equal,
  .print = sit_reference_list_accessible_value_print,
};

/*< private >
 * sit_reference_list_accessible_value_new:
 * @value: (element-type SitAccessible) (transfer full): a list of accessible objects
 *
 * Creates a new `SitAccessible` that stores a list of references
 * to `SitAccessible` objects.
 *
 * Returns: (transfer full): the newly created `SitAccessible`
 */
SitAccessibleValue *
sit_reference_list_accessible_value_new (GList *value)
{
  SitAccessibleValue *res = sit_accessible_value_alloc (&SIT_REFERENCE_LIST_ACCESSIBLE_VALUE);

  SitReferenceListAccessibleValue *self = (SitReferenceListAccessibleValue *) res;

  self->refs = value;
  if (self->refs != NULL)
    {
      for (GList *l = self->refs; l != NULL; l = l->next)
        g_object_weak_ref (l->data, remove_weak_ref_from_list, self);
    }

  return res;
}

GList *
sit_reference_list_accessible_value_get (const SitAccessibleValue *value)
{
  SitReferenceListAccessibleValue *self = (SitReferenceListAccessibleValue *) value;

  g_return_val_if_fail (value != NULL, 0);
  g_return_val_if_fail (value->value_class == &SIT_REFERENCE_LIST_ACCESSIBLE_VALUE, 0);

  return self->refs;
}

void
sit_reference_list_accessible_value_append (SitAccessibleValue *value,
                                            SitAccessible      *ref)
{
  SitReferenceListAccessibleValue *self = (SitReferenceListAccessibleValue *) value;

  g_return_if_fail (value != NULL);
  g_return_if_fail (value->value_class == &SIT_REFERENCE_LIST_ACCESSIBLE_VALUE);

  if (g_list_find (self->refs, ref) != NULL)
    return;

  self->refs = g_list_append (self->refs, ref);

  g_object_weak_ref (G_OBJECT (ref), remove_weak_ref_from_list, self);
}

void
sit_reference_list_accessible_value_remove (SitAccessibleValue *value,
                                            SitAccessible      *ref)
{
  SitReferenceListAccessibleValue *self = (SitReferenceListAccessibleValue *) value;

  g_return_if_fail (value != NULL);
  g_return_if_fail (value->value_class == &SIT_REFERENCE_LIST_ACCESSIBLE_VALUE);

  if (g_list_find (self->refs, ref) == NULL)
    {
      g_warning ("Trying to remove accessible '%s', but it cannot be found in "
                 "the reference list %p",
                 G_OBJECT_TYPE_NAME (ref),
                 value);
      return;
    }

  self->refs = g_list_remove (self->refs, ref);

  g_object_weak_unref (G_OBJECT (ref), remove_weak_ref_from_list, self);
}

/* }}} */

/* {{{ Collection API */

typedef enum {
  SIT_ACCESSIBLE_COLLECT_INVALID = -1,

  /* true/false */
  SIT_ACCESSIBLE_COLLECT_BOOLEAN = 0,

  /* true/false/mixed/undefined */
  SIT_ACCESSIBLE_COLLECT_TRISTATE,

  /* one token */
  SIT_ACCESSIBLE_COLLECT_TOKEN,

  /* integer number */
  SIT_ACCESSIBLE_COLLECT_INTEGER,

  /* real number */
  SIT_ACCESSIBLE_COLLECT_NUMBER,

  /* string */
  SIT_ACCESSIBLE_COLLECT_STRING,

  /* reference */
  SIT_ACCESSIBLE_COLLECT_REFERENCE,

  /* references list */
  SIT_ACCESSIBLE_COLLECT_REFERENCE_LIST,

  /* allows collecting SIT_ACCESSIBLE_VALUE_UNDEFINED; implied
   * by SIT_ACCESSIBLE_COLLECT_TRISTATE
   */
  SIT_ACCESSIBLE_COLLECT_UNDEFINED = 1 << 16
} SitAccessibleCollectType;

typedef struct {
  int value;
  SitAccessibleCollectType ctype;
  const char *name;

  /* The constructor and getter will be derived by the
   * @ctype field and by the collected value, except for the
   * SIT_ACCESSIBLE_COLLECT_TOKEN collection type. You can
   * override the default ones by filling out these two
   * pointers
   */
  GCallback ctor;
  GCallback getter;
  GCallback parser;
  GCallback init_value;
} SitAccessibleCollect;

static const SitAccessibleCollect collect_states[] = {
  [SIT_ACCESSIBLE_STATE_BUSY] = {
    .value = SIT_ACCESSIBLE_STATE_BUSY,
    .ctype = SIT_ACCESSIBLE_COLLECT_BOOLEAN,
    .name = "busy"
  },
  [SIT_ACCESSIBLE_STATE_CHECKED] = {
    .value = SIT_ACCESSIBLE_STATE_CHECKED,
    .ctype = SIT_ACCESSIBLE_COLLECT_TRISTATE,
    .name = "checked"
  },
  [SIT_ACCESSIBLE_STATE_DISABLED] = {
    .value = SIT_ACCESSIBLE_STATE_DISABLED,
    .ctype = SIT_ACCESSIBLE_COLLECT_BOOLEAN,
    .name = "disabled"
  },
  [SIT_ACCESSIBLE_STATE_EXPANDED] = {
    .value = SIT_ACCESSIBLE_STATE_EXPANDED,
    .ctype = SIT_ACCESSIBLE_COLLECT_BOOLEAN | SIT_ACCESSIBLE_COLLECT_UNDEFINED,
    .name = "expanded"
  },
  [SIT_ACCESSIBLE_STATE_HIDDEN] = {
    .value = SIT_ACCESSIBLE_STATE_HIDDEN,
    .ctype = SIT_ACCESSIBLE_COLLECT_BOOLEAN,
    .name = "hidden"
  },
  [SIT_ACCESSIBLE_STATE_INVALID] = {
    .value = SIT_ACCESSIBLE_STATE_INVALID,
    .ctype = SIT_ACCESSIBLE_COLLECT_TOKEN,
    .name = "invalid",
    .ctor = (GCallback) sit_invalid_accessible_value_new,
    .getter = (GCallback) sit_invalid_accessible_value_get,
    .parser = (GCallback) sit_invalid_accessible_value_parse,
    .init_value = (GCallback) sit_invalid_accessible_value_init_value,
  },
  [SIT_ACCESSIBLE_STATE_PRESSED] = {
    .value = SIT_ACCESSIBLE_STATE_PRESSED,
    .ctype = SIT_ACCESSIBLE_COLLECT_TRISTATE,
    .name = "pressed"
  },
  [SIT_ACCESSIBLE_STATE_SELECTED] = {
    .value = SIT_ACCESSIBLE_STATE_SELECTED,
    .ctype = SIT_ACCESSIBLE_COLLECT_BOOLEAN | SIT_ACCESSIBLE_COLLECT_UNDEFINED,
    .name = "selected"
  },
  [SIT_ACCESSIBLE_STATE_VISITED] = {
    .value = SIT_ACCESSIBLE_STATE_VISITED,
    .ctype = SIT_ACCESSIBLE_COLLECT_BOOLEAN|SIT_ACCESSIBLE_COLLECT_UNDEFINED,
    .name = "visited"
  }
};

/* § 6.6.1 Widget attributes */
static const SitAccessibleCollect collect_props[] = {
  [SIT_ACCESSIBLE_PROPERTY_AUTOCOMPLETE] = {
    .value = SIT_ACCESSIBLE_PROPERTY_AUTOCOMPLETE,
    .ctype = SIT_ACCESSIBLE_COLLECT_TOKEN,
    .name = "autocomplete",
    .ctor = (GCallback) sit_autocomplete_accessible_value_new,
    .getter = (GCallback) sit_autocomplete_accessible_value_get,
    .parser = (GCallback) sit_autocomplete_accessible_value_parse,
    .init_value = (GCallback) sit_autocomplete_accessible_value_init_value,
  },
  [SIT_ACCESSIBLE_PROPERTY_DESCRIPTION] = {
    .value = SIT_ACCESSIBLE_PROPERTY_DESCRIPTION,
    .ctype = SIT_ACCESSIBLE_COLLECT_STRING,
    .name = "description"
  },
  [SIT_ACCESSIBLE_PROPERTY_HAS_POPUP] = {
    .value = SIT_ACCESSIBLE_PROPERTY_HAS_POPUP,
    .ctype = SIT_ACCESSIBLE_COLLECT_BOOLEAN,
    .name = "haspopup"
  },
  [SIT_ACCESSIBLE_PROPERTY_KEY_SHORTCUTS] = {
    .value = SIT_ACCESSIBLE_PROPERTY_KEY_SHORTCUTS,
    .ctype = SIT_ACCESSIBLE_COLLECT_STRING,
    .name = "keyshortcuts"
  },
  [SIT_ACCESSIBLE_PROPERTY_LABEL] = {
    .value = SIT_ACCESSIBLE_PROPERTY_LABEL,
    .ctype = SIT_ACCESSIBLE_COLLECT_STRING,
    .name = "label"
  },
  [SIT_ACCESSIBLE_PROPERTY_LEVEL] = {
    .value = SIT_ACCESSIBLE_PROPERTY_LEVEL,
    .ctype = SIT_ACCESSIBLE_COLLECT_INTEGER,
    .name = "level"
  },
  [SIT_ACCESSIBLE_PROPERTY_MODAL] = {
    .value = SIT_ACCESSIBLE_PROPERTY_MODAL,
    .ctype = SIT_ACCESSIBLE_COLLECT_BOOLEAN,
    .name = "modal"
  },
  [SIT_ACCESSIBLE_PROPERTY_MULTI_LINE] = {
    .value = SIT_ACCESSIBLE_PROPERTY_MULTI_LINE,
    .ctype = SIT_ACCESSIBLE_COLLECT_BOOLEAN,
    .name = "multiline"
  },
  [SIT_ACCESSIBLE_PROPERTY_MULTI_SELECTABLE] = {
    .value = SIT_ACCESSIBLE_PROPERTY_MULTI_SELECTABLE,
    .ctype = SIT_ACCESSIBLE_COLLECT_BOOLEAN,
    .name = "multiselectable"
  },
  /* "orientation" is a bit special; it maps to SitOrientation, but it
   * can also be "undefined". This means we need to override constructor
   * and getter, in order to properly handle SIT_ACCESSIBLE_VALUE_UNDEFINED
   */
  [SIT_ACCESSIBLE_PROPERTY_ORIENTATION] = {
    .value = SIT_ACCESSIBLE_PROPERTY_ORIENTATION,
    .ctype = SIT_ACCESSIBLE_COLLECT_TOKEN | SIT_ACCESSIBLE_COLLECT_UNDEFINED,
    .name = "orientation",
    .ctor = (GCallback) sit_orientation_accessible_value_new,
    .getter = (GCallback) sit_orientation_accessible_value_get,
    .parser = (GCallback) sit_orientation_accessible_value_parse,
    .init_value = (GCallback) sit_orientation_accessible_value_init_value,
  },
  [SIT_ACCESSIBLE_PROPERTY_PLACEHOLDER] = {
    .value = SIT_ACCESSIBLE_PROPERTY_PLACEHOLDER,
    .ctype = SIT_ACCESSIBLE_COLLECT_STRING,
    .name = "placeholder"
  },
  [SIT_ACCESSIBLE_PROPERTY_READ_ONLY] = {
    .value = SIT_ACCESSIBLE_PROPERTY_READ_ONLY,
    .ctype = SIT_ACCESSIBLE_COLLECT_BOOLEAN,
    .name = "readonly"
  },
  [SIT_ACCESSIBLE_PROPERTY_REQUIRED] = {
    .value = SIT_ACCESSIBLE_PROPERTY_REQUIRED,
    .ctype = SIT_ACCESSIBLE_COLLECT_BOOLEAN,
    .name = "required"
  },
  [SIT_ACCESSIBLE_PROPERTY_ROLE_DESCRIPTION] = {
    .value = SIT_ACCESSIBLE_PROPERTY_ROLE_DESCRIPTION,
    .ctype = SIT_ACCESSIBLE_COLLECT_STRING,
    .name = "roledescription"
  },
  [SIT_ACCESSIBLE_PROPERTY_SORT] = {
    .value = SIT_ACCESSIBLE_PROPERTY_SORT,
    .ctype = SIT_ACCESSIBLE_COLLECT_TOKEN,
    .name = "sort",
    .ctor = (GCallback) sit_sort_accessible_value_new,
    .getter = (GCallback) sit_sort_accessible_value_get,
    .parser = (GCallback) sit_sort_accessible_value_parse,
    .init_value = (GCallback) sit_sort_accessible_value_init_value,
  },
  [SIT_ACCESSIBLE_PROPERTY_VALUE_MAX] = {
    .value = SIT_ACCESSIBLE_PROPERTY_VALUE_MAX,
    .ctype = SIT_ACCESSIBLE_COLLECT_NUMBER,
    .name = "valuemax"
  },
  [SIT_ACCESSIBLE_PROPERTY_VALUE_MIN] = {
    .value = SIT_ACCESSIBLE_PROPERTY_VALUE_MIN,
    .ctype = SIT_ACCESSIBLE_COLLECT_NUMBER,
    .name = "valuemin"
  },
  [SIT_ACCESSIBLE_PROPERTY_VALUE_NOW] = {
    .value = SIT_ACCESSIBLE_PROPERTY_VALUE_NOW,
    .ctype = SIT_ACCESSIBLE_COLLECT_NUMBER,
    .name = "valuenow"
  },
  [SIT_ACCESSIBLE_PROPERTY_VALUE_TEXT] = {
    .value = SIT_ACCESSIBLE_PROPERTY_VALUE_TEXT,
    .ctype = SIT_ACCESSIBLE_COLLECT_STRING,
    .name = "valuetext"
  },
  [SIT_ACCESSIBLE_PROPERTY_HELP_TEXT] = {
    .value = SIT_ACCESSIBLE_PROPERTY_HELP_TEXT,
    .ctype = SIT_ACCESSIBLE_COLLECT_STRING,
    .name = "helptext"
  },
};

/* § 6.6.4 Relationship Attributes */
static const SitAccessibleCollect collect_rels[] = {
  [SIT_ACCESSIBLE_RELATION_ACTIVE_DESCENDANT] = {
    .value = SIT_ACCESSIBLE_RELATION_ACTIVE_DESCENDANT,
    .ctype = SIT_ACCESSIBLE_COLLECT_REFERENCE,
    .name = "activedescendant"
  },
  [SIT_ACCESSIBLE_RELATION_COL_COUNT] = {
    .value = SIT_ACCESSIBLE_RELATION_COL_COUNT,
    .ctype = SIT_ACCESSIBLE_COLLECT_INTEGER,
    .name = "colcount"
  },
  [SIT_ACCESSIBLE_RELATION_COL_INDEX] = {
    .value = SIT_ACCESSIBLE_RELATION_COL_INDEX,
    .ctype = SIT_ACCESSIBLE_COLLECT_INTEGER,
    .name = "colindex"
  },
  [SIT_ACCESSIBLE_RELATION_COL_INDEX_TEXT] = {
    .value = SIT_ACCESSIBLE_RELATION_COL_INDEX_TEXT,
    .ctype = SIT_ACCESSIBLE_COLLECT_STRING,
    .name = "colindextext"
  },
  [SIT_ACCESSIBLE_RELATION_COL_SPAN] = {
    .value = SIT_ACCESSIBLE_RELATION_COL_SPAN,
    .ctype = SIT_ACCESSIBLE_COLLECT_INTEGER,
    .name = "colspan"
  },
  [SIT_ACCESSIBLE_RELATION_CONTROLS] = {
    .value = SIT_ACCESSIBLE_RELATION_CONTROLS,
    .ctype = SIT_ACCESSIBLE_COLLECT_REFERENCE_LIST,
    .name = "controls"
  },
  [SIT_ACCESSIBLE_RELATION_DESCRIBED_BY] = {
    .value = SIT_ACCESSIBLE_RELATION_DESCRIBED_BY,
    .ctype = SIT_ACCESSIBLE_COLLECT_REFERENCE_LIST,
    .name = "describedby"
  },
  [SIT_ACCESSIBLE_RELATION_DETAILS] = {
    .value = SIT_ACCESSIBLE_RELATION_DETAILS,
    .ctype = SIT_ACCESSIBLE_COLLECT_REFERENCE_LIST,
    .name = "details"
  },
  [SIT_ACCESSIBLE_RELATION_ERROR_MESSAGE] = {
    .value = SIT_ACCESSIBLE_RELATION_ERROR_MESSAGE,
    .ctype = SIT_ACCESSIBLE_COLLECT_REFERENCE_LIST,
    .name = "errormessage"
  },
  [SIT_ACCESSIBLE_RELATION_FLOW_TO] = {
    .value = SIT_ACCESSIBLE_RELATION_FLOW_TO,
    .ctype = SIT_ACCESSIBLE_COLLECT_REFERENCE_LIST,
    .name = "flowto"
  },
  [SIT_ACCESSIBLE_RELATION_LABELLED_BY] = {
    .value = SIT_ACCESSIBLE_RELATION_LABELLED_BY,
    .ctype = SIT_ACCESSIBLE_COLLECT_REFERENCE_LIST,
    .name = "labelledby"
  },
  [SIT_ACCESSIBLE_RELATION_OWNS] = {
    .value = SIT_ACCESSIBLE_RELATION_OWNS,
    .ctype = SIT_ACCESSIBLE_COLLECT_REFERENCE_LIST,
    .name = "owns"
  },
  [SIT_ACCESSIBLE_RELATION_POS_IN_SET] = {
    .value = SIT_ACCESSIBLE_RELATION_POS_IN_SET,
    .ctype = SIT_ACCESSIBLE_COLLECT_INTEGER,
    .name = "posinset"
  },
  [SIT_ACCESSIBLE_RELATION_ROW_COUNT] = {
    .value = SIT_ACCESSIBLE_RELATION_ROW_COUNT,
    .ctype = SIT_ACCESSIBLE_COLLECT_INTEGER,
    .name = "rowcount"
  },
  [SIT_ACCESSIBLE_RELATION_ROW_INDEX] = {
    .value = SIT_ACCESSIBLE_RELATION_ROW_INDEX,
    .ctype = SIT_ACCESSIBLE_COLLECT_INTEGER,
    .name = "rowindex"
  },
  [SIT_ACCESSIBLE_RELATION_ROW_INDEX_TEXT] = {
    .value = SIT_ACCESSIBLE_RELATION_ROW_INDEX_TEXT,
    .ctype = SIT_ACCESSIBLE_COLLECT_STRING,
    .name = "rowindextext"
  },
  [SIT_ACCESSIBLE_RELATION_ROW_SPAN] = {
    .value = SIT_ACCESSIBLE_RELATION_ROW_SPAN,
    .ctype = SIT_ACCESSIBLE_COLLECT_INTEGER,
    .name = "rowspan"
  },
  [SIT_ACCESSIBLE_RELATION_SET_SIZE] = {
    .value = SIT_ACCESSIBLE_RELATION_SET_SIZE,
    .ctype = SIT_ACCESSIBLE_COLLECT_INTEGER,
    .name = "setsize"
  },
  [SIT_ACCESSIBLE_RELATION_LABEL_FOR] = {
    .value = SIT_ACCESSIBLE_RELATION_LABEL_FOR,
    .ctype = SIT_ACCESSIBLE_COLLECT_REFERENCE_LIST,
    .name = "labelfor"
  },
  [SIT_ACCESSIBLE_RELATION_DESCRIPTION_FOR] = {
    .value = SIT_ACCESSIBLE_RELATION_DESCRIPTION_FOR,
    .ctype = SIT_ACCESSIBLE_COLLECT_REFERENCE_LIST,
    .name = "descriptionfor"
  },
  [SIT_ACCESSIBLE_RELATION_CONTROLLED_BY] = {
    .value = SIT_ACCESSIBLE_RELATION_CONTROLLED_BY,
    .ctype = SIT_ACCESSIBLE_COLLECT_REFERENCE_LIST,
    .name = "controlledby"
  },
  [SIT_ACCESSIBLE_RELATION_DETAILS_FOR] = {
    .value = SIT_ACCESSIBLE_RELATION_DETAILS_FOR,
    .ctype = SIT_ACCESSIBLE_COLLECT_REFERENCE_LIST,
    .name = "detailsfor"
  },
  [SIT_ACCESSIBLE_RELATION_ERROR_MESSAGE_FOR] = {
    .value = SIT_ACCESSIBLE_RELATION_ERROR_MESSAGE_FOR,
    .ctype = SIT_ACCESSIBLE_COLLECT_REFERENCE_LIST,
    .name = "errormessagefor"
  },
  [SIT_ACCESSIBLE_RELATION_FLOW_FROM] = {
    .value = SIT_ACCESSIBLE_RELATION_FLOW_FROM,
    .ctype = SIT_ACCESSIBLE_COLLECT_REFERENCE_LIST,
    .name = "flowfrom"
  },
};

typedef SitAccessibleValue * (* SitAccessibleValueBooleanCtor)  (gboolean value);
typedef SitAccessibleValue * (* SitAccessibleValueIntCtor)      (int value);
typedef SitAccessibleValue * (* SitAccessibleValueTristateCtor) (int value);
typedef SitAccessibleValue * (* SitAccessibleValueEnumCtor)     (int value);
typedef SitAccessibleValue * (* SitAccessibleValueNumberCtor)   (double value);
typedef SitAccessibleValue * (* SitAccessibleValueStringCtor)   (const char *value);
typedef SitAccessibleValue * (* SitAccessibleValueRefCtor)      (SitAccessible *value);
typedef SitAccessibleValue * (* SitAccessibleValueRefListCtor)  (GList *value);

typedef SitAccessibleValue * (* SitAccessibleValueEnumParser)   (const char  *str,
                                                                 gsize        len,
                                                                 GError     **error);
typedef void                 (* SitAccessibleValueEnumInit)     (GValue      *value);

/*< private >
 * sit_accessible_value_get_default_for_state:
 * @state: a `SitAccessibleState`
 *
 * Retrieves the `SitAccessibleValue` that contains the default for the
 * given @state.
 *
 * Returns: (transfer full): the `SitAccessibleValue`
 */
SitAccessibleValue *
sit_accessible_value_get_default_for_state (SitAccessibleState state)
{
  const SitAccessibleCollect *cstate = &collect_states[state];

  g_return_val_if_fail (state <= SIT_ACCESSIBLE_STATE_VISITED, NULL);

  switch (cstate->value)
    {
    case SIT_ACCESSIBLE_STATE_BUSY:
    case SIT_ACCESSIBLE_STATE_DISABLED:
    case SIT_ACCESSIBLE_STATE_HIDDEN:
      return sit_boolean_accessible_value_new (FALSE);

    case SIT_ACCESSIBLE_STATE_CHECKED:
    case SIT_ACCESSIBLE_STATE_EXPANDED:
    case SIT_ACCESSIBLE_STATE_PRESSED:
    case SIT_ACCESSIBLE_STATE_SELECTED:
    case SIT_ACCESSIBLE_STATE_VISITED:
      return sit_undefined_accessible_value_new ();

    case SIT_ACCESSIBLE_STATE_INVALID:
      return sit_invalid_accessible_value_new (SIT_ACCESSIBLE_INVALID_FALSE);

    default:
      g_critical ("Unknown value for accessible state “%s”", cstate->name);
      break;
    }

  return NULL;
}

static SitAccessibleValue *
sit_accessible_value_collect_valist (const SitAccessibleCollect  *cstate,
                                     GError                     **error,
                                     va_list                     *args)
{
  SitAccessibleValue *res = NULL;
  SitAccessibleCollectType ctype = cstate->ctype;
  gboolean collects_undef = (ctype & SIT_ACCESSIBLE_COLLECT_UNDEFINED) != 0;

  ctype &= (SIT_ACCESSIBLE_COLLECT_UNDEFINED - 1);

  /* Tristate values include "undefined" by definition */
  if (ctype == SIT_ACCESSIBLE_COLLECT_TRISTATE)
    collects_undef = TRUE;

  switch (ctype)
    {
    case SIT_ACCESSIBLE_COLLECT_BOOLEAN:
      {
        if (collects_undef)
          {
            int value = va_arg (*args, int);

            if (value == SIT_ACCESSIBLE_VALUE_UNDEFINED)
              res = sit_undefined_accessible_value_new ();
            else
              res = sit_boolean_accessible_value_new (value == 0 ? FALSE : TRUE);
          }
        else
          {
            gboolean value = va_arg (*args, gboolean);

            res = sit_boolean_accessible_value_new (value);
          }
      }
      break;

    case SIT_ACCESSIBLE_COLLECT_TRISTATE:
      {
        int value = va_arg (*args, int);

        if (collects_undef && value == SIT_ACCESSIBLE_VALUE_UNDEFINED)
          res = sit_undefined_accessible_value_new ();
        else
          res = sit_tristate_accessible_value_new (value);
      }
      break;

    case SIT_ACCESSIBLE_COLLECT_TOKEN:
      {
        SitAccessibleValueEnumCtor ctor =
          (SitAccessibleValueEnumCtor) cstate->ctor;

        int value = va_arg (*args, int);

        if (collects_undef && value == SIT_ACCESSIBLE_VALUE_UNDEFINED)
          {
            res = sit_undefined_accessible_value_new ();
          }
        else
          {
            /* Token collection requires a constructor */
            g_assert (ctor != NULL);

            res = (* ctor) (value);
          }

        if (res == NULL)
          {
            g_set_error (error, SIT_ACCESSIBLE_VALUE_ERROR,
                         SIT_ACCESSIBLE_VALUE_ERROR_INVALID_TOKEN,
                         "Invalid value for token attribute: %d",
                         value);
          }
      }
      break;

    case SIT_ACCESSIBLE_COLLECT_INTEGER:
      {
        SitAccessibleValueEnumCtor ctor =
          (SitAccessibleValueEnumCtor) cstate->ctor;

        int value = va_arg (*args, int);

        if (ctor == NULL)
          res = sit_int_accessible_value_new (value);
        else
          res = (* ctor) (value);
      }
      break;

    case SIT_ACCESSIBLE_COLLECT_NUMBER:
      {
        SitAccessibleValueNumberCtor ctor =
          (SitAccessibleValueNumberCtor) cstate->ctor;

        double value = va_arg (*args, double);

        if (isnan (value) || isinf (value))
          {
            g_set_error_literal (error, SIT_ACCESSIBLE_VALUE_ERROR,
                                 SIT_ACCESSIBLE_VALUE_ERROR_INVALID_VALUE,
                                 "Invalid numeric value");
            return NULL;
          }

        if (ctor == NULL)
          res = sit_number_accessible_value_new (value);
        else
          res = (* ctor) (value);
      }
      break;

    case SIT_ACCESSIBLE_COLLECT_STRING:
      {
        SitAccessibleValueStringCtor ctor =
          (SitAccessibleValueStringCtor) cstate->ctor;

        const char *value = va_arg (*args, char*);

        if (ctor == NULL)
          {
            if (value != NULL)
              res = sit_string_accessible_value_new (value);
          }
        else
          {
            res = (* ctor) (value);
          }
      }
      break;

    case SIT_ACCESSIBLE_COLLECT_REFERENCE:
      {
        SitAccessibleValueRefCtor ctor =
          (SitAccessibleValueRefCtor) cstate->ctor;

        gpointer value = va_arg (*args, gpointer);

        if (value != NULL && !SIT_IS_ACCESSIBLE (value))
          {
            g_set_error_literal (error, SIT_ACCESSIBLE_VALUE_ERROR,
                                 SIT_ACCESSIBLE_VALUE_ERROR_INVALID_VALUE,
                                 "Reference does not implement SitAccessible");
            return NULL;
          }

        if (ctor == NULL)
          {
            if (value != NULL)
              res = sit_reference_accessible_value_new (value);
            else
              res = sit_undefined_accessible_value_new ();
          }
        else
          {
            res = (* ctor) (value);
          }
      }
      break;

    case SIT_ACCESSIBLE_COLLECT_REFERENCE_LIST:
      {
        SitAccessibleValueRefListCtor ctor =
          (SitAccessibleValueRefListCtor) cstate->ctor;

        SitAccessible *ref = va_arg (*args, gpointer);
        GList *value = NULL;

        while (ref != NULL)
          {
            if (!SIT_IS_ACCESSIBLE (ref))
              {
                g_set_error (error, SIT_ACCESSIBLE_VALUE_ERROR,
                             SIT_ACCESSIBLE_VALUE_ERROR_INVALID_VALUE,
                             "Reference of type “%s” [%p] does not implement SitAccessible",
                             G_OBJECT_TYPE_NAME (ref), ref);
                return NULL;
              }

            value = g_list_prepend (value, ref);

            ref = va_arg (*args, gpointer);
          }

        if (value == NULL)
          res = sit_undefined_accessible_value_new ();
        else
          {
            value = g_list_reverse (value);

            if (ctor == NULL)
              res = sit_reference_list_accessible_value_new (value);
            else
              res = (* ctor) (value);
          }
      }
      break;

    case SIT_ACCESSIBLE_COLLECT_UNDEFINED:
    case SIT_ACCESSIBLE_COLLECT_INVALID:
    default:
      g_assert_not_reached ();
      break;
    }

  return res;
}

static SitAccessibleValue *
sit_accessible_value_collect_value (const SitAccessibleCollect  *cstate,
                                    const GValue                *value_,
                                    GError                     **error)
{
  SitAccessibleValue *res = NULL;
  SitAccessibleCollectType ctype = cstate->ctype;
  gboolean collects_undef = (ctype & SIT_ACCESSIBLE_COLLECT_UNDEFINED) != 0;

  ctype &= (SIT_ACCESSIBLE_COLLECT_UNDEFINED - 1);

  /* Tristate values include "undefined" by definition */
  if (ctype == SIT_ACCESSIBLE_COLLECT_TRISTATE)
    collects_undef = TRUE;

  switch (ctype)
    {
    case SIT_ACCESSIBLE_COLLECT_BOOLEAN:
      {
        if (collects_undef)
          {
            int value = g_value_get_int (value_);

            if (value == SIT_ACCESSIBLE_VALUE_UNDEFINED)
              res = sit_undefined_accessible_value_new ();
            else
              res = sit_boolean_accessible_value_new (value == 0 ? FALSE : TRUE);
          }
        else
          {
            gboolean value = g_value_get_boolean (value_);

            res = sit_boolean_accessible_value_new (value);
          }
      }
      break;

    case SIT_ACCESSIBLE_COLLECT_TRISTATE:
      {
        int value = g_value_get_int (value_);

        if (collects_undef && value == SIT_ACCESSIBLE_VALUE_UNDEFINED)
          res = sit_undefined_accessible_value_new ();
        else
          res = sit_tristate_accessible_value_new (value);
      }
      break;

    case SIT_ACCESSIBLE_COLLECT_TOKEN:
      {
        SitAccessibleValueEnumCtor ctor =
          (SitAccessibleValueEnumCtor) cstate->ctor;

        int value = g_value_get_int (value_);

        if (collects_undef && value == SIT_ACCESSIBLE_VALUE_UNDEFINED)
          {
            res = sit_undefined_accessible_value_new ();
          }
        else
          {
            /* Token collection requires a constructor */
            g_assert (ctor != NULL);

            res = (* ctor) (value);
          }

        if (res == NULL)
          {
            g_set_error (error, SIT_ACCESSIBLE_VALUE_ERROR,
                         SIT_ACCESSIBLE_VALUE_ERROR_INVALID_TOKEN,
                         "Invalid value for token attribute: %d",
                         value);
          }
      }
      break;

    case SIT_ACCESSIBLE_COLLECT_INTEGER:
      {
        SitAccessibleValueEnumCtor ctor =
          (SitAccessibleValueEnumCtor) cstate->ctor;

        int value = g_value_get_int (value_);

        if (ctor == NULL)
          res = sit_int_accessible_value_new (value);
        else
          res = (* ctor) (value);
      }
      break;

    case SIT_ACCESSIBLE_COLLECT_NUMBER:
      {
        SitAccessibleValueNumberCtor ctor =
          (SitAccessibleValueNumberCtor) cstate->ctor;

        double value = g_value_get_double (value_);

        if (isnan (value) || isinf (value))
          {
            g_set_error_literal (error, SIT_ACCESSIBLE_VALUE_ERROR,
                                 SIT_ACCESSIBLE_VALUE_ERROR_INVALID_VALUE,
                                 "Invalid numeric value");
            return NULL;
          }

        if (ctor == NULL)
          res = sit_number_accessible_value_new (value);
        else
          res = (* ctor) (value);
      }
      break;

    case SIT_ACCESSIBLE_COLLECT_STRING:
      {
        SitAccessibleValueStringCtor ctor =
          (SitAccessibleValueStringCtor) cstate->ctor;

        const char *value = g_value_get_string (value_);

        if (ctor == NULL)
          {
            if (value != NULL)
              res = sit_string_accessible_value_new (value);
          }
        else
          {
            res = (* ctor) (value);
          }
      }
      break;

    case SIT_ACCESSIBLE_COLLECT_REFERENCE:
      {
        SitAccessibleValueRefCtor ctor =
          (SitAccessibleValueRefCtor) cstate->ctor;

        gpointer value = g_value_get_object (value_);

        if (value != NULL && !SIT_IS_ACCESSIBLE (value))
          {
            g_set_error_literal (error, SIT_ACCESSIBLE_VALUE_ERROR,
                                 SIT_ACCESSIBLE_VALUE_ERROR_INVALID_VALUE,
                                 "Reference does not implement SitAccessible");
            return NULL;
          }

        if (ctor == NULL)
          {
            if (value != NULL)
              res = sit_reference_accessible_value_new (value);
          }
        else
          {
            res = (* ctor) (value);
          }
      }
      break;

    case SIT_ACCESSIBLE_COLLECT_REFERENCE_LIST:
      {
        SitAccessibleValueRefListCtor ctor =
          (SitAccessibleValueRefListCtor) cstate->ctor;

        GList *value;

        if (g_type_is_a (G_VALUE_TYPE(value_), SIT_ACCESSIBLE_LIST))
          {
            SitAccessibleList *boxed = g_value_get_boxed (value_);

            value = sit_accessible_list_get_objects (boxed);
          }
        else
          {
            value = g_list_copy (g_value_get_pointer (value_));
          }

        if (ctor == NULL)
          {
            if (value != NULL)
              res = sit_reference_list_accessible_value_new (value);
          }
        else
          {
            res = (* ctor) (value);
          }
      }
      break;

    case SIT_ACCESSIBLE_COLLECT_UNDEFINED:
    case SIT_ACCESSIBLE_COLLECT_INVALID:
    default:
      g_assert_not_reached ();
      break;
    }

  return res;
}

static SitAccessibleValue *
sit_accessible_value_parse (const SitAccessibleCollect  *cstate,
                            const char                  *str,
                            gsize                        len,
                            GError                     **error)
{
  SitAccessibleValue *res = NULL;
  SitAccessibleCollectType ctype = cstate->ctype;
  gboolean collects_undef = (ctype & SIT_ACCESSIBLE_COLLECT_UNDEFINED) != 0;

  ctype &= (SIT_ACCESSIBLE_COLLECT_UNDEFINED - 1);

  /* Tristate values include "undefined" by definition */
  if (ctype == SIT_ACCESSIBLE_COLLECT_TRISTATE)
    collects_undef = TRUE;

  switch (ctype)
    {
    case SIT_ACCESSIBLE_COLLECT_BOOLEAN:
      {
        gboolean b;

        if (collects_undef && strncmp (str, "undefined", 9) == 0)
          res = sit_undefined_accessible_value_new ();
        else if (_sit_builder_boolean_from_string (str, &b, error))
          res = sit_boolean_accessible_value_new (b);
      }
      break;

    case SIT_ACCESSIBLE_COLLECT_TRISTATE:
      {
        int value;

        if (collects_undef && strncmp (str, "undefined", 9) == 0)
          res = sit_undefined_accessible_value_new ();
        else if (_sit_builder_enum_from_string (SIT_TYPE_ACCESSIBLE_TRISTATE, str, &value, error))
          res = sit_boolean_accessible_value_new (value);
      }
      break;

    case SIT_ACCESSIBLE_COLLECT_TOKEN:
      {
        SitAccessibleValueEnumParser parser =
          (SitAccessibleValueEnumParser) cstate->parser;

        if (collects_undef && strncmp (str, "undefined", 9) == 0)
          {
            res = sit_undefined_accessible_value_new ();
          }
        else
          {
            /* Token collection requires a constructor */
            g_assert (parser != NULL);

            res = (* parser) (str, len, error);
          }
      }
      break;

    case SIT_ACCESSIBLE_COLLECT_INTEGER:
      {
        char *end = NULL;
        gint64 value = g_ascii_strtoll (str, &end, 10);

        if (str == end)
          {
            int saved_errno = errno;
            g_set_error (error, SIT_ACCESSIBLE_VALUE_ERROR,
                         SIT_ACCESSIBLE_VALUE_ERROR_INVALID_VALUE,
                         "Invalid integer value “%s”: %s",
                         str, g_strerror (saved_errno));

            return NULL;
          }
        else
          res = sit_int_accessible_value_new ((int) value);
      }
      break;

    case SIT_ACCESSIBLE_COLLECT_NUMBER:
      {
        char *end = NULL;
        double value = g_ascii_strtod (str, &end);

        if (str == end || isnan (value) || isinf (value))
          {
            g_set_error (error, SIT_ACCESSIBLE_VALUE_ERROR,
                         SIT_ACCESSIBLE_VALUE_ERROR_INVALID_VALUE,
                         "Invalid numeric value “%s”",
                         str);
            return NULL;
          }

        res = sit_number_accessible_value_new (value);
      }
      break;

    case SIT_ACCESSIBLE_COLLECT_STRING:
      {
        res = sit_string_accessible_value_new (str);
      }
      break;

    case SIT_ACCESSIBLE_COLLECT_REFERENCE:
    case SIT_ACCESSIBLE_COLLECT_REFERENCE_LIST:
      {
        /* We do not error out, to let the caller code deal
         * with the references themselves
         */
        res = NULL;
      }
      break;

    case SIT_ACCESSIBLE_COLLECT_UNDEFINED:
    case SIT_ACCESSIBLE_COLLECT_INVALID:
    default:
      g_assert_not_reached ();
      break;
    }

  return res;
}

static void
sit_accessible_attribute_init_value (const SitAccessibleCollect *cstate,
                                     GValue                     *value)
{
  SitAccessibleCollectType ctype = cstate->ctype;
  gboolean collects_undef = (ctype & SIT_ACCESSIBLE_COLLECT_UNDEFINED) != 0;

  ctype &= (SIT_ACCESSIBLE_COLLECT_UNDEFINED - 1);

  /* Tristate values include "undefined" by definition */
  if (ctype == SIT_ACCESSIBLE_COLLECT_TRISTATE)
    collects_undef = TRUE;

  switch (ctype)
    {
    case SIT_ACCESSIBLE_COLLECT_BOOLEAN:
      {
        if (collects_undef)
          g_value_init (value, G_TYPE_INT);
        else
          g_value_init (value, G_TYPE_BOOLEAN);
      }
      break;

    case SIT_ACCESSIBLE_COLLECT_TRISTATE:
      g_value_init (value, SIT_TYPE_ACCESSIBLE_TRISTATE);
      break;

    case SIT_ACCESSIBLE_COLLECT_TOKEN:
      if (cstate->init_value != NULL)
        {
          SitAccessibleValueEnumInit init_value =
            (SitAccessibleValueEnumInit) cstate->init_value;

          (* init_value) (value);
        }
      else
        g_value_init (value, G_TYPE_INT);
      break;

    case SIT_ACCESSIBLE_COLLECT_INTEGER:
      g_value_init (value, G_TYPE_INT);
      break;

    case SIT_ACCESSIBLE_COLLECT_NUMBER:
      g_value_init (value, G_TYPE_DOUBLE);
      break;

    case SIT_ACCESSIBLE_COLLECT_STRING:
      g_value_init (value, G_TYPE_STRING);
      break;

    case SIT_ACCESSIBLE_COLLECT_REFERENCE:
      g_value_init (value, SIT_TYPE_ACCESSIBLE);
      break;

    case SIT_ACCESSIBLE_COLLECT_REFERENCE_LIST:
      g_value_init (value, G_TYPE_POINTER);
      break;

    case SIT_ACCESSIBLE_COLLECT_UNDEFINED:
    case SIT_ACCESSIBLE_COLLECT_INVALID:
    default:
      g_assert_not_reached ();
      break;
    }
}

/*< private >
 * sit_accessible_value_collect_for_state:
 * @state: a `SitAccessibleState`
 * @error: return location for a `GError`
 * @args: a `va_list` reference
 *
 * Collects and consumes the next item in the @args variadic arguments list,
 * and returns a `SitAccessibleValue` for it.
 *
 * If the collection fails, @error is set and %NULL is returned.
 *
 * The returned value could be %NULL even on success, in which case the state
 * should be reset to its default value by the caller.
 *
 * Returns: (transfer full) (nullable): a `SitAccessibleValue`
 */
SitAccessibleValue *
sit_accessible_value_collect_for_state (SitAccessibleState   state,
                                        GError             **error,
                                        va_list             *args)
{
  const SitAccessibleCollect *cstate = &collect_states[state];

  g_return_val_if_fail (state <= SIT_ACCESSIBLE_STATE_VISITED, NULL);

  return sit_accessible_value_collect_valist (cstate, error, args);
}

/*< private >
 * sit_accessible_value_collect_for_state_value:
 * @state: a `SitAccessibleState`
 * @value: a `GValue`
 * @error: return location for a `GError`
 *
 * Retrieves the value stored inside @value and returns a `SitAccessibleValue`
 * for the given @state.
 *
 * If the collection fails, @error is set and %NULL is returned.
 *
 * The returned value could be %NULL even on success, in which case the state
 * should be reset to its default value by the caller.
 *
 * Returns: (transfer full) (nullable): a `SitAccessibleValue`
 */
SitAccessibleValue *
sit_accessible_value_collect_for_state_value (SitAccessibleState   state,
                                              const GValue        *value,
                                              GError             **error)
{
  const SitAccessibleCollect *cstate = &collect_states[state];

  g_return_val_if_fail (state <= SIT_ACCESSIBLE_STATE_VISITED, NULL);

  return sit_accessible_value_collect_value (cstate, value, error);
}

SitAccessibleValue *
sit_accessible_value_parse_for_state (SitAccessibleState   state,
                                      const char          *str,
                                      gsize                len,
                                      GError             **error)
{
  const SitAccessibleCollect *cstate = &collect_states[state];

  g_return_val_if_fail (state <= SIT_ACCESSIBLE_STATE_VISITED, NULL);

  return sit_accessible_value_parse (cstate, str, len, error);
}

/**
 * sit_accessible_state_init_value:
 * @state: a `SitAccessibleState`
 * @value: an uninitialized `GValue`
 *
 * Initializes @value with the appropriate type for the @state.
 *
 * This function is mostly meant for language bindings, in conjunction
 * with sit_accessible_update_relation_state().
 */
void
sit_accessible_state_init_value (SitAccessibleState  state,
                                 GValue             *value)
{
  const SitAccessibleCollect *cstate = &collect_states[state];

  g_return_if_fail (state <= SIT_ACCESSIBLE_STATE_SELECTED);

  sit_accessible_attribute_init_value (cstate, value);
}

/*< private >
 * sit_accessible_value_get_default_for_property:
 * @property: a `SitAccessibleProperty`
 *
 * Retrieves the `SitAccessibleValue` that contains the default for the
 * given @property.
 *
 * Returns: (transfer full): the `SitAccessibleValue`
 */
SitAccessibleValue *
sit_accessible_value_get_default_for_property (SitAccessibleProperty property)
{
  const SitAccessibleCollect *cstate = &collect_props[property];

  g_return_val_if_fail (property <= SIT_ACCESSIBLE_PROPERTY_HELP_TEXT, NULL);

  switch (cstate->value)
    {
    /* Boolean properties */
    case SIT_ACCESSIBLE_PROPERTY_HAS_POPUP:
    case SIT_ACCESSIBLE_PROPERTY_MODAL:
    case SIT_ACCESSIBLE_PROPERTY_MULTI_LINE:
    case SIT_ACCESSIBLE_PROPERTY_MULTI_SELECTABLE:
    case SIT_ACCESSIBLE_PROPERTY_READ_ONLY:
    case SIT_ACCESSIBLE_PROPERTY_REQUIRED:
      return sit_boolean_accessible_value_new (FALSE);

    /* Integer properties */
    case SIT_ACCESSIBLE_PROPERTY_LEVEL:
      return sit_int_accessible_value_new (0);

    /* Number properties */
    case SIT_ACCESSIBLE_PROPERTY_VALUE_MAX:
    case SIT_ACCESSIBLE_PROPERTY_VALUE_MIN:
    case SIT_ACCESSIBLE_PROPERTY_VALUE_NOW:
      return sit_number_accessible_value_new (0);

    /* String properties */
    case SIT_ACCESSIBLE_PROPERTY_DESCRIPTION:
    case SIT_ACCESSIBLE_PROPERTY_KEY_SHORTCUTS:
    case SIT_ACCESSIBLE_PROPERTY_LABEL:
    case SIT_ACCESSIBLE_PROPERTY_PLACEHOLDER:
    case SIT_ACCESSIBLE_PROPERTY_ROLE_DESCRIPTION:
    case SIT_ACCESSIBLE_PROPERTY_VALUE_TEXT:
    case SIT_ACCESSIBLE_PROPERTY_HELP_TEXT:
      return sit_undefined_accessible_value_new ();

    /* Token properties */
    case SIT_ACCESSIBLE_PROPERTY_AUTOCOMPLETE:
      return sit_autocomplete_accessible_value_new (SIT_ACCESSIBLE_AUTOCOMPLETE_NONE);

    case SIT_ACCESSIBLE_PROPERTY_ORIENTATION:
      return sit_undefined_accessible_value_new ();

    case SIT_ACCESSIBLE_PROPERTY_SORT:
      return sit_sort_accessible_value_new (SIT_ACCESSIBLE_SORT_NONE);

    default:
      g_critical ("Unknown value for accessible property “%s”", cstate->name);
      break;
    }

  return NULL;
}

/*< private >
 * sit_accessible_value_collect_for_property:
 * @property: a `SitAccessibleProperty`
 * @error: return location for a `GError`
 * @args: a `va_list` reference
 *
 * Collects and consumes the next item in the @args variadic arguments list,
 * and returns a `SitAccessibleValue` for it.
 *
 * If the collection fails, @error is set.
 *
 * Returns: (transfer full) (nullable): a `SitAccessibleValue`
 */
SitAccessibleValue *
sit_accessible_value_collect_for_property (SitAccessibleProperty   property,
                                           GError                **error,
                                           va_list                *args)
{
  const SitAccessibleCollect *cstate = &collect_props[property];

  g_return_val_if_fail (property <= SIT_ACCESSIBLE_PROPERTY_HELP_TEXT, NULL);

  return sit_accessible_value_collect_valist (cstate, error, args);
}

/*< private >
 * sit_accessible_value_collect_for_property_value:
 * @property: a `SitAccessibleProperty`
 * @value: a `GValue`
 * @error: return location for a `GError`
 *
 * Retrieves the value stored inside @value and returns a `SitAccessibleValue`
 * for the given @property.
 *
 * If the collection fails, @error is set.
 *
 * The returned value could be %NULL even on success, in which case the property
 * should be reset to its default value by the caller.
 *
 * Returns: (transfer full) (nullable): a `SitAccessibleValue`
 */
SitAccessibleValue *
sit_accessible_value_collect_for_property_value (SitAccessibleProperty   property,
                                                 const GValue           *value,
                                                 GError                **error)
{
  const SitAccessibleCollect *cstate = &collect_props[property];

  g_return_val_if_fail (property <= SIT_ACCESSIBLE_PROPERTY_HELP_TEXT, NULL);

  return sit_accessible_value_collect_value (cstate, value, error);
}

SitAccessibleValue *
sit_accessible_value_parse_for_property (SitAccessibleProperty   property,
                                         const char             *str,
                                         gsize                   len,
                                         GError                **error)
{
  const SitAccessibleCollect *cstate = &collect_props[property];

  g_return_val_if_fail (property <= SIT_ACCESSIBLE_PROPERTY_HELP_TEXT, NULL);

  return sit_accessible_value_parse (cstate, str, len, error);
}

/**
 * sit_accessible_property_init_value:
 * @property: a `SitAccessibleProperty`
 * @value: an uninitialized `GValue`
 *
 * Initializes @value with the appropriate type for the @property.
 *
 * This function is mostly meant for language bindings, in conjunction
 * with sit_accessible_update_property_value().
 */
void
sit_accessible_property_init_value (SitAccessibleProperty  property,
                                    GValue                *value)
{
  const SitAccessibleCollect *cstate = &collect_props[property];

  g_return_if_fail (property <= SIT_ACCESSIBLE_PROPERTY_HELP_TEXT);

  sit_accessible_attribute_init_value (cstate, value);
}

/*< private >
 * sit_accessible_value_get_default_for_relation:
 * @relation: a `SitAccessibleRelation`
 *
 * Retrieves the `SitAccessibleValue` that contains the default for the
 * given @relation.
 *
 * Returns: (transfer full): the `SitAccessibleValue`
 */
SitAccessibleValue *
sit_accessible_value_get_default_for_relation (SitAccessibleRelation relation)
{
  const SitAccessibleCollect *cstate = &collect_rels[relation];

  g_return_val_if_fail (relation <= SIT_ACCESSIBLE_RELATION_FLOW_FROM, NULL);

  switch (cstate->value)
    {
    /* References */
    case SIT_ACCESSIBLE_RELATION_ACTIVE_DESCENDANT:
    case SIT_ACCESSIBLE_RELATION_CONTROLS:
    case SIT_ACCESSIBLE_RELATION_CONTROLLED_BY:
    case SIT_ACCESSIBLE_RELATION_DESCRIBED_BY:
    case SIT_ACCESSIBLE_RELATION_DESCRIPTION_FOR:
    case SIT_ACCESSIBLE_RELATION_DETAILS:
    case SIT_ACCESSIBLE_RELATION_DETAILS_FOR:
    case SIT_ACCESSIBLE_RELATION_ERROR_MESSAGE:
    case SIT_ACCESSIBLE_RELATION_ERROR_MESSAGE_FOR:
    case SIT_ACCESSIBLE_RELATION_FLOW_FROM:
    case SIT_ACCESSIBLE_RELATION_FLOW_TO:
    case SIT_ACCESSIBLE_RELATION_LABELLED_BY:
    case SIT_ACCESSIBLE_RELATION_LABEL_FOR:
    case SIT_ACCESSIBLE_RELATION_OWNS:
      return sit_undefined_accessible_value_new ();

    /* Integers */
    case SIT_ACCESSIBLE_RELATION_COL_COUNT:
    case SIT_ACCESSIBLE_RELATION_COL_INDEX:
    case SIT_ACCESSIBLE_RELATION_COL_SPAN:
    case SIT_ACCESSIBLE_RELATION_POS_IN_SET:
    case SIT_ACCESSIBLE_RELATION_ROW_COUNT:
    case SIT_ACCESSIBLE_RELATION_ROW_INDEX:
    case SIT_ACCESSIBLE_RELATION_ROW_SPAN:
    case SIT_ACCESSIBLE_RELATION_SET_SIZE:
      return sit_int_accessible_value_new (0);

    /* Strings */
    case SIT_ACCESSIBLE_RELATION_ROW_INDEX_TEXT:
    case SIT_ACCESSIBLE_RELATION_COL_INDEX_TEXT:
      return sit_undefined_accessible_value_new ();

    default:
      g_critical ("Unknown value for accessible property “%s”", cstate->name);
      break;
    }

  return NULL;
}

/*< private >
 * sit_accessible_value_collect_for_relation:
 * @relation: a `SitAccessibleRelation`
 * @error: return location for a `GError`
 * @args: a `va_list` reference
 *
 * Collects and consumes the next item in the @args variadic arguments list,
 * and returns a `SitAccessibleValue` for it.
 *
 * If the collection fails, @error is set and %NULL is returned.
 *
 * The returned value could be %NULL even on success, in which case the relation
 * should be reset to its default value by the caller.
 *
 * Returns: (transfer full) (nullable): a `SitAccessibleValue`
 */
SitAccessibleValue *
sit_accessible_value_collect_for_relation (SitAccessibleRelation   relation,
                                           GError                **error,
                                           va_list                *args)
{
  const SitAccessibleCollect *cstate = &collect_rels[relation];

  g_return_val_if_fail (relation <= SIT_ACCESSIBLE_RELATION_FLOW_FROM, NULL);

  return sit_accessible_value_collect_valist (cstate, error, args);
}

/*< private >
 * sit_accessible_value_collect_for_relation_value:
 * @relation: a `SitAccessibleRelation`
 * @value: a `GValue`
 * @error: return location for a `GError`
 *
 * Retrieves the value stored inside @value and returns a `SitAccessibleValue`
 * for the given @relation.
 *
 * If the collection fails, @error is set and %NULL is returned.
 *
 * The returned value could be %NULL even on success, in which case the relation
 * should be reset to its default value by the caller.
 *
 * Returns: (transfer full) (nullable): a `SitAccessibleValue`
 */
SitAccessibleValue *
sit_accessible_value_collect_for_relation_value (SitAccessibleRelation   relation,
                                                 const GValue           *value,
                                                 GError                **error)
{
  const SitAccessibleCollect *cstate = &collect_rels[relation];

  g_return_val_if_fail (relation <= SIT_ACCESSIBLE_RELATION_FLOW_FROM, NULL);

  return sit_accessible_value_collect_value (cstate, value, error);
}

SitAccessibleValue *
sit_accessible_value_parse_for_relation (SitAccessibleRelation   relation,
                                         const char             *str,
                                         gsize                   len,
                                         GError                **error)
{
  const SitAccessibleCollect *cstate = &collect_rels[relation];

  g_return_val_if_fail (relation <= SIT_ACCESSIBLE_RELATION_FLOW_FROM, NULL);

  return sit_accessible_value_parse (cstate, str, len, error);
}

/**
 * sit_accessible_relation_init_value:
 * @relation: a `SitAccessibleRelation`
 * @value: an uninitialized `GValue`
 *
 * Initializes @value with the appropriate type for the @relation.
 *
 * This function is mostly meant for language bindings, in conjunction
 * with sit_accessible_update_relation_value().
 */
void
sit_accessible_relation_init_value (SitAccessibleRelation  relation,
                                    GValue                *value)
{
  const SitAccessibleCollect *cstate = &collect_rels[relation];

  g_return_if_fail (relation <= SIT_ACCESSIBLE_RELATION_FLOW_FROM);

  sit_accessible_attribute_init_value (cstate, value);
}

/* }}} */
