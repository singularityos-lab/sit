#ifdef SIT_PREAMBLE
textures = 1;
acs_equals_ccs = true;
acs_premultiplied = true;
opacity = false;

graphene_rect_t rect;
graphene_rect_t tex_rect;
#endif /* SIT_PREAMBLE */

#include "sitgputextureinstance.glsl"

PASS(0) vec2 _pos;
PASS_FLAT(1) Rect _rect;
PASS(2) vec2 _tex_coord;


#ifdef SIT_VERTEX_SHADER

void
run (out vec2 pos)
{
  Rect r = rect_from_sit (in_rect);
  
  pos = rect_get_position (r);

  _pos = pos;
  _rect = r;
  _tex_coord = rect_get_coord (rect_from_sit (in_tex_rect), pos);
}

#endif



#ifdef SIT_FRAGMENT_SHADER

void
run (out vec4 color,
     out vec2 position)
{
  color = texture (SIT_TEXTURE0, _tex_coord) *
          rect_coverage (_rect, _pos);
  position = _pos;
}

#endif
