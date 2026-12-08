/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2010, Red Hat, Inc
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

#include "sitdisplaymanager.h"

G_BEGIN_DECLS

#define SIT_DISPLAY_MANAGER_CLASS(klass)      (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_DISPLAY_MANAGER, SitDisplayManagerClass))
#define SIT_IS_DISPLAY_MANAGER_CLASS(klass)   (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_DISPLAY_MANAGER))
#define SIT_DISPLAY_MANAGER_GET_CLASS(obj)    (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_DISPLAY_MANAGER, SitDisplayManagerClass))

typedef struct _SitDisplayManagerClass SitDisplayManagerClass;

struct _SitDisplayManager
{
  GObject parent_instance;

  SitDisplay *default_display;

  GSList *displays;
};

struct _SitDisplayManagerClass
{
  GObjectClass parent_class;

  /* signals */
  void         (*display_opened)      (SitDisplayManager *manager,
                                       SitDisplay        *display);
};

void            _sit_display_manager_add_display        (SitDisplayManager      *manager,
                                                         SitDisplay             *display);
void            _sit_display_manager_remove_display     (SitDisplayManager      *manager,
                                                         SitDisplay             *display);

G_END_DECLS

