precision highp float;

#if __VERSION__ < 420 || (defined(SIT_GLES) && __VERSION__ < 310)
layout(std140)
#else
layout(std140, binding = 0)
#endif
uniform PushConstants
{
    mat4 mvp;
    mat3x4 clip;
    vec2 scale;
} push;

#define SIT_GLOBAL_MVP push.mvp
#define SIT_GLOBAL_CLIP push.clip
#define SIT_GLOBAL_CLIP_RECT push.clip[0]
#define SIT_GLOBAL_SCALE push.scale

#define SIT_VERTEX_INDEX gl_VertexID


#ifdef SIT_VERTEX_SHADER
#define IN(_loc) in
#define PASS(_loc) out
#define PASS_FLAT(_loc) flat out
#endif


#ifdef SIT_FRAGMENT_SHADER
#define PASS(_loc) in
#define PASS_FLAT(_loc) flat in

#if SIT_N_TEXTURES > 0

#ifdef SIT_TEXTURE0_IS_EXTERNAL
uniform samplerExternalOES SIT_TEXTURE0;
#define SIT_TEXTURE0_1 SIT_TEXTURE0
#define SIT_TEXTURE0_2 SIT_TEXTURE0
#define HAS_EXTERNAL_TEXTURES
#else
uniform sampler2D SIT_TEXTURE0;
uniform sampler2D SIT_TEXTURE0_1;
uniform sampler2D SIT_TEXTURE0_2;
#endif

#if SIT_N_TEXTURES > 1

#ifdef SIT_TEXTURE1_IS_EXTERNAL
uniform samplerExternalOES SIT_TEXTURE1;
#define SIT_TEXTURE1_1 SIT_TEXTURE1
#define SIT_TEXTURE1_2 SIT_TEXTURE1
#ifndef HAS_EXTERNAL_TEXTURES
#define HAS_EXTERNAL_TEXTURES
#endif
#else
uniform sampler2D SIT_TEXTURE1;
uniform sampler2D SIT_TEXTURE1_1;
uniform sampler2D SIT_TEXTURE1_2;
#endif

#endif
#endif

#ifdef HAS_EXTERNAL_TEXTURES
vec4
sit_texture_straight_alpha (samplerExternalOES tex,
                            vec2               pos)
{
  vec2 size = vec2 (textureSize (tex, 0));
  pos *= size;
  size -= vec2 (1.0);
  /* GL_CLAMP_TO_EDGE */
  pos = clamp (pos - 0.5, vec2 (0.0), size);
  ivec2 ipos = ivec2 (pos);
  pos = fract (pos);
  vec4 tl = texelFetch (tex, ipos, 0);
  tl.rgb *= tl.a;
  vec4 tr = texelFetch (tex, ipos + ivec2(1, 0), 0);
  tr.rgb *= tr.a;
  vec4 bl = texelFetch (tex, ipos + ivec2(0, 1), 0);
  bl.rgb *= bl.a;
  vec4 br = texelFetch (tex, ipos + ivec2(1, 1), 0);
  br.rgb *= br.a;
  return mix (mix (tl, tr, pos.x), mix (bl, br, pos.x), pos.y);
}
#endif

layout(location = 0) out vec4 out_color;
void
sit_set_output_color (vec4 color)
{
  out_color = color;
}

#ifdef SIT_DUAL_BLEND
layout(location = 0, index = 1) out vec4 out_mask;
void
sit_set_output_mask (vec4 mask)
{
  out_mask = mask;
}
#endif

#endif
