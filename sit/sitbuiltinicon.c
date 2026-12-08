
/*
 * Copyright © 2015 Endless Mobile, Inc.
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
 * Authors: Cosimo Cecchi <cosimoc@gnome.org>
 */

#include "config.h"

#include "sitcssnodeprivate.h"
#include "sitcssnumbervalueprivate.h"
#include "sitbuiltiniconprivate.h"
#include "sitwidgetprivate.h"
#include "sitrendericonprivate.h"
#include "sit/render/sitrendersnapshot.h"

/* SitBuiltinIcon was a minimal widget wrapped around a SitBuiltinIcon gadget,
 * It should be used whenever builtin-icon functionality is desired
 * but a widget is needed for other reasons.
 */

struct _SitBuiltinIcon
{
  SitWidget parent;
};

G_DEFINE_TYPE (SitBuiltinIcon, sit_builtin_icon, SIT_TYPE_WIDGET)

static void
sit_builtin_icon_snapshot (SitWidget   *widget,
                           SitSnapshot *snapshot)
{
  SitCssStyle *style = sit_css_node_get_style (sit_widget_get_css_node (widget));
  int width, height;

  width = sit_widget_get_width (widget);
  height = sit_widget_get_height (widget);

  if (width > 0 && height > 0)
    sit_css_style_snapshot_icon (style, snapshot, width, height);
}

static void
sit_builtin_icon_css_changed (SitWidget         *widget,
                              SitCssStyleChange *change)
{
  SIT_WIDGET_CLASS (sit_builtin_icon_parent_class)->css_changed (widget, change);

  if (change == NULL ||
      sit_css_style_change_affects (change, SIT_CSS_AFFECTS_ICON_SIZE))
    {
      sit_widget_queue_resize (widget);
    }
  else if (sit_css_style_change_affects (change, SIT_CSS_AFFECTS_ICON_TEXTURE |
                                                 SIT_CSS_AFFECTS_ICON_REDRAW))
    {
      sit_widget_queue_draw (widget);
    }
}

static void
sit_builtin_icon_measure (SitWidget      *widget,
                          SitOrientation  orientation,
                          int             for_size,
                          int            *minimum,
                          int            *natural,
                          int            *minimum_baseline,
                          int            *natural_baseline)
{
  SitCssStyle *style;

  style = sit_css_node_get_style (sit_widget_get_css_node (widget));

  *minimum = *natural = sit_css_number_value_get (style->icon->icon_size, 100);
}

static void
sit_builtin_icon_class_init (SitBuiltinIconClass *klass)
{
  SitWidgetClass *wclass = SIT_WIDGET_CLASS (klass);

  wclass->snapshot = sit_builtin_icon_snapshot;
  wclass->measure = sit_builtin_icon_measure;
  wclass->css_changed = sit_builtin_icon_css_changed;
}

static void
sit_builtin_icon_init (SitBuiltinIcon *self)
{
}

SitWidget *
sit_builtin_icon_new (const char *css_name)
{
  return g_object_new (SIT_TYPE_BUILTIN_ICON,
                       "css-name", css_name,
                       NULL);
}

void
sit_builtin_icon_set_css_name (SitBuiltinIcon *self,
                               const char     *css_name)
{
  sit_css_node_set_name (sit_widget_get_css_node (SIT_WIDGET (self)),
                         g_quark_from_string (css_name));
}
