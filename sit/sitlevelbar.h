/* GTK - The GIMP Toolkit
 * Copyright © 2012 Red Hat, Inc.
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
 *
 * Author: Cosimo Cecchi <cosimoc@gnome.org>
 *
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_LEVEL_BAR            (sit_level_bar_get_type ())
#define SIT_LEVEL_BAR(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_LEVEL_BAR, SitLevelBar))
#define SIT_IS_LEVEL_BAR(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_LEVEL_BAR))

/**
 * SIT_LEVEL_BAR_OFFSET_LOW:
 *
 * The name used for the stock low offset included by `SitLevelBar`.
 */
#define SIT_LEVEL_BAR_OFFSET_LOW  "low"

/**
 * SIT_LEVEL_BAR_OFFSET_HIGH:
 *
 * The name used for the stock high offset included by `SitLevelBar`.
 */
#define SIT_LEVEL_BAR_OFFSET_HIGH "high"

/**
 * SIT_LEVEL_BAR_OFFSET_FULL:
 *
 * The name used for the stock full offset included by `SitLevelBar`.
 */
#define SIT_LEVEL_BAR_OFFSET_FULL "full"

typedef struct _SitLevelBar        SitLevelBar;


SIT_AVAILABLE_IN_ALL
GType      sit_level_bar_get_type           (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitWidget *sit_level_bar_new                (void);

SIT_AVAILABLE_IN_ALL
SitWidget *sit_level_bar_new_for_interval   (double       min_value,
                                             double       max_value);

SIT_AVAILABLE_IN_ALL
void       sit_level_bar_set_mode           (SitLevelBar *self,
                                             SitLevelBarMode mode);
SIT_AVAILABLE_IN_ALL
SitLevelBarMode sit_level_bar_get_mode      (SitLevelBar *self);

SIT_AVAILABLE_IN_ALL
void       sit_level_bar_set_value          (SitLevelBar *self,
                                             double       value);
SIT_AVAILABLE_IN_ALL
double     sit_level_bar_get_value          (SitLevelBar *self);

SIT_AVAILABLE_IN_ALL
void       sit_level_bar_set_min_value      (SitLevelBar *self,
                                             double       value);
SIT_AVAILABLE_IN_ALL
double     sit_level_bar_get_min_value      (SitLevelBar *self);

SIT_AVAILABLE_IN_ALL
void       sit_level_bar_set_max_value      (SitLevelBar *self,
                                             double       value);
SIT_AVAILABLE_IN_ALL
double     sit_level_bar_get_max_value      (SitLevelBar *self);

SIT_AVAILABLE_IN_ALL
void       sit_level_bar_set_inverted       (SitLevelBar *self,
                                             gboolean     inverted);

SIT_AVAILABLE_IN_ALL
gboolean   sit_level_bar_get_inverted       (SitLevelBar *self);

SIT_AVAILABLE_IN_ALL
void       sit_level_bar_add_offset_value   (SitLevelBar *self,
                                             const char *name,
                                             double       value);
SIT_AVAILABLE_IN_ALL
void       sit_level_bar_remove_offset_value (SitLevelBar *self,
                                              const char *name);
SIT_AVAILABLE_IN_ALL
gboolean   sit_level_bar_get_offset_value   (SitLevelBar *self,
                                             const char *name,
                                             double      *value);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitLevelBar, g_object_unref)

G_END_DECLS

