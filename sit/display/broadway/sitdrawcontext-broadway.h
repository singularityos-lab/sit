/* SIT - The GIMP Drawing Kit
 *
 * Copyright © 2018  Benjamin Otte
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

#include "sitdisplayconfig.h"

#include "sitdrawcontextprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_BROADWAY_DRAW_CONTEXT                  (sit_broadway_draw_context_get_type ())
#define SIT_BROADWAY_DRAW_CONTEXT(obj)                  (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_BROADWAY_DRAW_CONTEXT, SitBroadwayDrawContext))
#define SIT_IS_BROADWAY_DRAW_CONTEXT(obj)               (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_BROADWAY_DRAW_CONTEXT))
#define SIT_BROADWAY_DRAW_CONTEXT_CLASS(klass)          (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_BROADWAY_DRAW_CONTEXT, SitBroadwayDrawContextClass))
#define SIT_IS_BROADWAY_DRAW_CONTEXT_CLASS(klass)       (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_BROADWAY_DRAW_CONTEXT))
#define SIT_BROADWAY_DRAW_CONTEXT_GET_CLASS(obj)        (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_BROADWAY_DRAW_CONTEXT, SitBroadwayDrawContextClass))

typedef struct _SitBroadwayDrawContext SitBroadwayDrawContext;
typedef struct _SitBroadwayDrawContextClass SitBroadwayDrawContextClass;

struct _SitBroadwayDrawContext
{
  SitDrawContext parent_instance;

  GPtrArray *node_textures;
  GArray *nodes;
};

struct _SitBroadwayDrawContextClass
{
  SitDrawContextClass parent_class;
};

SIT_AVAILABLE_IN_ALL
GType sit_broadway_draw_context_get_type (void) G_GNUC_CONST;

SitBroadwayDrawContext *sit_broadway_draw_context_context (SitSurface *surface);

G_END_DECLS

