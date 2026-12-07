/* sitfixedlayout.c: Fixed positioning layout manager
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
 *
 * Copyright 2019 GNOME Foundation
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

/**
 * SitFixedLayout:
 *
 * Places child widgets at fixed positions.
 *
 * Most applications should never use this layout manager; fixed positioning
 * and sizing requires constant recalculations on where children need to be
 * positioned and sized. Other layout managers perform this kind of work
 * internally so that application developers don't need to do it. Specifically,
 * widgets positioned in a fixed layout manager will need to take into account:
 *
 * - Themes, which may change widget sizes.
 *
 * - Fonts other than the one you used to write the app will of course
 *   change the size of widgets containing text; keep in mind that
 *   users may use a larger font because of difficulty reading the
 *   default, or they may be using a different OS that provides different
 *   fonts.
 *
 * - Translation of text into other languages changes its size. Also,
 *   display of non-English text will use a different font in many
 *   cases.
 *
 * In addition, `SitFixedLayout` does not pay attention to text direction and
 * thus may produce unwanted results if your app is run under right-to-left
 * languages such as Hebrew or Arabic. That is: normally GTK will order
 * containers appropriately depending on the text direction, e.g. to put labels
 * to the right of the thing they label when using an RTL language;
 * `SitFixedLayout` won't be able to do that for you.
 *
 * Finally, fixed positioning makes it kind of annoying to add/remove UI
 * elements, since you have to reposition all the other  elements. This is a
 * long-term maintenance problem for your application.
 */

/**
 * SitFixedLayoutChild:
 *
 * `SitLayoutChild` subclass for children in a `SitFixedLayout`.
 */

#include "config.h"

#include "sitfixedlayout.h"

#include "sitlayoutchild.h"
#include "sitprivate.h"
#include "sitwidgetprivate.h"

#include <graphene-gobject.h>

struct _SitFixedLayout
{
  SitLayoutManager parent_instance;
};

struct _SitFixedLayoutChild
{
  SitLayoutChild parent_instance;

  GskTransform *transform;
};

enum
{
  PROP_CHILD_TRANSFORM = 1,

  N_CHILD_PROPERTIES
};

static GParamSpec *child_props[N_CHILD_PROPERTIES];

G_DEFINE_TYPE (SitFixedLayoutChild, sit_fixed_layout_child, SIT_TYPE_LAYOUT_CHILD)

static void
sit_fixed_layout_child_set_property (GObject      *gobject,
                                     guint         prop_id,
                                     const GValue *value,
                                     GParamSpec   *pspec)
{
  SitFixedLayoutChild *self = SIT_FIXED_LAYOUT_CHILD (gobject);

  switch (prop_id)
    {
    case PROP_CHILD_TRANSFORM:
      sit_fixed_layout_child_set_transform (self, g_value_get_boxed (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (gobject, prop_id, pspec);
      break;
    }
}

static void
sit_fixed_layout_child_get_property (GObject    *gobject,
                                     guint       prop_id,
                                     GValue     *value,
                                     GParamSpec *pspec)
{
  SitFixedLayoutChild *self = SIT_FIXED_LAYOUT_CHILD (gobject);

  switch (prop_id)
    {
    case PROP_CHILD_TRANSFORM:
      g_value_set_boxed (value, &self->transform);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (gobject, prop_id, pspec);
      break;
    }
}

static void
sit_fixed_layout_child_finalize (GObject *gobject)
{
  SitFixedLayoutChild *self = SIT_FIXED_LAYOUT_CHILD (gobject);

  gsk_transform_unref (self->transform);

  G_OBJECT_CLASS (sit_fixed_layout_child_parent_class)->finalize (gobject);
}

static void
sit_fixed_layout_child_class_init (SitFixedLayoutChildClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  gobject_class->set_property = sit_fixed_layout_child_set_property;
  gobject_class->get_property = sit_fixed_layout_child_get_property;
  gobject_class->finalize = sit_fixed_layout_child_finalize;

  /**
   * SitFixedLayoutChild:transform:
   *
   * The transform of the child.
   */
  child_props[PROP_CHILD_TRANSFORM] =
    g_param_spec_boxed ("transform", NULL, NULL,
                        GSK_TYPE_TRANSFORM,
                        G_PARAM_READWRITE |
                        G_PARAM_STATIC_STRINGS |
                        G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (gobject_class, N_CHILD_PROPERTIES, child_props);
}

static void
sit_fixed_layout_child_init (SitFixedLayoutChild *self)
{
}

/**
 * sit_fixed_layout_child_set_transform:
 * @child: a `SitFixedLayoutChild`
 * @transform: a `GskTransform`
 *
 * Sets the transformation of the child of a `SitFixedLayout`.
 */
void
sit_fixed_layout_child_set_transform (SitFixedLayoutChild *child,
                                      GskTransform        *transform)
{
  SitLayoutManager *layout;

  g_return_if_fail (SIT_IS_FIXED_LAYOUT_CHILD (child));

  gsk_transform_unref (child->transform);
  child->transform = gsk_transform_ref (transform);

  layout = sit_layout_child_get_layout_manager (SIT_LAYOUT_CHILD (child));
  sit_layout_manager_layout_changed (layout);

  g_object_notify_by_pspec (G_OBJECT (child), child_props[PROP_CHILD_TRANSFORM]);
}

/**
 * sit_fixed_layout_child_get_transform:
 * @child: a `SitFixedLayoutChild`
 *
 * Retrieves the transformation of the child.
 *
 * Returns: (transfer none) (nullable): a `GskTransform`
 */
GskTransform *
sit_fixed_layout_child_get_transform (SitFixedLayoutChild *child)
{
  g_return_val_if_fail (SIT_IS_FIXED_LAYOUT_CHILD (child), NULL);

  return child->transform;
}

G_DEFINE_TYPE (SitFixedLayout, sit_fixed_layout, SIT_TYPE_LAYOUT_MANAGER)

static SitSizeRequestMode
sit_fixed_layout_get_request_mode (SitLayoutManager *layout_manager,
                                   SitWidget        *widget)
{
  return SIT_SIZE_REQUEST_CONSTANT_SIZE;
}

static void
sit_fixed_layout_measure (SitLayoutManager *layout_manager,
                          SitWidget        *widget,
                          SitOrientation    orientation,
                          int               for_size,
                          int              *minimum,
                          int              *natural,
                          int              *minimum_baseline,
                          int              *natural_baseline)
{
  SitFixedLayoutChild *child_info;
  SitWidget *child;
  int minimum_size = 0;
  int natural_size = 0;

  for (child = _sit_widget_get_first_child (widget);
       child != NULL;
       child = _sit_widget_get_next_sibling (child))
    {
      int child_min = 0, child_nat = 0;
      int child_min_opp = 0, child_nat_opp = 0;
      graphene_rect_t min_rect, nat_rect;

      if (!sit_widget_should_layout (child))
        continue;

      child_info = SIT_FIXED_LAYOUT_CHILD (sit_layout_manager_get_layout_child (layout_manager, child));

      sit_widget_measure (child, orientation, -1,
                          &child_min, &child_nat,
                          NULL, NULL);
      sit_widget_measure (child, OPPOSITE_ORIENTATION (orientation), -1,
                          &child_min_opp, &child_nat_opp,
                          NULL, NULL);

      min_rect.origin.x = min_rect.origin.y = 0;
      nat_rect.origin.x = nat_rect.origin.y = 0;
      if (orientation == SIT_ORIENTATION_HORIZONTAL)
        {
          min_rect.size.width = child_min;
          min_rect.size.height = child_min_opp;
          nat_rect.size.width = child_nat;
          nat_rect.size.height = child_nat_opp;
        }
      else
       {
          min_rect.size.width = child_min_opp;
          min_rect.size.height = child_min;
          nat_rect.size.width = child_nat_opp;
          nat_rect.size.height = child_nat;
       }

      gsk_transform_transform_bounds (child_info->transform, &min_rect, &min_rect);
      gsk_transform_transform_bounds (child_info->transform, &nat_rect, &nat_rect);

      if (orientation == SIT_ORIENTATION_HORIZONTAL)
        {
          minimum_size = MAX (minimum_size, min_rect.origin.x + min_rect.size.width);
          natural_size = MAX (natural_size, nat_rect.origin.x + nat_rect.size.width);
        }
      else
        {
          minimum_size = MAX (minimum_size, min_rect.origin.y + min_rect.size.height);
          natural_size = MAX (natural_size, nat_rect.origin.y + nat_rect.size.height);
        }
    }

  if (minimum != NULL)
    *minimum = minimum_size;
  if (natural != NULL)
    *natural = natural_size;
}

static void
sit_fixed_layout_allocate (SitLayoutManager *layout_manager,
                           SitWidget        *widget,
                           int               width,
                           int               height,
                           int               baseline)
{
  SitFixedLayoutChild *child_info;
  SitWidget *child;

  for (child = _sit_widget_get_first_child (widget);
       child != NULL;
       child = _sit_widget_get_next_sibling (child))
    {
      SitRequisition child_req;

      if (!sit_widget_should_layout (child))
        continue;

      child_info = SIT_FIXED_LAYOUT_CHILD (sit_layout_manager_get_layout_child (layout_manager, child));
      sit_widget_get_preferred_size (child, &child_req, NULL);

      sit_widget_allocate (child,
                           child_req.width,
                           child_req.height,
                           -1,
                           gsk_transform_ref (child_info->transform));
    }
}

static SitLayoutChild *
sit_fixed_layout_create_layout_child (SitLayoutManager *manager,
                                      SitWidget        *widget,
                                      SitWidget        *for_child)
{
  return g_object_new (SIT_TYPE_FIXED_LAYOUT_CHILD,
                       "layout-manager", manager,
                       "child-widget", for_child,
                       NULL);
}

static void
sit_fixed_layout_class_init (SitFixedLayoutClass *klass)
{
  SitLayoutManagerClass *layout_class = SIT_LAYOUT_MANAGER_CLASS (klass);

  layout_class->layout_child_type = SIT_TYPE_FIXED_LAYOUT_CHILD;

  layout_class->get_request_mode = sit_fixed_layout_get_request_mode;
  layout_class->measure = sit_fixed_layout_measure;
  layout_class->allocate = sit_fixed_layout_allocate;
  layout_class->create_layout_child = sit_fixed_layout_create_layout_child;
}

static void
sit_fixed_layout_init (SitFixedLayout *self)
{
}

/**
 * sit_fixed_layout_new:
 *
 * Creates a new `SitFixedLayout`.
 *
 * Returns: the newly created `SitFixedLayout`
 */
SitLayoutManager *
sit_fixed_layout_new (void)
{
  return g_object_new (SIT_TYPE_FIXED_LAYOUT, NULL);
}
