#include "enums.glsl"

layout(push_constant) uniform PushConstants {
    mat4 mvp;
    mat3x4 clip;
    vec2 scale;
} push;

layout(constant_id=0) const uint SIT_FLAGS = 0;
layout(constant_id=1) const uint SIT_COLOR_STATES = 0;
layout(constant_id=2) const uint SIT_VARIATION = 0;

#define SIT_GLOBAL_MVP push.mvp
#define SIT_GLOBAL_CLIP push.clip
#define SIT_GLOBAL_CLIP_RECT push.clip[0]
#define SIT_GLOBAL_SCALE push.scale

#define SIT_VERTEX_INDEX gl_VertexIndex

#ifdef SIT_VERTEX_SHADER
#define IN(_loc) layout(location = _loc) in
#define PASS(_loc) layout(location = _loc) out
#define PASS_FLAT(_loc) layout(location = _loc) flat out
#endif


#ifdef SIT_FRAGMENT_SHADER
#define PASS(_loc) layout(location = _loc) in
#define PASS_FLAT(_loc) layout(location = _loc) flat in

layout(set = 0, binding = 0) uniform sampler2D SIT_TEXTURE0_ARRAY[3];
#define SIT_TEXTURE0 SIT_TEXTURE0_ARRAY[0]
#define SIT_TEXTURE0_1 SIT_TEXTURE0_ARRAY[1]
#define SIT_TEXTURE0_2 SIT_TEXTURE0_ARRAY[2]
layout(set = 1, binding = 0) uniform sampler2D SIT_TEXTURE1_ARRAY[3];
#define SIT_TEXTURE1 SIT_TEXTURE1_ARRAY[0]
#define SIT_TEXTURE1_1 SIT_TEXTURE1_ARRAY[1]
#define SIT_TEXTURE1_2 SIT_TEXTURE1_ARRAY[2]
layout(location = 0) out vec4 out_color;
#ifdef SIT_DUAL_BLEND
layout(location = 0, index = 1) out vec4 out_mask;
#endif

void
sit_set_output_color (vec4 color)
{
  out_color = color;
}

#ifdef SIT_DUAL_BLEND
void
sit_set_output_mask (vec4 mask)
{
  out_mask = mask;
}
#endif

#endif
