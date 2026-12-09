/* SitIconTheme - a loader for icon themes
 * gtk-icon-loader.h Copyright (C) 2002, 2003 Red Hat, Inc.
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
#include <sit/siticonpaintable.h>

G_BEGIN_DECLS

typedef struct _SitIconTheme      SitIconTheme;

#define SIT_TYPE_ICON_THEME        (sit_icon_theme_get_type ())
#define SIT_ICON_THEME(obj)        (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_ICON_THEME, SitIconTheme))
#define SIT_IS_ICON_THEME(obj)     (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_ICON_THEME))

/**
 * SitIconLookupFlags:
 * @SIT_ICON_LOOKUP_FORCE_REGULAR: Try to always load regular icons, even
 *   when symbolic icon names are given
 * @SIT_ICON_LOOKUP_FORCE_SYMBOLIC: Try to always load symbolic icons, even
 *   when regular icon names are given
 * @SIT_ICON_LOOKUP_PRELOAD: Starts loading the texture in the background
 *   so it is ready when later needed.
 *
 * Used to specify options for sit_icon_theme_lookup_icon().
 */
/**
 * SIT_ICON_LOOKUP_NONE:
 *
 * Perform a regular lookup.
 *
 * Since: 4.18
 */
typedef enum
{
  SIT_ICON_LOOKUP_NONE SIT_AVAILABLE_ENUMERATOR_IN_4_18 = 0,
  SIT_ICON_LOOKUP_FORCE_REGULAR  = 1 << 0,
  SIT_ICON_LOOKUP_FORCE_SYMBOLIC = 1 << 1,
  SIT_ICON_LOOKUP_PRELOAD        = 1 << 2,
} SitIconLookupFlags;

/**
 * SIT_ICON_THEME_ERROR:
 *
 * The `GQuark` used for `SitIconThemeError` errors.
 */
#define SIT_ICON_THEME_ERROR sit_icon_theme_error_quark ()

/**
 * SitIconThemeError:
 * @SIT_ICON_THEME_NOT_FOUND: The icon specified does not exist in the theme
 * @SIT_ICON_THEME_FAILED: An unspecified error occurred.
 *
 * Error codes for `SitIconTheme` operations.
 **/
typedef enum {
  SIT_ICON_THEME_NOT_FOUND,
  SIT_ICON_THEME_FAILED
} SitIconThemeError;

SIT_AVAILABLE_IN_ALL
GQuark sit_icon_theme_error_quark (void);

SIT_AVAILABLE_IN_ALL
GType            sit_icon_theme_get_type             (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitIconTheme    *sit_icon_theme_new                  (void);
SIT_AVAILABLE_IN_ALL
SitIconTheme    *sit_icon_theme_get_for_display      (SitDisplay                  *display);

SIT_AVAILABLE_IN_ALL
SitDisplay *     sit_icon_theme_get_display          (SitIconTheme                *self);

SIT_AVAILABLE_IN_ALL
void             sit_icon_theme_set_search_path      (SitIconTheme                *self,
                                                      const char * const          *path);
SIT_AVAILABLE_IN_ALL
char **          sit_icon_theme_get_search_path      (SitIconTheme                *self);
SIT_AVAILABLE_IN_ALL
void             sit_icon_theme_add_search_path      (SitIconTheme                *self,
                                                      const char                  *path);

SIT_AVAILABLE_IN_ALL
void             sit_icon_theme_set_resource_path    (SitIconTheme                *self,
                                                      const char * const          *path);
SIT_AVAILABLE_IN_ALL
char **          sit_icon_theme_get_resource_path    (SitIconTheme                *self);
SIT_AVAILABLE_IN_ALL
void             sit_icon_theme_add_resource_path    (SitIconTheme                *self,
                                                      const char                  *path);

SIT_AVAILABLE_IN_ALL
void             sit_icon_theme_set_theme_name       (SitIconTheme                *self,
                                                      const char                  *theme_name);
SIT_AVAILABLE_IN_ALL
char *           sit_icon_theme_get_theme_name       (SitIconTheme                *self);

SIT_AVAILABLE_IN_ALL
gboolean         sit_icon_theme_has_icon             (SitIconTheme                *self,
                                                      const char                  *icon_name);
SIT_AVAILABLE_IN_4_2
gboolean         sit_icon_theme_has_gicon            (SitIconTheme                *self,
                                                      GIcon                       *gicon);
SIT_AVAILABLE_IN_ALL
int              *sit_icon_theme_get_icon_sizes      (SitIconTheme                *self,
                                                      const char                  *icon_name);
SIT_AVAILABLE_IN_ALL
SitIconPaintable *sit_icon_theme_lookup_icon         (SitIconTheme                *self,
                                                      const char                  *icon_name,
                                                      const char                  *fallbacks[],
                                                      int                          size,
                                                      int                          scale,
                                                      SitTextDirection             direction,
                                                      SitIconLookupFlags           flags);
SIT_AVAILABLE_IN_ALL
SitIconPaintable *sit_icon_theme_lookup_by_gicon     (SitIconTheme                *self,
                                                      GIcon                       *icon,
                                                      int                          size,
                                                      int                          scale,
                                                      SitTextDirection             direction,
                                                      SitIconLookupFlags           flags);
SIT_AVAILABLE_IN_ALL
char **               sit_icon_theme_get_icon_names  (SitIconTheme                *self);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitIconTheme, g_object_unref)

G_END_DECLS

