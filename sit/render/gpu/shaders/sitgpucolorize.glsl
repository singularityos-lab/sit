#ifdef SIT_PREAMBLE
textures = 1;

graphene_rect_t rect;
graphene_rect_t tex_rect;
SitColor color;

#endif /* SIT_PREAMBLE */

#include "sitgpucolorizeinstance.glsl"

PASS(0) vec2 _pos;
PASS_FLAT(1) Rect _rect;
PASS_FLAT(2) vec4 _color;
PASS(3) vec2 _tex_coord;


#ifdef SIT_VERTEX_SHADER

void
run (out vec2 pos)
{
  Rect r = rect_from_sit (in_rect);
  
  pos = rect_get_position (r);

  _pos = pos;
  _rect = r;
  _color = output_color_from_alt (in_color);
  _tex_coord = rect_get_coord (rect_from_sit (in_tex_rect), pos);
}

#endif



#ifdef SIT_FRAGMENT_SHADER

void
run (out vec4 color,
     out vec2 position)
{
  float alpha = texture (SIT_TEXTURE0, _tex_coord).a * rect_coverage (_rect, _pos);
  color = output_color_alpha (_color, alpha);
  position = _pos;
}

#endif
