/* GTK - The GIMP Toolkit
 * Copyright (C) 2011 Benjamin Otte <otte@gnome.org>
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

#include "sitcsstypesprivate.h"

#include "sitcssnumbervalueprivate.h"

void
sit_css_change_print (SitCssChange  change,
                      GString      *string)
{
  const struct {
    SitCssChange flags;
    const char *name;
  } names[] = {
    { SIT_CSS_CHANGE_CLASS, "class" },
    { SIT_CSS_CHANGE_NAME, "name" },
    { SIT_CSS_CHANGE_ID, "id" },
    { SIT_CSS_CHANGE_FIRST_CHILD, "first-child" },
    { SIT_CSS_CHANGE_LAST_CHILD, "last-child" },
    { SIT_CSS_CHANGE_NTH_CHILD, "nth-child" },
    { SIT_CSS_CHANGE_NTH_LAST_CHILD, "nth-last-child" },
    { SIT_CSS_CHANGE_STATE, "state" },
    { SIT_CSS_CHANGE_HOVER, "hover" },
    { SIT_CSS_CHANGE_DISABLED, "disabled" },
    { SIT_CSS_CHANGE_BACKDROP, "backdrop" },
    { SIT_CSS_CHANGE_SELECTED, "selected" },

    { SIT_CSS_CHANGE_SIBLING_CLASS, "sibling-class" },
    { SIT_CSS_CHANGE_SIBLING_NAME, "sibling-name" },
    { SIT_CSS_CHANGE_SIBLING_ID, "sibling-id" },
    { SIT_CSS_CHANGE_SIBLING_FIRST_CHILD, "sibling-first-child" },
    { SIT_CSS_CHANGE_SIBLING_LAST_CHILD, "sibling-last-child" },
    { SIT_CSS_CHANGE_SIBLING_NTH_CHILD, "sibling-nth-child" },
    { SIT_CSS_CHANGE_SIBLING_NTH_LAST_CHILD, "sibling-nth-last-child" },
    { SIT_CSS_CHANGE_SIBLING_STATE, "sibling-state" },
    { SIT_CSS_CHANGE_SIBLING_HOVER, "sibling-hover" },
    { SIT_CSS_CHANGE_SIBLING_DISABLED, "sibling-disabled" },
    { SIT_CSS_CHANGE_SIBLING_BACKDROP, "sibling-backdrop" },
    { SIT_CSS_CHANGE_SIBLING_SELECTED, "sibling-selected" },

    { SIT_CSS_CHANGE_PARENT_CLASS, "parent-class" },
    { SIT_CSS_CHANGE_PARENT_NAME, "parent-name" },
    { SIT_CSS_CHANGE_PARENT_ID, "parent-id" },
    { SIT_CSS_CHANGE_PARENT_FIRST_CHILD, "parent-first-child" },
    { SIT_CSS_CHANGE_PARENT_LAST_CHILD, "parent-last-child" },
    { SIT_CSS_CHANGE_PARENT_NTH_CHILD, "parent-nth-child" },
    { SIT_CSS_CHANGE_PARENT_NTH_LAST_CHILD, "parent-nth-last-child" },
    { SIT_CSS_CHANGE_PARENT_STATE, "parent-state" },
    { SIT_CSS_CHANGE_PARENT_HOVER, "parent-hover" },
    { SIT_CSS_CHANGE_PARENT_DISABLED, "parent-disabled" },
    { SIT_CSS_CHANGE_PARENT_BACKDROP, "parent-backdrop" },
    { SIT_CSS_CHANGE_PARENT_SELECTED, "parent-selected" },

    { SIT_CSS_CHANGE_PARENT_SIBLING_CLASS, "parent-sibling-class" },
    { SIT_CSS_CHANGE_PARENT_SIBLING_NAME, "parent-sibling-name" },
    { SIT_CSS_CHANGE_PARENT_SIBLING_ID, "parent-sibling-id" },
    { SIT_CSS_CHANGE_PARENT_SIBLING_FIRST_CHILD, "parent-sibling-first-child" },
    { SIT_CSS_CHANGE_PARENT_SIBLING_LAST_CHILD, "parent-sibling-last-child" },
    { SIT_CSS_CHANGE_PARENT_SIBLING_NTH_CHILD, "parent-sibling-nth-child" },
    { SIT_CSS_CHANGE_PARENT_SIBLING_NTH_LAST_CHILD, "parent-sibling-nth-last-child" },
    { SIT_CSS_CHANGE_PARENT_SIBLING_STATE, "parent-sibling-state" },
    { SIT_CSS_CHANGE_PARENT_SIBLING_HOVER, "parent-sibling-hover" },
    { SIT_CSS_CHANGE_PARENT_SIBLING_DISABLED, "parent-sibling-disabled" },
    { SIT_CSS_CHANGE_PARENT_SIBLING_BACKDROP, "parent-sibling-backdrop" },
    { SIT_CSS_CHANGE_PARENT_SIBLING_SELECTED, "parent-sibling-selected" },

    { SIT_CSS_CHANGE_SOURCE, "source" },
    { SIT_CSS_CHANGE_PARENT_STYLE, "parent-style" },
    { SIT_CSS_CHANGE_TIMESTAMP, "timestamp" },
    { SIT_CSS_CHANGE_ANIMATIONS, "animations" },
  };
  guint i;
  gboolean first;

  first = TRUE;

  for (i = 0; i < G_N_ELEMENTS (names); i++)
    {
      if (change & names[i].flags)
        {
          if (first)
            first = FALSE;
          else
            g_string_append (string, "|");
          g_string_append (string, names[i].name);
        }
    }
}

SitCssDimension
sit_css_unit_get_dimension (SitCssUnit unit)
{
  switch (unit)
    {
    case SIT_CSS_NUMBER:
      return SIT_CSS_DIMENSION_NUMBER;

    case SIT_CSS_PERCENT:
      return SIT_CSS_DIMENSION_PERCENTAGE;

    case SIT_CSS_PX:
    case SIT_CSS_PT:
    case SIT_CSS_EM:
    case SIT_CSS_EX:
    case SIT_CSS_REM:
    case SIT_CSS_PC:
    case SIT_CSS_IN:
    case SIT_CSS_CM:
    case SIT_CSS_MM:
      return SIT_CSS_DIMENSION_LENGTH;

    case SIT_CSS_RAD:
    case SIT_CSS_DEG:
    case SIT_CSS_GRAD:
    case SIT_CSS_TURN:
      return SIT_CSS_DIMENSION_ANGLE;

    case SIT_CSS_S:
    case SIT_CSS_MS:
      return SIT_CSS_DIMENSION_TIME;

    default:
      g_assert_not_reached ();
      return SIT_CSS_DIMENSION_PERCENTAGE;
    }
}

char *
sit_css_change_to_string (SitCssChange change)
{
  GString *string = g_string_new (NULL);

  sit_css_change_print (change, string);

  return g_string_free (string, FALSE);
}

const char *
sit_css_pseudoclass_name (SitStateFlags state)
{
  static const char * state_names[] = {
    "active",
    "hover",
    "selected",
    "disabled",
    "indeterminate",
    "focus",
    "backdrop",
    "dir(ltr)",
    "dir(rtl)",
    "link",
    "visited",
    "checked",
    "drop(active)",
    "focus-visible",
    "focus-within"
  };
  guint i;

  for (i = 0; i < G_N_ELEMENTS (state_names); i++)
    {
      if (state == (1 << i))
        return state_names[i];
    }

  return NULL;
}

