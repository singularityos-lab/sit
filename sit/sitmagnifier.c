/* GTK - The GIMP Toolkit
 * Copyright © 2013 Carlos Garnacho <carlosg@gnome.org>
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
#include "sit/sit.h"
#include "sitmagnifierprivate.h"
#include "sitwidgetprivate.h"
#include "sit/render/sitrendersnapshot.h"
#include "sitcssboxesprivate.h"

enum {
  PROP_INSPECTED = 1,
  PROP_RESIZE,
  PROP_MAGNIFICATION
};

struct _SitMagnifier
{
  SitWidget parent_instance;

  SitPaintable *paintable;
  double magnification;
  int x;
  int y;
  gboolean resize;
};

typedef struct
{
  SitWidgetClass parent_class;
} SitMagnifierClass;

G_DEFINE_TYPE (SitMagnifier, sit_magnifier, SIT_TYPE_WIDGET)

static void
_sit_magnifier_set_property (GObject      *object,
                             guint         param_id,
                             const GValue *value,
                             GParamSpec   *pspec)
{
  SitMagnifier *magnifier = SIT_MAGNIFIER (object);

  switch (param_id)
    {
    case PROP_INSPECTED:
      _sit_magnifier_set_inspected (magnifier, g_value_get_object (value));
      break;

    case PROP_MAGNIFICATION:
      _sit_magnifier_set_magnification (magnifier, g_value_get_double (value));
      break;

    case PROP_RESIZE:
      _sit_magnifier_set_resize (magnifier, g_value_get_boolean (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, param_id, pspec);
    }
}

static void
_sit_magnifier_get_property (GObject    *object,
                             guint       param_id,
                             GValue     *value,
                             GParamSpec *pspec)
{
  SitMagnifier *magnifier = SIT_MAGNIFIER (object);

  switch (param_id)
    {
    case PROP_INSPECTED:
      g_value_set_object (value, sit_widget_paintable_get_widget (SIT_WIDGET_PAINTABLE (magnifier->paintable)));
      break;

    case PROP_MAGNIFICATION:
      g_value_set_double (value, magnifier->magnification);
      break;

    case PROP_RESIZE:
      g_value_set_boolean (value, magnifier->resize);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, param_id, pspec);
    }
}

static void
sit_magnifier_snapshot (SitWidget   *widget,
                        SitSnapshot *snapshot)
{
  SitMagnifier *magnifier = SIT_MAGNIFIER (widget);
  double width, height, paintable_width, paintable_height;
  SitWidget *inspected;
  SitCssBoxes boxes;
  const graphene_rect_t *content_rect;
  const graphene_rect_t *border_rect;
  graphene_point_t offset;

  inspected = sit_widget_paintable_get_widget (SIT_WIDGET_PAINTABLE (magnifier->paintable));
  if (inspected == NULL)
    return;

  sit_css_boxes_init (&boxes, inspected);
  content_rect = sit_css_boxes_get_content_rect (&boxes);
  border_rect = sit_css_boxes_get_border_rect (&boxes);

  offset.x = content_rect->origin.x - border_rect->origin.x;
  offset.y = content_rect->origin.y - border_rect->origin.y;

  width = sit_widget_get_width (widget);
  height = sit_widget_get_height (widget);
  paintable_width = sit_paintable_get_intrinsic_width (magnifier->paintable);
  paintable_height = sit_paintable_get_intrinsic_height (magnifier->paintable);
  if (paintable_width <= 0.0 || paintable_height <= 0.0)
    return;

  sit_snapshot_save (snapshot);
  if (!magnifier->resize)
    sit_snapshot_translate (snapshot, &GRAPHENE_POINT_INIT (width / 2, height / 2));
  sit_snapshot_scale (snapshot, magnifier->magnification, magnifier->magnification);
  sit_snapshot_translate (snapshot, &GRAPHENE_POINT_INIT (
                          - CLAMP (magnifier->x + offset.x, 0, paintable_width),
                          - CLAMP (magnifier->y + offset.y, 0, paintable_height)));

  sit_paintable_snapshot (magnifier->paintable, snapshot, paintable_width, paintable_height);
  sit_snapshot_restore (snapshot);
}

static void
sit_magnifier_measure (SitWidget      *widget,
                       SitOrientation  orientation,
                       int             for_size,
                       int            *minimum,
                       int            *natural,
                       int            *minimum_baseline,
                       int            *natural_baseline)
{
  SitMagnifier *magnifier = SIT_MAGNIFIER (widget);
  int size;

  if (magnifier->resize)
    {
      if (orientation == SIT_ORIENTATION_HORIZONTAL)
        size = magnifier->magnification * sit_paintable_get_intrinsic_width (magnifier->paintable);
      else
        size = magnifier->magnification * sit_paintable_get_intrinsic_height (magnifier->paintable);
    }
  else
    size = 0;

  *minimum = size;
  *natural = size;
}

static void
sit_magnifier_dispose (GObject *object)
{
  SitMagnifier *magnifier = SIT_MAGNIFIER (object);

  if (magnifier->paintable)
    _sit_magnifier_set_inspected (magnifier, NULL);

  g_clear_object (&magnifier->paintable);

  G_OBJECT_CLASS (sit_magnifier_parent_class)->dispose (object);
}

static void
sit_magnifier_class_init (SitMagnifierClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->set_property = _sit_magnifier_set_property;
  object_class->get_property = _sit_magnifier_get_property;
  object_class->dispose = sit_magnifier_dispose;

  widget_class->snapshot = sit_magnifier_snapshot;
  widget_class->measure = sit_magnifier_measure;

  g_object_class_install_property (object_class,
                                   PROP_INSPECTED,
                                   g_param_spec_object ("inspected", NULL, NULL,
                                                        SIT_TYPE_WIDGET,
                                                        G_PARAM_READWRITE));
  g_object_class_install_property (object_class,
                                   PROP_MAGNIFICATION,
                                   g_param_spec_double ("magnification", NULL, NULL,
                                                        1, G_MAXDOUBLE, 1,
                                                        G_PARAM_READWRITE));
  g_object_class_install_property (object_class,
                                   PROP_RESIZE,
                                   g_param_spec_boolean ("resize", NULL, NULL,
                                                         FALSE,
                                                         G_PARAM_READWRITE));

  sit_widget_class_set_css_name (widget_class, "magnifier");
}

static void
sit_magnifier_init (SitMagnifier *magnifier)
{
  SitWidget *widget = SIT_WIDGET (magnifier);

  sit_widget_set_overflow (widget, SIT_OVERFLOW_HIDDEN);

  magnifier->magnification = 1;
  magnifier->resize = FALSE;
  magnifier->paintable = sit_widget_paintable_new (NULL);
  g_signal_connect_swapped (magnifier->paintable, "invalidate-contents", G_CALLBACK (sit_widget_queue_draw), magnifier);
  g_signal_connect_swapped (magnifier->paintable, "invalidate-size", G_CALLBACK (sit_widget_queue_resize), magnifier);
}

SitWidget *
_sit_magnifier_new (SitWidget *inspected)
{
  g_return_val_if_fail (SIT_IS_WIDGET (inspected), NULL);

  return g_object_new (SIT_TYPE_MAGNIFIER,
                       "inspected", inspected,
                       NULL);
}

SitWidget *
_sit_magnifier_get_inspected (SitMagnifier *magnifier)
{
  g_return_val_if_fail (SIT_IS_MAGNIFIER (magnifier), NULL);

  return sit_widget_paintable_get_widget (SIT_WIDGET_PAINTABLE (magnifier->paintable));
}

void
_sit_magnifier_set_inspected (SitMagnifier *magnifier,
                              SitWidget    *inspected)
{
  g_return_if_fail (SIT_IS_MAGNIFIER (magnifier));
  g_return_if_fail (inspected == NULL || SIT_IS_WIDGET (inspected));

  sit_widget_paintable_set_widget (SIT_WIDGET_PAINTABLE (magnifier->paintable), inspected);

  g_object_notify (G_OBJECT (magnifier), "inspected");
}

void
_sit_magnifier_set_coords (SitMagnifier *magnifier,
                           double        x,
                           double        y)
{
  g_return_if_fail (SIT_IS_MAGNIFIER (magnifier));

  if (magnifier->x == x && magnifier->y == y)
    return;

  magnifier->x = x;
  magnifier->y = y;

  sit_widget_queue_draw (SIT_WIDGET (magnifier));
}

void
_sit_magnifier_get_coords (SitMagnifier *magnifier,
                           double       *x,
                           double       *y)
{
  g_return_if_fail (SIT_IS_MAGNIFIER (magnifier));

  if (x)
    *x = magnifier->x;

  if (y)
    *y = magnifier->y;
}

void
_sit_magnifier_set_magnification (SitMagnifier *magnifier,
                                  double        magnification)
{
  g_return_if_fail (SIT_IS_MAGNIFIER (magnifier));

  if (magnifier->magnification == magnification)
    return;

  magnifier->magnification = magnification;
  g_object_notify (G_OBJECT (magnifier), "magnification");

  if (magnifier->resize)
    sit_widget_queue_resize (SIT_WIDGET (magnifier));

  sit_widget_queue_draw (SIT_WIDGET (magnifier));
}

double
_sit_magnifier_get_magnification (SitMagnifier *magnifier)
{
  g_return_val_if_fail (SIT_IS_MAGNIFIER (magnifier), 1);

  return magnifier->magnification;
}

void
_sit_magnifier_set_resize (SitMagnifier *magnifier,
                           gboolean      resize)
{
  g_return_if_fail (SIT_IS_MAGNIFIER (magnifier));

  if (magnifier->resize == resize)
    return;

  magnifier->resize = resize;

  sit_widget_queue_resize (SIT_WIDGET (magnifier));
}

gboolean
_sit_magnifier_get_resize (SitMagnifier *magnifier)
{
  g_return_val_if_fail (SIT_IS_MAGNIFIER (magnifier), FALSE);

  return magnifier->resize;
}
