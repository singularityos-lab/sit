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

#include "sitpopovercontentprivate.h"

#include "sitcssstylechangeprivate.h"
#include "sitwidgetprivate.h"
#include "sitprivate.h"

/* A private class used as the child of SitPopover. The only thing
 * special here is that we need to queue a resize on the popover when
 * our shadow changes.
 */

G_DEFINE_TYPE (SitPopoverContent, sit_popover_content, SIT_TYPE_WIDGET);

static void
sit_popover_content_css_changed (SitWidget         *widget,
                                 SitCssStyleChange *change)
{
  SIT_WIDGET_CLASS (sit_popover_content_parent_class)->css_changed (widget, change);

  if (change == NULL ||
      sit_css_style_change_changes_property (change, SIT_CSS_PROPERTY_BOX_SHADOW))
    sit_widget_queue_resize (sit_widget_get_parent (widget));
}

static void
sit_popover_content_finalize (GObject *object)
{
  SitPopoverContent *self = SIT_POPOVER_CONTENT (object);
  SitWidget *widget;

  widget = _sit_widget_get_first_child (SIT_WIDGET (self));
  while (widget != NULL)
    {
      SitWidget *next = _sit_widget_get_next_sibling (widget);

      sit_widget_unparent (widget);

      widget = next;
    }

  G_OBJECT_CLASS (sit_popover_content_parent_class)->finalize (object);
}

static void
sit_popover_content_class_init (SitPopoverContentClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->finalize = sit_popover_content_finalize;

  widget_class->focus = sit_widget_focus_child;
  widget_class->grab_focus = sit_widget_grab_focus_child;
  widget_class->css_changed = sit_popover_content_css_changed;

  sit_widget_class_set_css_name (widget_class, I_("contents"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_GENERIC);
}

static void
sit_popover_content_init (SitPopoverContent *self)
{
}

SitWidget *
sit_popover_content_new (void)
{
  return g_object_new (SIT_TYPE_POPOVER_CONTENT, NULL);
}
