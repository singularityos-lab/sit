/*
 * Copyright © 2016  Benjamin Otte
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

G_BEGIN_DECLS

#define SIT_TYPE_GPU_RENDERER (sit_gpu_renderer_get_type ())

#define SIT_GPU_RENDERER(obj)                 (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_GPU_RENDERER, SitGpuRenderer))
#define SIT_IS_GPU_RENDERER(obj)              (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_GPU_RENDERER))

typedef struct _SitGpuRenderer                SitGpuRenderer;

SIT_AVAILABLE_IN_ALL
GType                   sit_gpu_renderer_get_type            (void) G_GNUC_CONST;

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitGpuRenderer, g_object_unref)

G_END_DECLS

