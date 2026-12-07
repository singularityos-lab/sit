/*
 * Copyright © 2018 Red Hat Inc.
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
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#include "config.h"

#include "sitcssdynamicprivate.h"
#include "sitprogresstrackerprivate.h"

struct _SitCssDynamic
{
  SitStyleAnimation parent;
  gint64            timestamp;
};

static SitStyleAnimation *
sit_css_dynamic_advance (SitStyleAnimation    *style_animation,
                         gint64                timestamp)
{
  return sit_css_dynamic_new (timestamp);
}

static void
sit_css_dynamic_apply_values (SitStyleAnimation    *style_animation,
                              SitCssAnimatedStyle  *style)
{
  SitCssDynamic *dynamic = (SitCssDynamic *)style_animation;
  guint i;

  for (i = 0; i < SIT_CSS_PROPERTY_N_PROPERTIES; i++)
    {
      SitCssValue *value, *dynamic_value;

      value = sit_css_style_get_value (SIT_CSS_STYLE (style), i);
      dynamic_value = sit_css_value_get_dynamic_value (value, dynamic->timestamp);
      if (value != dynamic_value)
        sit_css_animated_style_set_animated_value (style, i, dynamic_value);
      else
        sit_css_value_unref (dynamic_value);
    }
}

static gboolean
sit_css_dynamic_is_finished (SitStyleAnimation *style_animation)
{
  return FALSE;
}

static gboolean
sit_css_dynamic_is_static (SitStyleAnimation *style_animation)
{
  return FALSE;
}

static void
sit_css_dynamic_free (SitStyleAnimation *animation)
{
  g_free (animation);
}

static const SitStyleAnimationClass SIT_CSS_DYNAMIC_CLASS = {
  "SitCssDynamic",
  sit_css_dynamic_free,
  sit_css_dynamic_is_finished,
  sit_css_dynamic_is_static,
  sit_css_dynamic_apply_values,
  sit_css_dynamic_advance,
};

SitStyleAnimation *
sit_css_dynamic_new (gint64 timestamp)
{
  SitCssDynamic *dynamic = g_new (SitCssDynamic, 1);

  dynamic->parent.class = &SIT_CSS_DYNAMIC_CLASS;
  dynamic->parent.ref_count = 1;
  dynamic->timestamp = timestamp;

  return (SitStyleAnimation *)dynamic;
}

