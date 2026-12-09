/*
 * Copyright (c) 2017 Timm Bäder <mail@baedert.org>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
 * or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Lesser General Public
 * License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program; if not, write to the Free Software Foundation,
 * Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
 *
 * Author: Timm Bäder <mail@baedert.org>
 *
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include "sitwidget.h"

G_BEGIN_DECLS

#define SIT_TYPE_CENTER_BOX                 (sit_center_box_get_type ())
#define SIT_CENTER_BOX(obj)                 (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_CENTER_BOX, SitCenterBox))
#define SIT_CENTER_BOX_CLASS(klass)         (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_CENTER_BOX, SitCenterBoxClass))
#define SIT_IS_CENTER_BOX(obj)              (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_CENTER_BOX))
#define SIT_IS_CENTER_BOX_CLASS(klass)      (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_CENTER_BOX))
#define SIT_CENTER_BOX_GET_CLASS(obj)       (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CENTER_BOX, SitCenterBoxClass))

typedef struct _SitCenterBox             SitCenterBox;
typedef struct _SitCenterBoxClass        SitCenterBoxClass;

SIT_AVAILABLE_IN_ALL
GType      sit_center_box_get_type (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitWidget *sit_center_box_new (void);
SIT_AVAILABLE_IN_ALL
void       sit_center_box_set_start_widget   (SitCenterBox *self,
                                              SitWidget    *child);
SIT_AVAILABLE_IN_ALL
void       sit_center_box_set_center_widget  (SitCenterBox *self,
                                              SitWidget    *child);
SIT_AVAILABLE_IN_ALL
void       sit_center_box_set_end_widget     (SitCenterBox *self,
                                              SitWidget    *child);

SIT_AVAILABLE_IN_ALL
SitWidget * sit_center_box_get_start_widget  (SitCenterBox *self);
SIT_AVAILABLE_IN_ALL
SitWidget * sit_center_box_get_center_widget (SitCenterBox *self);
SIT_AVAILABLE_IN_ALL
SitWidget * sit_center_box_get_end_widget    (SitCenterBox *self);

SIT_AVAILABLE_IN_ALL
void                sit_center_box_set_baseline_position (SitCenterBox        *self,
                                                          SitBaselinePosition  position);
SIT_AVAILABLE_IN_ALL
SitBaselinePosition sit_center_box_get_baseline_position (SitCenterBox        *self);

SIT_AVAILABLE_IN_4_12
void        sit_center_box_set_shrink_center_last (SitCenterBox *self,
                                                   gboolean      shrink_center_last);
SIT_AVAILABLE_IN_4_12
gboolean    sit_center_box_get_shrink_center_last (SitCenterBox *self);

G_END_DECLS

