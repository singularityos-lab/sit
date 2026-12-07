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

GDK_AVAILABLE_IN_ALL
GType           sit_popover_get_type (void) G_GNUC_CONST;

GDK_AVAILABLE_IN_ALL
SitWidget *     sit_popover_new             (void);

GDK_AVAILABLE_IN_ALL
void            sit_popover_set_child       (SitPopover         *popover,
                                             SitWidget          *child);
GDK_AVAILABLE_IN_ALL
SitWidget *     sit_popover_get_child       (SitPopover         *popover);

GDK_AVAILABLE_IN_ALL
void            sit_popover_set_pointing_to (SitPopover         *popover,
                                             const GdkRectangle *rect);
GDK_AVAILABLE_IN_ALL
gboolean        sit_popover_get_pointing_to (SitPopover         *popover,
                                             GdkRectangle       *rect);
GDK_AVAILABLE_IN_ALL
void            sit_popover_set_position    (SitPopover         *popover,
                                             SitPositionType     position);
GDK_AVAILABLE_IN_ALL
SitPositionType sit_popover_get_position    (SitPopover         *popover);

GDK_AVAILABLE_IN_ALL
void            sit_popover_set_autohide    (SitPopover         *popover,
                                             gboolean            autohide);
GDK_AVAILABLE_IN_ALL
gboolean        sit_popover_get_autohide    (SitPopover         *popover);

GDK_AVAILABLE_IN_ALL
void            sit_popover_set_has_arrow   (SitPopover         *popover,
                                             gboolean            has_arrow);
GDK_AVAILABLE_IN_ALL
gboolean        sit_popover_get_has_arrow   (SitPopover         *popover);

GDK_AVAILABLE_IN_ALL
void            sit_popover_set_mnemonics_visible (SitPopover   *popover,
                                                   gboolean      mnemonics_visible);
GDK_AVAILABLE_IN_ALL
gboolean        sit_popover_get_mnemonics_visible (SitPopover   *popover);

GDK_AVAILABLE_IN_ALL
void            sit_popover_popup (SitPopover *popover);
GDK_AVAILABLE_IN_ALL
void            sit_popover_popdown (SitPopover *popover);

GDK_AVAILABLE_IN_ALL
void            sit_popover_set_offset (SitPopover *popover,
                                        int         x_offset,
                                        int         y_offset);
GDK_AVAILABLE_IN_ALL
void            sit_popover_get_offset (SitPopover *popover,
                                        int        *x_offset,
                                        int        *y_offset);
GDK_AVAILABLE_IN_ALL
void            sit_popover_set_cascade_popdown (SitPopover *popover,
                                                 gboolean    cascade_popdown);
GDK_AVAILABLE_IN_ALL
gboolean        sit_popover_get_cascade_popdown (SitPopover *popover);

GDK_AVAILABLE_IN_ALL
void sit_popover_set_default_widget (SitPopover *popover,
                                     SitWidget  *widget);

GDK_AVAILABLE_IN_ALL
void sit_popover_present (SitPopover *popover);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitPopover, g_object_unref)

G_END_DECLS

