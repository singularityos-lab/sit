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

#include <gio/gio.h>
#include <sit/css/sitcss.h>

G_BEGIN_DECLS

#define SIT_TYPE_CSS_PROVIDER         (sit_css_provider_get_type ())
#define SIT_CSS_PROVIDER(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_CSS_PROVIDER, SitCssProvider))
#define SIT_IS_CSS_PROVIDER(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_CSS_PROVIDER))

typedef struct _SitCssProvider SitCssProvider;
typedef struct _SitCssProviderClass SitCssProviderClass;
typedef struct _SitCssProviderPrivate SitCssProviderPrivate;

struct _SitCssProvider
{
  GObject parent_instance;
};


SIT_AVAILABLE_IN_ALL
GType sit_css_provider_get_type (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitCssProvider * sit_css_provider_new (void);

SIT_AVAILABLE_IN_ALL
char *           sit_css_provider_to_string      (SitCssProvider  *provider);

SIT_DEPRECATED_IN_4_12_FOR(sit_css_provider_load_from_string)
void             sit_css_provider_load_from_data (SitCssProvider  *css_provider,
                                                  const char      *data,
                                                  gssize           length);
SIT_AVAILABLE_IN_4_12
void             sit_css_provider_load_from_string (SitCssProvider *css_provider,
                                                    const char     *string);

SIT_AVAILABLE_IN_4_12
void             sit_css_provider_load_from_bytes  (SitCssProvider *css_provider,
                                                    GBytes         *data);

SIT_AVAILABLE_IN_ALL
void             sit_css_provider_load_from_file (SitCssProvider  *css_provider,
                                                  GFile           *file);
SIT_AVAILABLE_IN_ALL
void             sit_css_provider_load_from_path (SitCssProvider  *css_provider,
                                                  const char      *path);

SIT_AVAILABLE_IN_ALL
void             sit_css_provider_load_from_resource (SitCssProvider *css_provider,
                                                      const char     *resource_path);

SIT_AVAILABLE_IN_ALL
void             sit_css_provider_load_named     (SitCssProvider  *provider,
                                                  const char      *name,
                                                  const char      *variant);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitCssProvider, g_object_unref)

G_END_DECLS

