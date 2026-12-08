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

#include <sit/sitsettings.h>
#include "sitstylecascadeprivate.h"

G_BEGIN_DECLS

#define DEFAULT_THEME_NAME      "Default"
#define SIT_THEME_NAME          "Singularity"
#define DEFAULT_ICON_THEME      "Adwaita"

const cairo_font_options_t *
                    sit_settings_get_font_options            (SitSettings            *settings);
SitDisplay         *_sit_settings_get_display                (SitSettings            *settings);
SitStyleCascade    *_sit_settings_get_style_cascade          (SitSettings            *settings,
                                                              int                     scale);

typedef enum
{
  SIT_SETTINGS_SOURCE_DEFAULT,
  SIT_SETTINGS_SOURCE_THEME,
  SIT_SETTINGS_SOURCE_XSETTING,
  SIT_SETTINGS_SOURCE_APPLICATION
} SitSettingsSource;

SitSettingsSource  _sit_settings_get_setting_source (SitSettings *settings,
                                                     const char *name);

gboolean sit_settings_get_enable_animations  (SitSettings *settings);
int      sit_settings_get_dnd_drag_threshold (SitSettings *settings);
const char *sit_settings_get_font_family    (SitSettings *settings);
int          sit_settings_get_font_size      (SitSettings *settings);
gboolean     sit_settings_get_font_size_is_absolute (SitSettings *settings);

G_END_DECLS

