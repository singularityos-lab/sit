/* GTK - The GIMP Toolkit
 * Copyright (C) 2019 Red Hat, Inc.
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

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_POPOVER                 (sit_popover_get_type ())
#define SIT_POPOVER(obj)                 (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_POPOVER, SitPopover))
#define SIT_POPOVER_CLASS(klass)         (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_POPOVER, SitPopoverClass))
#define SIT_IS_POPOVER(obj)              (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_POPOVER))
#define SIT_IS_POPOVER_CLASS(klass)      (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_POPOVER))
#define SIT_POPOVER_GET_CLASS(obj)       (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_POPOVER, SitPopoverClass))

typedef struct _SitPopover       SitPopover;
typedef struct _SitPopoverClass  SitPopoverClass;

struct _SitPopover
{
  SitWidget parent;
};

struct _SitPopoverClass
{
  SitWidgetClass parent_class;

  void (* closed)           (SitPopover *popover);
  void (* activate_default) (SitPopover *popover);

  /*< private >*/

  gpointer reserved[8];
};

SIT_AVAILABLE_IN_ALL
GType           sit_popover_get_type (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitWidget *     sit_popover_new             (void);

SIT_AVAILABLE_IN_ALL
void            sit_popover_set_child       (SitPopover         *popover,
                                             SitWidget          *child);
SIT_AVAILABLE_IN_ALL
SitWidget *     sit_popover_get_child       (SitPopover         *popover);

SIT_AVAILABLE_IN_ALL
void            sit_popover_set_pointing_to (SitPopover         *popover,
                                             const SitRectangle *rect);
SIT_AVAILABLE_IN_ALL
gboolean        sit_popover_get_pointing_to (SitPopover         *popover,
                                             SitRectangle       *rect);
SIT_AVAILABLE_IN_ALL
void            sit_popover_set_position    (SitPopover         *popover,
                                             SitPositionType     position);
SIT_AVAILABLE_IN_ALL
SitPositionType sit_popover_get_position    (SitPopover         *popover);

SIT_AVAILABLE_IN_ALL
void            sit_popover_set_autohide    (SitPopover         *popover,
                                             gboolean            autohide);
SIT_AVAILABLE_IN_ALL
gboolean        sit_popover_get_autohide    (SitPopover         *popover);

SIT_AVAILABLE_IN_ALL
void            sit_popover_set_has_arrow   (SitPopover         *popover,
                                             gboolean            has_arrow);
SIT_AVAILABLE_IN_ALL
gboolean        sit_popover_get_has_arrow   (SitPopover         *popover);

SIT_AVAILABLE_IN_ALL
void            sit_popover_set_mnemonics_visible (SitPopover   *popover,
                                                   gboolean      mnemonics_visible);
SIT_AVAILABLE_IN_ALL
gboolean        sit_popover_get_mnemonics_visible (SitPopover   *popover);

SIT_AVAILABLE_IN_ALL
void            sit_popover_popup (SitPopover *popover);
SIT_AVAILABLE_IN_ALL
void            sit_popover_popdown (SitPopover *popover);

SIT_AVAILABLE_IN_ALL
void            sit_popover_set_offset (SitPopover *popover,
                                        int         x_offset,
                                        int         y_offset);
SIT_AVAILABLE_IN_ALL
void            sit_popover_get_offset (SitPopover *popover,
                                        int        *x_offset,
                                        int        *y_offset);
SIT_AVAILABLE_IN_ALL
void            sit_popover_set_cascade_popdown (SitPopover *popover,
                                                 gboolean    cascade_popdown);
SIT_AVAILABLE_IN_ALL
gboolean        sit_popover_get_cascade_popdown (SitPopover *popover);

SIT_AVAILABLE_IN_ALL
void sit_popover_set_default_widget (SitPopover *popover,
                                     SitWidget  *widget);

SIT_AVAILABLE_IN_ALL
void sit_popover_present (SitPopover *popover);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitPopover, g_object_unref)

G_END_DECLS

