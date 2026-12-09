/* GTK - The GIMP Toolkit
 * Copyright (C) 2010 Carlos Garnacho <carlosg@gnome.org>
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
#include <sit/sitenums.h>
#include <sit/sittypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_STYLE_PROVIDER          (sit_style_provider_get_type ())
#define SIT_STYLE_PROVIDER(o)            (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_STYLE_PROVIDER, SitStyleProvider))
#define SIT_IS_STYLE_PROVIDER(o)         (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_STYLE_PROVIDER))

/**
 * SIT_STYLE_PROVIDER_PRIORITY_FALLBACK:
 *
 * The priority used for default style information
 * that is used in the absence of themes.
 *
 * Note that this is not very useful for providing default
 * styling for custom style classes - themes are likely to
 * override styling provided at this priority with
 * catch-all `* {...}` rules.
 */
#define SIT_STYLE_PROVIDER_PRIORITY_FALLBACK      1

/**
 * SIT_STYLE_PROVIDER_PRIORITY_THEME:
 *
 * The priority used for style information provided
 * by themes.
 */
#define SIT_STYLE_PROVIDER_PRIORITY_THEME     200

/**
 * SIT_STYLE_PROVIDER_PRIORITY_SETTINGS:
 *
 * The priority used for style information provided
 * via `SitSettings`.
 *
 * This priority is higher than %SIT_STYLE_PROVIDER_PRIORITY_THEME
 * to let settings override themes.
 */
#define SIT_STYLE_PROVIDER_PRIORITY_SETTINGS    400

/**
 * SIT_STYLE_PROVIDER_PRIORITY_APPLICATION:
 *
 * A priority that can be used when adding a `SitStyleProvider`
 * for application-specific style information.
 */
#define SIT_STYLE_PROVIDER_PRIORITY_APPLICATION 600

/**
 * SIT_STYLE_PROVIDER_PRIORITY_USER:
 *
 * The priority used for the style information from
 * `$XDG_CONFIG_HOME/sit-1/sit.css`.
 *
 * You should not use priorities higher than this, to
 * give the user the last word.
 */
#define SIT_STYLE_PROVIDER_PRIORITY_USER        800

typedef struct _SitStyleProvider SitStyleProvider; /* dummy typedef */

SIT_AVAILABLE_IN_ALL
GType sit_style_provider_get_type (void) G_GNUC_CONST;

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitStyleProvider, g_object_unref)

SIT_AVAILABLE_IN_ALL
void sit_style_context_add_provider_for_display    (SitDisplay       *display,
                                                    SitStyleProvider *provider,
                                                    guint             priority);
SIT_AVAILABLE_IN_ALL
void sit_style_context_remove_provider_for_display (SitDisplay       *display,
                                                    SitStyleProvider *provider);


G_END_DECLS

