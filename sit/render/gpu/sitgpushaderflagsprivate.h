#pragma once

#include "sitgputypesprivate.h"

static inline SitGpuShaderFlags
sit_gpu_shader_flags_create (SitGpuShaderClip clip,
                             SitShaderOp      texture0_shader_op,
                             gboolean         texture0_is_external,
                             SitShaderOp      texture1_shader_op,
                             gboolean         texture1_is_external)
{
  return (clip & SIT_GPU_SHADER_CLIP_MASK) |
         (texture0_is_external ? 1 << SIT_GPU_SHADER_CLIP_SHIFT : 0) | 
         (texture1_is_external ? 1 << (SIT_GPU_SHADER_CLIP_SHIFT + 1) : 0) |
         (texture0_shader_op << (SIT_GPU_SHADER_CLIP_SHIFT + 2)) |
         (texture1_shader_op << (SIT_GPU_SHADER_CLIP_SHIFT + 2 + SIT_GPU_SHADER_OP_SHIFT));
}

static inline gboolean
sit_gpu_shader_flags_has_external_textures (SitGpuShaderFlags flags)
{
  return flags & (3 << SIT_GPU_SHADER_CLIP_SHIFT) ? TRUE : FALSE;
}

static inline gboolean
sit_gpu_shader_flags_has_external_texture0 (SitGpuShaderFlags flags)
{
  return flags & (1 << SIT_GPU_SHADER_CLIP_SHIFT) ? TRUE : FALSE;
}

static inline gboolean
sit_gpu_shader_flags_has_external_texture1 (SitGpuShaderFlags flags)
{
  return flags & (2 << SIT_GPU_SHADER_CLIP_SHIFT) ? TRUE : FALSE;
}

static inline SitGpuShaderClip
sit_gpu_shader_flags_get_clip (SitGpuShaderFlags flags)
{
  return flags & SIT_GPU_SHADER_CLIP_MASK;
}

static inline SitShaderOp
sit_gpu_shader_flags_get_texture0_op (SitGpuShaderFlags flags)
{
  return flags >> (SIT_GPU_SHADER_CLIP_SHIFT + 2) & SIT_GPU_SHADER_OP_MASK;
}

static inline SitShaderOp
sit_gpu_shader_flags_get_texture1_op (SitGpuShaderFlags flags)
{
  return flags >> (SIT_GPU_SHADER_CLIP_SHIFT + 2 + SIT_GPU_SHADER_OP_SHIFT) & SIT_GPU_SHADER_OP_MASK;
}
