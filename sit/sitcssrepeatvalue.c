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

#include "sitcssrepeatvalueprivate.h"

#include "sitcssnumbervalueprivate.h"

struct _SitCssValue {
  SIT_CSS_VALUE_BASE
  SitCssRepeatStyle x;
  SitCssRepeatStyle y;
};

static void
sit_css_value_repeat_free (SitCssValue *value)
{
  g_free (value);
}

static SitCssValue *
sit_css_value_repeat_compute (SitCssValue          *value,
                              guint                 property_id,
                              SitCssComputeContext *context)
{
  return sit_css_value_ref (value);
}

static gboolean
sit_css_value_repeat_equal (const SitCssValue *repeat1,
                            const SitCssValue *repeat2)
{
  return repeat1->x == repeat2->x
      && repeat1->y == repeat2->y;
}

static SitCssValue *
sit_css_value_repeat_transition (SitCssValue *start,
                                 SitCssValue *end,
                                 guint        property_id,
                                 double       progress)
{
  return NULL;
}

static void
sit_css_value_background_repeat_print (const SitCssValue *repeat,
                                       GString           *string)
{
  static const char *names[] = {
    "no-repeat",
    "repeat",
    "round",
    "space"
  };

  if (repeat->x == repeat->y)
    {
      g_string_append (string, names[repeat->x]);
    }
  else if (repeat->x == SIT_CSS_REPEAT_STYLE_REPEAT &&
           repeat->y == SIT_CSS_REPEAT_STYLE_NO_REPEAT)
    {
      g_string_append (string, "repeat-x");
    }
  else if (repeat->x == SIT_CSS_REPEAT_STYLE_NO_REPEAT &&
           repeat->y == SIT_CSS_REPEAT_STYLE_REPEAT)
    {
      g_string_append (string, "repeat-y");
    }
  else
    {
      g_string_append (string, names[repeat->x]);
      g_string_append_c (string, ' ');
      g_string_append (string, names[repeat->y]);
    }
}

static void
sit_css_value_border_repeat_print (const SitCssValue *repeat,
                                   GString           *string)
{
  static const char *names[] = {
    "stretch",
    "repeat",
    "round",
    "space"
  };

  g_string_append (string, names[repeat->x]);
  if (repeat->x != repeat->y)
    {
      g_string_append_c (string, ' ');
      g_string_append (string, names[repeat->y]);
    }
}

static const SitCssValueClass SIT_CSS_VALUE_BACKGROUND_REPEAT = {
  "SitCssBackgroundRepeatValue",
  sit_css_value_repeat_free,
  sit_css_value_repeat_compute,
  NULL,
  sit_css_value_repeat_equal,
  sit_css_value_repeat_transition,
  NULL,
  NULL,
  sit_css_value_background_repeat_print
};

static const SitCssValueClass SIT_CSS_VALUE_BORDER_REPEAT = {
  "SitCssBorderRepeatValue",
  sit_css_value_repeat_free,
  sit_css_value_repeat_compute,
  NULL,
  sit_css_value_repeat_equal,
  sit_css_value_repeat_transition,
  NULL,
  NULL,
  sit_css_value_border_repeat_print
};
/* BACKGROUND REPEAT */

static struct {
  const char *name;
  SitCssValue values[4];
} background_repeat_values[4] = {
  { "no-repeat",
  { { &SIT_CSS_VALUE_BACKGROUND_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_NO_REPEAT, SIT_CSS_REPEAT_STYLE_NO_REPEAT },
    { &SIT_CSS_VALUE_BACKGROUND_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_NO_REPEAT, SIT_CSS_REPEAT_STYLE_REPEAT    },
    { &SIT_CSS_VALUE_BACKGROUND_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_NO_REPEAT, SIT_CSS_REPEAT_STYLE_ROUND     },
    { &SIT_CSS_VALUE_BACKGROUND_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_NO_REPEAT, SIT_CSS_REPEAT_STYLE_SPACE     }
  } },
  { "repeat",
  { { &SIT_CSS_VALUE_BACKGROUND_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_REPEAT,    SIT_CSS_REPEAT_STYLE_NO_REPEAT },
    { &SIT_CSS_VALUE_BACKGROUND_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_REPEAT,    SIT_CSS_REPEAT_STYLE_REPEAT    },
    { &SIT_CSS_VALUE_BACKGROUND_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_REPEAT,    SIT_CSS_REPEAT_STYLE_ROUND     },
    { &SIT_CSS_VALUE_BACKGROUND_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_REPEAT,    SIT_CSS_REPEAT_STYLE_SPACE     }
  } }, 
  { "round",
  { { &SIT_CSS_VALUE_BACKGROUND_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_ROUND,     SIT_CSS_REPEAT_STYLE_NO_REPEAT },
    { &SIT_CSS_VALUE_BACKGROUND_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_ROUND,     SIT_CSS_REPEAT_STYLE_REPEAT    },
    { &SIT_CSS_VALUE_BACKGROUND_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_ROUND,     SIT_CSS_REPEAT_STYLE_ROUND     },
    { &SIT_CSS_VALUE_BACKGROUND_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_ROUND,     SIT_CSS_REPEAT_STYLE_SPACE     }
  } }, 
  { "space",
  { { &SIT_CSS_VALUE_BACKGROUND_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_SPACE,     SIT_CSS_REPEAT_STYLE_NO_REPEAT },
    { &SIT_CSS_VALUE_BACKGROUND_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_SPACE,     SIT_CSS_REPEAT_STYLE_REPEAT    },
    { &SIT_CSS_VALUE_BACKGROUND_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_SPACE,     SIT_CSS_REPEAT_STYLE_ROUND     },
    { &SIT_CSS_VALUE_BACKGROUND_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_SPACE,     SIT_CSS_REPEAT_STYLE_SPACE     }
  } }
};

SitCssValue *
_sit_css_background_repeat_value_new (SitCssRepeatStyle x,
                                      SitCssRepeatStyle y)
{
  return sit_css_value_ref (&background_repeat_values[x].values[y]);
}

static gboolean
_sit_css_background_repeat_style_try (SitCssParser      *parser,
                                      SitCssRepeatStyle *result)
{
  guint i;

  for (i = 0; i < G_N_ELEMENTS (background_repeat_values); i++)
    {
      if (sit_css_parser_try_ident (parser, background_repeat_values[i].name))
        {
          *result = i;
          return TRUE;
        }
    }

  return FALSE;
}

SitCssValue *
_sit_css_background_repeat_value_try_parse (SitCssParser *parser)
{
  SitCssRepeatStyle x, y;

  g_return_val_if_fail (parser != NULL, NULL);

  if (sit_css_parser_try_ident (parser, "repeat-x"))
    return _sit_css_background_repeat_value_new (SIT_CSS_REPEAT_STYLE_REPEAT, SIT_CSS_REPEAT_STYLE_NO_REPEAT);
  if (sit_css_parser_try_ident (parser, "repeat-y"))
    return _sit_css_background_repeat_value_new (SIT_CSS_REPEAT_STYLE_NO_REPEAT, SIT_CSS_REPEAT_STYLE_REPEAT);

  if (!_sit_css_background_repeat_style_try (parser, &x))
    return NULL;

  if (!_sit_css_background_repeat_style_try (parser, &y))
    y = x;

  return _sit_css_background_repeat_value_new (x, y);
}

SitCssRepeatStyle
_sit_css_background_repeat_value_get_x (const SitCssValue *repeat)
{
  g_return_val_if_fail (repeat->class == &SIT_CSS_VALUE_BACKGROUND_REPEAT, SIT_CSS_REPEAT_STYLE_NO_REPEAT);

  return repeat->x;
}

SitCssRepeatStyle
_sit_css_background_repeat_value_get_y (const SitCssValue *repeat)
{
  g_return_val_if_fail (repeat->class == &SIT_CSS_VALUE_BACKGROUND_REPEAT, SIT_CSS_REPEAT_STYLE_NO_REPEAT);

  return repeat->y;
}

/* BORDER IMAGE REPEAT */

static struct {
  const char *name;
  SitCssValue values[4];
} border_repeat_values[4] = {
  { "stretch",
  { { &SIT_CSS_VALUE_BORDER_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_STRETCH, SIT_CSS_REPEAT_STYLE_STRETCH },
    { &SIT_CSS_VALUE_BORDER_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_STRETCH, SIT_CSS_REPEAT_STYLE_REPEAT  },
    { &SIT_CSS_VALUE_BORDER_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_STRETCH, SIT_CSS_REPEAT_STYLE_ROUND   },
    { &SIT_CSS_VALUE_BORDER_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_STRETCH, SIT_CSS_REPEAT_STYLE_SPACE   }
  } },
  { "repeat",
  { { &SIT_CSS_VALUE_BORDER_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_REPEAT,  SIT_CSS_REPEAT_STYLE_STRETCH },
    { &SIT_CSS_VALUE_BORDER_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_REPEAT,  SIT_CSS_REPEAT_STYLE_REPEAT  },
    { &SIT_CSS_VALUE_BORDER_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_REPEAT,  SIT_CSS_REPEAT_STYLE_ROUND   },
    { &SIT_CSS_VALUE_BORDER_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_REPEAT,  SIT_CSS_REPEAT_STYLE_SPACE   }
  } }, 
  { "round",
  { { &SIT_CSS_VALUE_BORDER_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_ROUND,   SIT_CSS_REPEAT_STYLE_STRETCH },
    { &SIT_CSS_VALUE_BORDER_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_ROUND,   SIT_CSS_REPEAT_STYLE_REPEAT  },
    { &SIT_CSS_VALUE_BORDER_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_ROUND,   SIT_CSS_REPEAT_STYLE_ROUND   },
    { &SIT_CSS_VALUE_BORDER_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_ROUND,   SIT_CSS_REPEAT_STYLE_SPACE   }
  } }, 
  { "space",
  { { &SIT_CSS_VALUE_BORDER_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_SPACE,   SIT_CSS_REPEAT_STYLE_STRETCH },
    { &SIT_CSS_VALUE_BORDER_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_SPACE,   SIT_CSS_REPEAT_STYLE_REPEAT  },
    { &SIT_CSS_VALUE_BORDER_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_SPACE,   SIT_CSS_REPEAT_STYLE_ROUND   },
    { &SIT_CSS_VALUE_BORDER_REPEAT, 1, 1, 0, 0, SIT_CSS_REPEAT_STYLE_SPACE,   SIT_CSS_REPEAT_STYLE_SPACE   }
  } }
};

SitCssValue *
_sit_css_border_repeat_value_new (SitCssRepeatStyle x,
                                  SitCssRepeatStyle y)
{
  return sit_css_value_ref (&border_repeat_values[x].values[y]);
}

static gboolean
_sit_css_border_repeat_style_try (SitCssParser      *parser,
                                  SitCssRepeatStyle *result)
{
  guint i;

  for (i = 0; i < G_N_ELEMENTS (border_repeat_values); i++)
    {
      if (sit_css_parser_try_ident (parser, border_repeat_values[i].name))
        {
          *result = i;
          return TRUE;
        }
    }

  return FALSE;
}

SitCssValue *
_sit_css_border_repeat_value_try_parse (SitCssParser *parser)
{
  SitCssRepeatStyle x, y;

  g_return_val_if_fail (parser != NULL, NULL);

  if (!_sit_css_border_repeat_style_try (parser, &x))
    return NULL;

  if (!_sit_css_border_repeat_style_try (parser, &y))
    y = x;

  return _sit_css_border_repeat_value_new (x, y);
}

SitCssRepeatStyle
_sit_css_border_repeat_value_get_x (const SitCssValue *repeat)
{
  g_return_val_if_fail (repeat->class == &SIT_CSS_VALUE_BORDER_REPEAT, SIT_CSS_REPEAT_STYLE_STRETCH);

  return repeat->x;
}

SitCssRepeatStyle
_sit_css_border_repeat_value_get_y (const SitCssValue *repeat)
{
  g_return_val_if_fail (repeat->class == &SIT_CSS_VALUE_BORDER_REPEAT, SIT_CSS_REPEAT_STYLE_STRETCH);

  return repeat->y;
}

