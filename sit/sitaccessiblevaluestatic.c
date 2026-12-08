/* sitaccessiblevaluestatic.c: SitAccessibleValue static implementations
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

#include "config.h"

#include "sitaccessiblevalueprivate.h"
#include "sitbuilderprivate.h"
#include "sitenums.h"
#include "sittypebuiltins.h"

/* {{{ Undefined value */

static void
sit_undefined_accessible_value_print (const SitAccessibleValue *value,
                                      GString                  *buffer)
{
  g_string_append (buffer, "undefined");
}

static const SitAccessibleValueClass SIT_UNDEFINED_ACCESSIBLE_VALUE = {
  .type = SIT_ACCESSIBLE_VALUE_TYPE_UNDEFINED,
  .type_name = "SitUndefinedAccessibleValue",
  .instance_size = sizeof (SitAccessibleValue),
  .print = sit_undefined_accessible_value_print,
};

static SitAccessibleValue undefined_value =
  SIT_ACCESSIBLE_VALUE_INIT (&SIT_UNDEFINED_ACCESSIBLE_VALUE);

SitAccessibleValue *
sit_undefined_accessible_value_new (void)
{
  return sit_accessible_value_ref (&undefined_value);
}

int
sit_undefined_accessible_value_get (const SitAccessibleValue *value)
{
  g_return_val_if_fail (value != NULL, SIT_ACCESSIBLE_VALUE_UNDEFINED);
  g_return_val_if_fail (value->value_class == &SIT_UNDEFINED_ACCESSIBLE_VALUE,
                        SIT_ACCESSIBLE_VALUE_UNDEFINED);

  return SIT_ACCESSIBLE_VALUE_UNDEFINED;
}

/* }}} */

/* {{{ Boolean values */ 

typedef struct
{
  SitAccessibleValue parent;

  gboolean value;
} SitBooleanAccessibleValue;

static gboolean 
sit_boolean_accessible_value_equal (const SitAccessibleValue *value_a,
                                    const SitAccessibleValue *value_b)
{
  const SitBooleanAccessibleValue *bool_a = (SitBooleanAccessibleValue *) value_a;
  const SitBooleanAccessibleValue *bool_b = (SitBooleanAccessibleValue *) value_b;

  return bool_a->value == bool_b->value;
}

static void
sit_boolean_accessible_value_print (const SitAccessibleValue *value,
                                    GString                  *buffer)
{
  const SitBooleanAccessibleValue *self = (SitBooleanAccessibleValue *) value;

  g_string_append_printf (buffer, "%s", self->value ? "true" : "false");
}

static const SitAccessibleValueClass SIT_BOOLEAN_ACCESSIBLE_VALUE = {
  .type = SIT_ACCESSIBLE_VALUE_TYPE_BOOLEAN,
  .type_name = "SitBooleanAccessibleValue",
  .instance_size = sizeof (SitBooleanAccessibleValue),
  .equal = sit_boolean_accessible_value_equal,
  .print = sit_boolean_accessible_value_print,
};

static SitBooleanAccessibleValue boolean_values[] = {
  { SIT_ACCESSIBLE_VALUE_INIT (&SIT_BOOLEAN_ACCESSIBLE_VALUE), FALSE },
  { SIT_ACCESSIBLE_VALUE_INIT (&SIT_BOOLEAN_ACCESSIBLE_VALUE), TRUE },
};

SitAccessibleValue *
sit_boolean_accessible_value_new (gboolean state)
{
  if (state)
    return sit_accessible_value_ref ((SitAccessibleValue *) &boolean_values[1]);

  return sit_accessible_value_ref ((SitAccessibleValue *) &boolean_values[0]);
}

gboolean
sit_boolean_accessible_value_get (const SitAccessibleValue *value)
{
  SitBooleanAccessibleValue *self = (SitBooleanAccessibleValue *) value;

  g_return_val_if_fail (value != NULL, FALSE);
  g_return_val_if_fail (value->value_class == &SIT_BOOLEAN_ACCESSIBLE_VALUE, FALSE);

  return self->value;
}

/* }}} */

/* {{{ Tri-state values */

typedef struct {
  SitAccessibleValue parent;

  SitAccessibleTristate value;
} SitTristateAccessibleValue;

static gboolean
sit_tristate_accessible_value_equal (const SitAccessibleValue *value_a,
                                     const SitAccessibleValue *value_b)
{
  const SitTristateAccessibleValue *self_a = (SitTristateAccessibleValue *) value_a;
  const SitTristateAccessibleValue *self_b = (SitTristateAccessibleValue *) value_b;

  return self_a->value == self_b->value;
}

static void
sit_tristate_accessible_value_print (const SitAccessibleValue *value,
                                     GString                  *buffer)
{
  const SitTristateAccessibleValue *self = (SitTristateAccessibleValue *) value;

  switch (self->value)
    {
    case SIT_ACCESSIBLE_TRISTATE_FALSE:
      g_string_append (buffer, "false");
      break;

    case SIT_ACCESSIBLE_TRISTATE_TRUE:
      g_string_append (buffer, "true");
      break;

    case SIT_ACCESSIBLE_TRISTATE_MIXED:
      g_string_append (buffer, "mixed");
      break;

    default:
      g_assert_not_reached ();
      break;
    }
}

static const SitAccessibleValueClass SIT_TRISTATE_ACCESSIBLE_VALUE = {
  .type = SIT_ACCESSIBLE_VALUE_TYPE_TRISTATE,
  .type_name = "SitTristateAccessibleValue",
  .instance_size = sizeof (SitTristateAccessibleValue),
  .equal = sit_tristate_accessible_value_equal,
  .print = sit_tristate_accessible_value_print,
};

static SitTristateAccessibleValue tristate_values[] = {
  [SIT_ACCESSIBLE_TRISTATE_FALSE] = {
    SIT_ACCESSIBLE_VALUE_INIT (&SIT_TRISTATE_ACCESSIBLE_VALUE), SIT_ACCESSIBLE_TRISTATE_FALSE
  },
  [SIT_ACCESSIBLE_TRISTATE_TRUE] = {
    SIT_ACCESSIBLE_VALUE_INIT (&SIT_TRISTATE_ACCESSIBLE_VALUE), SIT_ACCESSIBLE_TRISTATE_TRUE
  },
  [SIT_ACCESSIBLE_TRISTATE_MIXED] = {
    SIT_ACCESSIBLE_VALUE_INIT (&SIT_TRISTATE_ACCESSIBLE_VALUE), SIT_ACCESSIBLE_TRISTATE_MIXED
  },
};

SitAccessibleValue *
sit_tristate_accessible_value_new (SitAccessibleTristate value)
{
  g_return_val_if_fail (value >= SIT_ACCESSIBLE_TRISTATE_FALSE &&
                        value <= SIT_ACCESSIBLE_TRISTATE_MIXED, NULL);

  return sit_accessible_value_ref ((SitAccessibleValue *) &tristate_values[value]);
}

SitAccessibleTristate
sit_tristate_accessible_value_get (const SitAccessibleValue *value)
{
  g_return_val_if_fail (value != NULL, SIT_ACCESSIBLE_TRISTATE_FALSE);
  g_return_val_if_fail (value->value_class == &SIT_TRISTATE_ACCESSIBLE_VALUE,
                        SIT_ACCESSIBLE_TRISTATE_FALSE);

  SitTristateAccessibleValue *self = (SitTristateAccessibleValue *) value;

  return self->value;
}

/* }}} */

/* {{{ Enumeration values */

typedef struct {
  SitAccessibleValue parent;

  int value;
  const char *token;
} SitTokenAccessibleValue;

static gboolean
sit_token_accessible_value_equal (const SitAccessibleValue *value_a,
                                  const SitAccessibleValue *value_b)
{
  const SitTokenAccessibleValue *self_a = (SitTokenAccessibleValue *) value_a;
  const SitTokenAccessibleValue *self_b = (SitTokenAccessibleValue *) value_b;

  return self_a->value == self_b->value;
}

static void
sit_token_accessible_value_print (const SitAccessibleValue *value,
                                  GString                  *buffer)
{
  const SitTokenAccessibleValue *self = (SitTokenAccessibleValue *) value;

  g_string_append (buffer, self->token);
}

static const SitAccessibleValueClass SIT_INVALID_ACCESSIBLE_VALUE = {
  .type = SIT_ACCESSIBLE_VALUE_TYPE_TOKEN,
  .type_name = "SitInvalidAccessibleValue",
  .instance_size = sizeof (SitTokenAccessibleValue),
  .equal = sit_token_accessible_value_equal,
  .print = sit_token_accessible_value_print,
};

static SitTokenAccessibleValue invalid_values[] = {
  [SIT_ACCESSIBLE_INVALID_FALSE] = {
    SIT_ACCESSIBLE_VALUE_INIT (&SIT_INVALID_ACCESSIBLE_VALUE), SIT_ACCESSIBLE_INVALID_FALSE, "false"
  },
  [SIT_ACCESSIBLE_INVALID_TRUE] = {
    SIT_ACCESSIBLE_VALUE_INIT (&SIT_INVALID_ACCESSIBLE_VALUE), SIT_ACCESSIBLE_INVALID_TRUE, "true"
  },
  [SIT_ACCESSIBLE_INVALID_GRAMMAR] = {
    SIT_ACCESSIBLE_VALUE_INIT (&SIT_INVALID_ACCESSIBLE_VALUE), SIT_ACCESSIBLE_INVALID_GRAMMAR, "grammar"
  },
  [SIT_ACCESSIBLE_INVALID_SPELLING] = {
    SIT_ACCESSIBLE_VALUE_INIT (&SIT_INVALID_ACCESSIBLE_VALUE), SIT_ACCESSIBLE_INVALID_SPELLING, "spelling"
  },
};

SitAccessibleValue *
sit_invalid_accessible_value_new (SitAccessibleInvalidState state)
{
  g_return_val_if_fail (state >= SIT_ACCESSIBLE_INVALID_FALSE &&
                        state <= SIT_ACCESSIBLE_INVALID_SPELLING,
                        NULL);

  return sit_accessible_value_ref ((SitAccessibleValue *) &invalid_values[state]);
}

SitAccessibleInvalidState
sit_invalid_accessible_value_get (const SitAccessibleValue *value)
{
  SitTokenAccessibleValue *self = (SitTokenAccessibleValue *) value;

  g_return_val_if_fail (value != NULL, SIT_ACCESSIBLE_INVALID_FALSE);
  g_return_val_if_fail (value->value_class == &SIT_INVALID_ACCESSIBLE_VALUE,
                        SIT_ACCESSIBLE_INVALID_FALSE);

  return self->value;
}

SitAccessibleValue *
sit_invalid_accessible_value_parse (const char  *str,
                                    gsize        len,
                                    GError     **error)
{
  int value;

  if (_sit_builder_enum_from_string (SIT_TYPE_ACCESSIBLE_INVALID_STATE, str, &value, error))
    return sit_invalid_accessible_value_new (value);

  return NULL;
}

void
sit_invalid_accessible_value_init_value (GValue *value)
{
  g_value_init (value, SIT_TYPE_ACCESSIBLE_INVALID_STATE);
}

static const SitAccessibleValueClass SIT_AUTOCOMPLETE_ACCESSIBLE_VALUE = {
  .type = SIT_ACCESSIBLE_VALUE_TYPE_TOKEN,
  .type_name = "SitAutocompleteAccessibleValue",
  .instance_size = sizeof (SitTokenAccessibleValue),
  .equal = sit_token_accessible_value_equal,
  .print = sit_token_accessible_value_print,
};

static SitTokenAccessibleValue autocomplete_values[] = {
  [SIT_ACCESSIBLE_AUTOCOMPLETE_NONE] = {
    SIT_ACCESSIBLE_VALUE_INIT (&SIT_AUTOCOMPLETE_ACCESSIBLE_VALUE), SIT_ACCESSIBLE_AUTOCOMPLETE_NONE, "none"
  },
  [SIT_ACCESSIBLE_AUTOCOMPLETE_INLINE] = {
    SIT_ACCESSIBLE_VALUE_INIT (&SIT_AUTOCOMPLETE_ACCESSIBLE_VALUE), SIT_ACCESSIBLE_AUTOCOMPLETE_INLINE, "inline"
  },
  [SIT_ACCESSIBLE_AUTOCOMPLETE_LIST] = {
    SIT_ACCESSIBLE_VALUE_INIT (&SIT_AUTOCOMPLETE_ACCESSIBLE_VALUE), SIT_ACCESSIBLE_AUTOCOMPLETE_LIST, "list"
  },
  [SIT_ACCESSIBLE_AUTOCOMPLETE_BOTH] = {
    SIT_ACCESSIBLE_VALUE_INIT (&SIT_AUTOCOMPLETE_ACCESSIBLE_VALUE), SIT_ACCESSIBLE_AUTOCOMPLETE_BOTH, "both"
  },
};

SitAccessibleValue *
sit_autocomplete_accessible_value_new (SitAccessibleAutocomplete value)
{
  g_return_val_if_fail (value >= SIT_ACCESSIBLE_AUTOCOMPLETE_NONE &&
                        value <= SIT_ACCESSIBLE_AUTOCOMPLETE_BOTH,
                        NULL);

  return sit_accessible_value_ref ((SitAccessibleValue *) &autocomplete_values[value]);
}

SitAccessibleAutocomplete
sit_autocomplete_accessible_value_get (const SitAccessibleValue *value)
{
  SitTokenAccessibleValue *self = (SitTokenAccessibleValue *) value;

  g_return_val_if_fail (value != NULL, SIT_ACCESSIBLE_AUTOCOMPLETE_NONE);
  g_return_val_if_fail (value->value_class == &SIT_AUTOCOMPLETE_ACCESSIBLE_VALUE,
                        SIT_ACCESSIBLE_AUTOCOMPLETE_NONE);

  return self->value;
}

SitAccessibleValue *
sit_autocomplete_accessible_value_parse (const char  *str,
                                         gsize        len,
                                         GError     **error)
{
  int value;

  if (_sit_builder_enum_from_string (SIT_TYPE_ACCESSIBLE_AUTOCOMPLETE, str, &value, error))
    return sit_autocomplete_accessible_value_new (value);

  return NULL;
}

void
sit_autocomplete_accessible_value_init_value (GValue *value)
{
  g_value_init (value, SIT_TYPE_ACCESSIBLE_AUTOCOMPLETE);
}

static const SitAccessibleValueClass SIT_ORIENTATION_ACCESSIBLE_VALUE = {
  .type = SIT_ACCESSIBLE_VALUE_TYPE_TOKEN,
  .type_name = "SitOrientationAccessibleValue",
  .instance_size = sizeof (SitTokenAccessibleValue),
  .equal = sit_token_accessible_value_equal,
  .print = sit_token_accessible_value_print,
};

static SitTokenAccessibleValue orientation_values[] = {
  [SIT_ORIENTATION_HORIZONTAL] = {
    SIT_ACCESSIBLE_VALUE_INIT (&SIT_ORIENTATION_ACCESSIBLE_VALUE), SIT_ORIENTATION_HORIZONTAL, "horizontal"
  },
  [SIT_ORIENTATION_VERTICAL] = {
    SIT_ACCESSIBLE_VALUE_INIT (&SIT_ORIENTATION_ACCESSIBLE_VALUE), SIT_ORIENTATION_VERTICAL, "vertical"
  },
};

SitAccessibleValue *
sit_orientation_accessible_value_new (SitOrientation value)
{
  g_return_val_if_fail (value >= SIT_ORIENTATION_HORIZONTAL &&
                        value <= SIT_ORIENTATION_VERTICAL,
                        NULL);

  return sit_accessible_value_ref ((SitAccessibleValue *) &orientation_values[value]);
}

SitOrientation
sit_orientation_accessible_value_get (const SitAccessibleValue *value)
{
  SitTokenAccessibleValue *self = (SitTokenAccessibleValue *) value;

  g_return_val_if_fail (value != NULL, SIT_ACCESSIBLE_VALUE_UNDEFINED);
  g_return_val_if_fail (value->value_class == &SIT_ORIENTATION_ACCESSIBLE_VALUE,
                        SIT_ACCESSIBLE_VALUE_UNDEFINED);

  return self->value;
}

SitAccessibleValue *
sit_orientation_accessible_value_parse (const char  *str,
                                        gsize        len,
                                        GError     **error)
{
  int value;

  if (_sit_builder_enum_from_string (SIT_TYPE_ORIENTATION, str, &value, error))
    return sit_orientation_accessible_value_new (value);

  return NULL;
}

void
sit_orientation_accessible_value_init_value (GValue *value)
{
  g_value_init (value, SIT_TYPE_ORIENTATION);
}

static const SitAccessibleValueClass SIT_SORT_ACCESSIBLE_VALUE = {
  .type = SIT_ACCESSIBLE_VALUE_TYPE_TOKEN,
  .type_name = "SitSortAccessibleValue",
  .instance_size = sizeof (SitTokenAccessibleValue),
  .equal = sit_token_accessible_value_equal,
  .print = sit_token_accessible_value_print,
};

static SitTokenAccessibleValue sort_values[] = {
  [SIT_ACCESSIBLE_SORT_NONE] = {
    SIT_ACCESSIBLE_VALUE_INIT (&SIT_SORT_ACCESSIBLE_VALUE), SIT_ACCESSIBLE_SORT_NONE, "none"
  },
  [SIT_ACCESSIBLE_SORT_ASCENDING] = {
    SIT_ACCESSIBLE_VALUE_INIT (&SIT_SORT_ACCESSIBLE_VALUE), SIT_ACCESSIBLE_SORT_ASCENDING, "ascending"
  },
  [SIT_ACCESSIBLE_SORT_DESCENDING] = {
    SIT_ACCESSIBLE_VALUE_INIT (&SIT_SORT_ACCESSIBLE_VALUE), SIT_ACCESSIBLE_SORT_DESCENDING, "descending"
  },
  [SIT_ACCESSIBLE_SORT_OTHER] = {
    SIT_ACCESSIBLE_VALUE_INIT (&SIT_SORT_ACCESSIBLE_VALUE), SIT_ACCESSIBLE_SORT_OTHER, "other"
  },
};

SitAccessibleValue *
sit_sort_accessible_value_new (SitAccessibleSort value)
{
  g_return_val_if_fail (value >= SIT_ACCESSIBLE_SORT_NONE &&
                        value <= SIT_ACCESSIBLE_SORT_OTHER,
                        NULL);

  return sit_accessible_value_ref ((SitAccessibleValue *) &sort_values[value]);
}

SitAccessibleSort
sit_sort_accessible_value_get (const SitAccessibleValue *value)
{
  SitTokenAccessibleValue *self = (SitTokenAccessibleValue *) value;

  g_return_val_if_fail (value != NULL, SIT_ACCESSIBLE_SORT_NONE);
  g_return_val_if_fail (value->value_class == &SIT_SORT_ACCESSIBLE_VALUE,
                        SIT_ACCESSIBLE_SORT_NONE);

  return self->value;
}

SitAccessibleValue *
sit_sort_accessible_value_parse (const char  *str,
                                 gsize        len,
                                 GError     **error)
{
  int value;

  if (_sit_builder_enum_from_string (SIT_TYPE_ACCESSIBLE_SORT, str, &value, error))
    return sit_sort_accessible_value_new (value);

  return NULL;
}

void
sit_sort_accessible_value_init_value (GValue *value)
{
  g_value_init (value, SIT_TYPE_ACCESSIBLE_SORT);
}

/* }}} */
