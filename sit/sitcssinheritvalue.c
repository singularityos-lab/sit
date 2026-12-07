/* GTK - The GIMP Toolkit
 * Copyright (C) 2011 Red Hat, Inc.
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

#include "config.h"

#include "sitcssinheritvalueprivate.h"

#include "sitcssinitialvalueprivate.h"
#include "sitcssstyleprivate.h"

struct _SitCssValue {
  SIT_CSS_VALUE_BASE
};

static void G_GNUC_NORETURN
sit_css_value_inherit_free (SitCssValue *value)
{
  /* Can only happen if the unique value gets unreffed too often */
  g_assert_not_reached ();
}

static SitCssValue *
sit_css_value_inherit_compute (SitCssValue          *value,
                               guint                 property_id,
                               SitCssComputeContext *context)
{
  if (context->parent_style)
    {
      return sit_css_value_ref (sit_css_style_get_value (context->parent_style, property_id));
    }
  else
    {
      return sit_css_value_compute (_sit_css_initial_value_get (),
                                    property_id,
                                    context);
    }
}

static gboolean
sit_css_value_inherit_equal (const SitCssValue *value1,
                             const SitCssValue *value2)
{
  return TRUE;
}

static SitCssValue *
sit_css_value_inherit_transition (SitCssValue *start,
                                  SitCssValue *end,
                                  guint        property_id,
                                  double       progress)
{
  return NULL;
}

static void
sit_css_value_inherit_print (const SitCssValue *value,
                             GString           *string)
{
  g_string_append (string, "inherit");
}

static const SitCssValueClass SIT_CSS_VALUE_INHERIT = {
  "SitCssInheritValue",
  sit_css_value_inherit_free,
  sit_css_value_inherit_compute,
  NULL,
  sit_css_value_inherit_equal,
  sit_css_value_inherit_transition,
  NULL,
  NULL,
  sit_css_value_inherit_print
};

static SitCssValue inherit = { &SIT_CSS_VALUE_INHERIT, 1 };

SitCssValue *
_sit_css_inherit_value_new (void)
{
  return sit_css_value_ref (&inherit);
}

SitCssValue *
_sit_css_inherit_value_get (void)
{
  return &inherit;
}
