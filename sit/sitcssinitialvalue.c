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

#include "sitcssinitialvalueprivate.h"

#include "sitcssarrayvalueprivate.h"
#include "sitcssnumbervalueprivate.h"
#include "sitcssstringvalueprivate.h"
#include "sitcssstylepropertyprivate.h"
#include "sitsettingsprivate.h"
#include "sitstyleproviderprivate.h"

struct _SitCssValue {
  SIT_CSS_VALUE_BASE
};

static void G_GNUC_NORETURN
sit_css_value_initial_free (SitCssValue *value)
{
  /* Can only happen if the unique value gets unreffed too often */
  g_assert_not_reached ();
}

static SitCssValue *
sit_css_value_initial_compute (SitCssValue          *value,
                               guint                 property_id,
                               SitCssComputeContext *context)
{
  SitSettings *settings;

  switch (property_id)
    {
    case SIT_CSS_PROPERTY_DPI:
      settings = sit_style_provider_get_settings (context->provider);
      if (settings)
        {
          int dpi_int;

          g_object_get (settings, "gtk-xft-dpi", &dpi_int, NULL);

          if (dpi_int > 0.0)
            return sit_css_number_value_new (dpi_int / 1024., SIT_CSS_NUMBER);
        }
      break;

    case SIT_CSS_PROPERTY_FONT_FAMILY:
      settings = sit_style_provider_get_settings (context->provider);
      if (settings && sit_settings_get_font_family (settings) != NULL)
        return _sit_css_array_value_new (_sit_css_string_value_new (sit_settings_get_font_family (settings)));
      break;

    default:
      break;
    }

  return sit_css_value_compute (_sit_css_style_property_get_initial_value (_sit_css_style_property_lookup_by_id (property_id)),
                                 property_id,
                                 context);
}

static gboolean
sit_css_value_initial_equal (const SitCssValue *value1,
                             const SitCssValue *value2)
{
  return TRUE;
}

static SitCssValue *
sit_css_value_initial_transition (SitCssValue *start,
                                  SitCssValue *end,
                                  guint        property_id,
                                  double       progress)
{
  return NULL;
}

static void
sit_css_value_initial_print (const SitCssValue *value,
                             GString           *string)
{
  g_string_append (string, "initial");
}

static const SitCssValueClass SIT_CSS_VALUE_INITIAL = {
  "SitCssInitialValue",
  sit_css_value_initial_free,
  sit_css_value_initial_compute,
  NULL,
  sit_css_value_initial_equal,
  sit_css_value_initial_transition,
  NULL,
  NULL,
  sit_css_value_initial_print
};

static SitCssValue initial = { &SIT_CSS_VALUE_INITIAL, 1 };

SitCssValue *
_sit_css_initial_value_new (void)
{
  return sit_css_value_ref (&initial);
}

SitCssValue *
_sit_css_initial_value_get (void)
{
  return &initial;
}
SitCssValue *
_sit_css_initial_value_new_compute (guint                 property_id,
                                    SitCssComputeContext *context)
{
  return sit_css_value_initial_compute (NULL,
                                        property_id,
                                        context);
}
