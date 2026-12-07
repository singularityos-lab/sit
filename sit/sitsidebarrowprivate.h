/* sitsidebarrowprivate.h
 *
 * Copyright (C) 2015 Carlos Soriano <csoriano@gnome.org>
 *
 * This file is free software; you can redistribute it and/or modify it
 * under the terms of the GNU Lesser General Public License as
 * published by the Free Software Foundation; either version 2.1 of the
 * License, or (at your option) any later version.
 *
 * This file is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */
#pragma once

#include <glib.h>
#include "sitlistbox.h"

G_BEGIN_DECLS

#define SIT_TYPE_SIDEBAR_ROW             (sit_sidebar_row_get_type())
#define SIT_SIDEBAR_ROW(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_SIDEBAR_ROW, SitSidebarRow))
#define SIT_SIDEBAR_ROW_CLASS(klass)     (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_SIDEBAR_ROW, SitSidebarRowClass))
#define SIT_IS_SIDEBAR_ROW(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_SIDEBAR_ROW))
#define SIT_IS_SIDEBAR_ROW_CLASS(klass)  (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_SIDEBAR_ROW))
#define SIT_SIDEBAR_ROW_GET_CLASS(obj)   (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_SIDEBAR_ROW, SitSidebarRowClass))

typedef struct _SitSidebarRow SitSidebarRow;
typedef struct _SitSidebarRowClass SitSidebarRowClass;

struct _SitSidebarRowClass
{
  SitListBoxRowClass parent;
};

GType      sit_sidebar_row_get_type   (void) G_GNUC_CONST;

SitSidebarRow *sit_sidebar_row_new    (void);
SitSidebarRow *sit_sidebar_row_clone  (SitSidebarRow *self);

/* Use these methods instead of sit_widget_hide/show to use an animation */
void           sit_sidebar_row_hide   (SitSidebarRow *self,
                                       gboolean       immediate);
void           sit_sidebar_row_reveal (SitSidebarRow *self);

SitWidget     *sit_sidebar_row_get_eject_button (SitSidebarRow *self);
void           sit_sidebar_row_set_start_icon   (SitSidebarRow *self,
                                                 GIcon         *icon);
void           sit_sidebar_row_set_end_icon     (SitSidebarRow *self,
                                                 GIcon         *icon);
void           sit_sidebar_row_set_busy         (SitSidebarRow *row,
                                                 gboolean       is_busy);

G_END_DECLS

