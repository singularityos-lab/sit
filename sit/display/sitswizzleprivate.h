#pragma once

#include "sitdxgiformatprivate.h"
#include "sitdisplaytypes.h"

/* epoxy needs this, see https://github.com/anholt/libepoxy/issues/299 */

#include <epoxy/gl.h>

#ifdef SIT_RENDERING_VULKAN
#include <vulkan/vulkan.h>
#endif

typedef enum {
  SIT_SWIZZLE_R,
  SIT_SWIZZLE_G,
  SIT_SWIZZLE_B,
  SIT_SWIZZLE_A,
  SIT_SWIZZLE_1,
  SIT_SWIZZLE_0
} SitSwizzleComponent;

typedef guint32 SitSwizzle;

#define SIT_SWIZZLE(r,g,b,a) \
  ((SIT_SWIZZLE_ ## r <<  0) | \
  (SIT_SWIZZLE_ ## g <<  8) | \
  (SIT_SWIZZLE_ ## b << 16) | \
  (SIT_SWIZZLE_ ## a << 24))

#define SIT_SWIZZLE_IDENTITY SIT_SWIZZLE (R, G, B, A)
#define SIT_SWIZZLE_OPAQUE SIT_SWIZZLE (R, G, B, 1)

static inline gboolean
sit_swizzle_is_identity (SitSwizzle swizzle)
{
  return swizzle == SIT_SWIZZLE_IDENTITY;
}

static inline gboolean
sit_swizzle_is_framebuffer_compatible (SitSwizzle swizzle)
{
  return swizzle == SIT_SWIZZLE_IDENTITY ||
         swizzle == SIT_SWIZZLE_OPAQUE;
}
static inline SitSwizzleComponent
sit_swizzle_get_component (SitSwizzle swizzle,
                           gsize      nth)
{
  return (swizzle >> 8 * nth) & 0xFF;
}

static inline D3D12_SHADER_COMPONENT_MAPPING
sit_swizzle_component_to_d3d12 (SitSwizzle swizzle)
{
  switch (swizzle)
    {
      case SIT_SWIZZLE_R:
        return D3D12_SHADER_COMPONENT_MAPPING_FROM_MEMORY_COMPONENT_0;
      case SIT_SWIZZLE_G:
        return D3D12_SHADER_COMPONENT_MAPPING_FROM_MEMORY_COMPONENT_1;
      case SIT_SWIZZLE_B:
        return D3D12_SHADER_COMPONENT_MAPPING_FROM_MEMORY_COMPONENT_2;
      case SIT_SWIZZLE_A:
        return D3D12_SHADER_COMPONENT_MAPPING_FROM_MEMORY_COMPONENT_3;
      case SIT_SWIZZLE_1:
        return D3D12_SHADER_COMPONENT_MAPPING_FORCE_VALUE_1;
      case SIT_SWIZZLE_0:
        return D3D12_SHADER_COMPONENT_MAPPING_FORCE_VALUE_0;
      default:
        g_assert_not_reached ();
        return D3D12_SHADER_COMPONENT_MAPPING_FORCE_VALUE_0;
    }
}

static inline guint
sit_swizzle_to_d3d12 (SitSwizzle swizzle)
{
  return D3D12_ENCODE_SHADER_4_COMPONENT_MAPPING (
            sit_swizzle_component_to_d3d12 (sit_swizzle_get_component (swizzle, 0)),
            sit_swizzle_component_to_d3d12 (sit_swizzle_get_component (swizzle, 1)),
            sit_swizzle_component_to_d3d12 (sit_swizzle_get_component (swizzle, 2)),
            sit_swizzle_component_to_d3d12 (sit_swizzle_get_component (swizzle, 3)));
}

#ifdef SIT_RENDERING_VULKAN
static inline VkComponentSwizzle
sit_swizzle_component_to_vk_component_swizzle (SitSwizzleComponent swizzle)
{
  switch (swizzle)
    {
      case SIT_SWIZZLE_R:
        return VK_COMPONENT_SWIZZLE_R;
      case SIT_SWIZZLE_G:
        return VK_COMPONENT_SWIZZLE_G;
      case SIT_SWIZZLE_B:
        return VK_COMPONENT_SWIZZLE_B;
      case SIT_SWIZZLE_A:
        return VK_COMPONENT_SWIZZLE_A;
      case SIT_SWIZZLE_1:
        return VK_COMPONENT_SWIZZLE_ONE;
      case SIT_SWIZZLE_0:
        return VK_COMPONENT_SWIZZLE_ZERO;
      default:
        g_assert_not_reached ();
        return VK_COMPONENT_SWIZZLE_IDENTITY;
    }
}

static inline void
sit_swizzle_to_vk_component_mapping (SitSwizzle          swizzle,
                                     VkComponentMapping *out_mapping)
{
  out_mapping->r = sit_swizzle_component_to_vk_component_swizzle (sit_swizzle_get_component (swizzle, 0));
  out_mapping->g = sit_swizzle_component_to_vk_component_swizzle (sit_swizzle_get_component (swizzle, 1));
  out_mapping->b = sit_swizzle_component_to_vk_component_swizzle (sit_swizzle_get_component (swizzle, 2));
  out_mapping->a = sit_swizzle_component_to_vk_component_swizzle (sit_swizzle_get_component (swizzle, 3));
}
#endif

static inline GLint
sit_swizzle_component_to_gl (SitSwizzleComponent swizzle)
{
  switch (swizzle)
    {
      case SIT_SWIZZLE_R:
        return GL_RED;
      case SIT_SWIZZLE_G:
        return GL_GREEN;
      case SIT_SWIZZLE_B:
        return GL_BLUE;
      case SIT_SWIZZLE_A:
        return GL_ALPHA;
      case SIT_SWIZZLE_1:
        return GL_ONE;
      case SIT_SWIZZLE_0:
        return GL_ZERO;
      default:
        g_assert_not_reached ();
        return GL_ZERO;
    }
}

static inline void
sit_swizzle_to_gl (SitSwizzle swizzle,
                   GLint      out_swizzle[4])
{
  out_swizzle[0] = sit_swizzle_component_to_gl (sit_swizzle_get_component (swizzle, 0));
  out_swizzle[1] = sit_swizzle_component_to_gl (sit_swizzle_get_component (swizzle, 1));
  out_swizzle[2] = sit_swizzle_component_to_gl (sit_swizzle_get_component (swizzle, 2));
  out_swizzle[3] = sit_swizzle_component_to_gl (sit_swizzle_get_component (swizzle, 3));
}
