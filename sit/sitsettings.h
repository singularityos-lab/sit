/* GTK - The GIMP Toolkit
 * Copyright (C) 2000 Red Hat, Inc.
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

#include <sit/display.h>
#include <sit/sittypes.h>

G_BEGIN_DECLS


/* -- type macros --- */
#define SIT_TYPE_SETTINGS             (sit_settings_get_type ())
#define SIT_SETTINGS(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_SETTINGS, SitSettings))
#define SIT_IS_SETTINGS(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_SETTINGS))

/* --- functions --- */
SIT_AVAILABLE_IN_ALL
GType           sit_settings_get_type                (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitSettings*    sit_settings_get_default             (void);
SIT_AVAILABLE_IN_ALL
SitSettings*    sit_settings_get_for_display         (SitDisplay *display);

SIT_AVAILABLE_IN_ALL
void     sit_settings_reset_property       (SitSettings            *settings,
                                            const char             *name);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitSettings, g_object_unref)

G_END_DECLS

