/* SIT - The SIT Scene Kit
 * Copyright 2016  Endless 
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

#if !defined (__SIT_RENDER_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/render.h> can be included directly."
#endif

#include <graphene.h>
#include <sit/display.h>
#include <sit/render/sitrenderenums.h>

typedef struct _SitPath                 SitPath;
typedef struct _SitPathBuilder          SitPathBuilder;
typedef struct _SitPathMeasure          SitPathMeasure;
typedef struct _SitPathPoint            SitPathPoint;
typedef struct _SitRenderer             SitRenderer;
typedef struct _SitRenderNode           SitRenderNode;
typedef struct _SitRenderReplay         SitRenderReplay;
typedef struct _SitRoundedRect          SitRoundedRect;
typedef struct _SitStroke               SitStroke;
typedef struct _SitTransform            SitTransform;
typedef struct _SitComponentTransfer    SitComponentTransfer;
