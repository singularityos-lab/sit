/*
 * sitappchooser.c: app-chooser interface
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

/**
 * SitAppChooser:
 *
 * `SitAppChooser` is an interface for widgets which allow the user to
 * choose an application.
 *
 * The main objects that implement this interface are
 * [class@Sit.AppChooserWidget],
 * [class@Sit.AppChooserDialog] and [class@Sit.AppChooserButton].
 *
 * Applications are represented by GIO `GAppInfo` objects here.
 * GIO has a concept of recommended and fallback applications for a
 * given content type. Recommended applications are those that claim
 * to handle the content type itself, while fallback also includes
 * applications that handle a more generic content type. GIO also
 * knows the default and last-used application for a given content
 * type. The `SitAppChooserWidget` provides detailed control over
 * whether the shown list of applications should include default,
 * recommended or fallback applications.
 *
 * To obtain the application that has been selected in a `SitAppChooser`,
 * use [method@Sit.AppChooser.get_app_info].
 *
 * Deprecated: 4.10: The application selection widgets should be
 *   implemented according to the design of each platform and/or
 *   application requiring them.
 */

#include "config.h"

#include "sitappchooser.h"

#include "sitappchooserprivate.h"
#include "sitwidget.h"

#include <glib.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

G_DEFINE_INTERFACE (SitAppChooser, sit_app_chooser, SIT_TYPE_WIDGET);

static void
sit_app_chooser_default_init (SitAppChooserIface *iface)
{
  GParamSpec *pspec;

  /**
   * SitAppChooser:content-type:
   *
   * The content type of the `SitAppChooser` object.
   *
   * See `GContentType` for more information about content types.
   */
  pspec = g_param_spec_string ("content-type", NULL, NULL,
                               NULL,
                               G_PARAM_CONSTRUCT_ONLY | G_PARAM_READWRITE |
                               G_PARAM_STATIC_STRINGS);
  g_object_interface_install_property (iface, pspec);
}


/**
 * sit_app_chooser_get_content_type:
 * @self: a `SitAppChooser`
 *
 * Returns the content type for which the `SitAppChooser`
 * shows applications.
 *
 * Returns: the content type of @self. Free with g_free()
 *
 * Deprecated: 4.10: This widget will be removed in GTK 5
 */
char *
sit_app_chooser_get_content_type (SitAppChooser *self)
{
  char *retval = NULL;

  g_return_val_if_fail (SIT_IS_APP_CHOOSER (self), NULL);

  g_object_get (self,
                "content-type", &retval,
                NULL);

  return retval;
}

/**
 * sit_app_chooser_get_app_info:
 * @self: a `SitAppChooser`
 *
 * Returns the currently selected application.
 *
 * Returns: (nullable) (transfer full): a `GAppInfo` for the
 *   currently selected application
 *
 * Deprecated: 4.10: This widget will be removed in GTK 5
 */
GAppInfo *
sit_app_chooser_get_app_info (SitAppChooser *self)
{
  return SIT_APP_CHOOSER_GET_IFACE (self)->get_app_info (self);
}

/**
 * sit_app_chooser_refresh:
 * @self: a `SitAppChooser`
 *
 * Reloads the list of applications.
 *
 * Deprecated: 4.10: This widget will be removed in GTK 5
 */
void
sit_app_chooser_refresh (SitAppChooser *self)
{
  SIT_APP_CHOOSER_GET_IFACE (self)->refresh (self);
}
