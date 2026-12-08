/*
 * Copyright © 2019  Alexander Larsson
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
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

#include <sit/display.h>
#include <sit/render/sitrenderer.h>

#ifdef SIT_WINDOWING_BROADWAY

#include <sit/display/broadway/sitbroadway.h>

G_BEGIN_DECLS

#define SIT_TYPE_BROADWAY_RENDERER (sit_broadway_renderer_get_type ())

#define SIT_BROADWAY_RENDERER(obj)                 (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_BROADWAY_RENDERER, SitBroadwayRenderer))
#define SIT_IS_BROADWAY_RENDERER(obj)              (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_BROADWAY_RENDERER))
#define SIT_BROADWAY_RENDERER_CLASS(klass)         (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_BROADWAY_RENDERER, SitBroadwayRendererClass))
#define SIT_IS_BROADWAY_RENDERER_CLASS(klass)      (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_BROADWAY_RENDERER))
#define SIT_BROADWAY_RENDERER_GET_CLASS(obj)       (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_BROADWAY_RENDERER, SitBroadwayRendererClass))

typedef struct _SitBroadwayRenderer                SitBroadwayRenderer;
typedef struct _SitBroadwayRendererClass           SitBroadwayRendererClass;


SIT_AVAILABLE_IN_ALL
GType                   sit_broadway_renderer_get_type          (void) G_GNUC_CONST;

SIT_DEPRECATED_IN_4_20
SitRenderer *           sit_broadway_renderer_new               (void);

G_END_DECLS

#endif /* SIT_WINDOWING_BROADWAY */

