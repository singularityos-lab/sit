/*
 * sitdisplay-broadway.h
 * 
 * Copyright 2001 Sun Microsystems Inc. 
 *
 * Erwann Chenede <erwann.chenede@sun.com>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include "sitbroadwaydisplay.h"

#include "sitdisplaydisplayprivate.h"
#include "sitkeys.h"
#include "sitsurface.h"
#include "sitbroadway-server.h"
#include "sitmonitorprivate.h"

G_BEGIN_DECLS

struct _SitBroadwayDisplay
{
  SitDisplay parent_instance;

  GHashTable *id_ht;
  GList *toplevels;

  SitDevice *core_pointer;
  SitDevice *core_keyboard;
  SitDevice *pointer;
  SitDevice *keyboard;
  SitDevice *touchscreen;

  GSource *event_source;

  /* Keyboard related information */
  SitKeymap *keymap;

  SitBroadwayServer *server;
  gpointer move_resize_data;

  GListStore *monitors;
  SitMonitor *monitor;
  int scale_factor;
  gboolean fixed_scale;

  GHashTable *texture_cache;

  guint idle_flush_id;
};

struct _SitBroadwayDisplayClass
{
  SitDisplayClass parent_class;
};

G_END_DECLS

