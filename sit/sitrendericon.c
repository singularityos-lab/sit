/* GTK - The GIMP Toolkit
 * Copyright (C) 2014,2015 Benjamin Otte
 * 
 * Authors: Benjamin Otte <otte@gnome.org>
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

#include "sitrendericonprivate.h"

#include "sitcsscolorvalueprivate.h"
#include "sitcssfiltervalueprivate.h"
#include "sitcssimagevalueprivate.h"
#include "sitcssshadowvalueprivate.h"
#include "sitcssstyleprivate.h"
#include "sitcsstransformvalueprivate.h"
#include "sitcssnumbervalueprivate.h"
#include "siticonthemeprivate.h"
#include "sit/render/sitrendersnapshot.h"
#include "sit/render/sitsymbolicpaintable.h"
#include "sittransform.h"

#include <math.h>

void
sit_css_style_snapshot_icon (SitCssStyle *style,
                             SitSnapshot *snapshot,
                             double       width,
                             double       height)
{
  SitTransform *transform;
  SitCssImage *image;
  gboolean has_shadow;

  g_return_if_fail (style != NULL);
  g_return_if_fail (snapshot != NULL);

  if (width == 0.0 || height == 0.0)
    return;

  image = _sit_css_image_value_get_image (style->used->icon_source);
  if (image == NULL)
    return;

  transform = sit_css_transform_value_get_transform (style->other->icon_transform);

  sit_snapshot_push_debug (snapshot, "CSS Icon @ %gx%g", width, height);

  sit_css_filter_value_push_snapshot (style->other->icon_filter, snapshot);

  has_shadow = sit_css_shadow_value_push_snapshot (style->used->icon_shadow, snapshot);

  if (transform == NULL)
    {
      sit_css_image_snapshot (image, snapshot, width, height);
    }
  else
    {
      sit_snapshot_save (snapshot);

      /* XXX: Implement -sit-icon-transform-origin instead of hardcoding "50% 50%" here */
      sit_snapshot_translate (snapshot, &GRAPHENE_POINT_INIT (width / 2.0, height / 2.0));
      sit_snapshot_transform (snapshot, transform);
      sit_snapshot_translate (snapshot, &GRAPHENE_POINT_INIT (- width / 2.0, - height / 2.0));

      sit_css_image_snapshot (image, snapshot, width, height);

      sit_snapshot_restore (snapshot);
    }

  if (has_shadow)
    sit_snapshot_pop (snapshot);

  sit_css_filter_value_pop_snapshot (style->other->icon_filter,
                                     &GRAPHENE_RECT_INIT (0, 0, width, height),
                                     snapshot);

  sit_snapshot_pop (snapshot);

  sit_transform_unref (transform);
}

void
sit_css_style_snapshot_icon_paintable (SitCssStyle  *style,
                                       SitSnapshot  *snapshot,
                                       SitPaintable *paintable,
                                       double        width,
                                       double        height)
{
  SitTransform *transform;
  gboolean has_shadow;
  gboolean is_symbolic_paintable;
  SitRGBA colors[5];
  double weight = 400;

  g_return_if_fail (style != NULL);
  g_return_if_fail (snapshot != NULL);
  g_return_if_fail (SIT_IS_PAINTABLE (paintable));
  g_return_if_fail (width > 0);
  g_return_if_fail (height > 0);

  transform = sit_css_transform_value_get_transform (style->other->icon_transform);

  sit_css_filter_value_push_snapshot (style->other->icon_filter, snapshot);

  has_shadow = sit_css_shadow_value_push_snapshot (style->used->icon_shadow, snapshot);

  is_symbolic_paintable = SIT_IS_SYMBOLIC_PAINTABLE (paintable);
  if (is_symbolic_paintable)
    {
      SitCssValue *value;

      value = sit_css_style_get_value (style, SIT_CSS_PROPERTY_ICON_WEIGHT);
      weight = sit_css_number_value_get (value, 100);

      sit_css_style_lookup_symbolic_colors (style, colors);

      if (sit_rgba_is_clear (&colors[0]))
        goto transparent;
    }

  if (transform == NULL)
    {
      if (is_symbolic_paintable)
        sit_symbolic_paintable_snapshot_with_weight (SIT_SYMBOLIC_PAINTABLE (paintable), snapshot, width, height, colors, G_N_ELEMENTS (colors), weight);
      else
        sit_paintable_snapshot (paintable, snapshot, width, height);
    }
  else
    {
      sit_snapshot_save (snapshot);

      /* XXX: Implement -sit-icon-transform-origin instead of hardcoding "50% 50%" here */
      sit_snapshot_translate (snapshot, &GRAPHENE_POINT_INIT (width / 2.0, height / 2.0));
      sit_snapshot_transform (snapshot, transform);
      sit_snapshot_translate (snapshot, &GRAPHENE_POINT_INIT (- width / 2.0, - height / 2.0));

      if (is_symbolic_paintable)
        sit_symbolic_paintable_snapshot_with_weight (SIT_SYMBOLIC_PAINTABLE (paintable), snapshot, width, height, colors, G_N_ELEMENTS (colors), weight);
      else
        sit_paintable_snapshot (paintable, snapshot, width, height);

      sit_snapshot_restore (snapshot);
    }

transparent:
  if (has_shadow)
    sit_snapshot_pop (snapshot);

  sit_css_filter_value_pop_snapshot (style->other->icon_filter,
                                     &GRAPHENE_RECT_INIT (0, 0, width, height),
                                     snapshot);

  sit_transform_unref (transform);
}
