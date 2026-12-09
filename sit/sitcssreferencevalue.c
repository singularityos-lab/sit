/*
 * Copyright (C) 2023 GNOME Foundation Inc.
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
 * Authors: Alice Mikhaylenko <alicem@gnome.org>
 */

#include "config.h"

#include "sitcssreferencevalueprivate.h"

#include "sitcssarrayvalueprivate.h"
#include "sitcsscustompropertypoolprivate.h"
#include "sitcssshorthandpropertyprivate.h"
#include "sitcssstyleprivate.h"
#include "sitcssunsetvalueprivate.h"
#include "sitcssvalueprivate.h"
#include "sitstyleproviderprivate.h"

#define SIT_ARRAY_NAME sit_css_refs
#define SIT_ARRAY_TYPE_NAME SitCssRefs
#define SIT_ARRAY_ELEMENT_TYPE gpointer
#define SIT_ARAY_PREALLOC 32
#define SIT_ARRAY_NO_MEMSET 1
#include "sit/display/sitarrayimpl.c"

#define MAX_TOKEN_LENGTH 65536

typedef enum {
  RESOLVE_SUCCESS,
  RESOLVE_INVALID,
  RESOLVE_ANIMATION_TAINTED,
} ResolveResult;

struct _SitCssValue {
  SIT_CSS_VALUE_BASE

  SitStyleProperty *property;
  SitCssVariableValue *value;
  GFile *file;
  guint subproperty;
};

static void
sit_css_value_reference_free (SitCssValue *value)
{
  sit_css_variable_value_unref (value->value);
  if (value->file)
    g_object_unref (value->file);
  g_free (value);
}

static ResolveResult
resolve_references_do (SitCssVariableValue *value,
                       guint                property_id,
                       SitCssVariableSet   *style_variables,
                       SitCssVariableSet   *keyframes_variables,
                       gboolean             root,
                       SitCssRefs          *refs,
                       gsize               *out_length,
                       gsize               *out_n_refs)
{
  SitCssCustomPropertyPool *pool = sit_css_custom_property_pool_get ();
  gsize i;
  gsize length = value->length;
  gsize n_refs = 0;
  ResolveResult ret = RESOLVE_SUCCESS;

  if (value->is_animation_tainted)
    {
      SitCssStyleProperty *prop = _sit_css_style_property_lookup_by_id (property_id);

      if (!_sit_css_style_property_is_animated (prop))
        {
          /* Animation-tainted variables make other variables that reference
           * them animation-tainted too, so unlike regular invalid variables it
           * propagates to the root. For example, if --test is animation-tainted,
           * --test2: var(--test, fallback1); prop: var(--test2, fallback2); will\
           * resolve to fallback2 and _not_ to fallback1. So we'll propagate it
           * up until the root, and treat it same as invalid there instead. */
          ret = RESOLVE_ANIMATION_TAINTED;
          goto error;
        }
    }

  if (value->is_invalid)
    {
      ret = RESOLVE_INVALID;
      goto error;
    }

  if (!root)
    {
      n_refs += 1;
      sit_css_refs_append (refs, value);
    }

  for (i = 0; i < value->n_references; i++)
    {
      SitCssVariableValueReference *ref = &value->references[i];
      int id = sit_css_custom_property_pool_lookup (pool, ref->name);
      SitCssVariableValue *var_value = NULL;
      gsize var_length = 0, var_refs = 0;
      SitCssVariableSet *source = style_variables;
      ResolveResult result = RESOLVE_INVALID;

      if (keyframes_variables)
        var_value = sit_css_variable_set_lookup (keyframes_variables, id, NULL);

      if (!var_value && style_variables)
        var_value = sit_css_variable_set_lookup (style_variables, id, &source);

      if (var_value)
        {
          result = resolve_references_do (var_value, property_id, source,
                                          keyframes_variables, FALSE,
                                          refs, &var_length, &var_refs);

          if (root && result == RESOLVE_ANIMATION_TAINTED)
            result = RESOLVE_INVALID;
        }

      if (result == RESOLVE_INVALID)
        {
          if (ref->fallback)
            {
              result = resolve_references_do (ref->fallback, property_id,
                                              style_variables, keyframes_variables,
                                              FALSE, refs, &var_length, &var_refs);

              if (root && result == RESOLVE_ANIMATION_TAINTED)
                result = RESOLVE_INVALID;
            }

          if (result != RESOLVE_SUCCESS)
            {
              ret = result;
              goto error;
            }
        }
      else if (result == RESOLVE_ANIMATION_TAINTED)
        {
          ret = RESOLVE_ANIMATION_TAINTED;
          goto error;
        }

      length += var_length - ref->length;
      n_refs += var_refs;

      if (length > MAX_TOKEN_LENGTH)
        {
          ret = RESOLVE_INVALID;
          goto error;
        }
    }

  if (out_length)
    *out_length = length;

  if (out_n_refs)
    *out_n_refs = n_refs;

  return ret;

error:
  /* Remove the references we added as if nothing happened */
  sit_css_refs_splice (refs, sit_css_refs_get_size (refs) - n_refs, n_refs, TRUE, NULL, 0);

  if (out_length)
    *out_length = 0;

  if (out_n_refs)
    *out_n_refs = 0;

  return ret;
}

static void
resolve_references (SitCssVariableValue *input,
                    guint                property_id,
                    SitCssStyle         *style,
                    SitCssVariableSet   *keyframes_variables,
                    SitCssRefs          *refs)
{
  if (resolve_references_do (input, property_id, style->variables,
                             keyframes_variables, TRUE, refs,
                             NULL, NULL) != RESOLVE_SUCCESS)
    {
      sit_css_refs_clear (refs);
    }
}

static void
parser_error (SitCssParser         *parser,
              const SitCssLocation *start,
              const SitCssLocation *end,
              const GError         *error,
              gpointer              user_data)
{
  SitStyleProvider *provider = user_data;
  GError *new_error = NULL;
  SitCssVariableValue **vars;
  char **names;
  gsize n_vars;

  sit_css_parser_get_expanding_variables (parser, &vars, &names, &n_vars);

  if (n_vars > 0)
    {
      for (int i = 0; i < n_vars; i++)
        {
          SitCssSection *section;

          if (names[i + 1])
            g_set_error (&new_error,
                         error->domain, error->code,
                         "While expanding %s: %s", names[i + 1], error->message);
          else
            g_set_error_literal (&new_error,
                                 error->domain, error->code,
                                 error->message);

          if (vars[i]->section == NULL)
            section = sit_css_section_new (sit_css_parser_get_file (parser), start, end);
          else
            section = sit_css_section_ref (vars[i]->section);

          sit_style_provider_emit_error (provider, section, new_error);

          sit_css_section_unref (section);
          g_clear_error (&new_error);
        }

      for (int i = 0; i < n_vars; i++)
        {
          if (vars[i])
            sit_css_variable_value_unref (vars[i]);
          g_free (names[i]);
        }

      g_free (vars);
      g_free (names);
    }
}

static SitCssValue *
sit_css_value_reference_compute (SitCssValue          *value,
                                 guint                 property_id,
                                 SitCssComputeContext *context)
{
  SitCssValue *result = NULL, *computed;
  SitCssRefs refs;
  guint shorthand_id = G_MAXUINT;

  if (SIT_IS_CSS_SHORTHAND_PROPERTY (value->property))
    {
      shorthand_id = _sit_css_shorthand_property_get_id (SIT_CSS_SHORTHAND_PROPERTY (value->property));
      if (context->shorthands && context->shorthands[shorthand_id])
        {
          result = sit_css_value_ref (context->shorthands[shorthand_id]);
          goto pick_subproperty;
        }
    }

  sit_css_refs_init (&refs);

  resolve_references (value->value, property_id, context->style, context->variables, &refs);

  if (sit_css_refs_get_size (&refs) > 0)
    {
      const SitCssToken *token;

      SitCssParser *value_parser =
        sit_css_parser_new_for_token_stream (value->value,
                                             value->file,
                                             (SitCssVariableValue **) refs.start,
                                             sit_css_refs_get_size (&refs),
                                             parser_error, context->provider,
                                             NULL);

      result = _sit_style_property_parse_value (value->property, value_parser);
      token = sit_css_parser_peek_token (value_parser);
      if (!sit_css_token_is (token, SIT_CSS_TOKEN_EOF))
        {
          char *junk;

          junk = sit_css_token_to_string (token);
          sit_css_parser_error_syntax (value_parser,
                                       "Junk at end of %s value: %s",
                                       value->property->name, junk);
          g_free (junk);

          g_clear_pointer (&result, sit_css_value_unref);
        }
      sit_css_parser_unref (value_parser);
    }

  sit_css_refs_clear (&refs);

  if (result == NULL)
    result = _sit_css_unset_value_new ();

  if (shorthand_id != G_MAXUINT)
    {
      SitCssValue *sub;

      if (context->shorthands)
        {
          g_assert (context->shorthands[shorthand_id] == NULL);
          context->shorthands[shorthand_id] = sit_css_value_ref (result);
        }

pick_subproperty:
      sub = sit_css_value_ref (_sit_css_array_value_get_nth (result, value->subproperty));
      sit_css_value_unref (result);
      result = sub;
    }

  computed = sit_css_value_compute (result, property_id, context);
  computed->is_computed = TRUE;

  sit_css_value_unref (result);

  return computed;
}

static gboolean
sit_css_value_reference_equal (const SitCssValue *value1,
                               const SitCssValue *value2)
{
  return FALSE;
}

static SitCssValue *
sit_css_value_reference_transition (SitCssValue *start,
                                    SitCssValue *end,
                                    guint        property_id,
                                    double       progress)
{
  return NULL;
}

static void
sit_css_value_reference_print (const SitCssValue *value,
                               GString           *string)
{
  sit_css_variable_value_print (value->value, string);
}

static const SitCssValueClass SIT_CSS_VALUE_REFERENCE = {
  "SitCssReferenceValue",
  sit_css_value_reference_free,
  sit_css_value_reference_compute,
  NULL,
  sit_css_value_reference_equal,
  sit_css_value_reference_transition,
  NULL,
  NULL,
  sit_css_value_reference_print
};

SitCssValue *
_sit_css_reference_value_new (SitStyleProperty    *property,
                              SitCssVariableValue *value,
                              GFile               *file)
{
  SitCssValue *result;

  result = sit_css_value_new (SitCssValue, &SIT_CSS_VALUE_REFERENCE);
  result->property = property;
  result->value = sit_css_variable_value_ref (value);
  result->contains_variables = TRUE;

  if (file)
    result->file = g_object_ref (file);
  else
    result->file = NULL;

  return result;
}

void
_sit_css_reference_value_set_subproperty (SitCssValue *value,
                                          guint        property)
{
  g_assert (SIT_IS_CSS_SHORTHAND_PROPERTY (value->property));

  value->subproperty = property;
}

