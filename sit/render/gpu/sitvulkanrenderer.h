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
#include <sit/render.h>

G_BEGIN_DECLS

#define SIT_TYPE_VULKAN_RENDERER (sit_vulkan_renderer_get_type ())

#define SIT_VULKAN_RENDERER(obj)                 (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_VULKAN_RENDERER, SitVulkanRenderer))
#define SIT_IS_VULKAN_RENDERER(obj)              (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_VULKAN_RENDERER))
#define SIT_VULKAN_RENDERER_CLASS(klass)         (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_VULKAN_RENDERER, SitVulkanRendererClass))
#define SIT_IS_VULKAN_RENDERER_CLASS(klass)      (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_VULKAN_RENDERER))
#define SIT_VULKAN_RENDERER_GET_CLASS(obj)       (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_VULKAN_RENDERER, SitVulkanRendererClass))

/**
 * SitVulkanRenderer:
 *
 * Renders a SIT rendernode tree with Vulkan.
 *
 * This renderer will fail to realize if Vulkan is not supported.
 */
typedef struct _SitVulkanRenderer                SitVulkanRenderer;
typedef struct _SitVulkanRendererClass           SitVulkanRendererClass;

SIT_AVAILABLE_IN_ALL
GType                   sit_vulkan_renderer_get_type            (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitRenderer *           sit_vulkan_renderer_new                 (void);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitVulkanRenderer, g_object_unref)

G_END_DECLS
