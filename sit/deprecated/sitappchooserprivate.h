/*
 * sitappchooserprivate.h: app-chooser interface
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

#include <glib.h>
#include <gio/gio.h>

#include "sitappchooser.h"
#include "sitappchooserwidget.h"
#include "sitentry.h"

G_BEGIN_DECLS

typedef struct _SitAppChooserIface SitAppChooserIface;
typedef SitAppChooserIface SitAppChooserInterface;

#define SIT_APP_CHOOSER_GET_IFACE(inst) (G_TYPE_INSTANCE_GET_INTERFACE ((inst), SIT_TYPE_APP_CHOOSER, SitAppChooserIface))

struct _SitAppChooserIface {
  GTypeInterface base_iface;

  GAppInfo * (* get_app_info) (SitAppChooser *object);
  void       (* refresh)      (SitAppChooser *object);
};

void
_sit_app_chooser_widget_set_search_entry (SitAppChooserWidget *self,
                                          SitEditable         *editable);


G_END_DECLS

