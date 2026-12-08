/* sitoverlaylayout.c: Overlay layout manager
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
 *
 * Copyright 2019 Red Hat, Inc.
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

#include "sitoverlaylayout.h"

#include "sitlayoutchild.h"
#include "sitoverlay.h"
#include "sitprivate.h"
#include "sitwidgetprivate.h"

#include <graphene-gobject.h>


/**
 * SitOverlayLayout:
 *
 * The layout manager used by [class@Sit.Overlay].
 *
 * It places widgets as overlays on top of the main child.
 *
 * This is not a reusable layout manager, since it expects its widget
 * to be a `SitOverlay`. It is only listed here so that its layout
 * properties get documented.
 */

/**
 * SitOverlayLayoutChild:
 *
 * `SitLayoutChild` subclass for children in a `SitOverlayLayout`.
 */

struct _SitOverlayLayout
{
  SitLayoutManager parent_instance;
};

struct _SitOverlayLayoutChild
{
  SitLayoutChild parent_instance;

  guint measure : 1;
  guint clip_overlay : 1;
};

enum
{
  PROP_MEASURE = 1,
  PROP_CLIP_OVERLAY,

  N_CHILD_PROPERTIES
};

static GParamSpec *child_props[N_CHILD_PROPERTIES];

G_DEFINE_TYPE (SitOverlayLayoutChild, sit_overlay_layout_child, SIT_TYPE_LAYOUT_CHILD)

static void
sit_overlay_layout_child_set_property (GObject      *gobject,
                                       guint         prop_id,
                                       const GValue *value,
                                       GParamSpec   *pspec)
{
  SitOverlayLayoutChild *self = SIT_OVERLAY_LAYOUT_CHILD (gobject);

  switch (prop_id)
    {
    case PROP_MEASURE:
      sit_overlay_layout_child_set_measure (self, g_value_get_boolean (value));
      break;

    case PROP_CLIP_OVERLAY:
      sit_overlay_layout_child_set_clip_overlay (self, g_value_get_boolean (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (gobject, prop_id, pspec);
      break;
    }
}

static void
sit_overlay_layout_child_get_property (GObject    *gobject,
                                       guint       prop_id,
                                       GValue     *value,
                                       GParamSpec *pspec)
{
  SitOverlayLayoutChild *self = SIT_OVERLAY_LAYOUT_CHILD (gobject);

  switch (prop_id)
    {
    case PROP_MEASURE:
      g_value_set_boolean (value, self->measure);
      break;

    case PROP_CLIP_OVERLAY:
      g_value_set_boolean (value, self->clip_overlay);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (gobject, prop_id, pspec);
      break;
    }
}

static void
sit_overlay_layout_child_class_init (SitOverlayLayoutChildClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  gobject_class->set_property = sit_overlay_layout_child_set_property;
  gobject_class->get_property = sit_overlay_layout_child_get_property;

  /**
   * SitOverlayLayoutChild:measure:
   *
   * Whether the child size should contribute to the `SitOverlayLayout`'s
   * measurement.
   */
  child_props[PROP_MEASURE] =
    g_param_spec_boolean ("measure", NULL, NULL,
                          FALSE,
                          SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitOverlayLayoutChild:clip-overlay:
   *
   * Whether the child should be clipped to fit the parent's size.
   */
  child_props[PROP_CLIP_OVERLAY] =
    g_param_spec_boolean ("clip-overlay", NULL, NULL,
                          FALSE,
                          SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (gobject_class, N_CHILD_PROPERTIES, child_props);
}

static void
sit_overlay_layout_child_init (SitOverlayLayoutChild *self)
{
}

/**
 * sit_overlay_layout_child_set_measure:
 * @child: a `SitOverlayLayoutChild`
 * @measure: whether to measure this child
 *
 * Sets whether to measure this child.
 */
void
sit_overlay_layout_child_set_measure (SitOverlayLayoutChild *child,
                                      gboolean               measure)
{
  SitLayoutManager *layout;

  g_return_if_fail (SIT_IS_OVERLAY_LAYOUT_CHILD (child));

  if (child->measure == measure)
    return;

  child->measure = measure;

  layout = sit_layout_child_get_layout_manager (SIT_LAYOUT_CHILD (child));
  sit_layout_manager_layout_changed (layout);

  g_object_notify_by_pspec (G_OBJECT (child), child_props[PROP_MEASURE]);
}

/**
 * sit_overlay_layout_child_get_measure:
 * @child: a `SitOverlayLayoutChild`
 *
 * Retrieves whether the child is measured.
 *
 * Returns: whether the child is measured
 */
gboolean
sit_overlay_layout_child_get_measure (SitOverlayLayoutChild *child)
{
  g_return_val_if_fail (SIT_IS_OVERLAY_LAYOUT_CHILD (child), FALSE);

  return child->measure;
}

/**
 * sit_overlay_layout_child_set_clip_overlay:
 * @child: a `SitOverlayLayoutChild`
 * @clip_overlay: whether to clip this child
 *
 * Sets whether to clip this child.
 */
void
sit_overlay_layout_child_set_clip_overlay (SitOverlayLayoutChild *child,
                                           gboolean               clip_overlay)
{
  SitLayoutManager *layout;

  g_return_if_fail (SIT_IS_OVERLAY_LAYOUT_CHILD (child));

  if (child->clip_overlay == clip_overlay)
    return;

  child->clip_overlay = clip_overlay;

  layout = sit_layout_child_get_layout_manager (SIT_LAYOUT_CHILD (child));
  sit_layout_manager_layout_changed (layout);

  g_object_notify_by_pspec (G_OBJECT (child), child_props[PROP_CLIP_OVERLAY]);
}

/**
 * sit_overlay_layout_child_get_clip_overlay:
 * @child: a `SitOverlayLayoutChild`
 *
 * Retrieves whether the child is clipped.
 *
 * Returns: whether the child is clipped
 */
gboolean
sit_overlay_layout_child_get_clip_overlay (SitOverlayLayoutChild *child)
{
  g_return_val_if_fail (SIT_IS_OVERLAY_LAYOUT_CHILD (child), FALSE);

  return child->clip_overlay;
}

G_DEFINE_TYPE (SitOverlayLayout, sit_overlay_layout, SIT_TYPE_LAYOUT_MANAGER)

static void
sit_overlay_layout_measure (SitLayoutManager *layout_manager,
                            SitWidget        *widget,
                            SitOrientation    orientation,
                            int               for_size,
                            int              *minimum,
                            int              *natural,
                            int              *minimum_baseline,
                            int              *natural_baseline)
{
  SitOverlayLayoutChild *child_info;
  SitWidget *child;
  int min, nat;
  SitWidget *main_widget;

  main_widget = sit_overlay_get_child (SIT_OVERLAY (widget));

  min = 0;
  nat = 0;

  for (child = _sit_widget_get_first_child (widget);
       child != NULL;
       child = _sit_widget_get_next_sibling (child))
    {
      if (!sit_widget_should_layout (child))
        continue;

      child_info = SIT_OVERLAY_LAYOUT_CHILD (sit_layout_manager_get_layout_child (layout_manager, child));

      if (child == main_widget || child_info->measure)
        {
          int child_min, child_nat, child_min_baseline, child_nat_baseline;

          sit_widget_measure (child,
                              orientation,
                              for_size,
                              &child_min, &child_nat,
                              &child_min_baseline, &child_nat_baseline);

          min = MAX (min, child_min);
          nat = MAX (nat, child_nat);
        }
    }

  if (minimum != NULL)
    *minimum = min;
  if (natural != NULL)
    *natural = nat;
}

static void
sit_overlay_compute_child_allocation (SitOverlay            *overlay,
                                      SitWidget             *widget,
                                      SitOverlayLayoutChild *child,
                                      SitAllocation         *widget_allocation)
{
  SitAllocation allocation;
  gboolean result;

  g_signal_emit_by_name (overlay, "get-child-position",
                         widget, &allocation, &result);

  widget_allocation->x = allocation.x;
  widget_allocation->y = allocation.y;
  widget_allocation->width = allocation.width;
  widget_allocation->height = allocation.height;
}

static SitAlign
effective_align (SitAlign         align,
                 SitTextDirection direction)
{
  switch (align)
    {
    case SIT_ALIGN_START:
      return direction == SIT_TEXT_DIR_RTL ? SIT_ALIGN_END : SIT_ALIGN_START;
    case SIT_ALIGN_END:
      return direction == SIT_TEXT_DIR_RTL ? SIT_ALIGN_START : SIT_ALIGN_END;
    case SIT_ALIGN_FILL:
    case SIT_ALIGN_CENTER:
    case SIT_ALIGN_BASELINE_FILL:
    case SIT_ALIGN_BASELINE_CENTER:
    default:
      return align;
    }
}

static void
sit_overlay_child_update_style_classes (SitOverlay *overlay,
                                        SitWidget *child,
                                        SitAllocation *child_allocation)
{
  SitWidget *widget = SIT_WIDGET (overlay);
  int width, height;
  SitAlign valign, halign;
  gboolean is_left, is_right, is_top, is_bottom;
  gboolean has_left, has_right, has_top, has_bottom;

  has_left = sit_widget_has_css_class (child, "left");
  has_right = sit_widget_has_css_class (child, "right");
  has_top = sit_widget_has_css_class (child, "top");
  has_bottom = sit_widget_has_css_class (child, "bottom");

  is_left = is_right = is_top = is_bottom = FALSE;

  width = sit_widget_get_width (widget);
  height = sit_widget_get_height (widget);

  halign = effective_align (sit_widget_get_halign (child),
                            sit_widget_get_direction (child));

  if (halign == SIT_ALIGN_START)
    is_left = (child_allocation->x == 0);
  else if (halign == SIT_ALIGN_END)
    is_right = (child_allocation->x + child_allocation->width == width);

  valign = sit_widget_get_valign (child);

  if (valign == SIT_ALIGN_START)
    is_top = (child_allocation->y == 0);
  else if (valign == SIT_ALIGN_END)
    is_bottom = (child_allocation->y + child_allocation->height == height);

  if (has_left && !is_left)
    sit_widget_remove_css_class (child, "left");
  else if (!has_left && is_left)
    sit_widget_add_css_class (child, "left");

  if (has_right && !is_right)
    sit_widget_remove_css_class (child, "right");
  else if (!has_right && is_right)
    sit_widget_add_css_class (child, "right");

  if (has_top && !is_top)
    sit_widget_remove_css_class (child, "top");
  else if (!has_top && is_top)
    sit_widget_add_css_class (child, "top");

  if (has_bottom && !is_bottom)
    sit_widget_remove_css_class (child, "bottom");
  else if (!has_bottom && is_bottom)
    sit_widget_add_css_class (child, "bottom");
}

static void
sit_overlay_child_allocate (SitOverlay            *overlay,
                            SitWidget             *widget,
                            SitOverlayLayoutChild *child)
{
  SitAllocation child_allocation;

  if (!sit_widget_should_layout (widget))
    return;

  sit_overlay_compute_child_allocation (overlay, widget, child, &child_allocation);

  sit_overlay_child_update_style_classes (overlay, widget, &child_allocation);
  sit_widget_size_allocate (widget, &child_allocation, -1);
}

static void
sit_overlay_layout_allocate (SitLayoutManager *layout_manager,
                             SitWidget        *widget,
                             int               width,
                             int               height,
                             int               baseline)
{
  SitWidget *child;
  SitWidget *main_widget;

  main_widget = sit_overlay_get_child (SIT_OVERLAY (widget));
  if (main_widget && sit_widget_get_visible (main_widget))
    sit_widget_size_allocate (main_widget,
                              &(SitAllocation) { 0, 0, width, height },
                              -1);

  for (child = _sit_widget_get_first_child (widget);
       child != NULL;
       child = _sit_widget_get_next_sibling (child))
    {
      if (child != main_widget)
        {
          SitOverlayLayoutChild *child_data;
          child_data = SIT_OVERLAY_LAYOUT_CHILD (sit_layout_manager_get_layout_child (layout_manager, child));

          sit_overlay_child_allocate (SIT_OVERLAY (widget), child, child_data);
        }
    }
}

static void
sit_overlay_layout_class_init (SitOverlayLayoutClass *klass)
{
  SitLayoutManagerClass *layout_class = SIT_LAYOUT_MANAGER_CLASS (klass);

  layout_class->layout_child_type = SIT_TYPE_OVERLAY_LAYOUT_CHILD;
  layout_class->measure = sit_overlay_layout_measure;
  layout_class->allocate = sit_overlay_layout_allocate;
}

static void
sit_overlay_layout_init (SitOverlayLayout *self)
{
}

/**
 * sit_overlay_layout_new:
 *
 * Creates a new `SitOverlayLayout` instance.
 *
 * Returns: the newly created instance
 */
SitLayoutManager *
sit_overlay_layout_new (void)
{
  return g_object_new (SIT_TYPE_OVERLAY_LAYOUT, NULL);
}
