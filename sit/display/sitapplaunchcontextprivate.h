/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2010 Red Hat, Inc.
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

#include "sitapplaunchcontext.h"
#include "sitdisplaytypes.h"

G_BEGIN_DECLS

#define SIT_APP_LAUNCH_CONTEXT_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST((k), SIT_TYPE_APP_LAUNCH_CONTEXT, SitAppLaunchContextClass))
#define SIT_IS_APP_LAUNCH_CONTEXT_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_APP_LAUNCH_CONTEXT))
#define SIT_APP_LAUNCH_CONTEXT_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_APP_LAUNCH_CONTEXT, SitAppLaunchContextClass))


typedef GAppLaunchContextClass SitAppLaunchContextClass;

struct _SitAppLaunchContext
{
  GAppLaunchContext parent_instance;

  SitDisplay *display;
  int workspace;
  guint32 timestamp;
  GIcon *icon;
  char *icon_name;
};

G_END_DECLS

