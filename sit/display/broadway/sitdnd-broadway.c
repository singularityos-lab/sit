/* SIT - The GIMP Drawing Kit
 * Copyright (C) 1995-1999 Peter Mattis, Spencer Kimball and Josh MacDonald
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

/*
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * SIT at ftp://ftp.gtk.org/pub/gtk/. 
 */

#include "config.h"

#include "sitdragprivate.h"

#include "sitsurfaceprivate.h"
#include "sitdisplayprivate-broadway.h"
#include "sitdisplay-broadway.h"

#include <string.h>

#define SIT_TYPE_BROADWAY_DRAG              (sit_broadway_drag_get_type ())
#define SIT_BROADWAY_DRAG(object)           (G_TYPE_CHECK_INSTANCE_CAST ((object), SIT_TYPE_BROADWAY_DRAG, SitBroadwayDrag))
#define SIT_BROADWAY_DRAG_CLASS(klass)      (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_BROADWAY_DRAG, SitBroadwayDragClass))
#define SIT_IS_BROADWAY_DRAG(object)        (G_TYPE_CHECK_INSTANCE_TYPE ((object), SIT_TYPE_BROADWAY_DRAG))
#define SIT_IS_BROADWAY_DRAG_CLASS(klass)   (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_BROADWAY_DRAG))
#define SIT_BROADWAY_DRAG_GET_CLASS(obj)    (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_BROADWAY_DRAG, SitBroadwayDragClass))

#ifdef SIT_COMPILATION
typedef struct _SitBroadwayDrag SitBroadwayDrag;
#else
typedef SitDragOperation SitBroadwayDrag;
#endif
typedef struct _SitBroadwayDragClass SitBroadwayDragClass;

GType     sit_broadway_drag_get_type (void);

struct _SitBroadwayDrag {
  SitDragOperation context;
};

struct _SitBroadwayDragClass
{
  SitDragOperationClass parent_class;
};

static void sit_broadway_drag_finalize (GObject *object);

static GList *contexts;

G_DEFINE_TYPE (SitBroadwayDrag, sit_broadway_drag, SIT_TYPE_DRAG_OPERATION)

static void
sit_broadway_drag_init (SitBroadwayDrag *dragcontext)
{
  contexts = g_list_prepend (contexts, dragcontext);
}

static void
sit_broadway_drag_finalize (GObject *object)
{
  SitDragOperation *context = SIT_DRAG_OPERATION (object);

  contexts = g_list_remove (contexts, context);

  G_OBJECT_CLASS (sit_broadway_drag_parent_class)->finalize (object);
}

/* Drag Contexts */

SitDragOperation *
_sit_broadway_surface_drag_begin (SitSurface         *surface,
                                  SitDevice          *device,
                                  SitContentProvider *content,
                                  SitDragAction       actions,
                                  double              dx,
                                  double              dy)
{
  SitDragOperation *new_context;

  g_return_val_if_fail (surface != NULL, NULL);
  g_return_val_if_fail (SIT_IS_BROADWAY_SURFACE (surface), NULL);

  new_context = g_object_new (SIT_TYPE_BROADWAY_DRAG,
                              "device", device,
                              "content", content,
                              NULL);

  return new_context;
}

static void
sit_broadway_drag_class_init (SitBroadwayDragClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->finalize = sit_broadway_drag_finalize;
}
