/*
 * sitappchooser.h: app-chooser interface
 *
 * Copyright (C) 2010 Red Hat, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Cosimo Cecchi <ccecchi@redhat.com>
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <glib.h>
#include <gio/gio.h>
#include <sit/display.h>

G_BEGIN_DECLS

#define SIT_TYPE_APP_CHOOSER    (sit_app_chooser_get_type ())
#define SIT_APP_CHOOSER(obj)    (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_APP_CHOOSER, SitAppChooser))
#define SIT_IS_APP_CHOOSER(obj) (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_APP_CHOOSER))

typedef struct _SitAppChooser SitAppChooser;

SIT_AVAILABLE_IN_ALL
GType      sit_app_chooser_get_type         (void) G_GNUC_CONST;

SIT_DEPRECATED_IN_4_10
GAppInfo * sit_app_chooser_get_app_info     (SitAppChooser *self);
SIT_DEPRECATED_IN_4_10
char *    sit_app_chooser_get_content_type (SitAppChooser *self);
SIT_DEPRECATED_IN_4_10
void       sit_app_chooser_refresh          (SitAppChooser *self);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitAppChooser, g_object_unref)

G_END_DECLS


