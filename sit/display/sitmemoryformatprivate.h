/*
 * Copyright © 2021 Benjamin Otte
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
 *
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#pragma once

#include "sitdisplayenums.h"
#include "sitmemorylayoutprivate.h"
#include "sitdxgiformatprivate.h"
#include "sitswizzleprivate.h"
#include "sitdisplaytypes.h"

/* epoxy needs this, see https://github.com/anholt/libepoxy/issues/299 */

#include <epoxy/gl.h>

#ifdef SIT_RENDERING_VULKAN
#include <vulkan/vulkan.h>
#endif

G_BEGIN_DECLS

typedef enum {
  SIT_MEMORY_ALPHA_PREMULTIPLIED,
  SIT_MEMORY_ALPHA_STRAIGHT,
  SIT_MEMORY_ALPHA_OPAQUE
} SitMemoryAlpha;

typedef enum {
  SIT_MEMORY_NONE,
  SIT_MEMORY_U8,
  SIT_MEMORY_U8_SRGB,
  SIT_MEMORY_FLOAT16,
  SIT_MEMORY_FLOAT32,

  SIT_N_DEPTHS
} SitMemoryDepth;

#define SIT_MEMORY_DEPTH_BITS 3

typedef enum {
  SIT_SHADER_DEFAULT,
  SIT_SHADER_STRAIGHT,
  SIT_SHADER_2_PLANES,
  SIT_SHADER_3_PLANES,
  SIT_SHADER_3_PLANES_10BIT_LSB,
  SIT_SHADER_3_PLANES_12BIT_LSB
} SitShaderOp;

static inline gsize
sit_shader_op_get_n_shaders (SitShaderOp op)
{
  static gsize n_shaders[] = { 1, 1, 2, 3, 3, 3 };
  return n_shaders[op];
}

gsize                   sit_memory_format_alignment         (SitMemoryFormat             format) G_GNUC_CONST;
SitMemoryAlpha          sit_memory_format_alpha             (SitMemoryFormat             format) G_GNUC_CONST;
SitMemoryFormat         sit_memory_format_get_premultiplied (SitMemoryFormat             format) G_GNUC_CONST;
SitMemoryFormat         sit_memory_format_get_straight      (SitMemoryFormat             format) G_GNUC_CONST;
const SitMemoryFormat * sit_memory_format_get_fallbacks     (SitMemoryFormat             format) G_GNUC_CONST;
SitMemoryFormat         sit_memory_format_get_mipmap_format (SitMemoryFormat             format) G_GNUC_CONST;
gboolean                sit_memory_format_get_rgba_format   (SitMemoryFormat             format,
                                                             SitMemoryFormat            *out_format,
                                                             SitSwizzle                 *out_swizzle);
SitMemoryDepth          sit_memory_format_get_depth         (SitMemoryFormat             format,
                                                             gboolean                    srgb) G_GNUC_CONST;
gsize                   sit_memory_format_get_n_planes      (SitMemoryFormat             format) G_GNUC_CONST;
gsize                   sit_memory_format_get_block_width   (SitMemoryFormat             format) G_GNUC_CONST;
gsize                   sit_memory_format_get_block_height  (SitMemoryFormat             format) G_GNUC_CONST;
gboolean                sit_memory_format_is_block_boundary (SitMemoryFormat             format,
                                                             gsize                       x,
                                                             gsize                       y) G_GNUC_CONST;
gsize                   sit_memory_format_get_plane_block_width
                                                            (SitMemoryFormat             format,
                                                             gsize                       plane) G_GNUC_CONST;
gsize                   sit_memory_format_get_plane_block_height
                                                            (SitMemoryFormat             format,
                                                             gsize                       plane) G_GNUC_CONST;
gsize                   sit_memory_format_get_plane_block_bytes
                                                            (SitMemoryFormat             format,
                                                             gsize                       plane) G_GNUC_CONST;
gboolean                sit_memory_depth_is_srgb            (SitMemoryDepth              depth) G_GNUC_CONST;
SitMemoryDepth          sit_memory_depth_merge              (SitMemoryDepth              depth1,
                                                             SitMemoryDepth              depth2) G_GNUC_CONST;
SitMemoryFormat         sit_memory_depth_get_format         (SitMemoryDepth              depth) G_GNUC_CONST;
SitMemoryFormat         sit_memory_depth_get_alpha_format   (SitMemoryDepth              depth) G_GNUC_CONST;
const char *            sit_memory_depth_get_name           (SitMemoryDepth              depth);
SitShaderOp             sit_memory_format_get_default_shader_op
                                                            (SitMemoryFormat             format);
gsize                   sit_memory_format_get_shader_plane  (SitMemoryFormat             format,
                                                             gsize                       plane,
                                                             gsize                      *width_subsample,
                                                             gsize                      *height_subsample,
                                                             gsize                      *bpp);
gboolean                sit_memory_format_gl_format         (SitMemoryFormat             format,
                                                             gsize                       plane,
                                                             gboolean                    gles,
                                                             GLint                      *out_internal_format,
                                                             GLint                      *out_internal_srgb_format,
                                                             GLenum                     *out_format,
                                                             GLenum                     *out_type,
                                                             SitSwizzle                 *out_swizzle) G_GNUC_WARN_UNUSED_RESULT;
#ifdef SIT_RENDERING_VULKAN
VkFormat                sit_memory_format_vk_format         (SitMemoryFormat             format,
                                                             VkComponentMapping         *out_swizzle,
                                                             gboolean                   *needs_ycbcr_conversion);
VkFormat                sit_memory_format_vk_srgb_format    (SitMemoryFormat             format);
#endif
gboolean                sit_memory_format_find_by_dmabuf_fourcc     (guint32                     fourcc,
                                                                     gboolean                    premultiplied,
                                                                     SitMemoryFormat            *out_format,
                                                                     gboolean                   *out_is_yuv);
guint32                 sit_memory_format_get_dmabuf_rgb_fourcc     (SitMemoryFormat             format);
guint32                 sit_memory_format_get_dmabuf_yuv_fourcc     (SitMemoryFormat             format);
guint32                 sit_memory_format_get_dmabuf_shader_fourcc  (SitMemoryFormat             format,
                                                                     gsize                       plane);

gboolean                sit_memory_format_find_by_dxgi_format       (DXGI_FORMAT                 format,
                                                                     gboolean                    premultiplied,
                                                                     SitMemoryFormat            *out_format);
DXGI_FORMAT             sit_memory_format_get_dxgi_format           (SitMemoryFormat             format,
                                                                     guint                      *out_shader_4_component_mapping);
DXGI_FORMAT             sit_memory_format_get_dxgi_srgb_format      (SitMemoryFormat             format);
guint32                 sit_memory_format_get_dmabuf_fourcc (SitMemoryFormat             format);
const char *            sit_memory_format_get_name          (SitMemoryFormat             format);

void                    sit_memory_convert                  (guchar                     *dest_data,
                                                             const SitMemoryLayout      *dest_layout,
                                                             SitColorState              *dest_cs,
                                                             const guchar               *src_data,
                                                             const SitMemoryLayout      *src_layout,
                                                             SitColorState              *src_cs);
void                    sit_memory_convert_color_state      (guchar                     *data,
                                                             const SitMemoryLayout      *layout,
                                                             SitColorState              *src_color_state,
                                                             SitColorState              *dest_color_state);
void                    sit_memory_mipmap                   (guchar                     *dest,
                                                             const SitMemoryLayout      *dest_layout,
                                                             const guchar               *src,
                                                             const SitMemoryLayout      *src_layout,
                                                             guint                       lod_level,
                                                             gboolean                    linear);


G_END_DECLS

