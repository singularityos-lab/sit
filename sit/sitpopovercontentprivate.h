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

#pragma once

#include "sitwidget.h"
#include "sitenums.h"

#define SIT_TYPE_POPOVER_CONTENT                 (sit_popover_content_get_type ())
#define SIT_POPOVER_CONTENT(obj)                 (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_POPOVER_CONTENT, SitPopoverContent))
#define SIT_POPOVER_CONTENT_CLASS(klass)         (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_POPOVER_CONTENT, SitPopoverContentClass))
#define SIT_IS_POPOVER_CONTENT(obj)              (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_POPOVER_CONTENT))
#define SIT_IS_POPOVER_CONTENT_CLASS(klass)      (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_POPOVER_CONTENT))
#define SIT_POPOVER_CONTENT_GET_CLASS(obj)       (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_POPOVER_CONTENT, SitPopoverContentClass))

typedef struct _SitPopoverContent             SitPopoverContent;
typedef struct _SitPopoverContentClass        SitPopoverContentClass;

struct _SitPopoverContent
{
  SitWidget parent_instance;
};

struct _SitPopoverContentClass
{
  SitWidgetClass parent_class;
};

GType      sit_popover_content_get_type (void) G_GNUC_CONST;

SitWidget *sit_popover_content_new (void);

