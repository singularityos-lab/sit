/* GTK - The GIMP Toolkit
 * Copyright (C) 2021 Red Hat, Inc.
 *
 * Authors:
 * - Matthias Clasen <mclasen@redhat.com>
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

#include "sitpanedhandleprivate.h"
#include "sitwidgetprivate.h"
#include "sitcssnodeprivate.h"
#include "sitcssstyleprivate.h"
#include "sitrendericonprivate.h"
#include "sitcssboxesprivate.h"
#include "sitprivate.h"

#include "sitpaned.h"


G_DEFINE_TYPE (SitPanedHandle, sit_paned_handle, SIT_TYPE_WIDGET);

static void
sit_paned_handle_snapshot (SitWidget   *widget,
                           SitSnapshot *snapshot)
{
  SitCssStyle *style = sit_css_node_get_style (sit_widget_get_css_node (widget));
  int width, height;

  width = sit_widget_get_width (widget);
  height = sit_widget_get_height (widget);

  if (width > 0 && height > 0)
    sit_css_style_snapshot_icon (style, snapshot, width, height);
}

#define HANDLE_EXTRA_SIZE 6

static gboolean
sit_paned_handle_contains (SitWidget *widget,
                           double     x,
                           double     y)
{
  SitWidget *paned;
  SitCssBoxes boxes;
  graphene_rect_t area;

  sit_css_boxes_init (&boxes, widget);

  graphene_rect_init_from_rect (&area, sit_css_boxes_get_border_rect (&boxes));

  paned = sit_widget_get_parent (widget);
  if (!sit_paned_get_wide_handle (SIT_PANED (paned)))
    graphene_rect_inset (&area, - HANDLE_EXTRA_SIZE, - HANDLE_EXTRA_SIZE);

  return graphene_rect_contains_point (&area, &GRAPHENE_POINT_INIT (x, y));
}

static void
sit_paned_handle_finalize (GObject *object)
{
  SitPanedHandle *self = SIT_PANED_HANDLE (object);
  SitWidget *widget;

  widget = _sit_widget_get_first_child (SIT_WIDGET (self));
  while (widget != NULL)
    {
      SitWidget *next = _sit_widget_get_next_sibling (widget);

      sit_widget_unparent (widget);

      widget = next;
    }

  G_OBJECT_CLASS (sit_paned_handle_parent_class)->finalize (object);
}

static void
sit_paned_handle_class_init (SitPanedHandleClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->finalize = sit_paned_handle_finalize;

  widget_class->snapshot = sit_paned_handle_snapshot;
  widget_class->contains = sit_paned_handle_contains;

  sit_widget_class_set_css_name (widget_class, I_("separator"));
}

static void
sit_paned_handle_init (SitPanedHandle *self)
{
}

SitWidget *
sit_paned_handle_new (void)
{
  return g_object_new (SIT_TYPE_PANED_HANDLE, NULL);
}
