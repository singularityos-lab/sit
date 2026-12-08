#include <sit/sit.h>
#include "sit/render/sitrendersnapshotprivate.h"
#include <sit/render/sitarithmeticnodeprivate.h>
#include <sit/render/sitblendnodeprivate.h>
#include <sit/render/sitbordernodeprivate.h>
#include <sit/render/sitcolormatrixnodeprivate.h>
#include <sit/render/sitcolornodeprivate.h>
#include <sit/render/sitcomponenttransfernodeprivate.h>
#include <sit/render/sitinsetshadownodeprivate.h>
#include <sit/render/sitoutsetshadownodeprivate.h>
#include <sit/render/sitrendernodeprivate.h>
#include <sit/render/sitrepeatnodeprivate.h>
#include "sit/render/sitrendersnapshotprivate.h"
#include "../display/udmabuf.h"

void
replay_node (SitRenderNode *node, SitSnapshot *snapshot);

static void
replay_container_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  for (guint i = 0; i < sit_container_node_get_n_children (node); i++)
    replay_node (sit_container_node_get_child (node, i), snapshot);
}

static void
replay_cairo_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  cairo_surface_t *surface = sit_cairo_node_get_surface (node);
  graphene_rect_t bounds;
  sit_render_node_get_bounds (node, &bounds);

  cairo_t *cr = sit_snapshot_append_cairo (snapshot, &bounds);
  cairo_set_source_surface (cr, surface, 0, 0);
  cairo_paint (cr);
}

static void
replay_color_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  graphene_rect_t bounds;
  sit_render_node_get_bounds (node, &bounds);
  sit_snapshot_add_color (snapshot,
                          sit_color_node_get_sit_color (node),
                          &bounds);
}

static void
replay_linear_gradient_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  graphene_rect_t bounds;
  const graphene_point_t *start, *end;
  const SitGradient *gradient;

  sit_render_node_get_bounds (node, &bounds);
  start = sit_linear_gradient_node_get_start (node);
  end = sit_linear_gradient_node_get_end (node);
  gradient = sit_gradient_node_get_gradient (node);

  sit_snapshot_add_linear_gradient (snapshot, &bounds, start, end, gradient);
}

static void
replay_radial_gradient_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  graphene_rect_t bounds;
  sit_render_node_get_bounds (node, &bounds);
  const graphene_point_t *center = sit_radial_gradient_node_get_center (node);
  float hradius = sit_radial_gradient_node_get_hradius (node);
  float vradius = sit_radial_gradient_node_get_vradius (node);
  float start = sit_radial_gradient_node_get_start (node);
  float end = sit_radial_gradient_node_get_end (node);
  const SitGradient *gradient = sit_gradient_node_get_gradient (node);

  sit_snapshot_add_radial_gradient (snapshot, &bounds,
                                    center, hradius * start,
                                    center, hradius * end,
                                    hradius / vradius,
                                    gradient);
}

static void
replay_conic_gradient_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  graphene_rect_t bounds;
  sit_render_node_get_bounds (node, &bounds);
  const graphene_point_t *center = sit_conic_gradient_node_get_center (node);
  float rotation = sit_conic_gradient_node_get_rotation (node);
  const SitGradient *gradient = sit_gradient_node_get_gradient (node);

  sit_snapshot_add_conic_gradient (snapshot, &bounds, center, rotation, gradient);
}

static void
replay_border_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  const SitRoundedRect *outline = sit_border_node_get_outline (node);
  const float *border_width = sit_border_node_get_widths (node);
  const SitColor *border_color = sit_border_node_get_sit_colors (node);

  sit_snapshot_add_border (snapshot, outline, border_width, border_color);
}

static void
replay_texture_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  SitTexture *texture = sit_texture_node_get_texture (node);
  graphene_rect_t bounds;
  sit_render_node_get_bounds (node, &bounds);

  g_object_ref (texture);

  if (g_test_rand_bit ())
    {
      SitTexture *t;

      t = udmabuf_texture_from_texture (texture, NULL);
      if (t)
        {
          g_object_unref (texture);
          texture = t;
        }
    }

  sit_snapshot_append_texture (snapshot, texture, &bounds);

  g_object_unref (texture);
}

static void
replay_inset_shadow_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  const SitRoundedRect *outline = sit_inset_shadow_node_get_outline (node);
  const SitColor *color = sit_inset_shadow_node_get_sit_color (node);
  const graphene_point_t *offset = sit_inset_shadow_node_get_offset (node);
  float spread = sit_inset_shadow_node_get_spread (node);
  float blur_radius = sit_inset_shadow_node_get_blur_radius (node);

  sit_snapshot_add_inset_shadow (snapshot, outline, color,
                                 offset, spread, blur_radius);
}

static void
replay_outset_shadow_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  const SitRoundedRect *outline = sit_outset_shadow_node_get_outline (node);
  const SitColor *color = sit_outset_shadow_node_get_sit_color (node);
  const graphene_point_t *offset = sit_outset_shadow_node_get_offset (node);
  float spread = sit_outset_shadow_node_get_spread (node);
  float blur_radius = sit_outset_shadow_node_get_blur_radius (node);

  sit_snapshot_add_outset_shadow (snapshot, outline, color,
                                  offset, spread, blur_radius);
}

static void
replay_transform_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  SitTransform *transform = sit_transform_node_get_transform (node);
  SitRenderNode *child = sit_transform_node_get_child (node);

  sit_snapshot_save (snapshot);
  sit_snapshot_transform (snapshot, transform);
  replay_node (child, snapshot);
  sit_snapshot_restore (snapshot);
}

static void
replay_opacity_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  float opacity = sit_opacity_node_get_opacity (node);
  SitRenderNode *child = sit_opacity_node_get_child (node);

  sit_snapshot_push_opacity (snapshot, opacity);
  replay_node (child, snapshot);
  sit_snapshot_pop (snapshot);
}

static void
replay_color_matrix_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  const graphene_matrix_t *matrix = sit_color_matrix_node_get_color_matrix (node);
  const graphene_vec4_t *offset = sit_color_matrix_node_get_color_offset (node);
  SitRenderNode *child = sit_color_matrix_node_get_child (node);

  sit_snapshot_push_color_matrix (snapshot, matrix, offset);
  replay_node (child, snapshot);
  sit_snapshot_pop (snapshot);
}

static void
replay_repeat_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  SitRenderNode *child = sit_repeat_node_get_child (node);
  const graphene_rect_t *child_bounds = sit_repeat_node_get_child_bounds (node);
  SitRepeat repeat = sit_repeat_node_get_repeat (node);
  graphene_rect_t bounds;
  sit_render_node_get_bounds (node, &bounds);

  sit_snapshot_push_repeat2 (snapshot, &bounds, child_bounds, repeat);
  replay_node (child, snapshot);
  sit_snapshot_pop (snapshot);
}

static void
replay_clip_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  const graphene_rect_t *clip = sit_clip_node_get_clip (node);
  SitRenderNode *child = sit_clip_node_get_child (node);

  sit_snapshot_push_clip (snapshot, clip);
  replay_node (child, snapshot);
  sit_snapshot_pop (snapshot);
}

static void
replay_rounded_clip_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  const SitRoundedRect *bounds = sit_rounded_clip_node_get_clip (node);
  SitRenderNode *child = sit_rounded_clip_node_get_child (node);

  sit_snapshot_push_rounded_clip (snapshot, bounds);
  replay_node (child, snapshot);
  sit_snapshot_pop (snapshot);
}

static void
replay_shadow_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  gsize n_shadows = sit_shadow_node_get_n_shadows (node);
  /* Hack: we know SitShadowNode stores shadows in a contiguous array.  */
  const SitShadowEntry *shadow = sit_shadow_node_get_shadow_entry (node, 0);
  SitRenderNode *child = sit_shadow_node_get_child (node);

  sit_snapshot_push_shadows (snapshot, shadow, n_shadows);
  replay_node (child, snapshot);
  sit_snapshot_pop (snapshot);
}

static void
replay_blend_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  SitRenderNode *bottom_child = sit_blend_node_get_bottom_child (node);
  SitRenderNode *top_child = sit_blend_node_get_top_child (node);
  SitBlendMode blend_mode = sit_blend_node_get_blend_mode (node);
  SitColorState *color_state = sit_blend_node_get_color_state (node);
  SitRenderNode *child;

  sit_snapshot_push_collect (snapshot);
  replay_node (bottom_child, snapshot);
  bottom_child = sit_snapshot_pop_collect (snapshot);
  sit_snapshot_push_collect (snapshot);
  replay_node (top_child, snapshot);
  top_child = sit_snapshot_pop_collect (snapshot);

  child = sit_blend_node_new2 (bottom_child, top_child, color_state, blend_mode);
  sit_snapshot_append_node (snapshot, child);
  sit_render_node_unref (child);
  sit_render_node_unref (bottom_child);
  sit_render_node_unref (top_child);
}

static void
replay_cross_fade_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  SitRenderNode *start_child = sit_cross_fade_node_get_start_child (node);
  SitRenderNode *end_child = sit_cross_fade_node_get_end_child (node);
  float progress = sit_cross_fade_node_get_progress (node);

  sit_snapshot_push_cross_fade (snapshot, progress);
  replay_node (start_child, snapshot);
  sit_snapshot_pop (snapshot);
  replay_node (end_child, snapshot);
  sit_snapshot_pop (snapshot);
}

static void
replay_text_node (SitRenderNode *node, SitSnapshot *snapshot)
{
#if 0
  /* The following does not compile, since sit_snapshot_append_text () is
   * not exported.  */

  PangoFont *font = sit_text_node_get_font (node);
  PangoGlyphString glyphs;
  guint n_glyphs = 0;
  glyphs.glyphs = (PangoGlyphInfo *) sit_text_node_get_glyphs (node, &n_glyphs);
  const SitRGBA *color = sit_text_node_get_color (node);
  const graphene_point_t *offset = sit_text_node_get_offset (node);

  glyphs.num_glyphs = n_glyphs;
  glyphs.log_clusters = NULL;

  sit_snapshot_append_text (snapshot, font, glyphs, color,
                            offset->x, offset->y);
#else
  sit_snapshot_append_node (snapshot, node);
#endif
}

static void
replay_blur_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  float radius = sit_blur_node_get_radius (node);
  SitRenderNode *child = sit_blur_node_get_child (node);

  sit_snapshot_push_blur (snapshot, radius);
  replay_node (child, snapshot);
  sit_snapshot_pop (snapshot);
}

static void
replay_debug_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  const char *message = sit_debug_node_get_message (node);
  SitRenderNode *child = sit_debug_node_get_child (node);

  sit_snapshot_push_debug (snapshot, "%s", message);
  replay_node (child, snapshot);
  sit_snapshot_pop (snapshot);
}

static void
replay_gl_shader_node (SitRenderNode *node, SitSnapshot *snapshot)
{
G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  graphene_rect_t bounds;
  sit_render_node_get_bounds (node, &bounds);
  SitGLShader *shader = sit_gl_shader_node_get_shader (node);
  GBytes *args = sit_gl_shader_node_get_args (node);

  sit_snapshot_push_gl_shader (snapshot, shader, &bounds, g_bytes_ref (args));
  for (guint i = 0; i < sit_gl_shader_node_get_n_children (node); i++)
    {
      SitRenderNode *child = sit_gl_shader_node_get_child (node, i);
      replay_node (child, snapshot);
      sit_snapshot_gl_shader_pop_texture (snapshot);
    }
  sit_snapshot_pop (snapshot);
G_GNUC_END_IGNORE_DEPRECATIONS
}

static void
replay_texture_scale_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  SitTexture *texture = sit_texture_scale_node_get_texture (node);
  SitScalingFilter filter = sit_texture_scale_node_get_filter (node);
  graphene_rect_t bounds;
  sit_render_node_get_bounds (node, &bounds);

  g_object_ref (texture);

  if (g_test_rand_bit ())
    {
      SitTexture *t;
      GError *error = NULL;

      t = udmabuf_texture_from_texture (texture, &error);
      if (t)
        {
          g_test_message ("Using dmabuf texture");
          g_object_unref (texture);
          texture = t;
        }
      else
        {
          g_test_message ("Creating dmabuf texture failed: %s", error->message);
          g_error_free (error);
        }
    }

  sit_snapshot_append_scaled_texture (snapshot, texture, filter, &bounds);

  g_object_unref (texture);
}

static void
replay_mask_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  SitMaskMode mask_mode = sit_mask_node_get_mask_mode (node);
  SitRenderNode *source = sit_mask_node_get_source (node);
  SitRenderNode *mask = sit_mask_node_get_mask (node);

  sit_snapshot_push_mask (snapshot, mask_mode);
  replay_node (mask, snapshot);
  sit_snapshot_pop (snapshot);
  replay_node (source, snapshot);
  sit_snapshot_pop (snapshot);
}

static void
replay_fill_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  SitPath *path = sit_fill_node_get_path (node);
  SitFillRule fill_rule = sit_fill_node_get_fill_rule (node);
  SitRenderNode *child = sit_fill_node_get_child (node);

  sit_snapshot_push_fill (snapshot, path, fill_rule);
  replay_node (child, snapshot);
  sit_snapshot_pop (snapshot);
}

static void
replay_stroke_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  SitPath *path = sit_stroke_node_get_path (node);
  const SitStroke *stroke = sit_stroke_node_get_stroke (node);
  SitRenderNode *child = sit_stroke_node_get_child (node);

  sit_snapshot_push_stroke (snapshot, path, stroke);
  replay_node (child, snapshot);
  sit_snapshot_pop (snapshot);
}

static void
replay_component_transfer_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  SitSnapshot *snapshot2;
  SitRenderNode *node2;

  snapshot2 = sit_snapshot_new ();
  replay_node (sit_component_transfer_node_get_child (node), snapshot2);
  node2 = sit_component_transfer_node_new2 (sit_snapshot_free_to_node (snapshot2),
                                            sit_component_transfer_node_get_color_state (node),
                                            sit_component_transfer_node_get_transfer (node, 0),
                                            sit_component_transfer_node_get_transfer (node, 1),
                                            sit_component_transfer_node_get_transfer (node, 2),
                                            sit_component_transfer_node_get_transfer (node, 3));
  sit_snapshot_append_node (snapshot, node2);
  sit_render_node_unref (node2);
}

static void
replay_copy_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  sit_snapshot_push_copy (snapshot);
  replay_node (sit_copy_node_get_child (node), snapshot);
  sit_snapshot_pop (snapshot);
}

static void
replay_paste_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  graphene_rect_t bounds;

  sit_render_node_get_bounds (node, &bounds);

  sit_snapshot_append_paste (snapshot,
                             &bounds,
                             sit_paste_node_get_depth (node));
}

static void
replay_composite_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  sit_snapshot_push_composite (snapshot, sit_composite_node_get_operator (node));
  replay_node (sit_composite_node_get_mask (node), snapshot);
  sit_snapshot_pop (snapshot);
  replay_node (sit_composite_node_get_child (node), snapshot);
  sit_snapshot_pop (snapshot);
}

static void
replay_isolation_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  sit_snapshot_push_isolation (snapshot, sit_isolation_node_get_isolations (node));
  replay_node (sit_isolation_node_get_child (node), snapshot);
  sit_snapshot_pop (snapshot);
}

static void
replay_displacement_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  sit_snapshot_append_node (snapshot, node);
}

static void
replay_arithmetic_node (SitRenderNode *node,
                        SitSnapshot   *snapshot)
{
  float k1, k2, k3, k4;
  SitSnapshot *snap;
  SitRenderNode *node1, *node2;
  graphene_rect_t bounds;
  SitColorState *color_state;

  sit_render_node_get_bounds (node, &bounds);
  sit_arithmetic_node_get_factors (node, &k1, &k2, &k3, &k4);
  color_state = sit_arithmetic_node_get_color_state (node);

  snap = sit_snapshot_new ();
  replay_node (sit_arithmetic_node_get_first_child (node), snap);
  node1 = sit_snapshot_free_to_node (snap);

  snap = sit_snapshot_new ();
  replay_node (sit_arithmetic_node_get_second_child (node), snap);
  node2 = sit_snapshot_free_to_node (snap);

  node = sit_arithmetic_node_new (&bounds, node1, node2, color_state, k1, k2, k3, k4);
  sit_snapshot_append_node (snapshot, node);
  sit_render_node_unref (node);
}

void
replay_node (SitRenderNode *node, SitSnapshot *snapshot)
{
  switch (sit_render_node_get_node_type (node))
    {
    case SIT_CONTAINER_NODE:
      replay_container_node (node, snapshot);
      break;

    case SIT_CAIRO_NODE:
      replay_cairo_node (node, snapshot);
      break;

    case SIT_COLOR_NODE:
      replay_color_node (node, snapshot);
      break;

    case SIT_LINEAR_GRADIENT_NODE:
    case SIT_REPEATING_LINEAR_GRADIENT_NODE:
      replay_linear_gradient_node (node, snapshot);
      break;

    case SIT_RADIAL_GRADIENT_NODE:
    case SIT_REPEATING_RADIAL_GRADIENT_NODE:
      replay_radial_gradient_node (node, snapshot);
      break;

    case SIT_CONIC_GRADIENT_NODE:
      replay_conic_gradient_node (node, snapshot);
      break;

    case SIT_BORDER_NODE:
      replay_border_node (node, snapshot);
      break;

    case SIT_TEXTURE_NODE:
      replay_texture_node (node, snapshot);
      break;

    case SIT_INSET_SHADOW_NODE:
      replay_inset_shadow_node (node, snapshot);
      break;

    case SIT_OUTSET_SHADOW_NODE:
      replay_outset_shadow_node (node, snapshot);
      break;

    case SIT_TRANSFORM_NODE:
      replay_transform_node (node, snapshot);
      break;

    case SIT_OPACITY_NODE:
      replay_opacity_node (node, snapshot);
      break;

    case SIT_COLOR_MATRIX_NODE:
      replay_color_matrix_node (node, snapshot);
      break;

    case SIT_REPEAT_NODE:
      replay_repeat_node (node, snapshot);
      break;

    case SIT_CLIP_NODE:
      replay_clip_node (node, snapshot);
      break;

    case SIT_ROUNDED_CLIP_NODE:
      replay_rounded_clip_node (node, snapshot);
      break;

    case SIT_SHADOW_NODE:
      replay_shadow_node (node, snapshot);
      break;

    case SIT_BLEND_NODE:
      replay_blend_node (node, snapshot);
      break;

    case SIT_CROSS_FADE_NODE:
      replay_cross_fade_node (node, snapshot);
      break;

    case SIT_TEXT_NODE:
      replay_text_node (node, snapshot);
      break;

    case SIT_BLUR_NODE:
      replay_blur_node (node, snapshot);
      break;

    case SIT_RENDER_DEBUG_NODE:
      replay_debug_node (node, snapshot);
      break;

    case SIT_GL_SHADER_NODE:
      replay_gl_shader_node (node, snapshot);
      break;

    case SIT_TEXTURE_SCALE_NODE:
      replay_texture_scale_node (node, snapshot);
      break;

    case SIT_MASK_NODE:
      replay_mask_node (node, snapshot);
      break;

    case SIT_FILL_NODE:
      replay_fill_node (node, snapshot);
      break;

    case SIT_STROKE_NODE:
      replay_stroke_node (node, snapshot);
      break;

    case SIT_COMPONENT_TRANSFER_NODE:
      replay_component_transfer_node (node, snapshot);
      break;

    case SIT_COPY_NODE:
      replay_copy_node (node, snapshot);
      break;

    case SIT_PASTE_NODE:
      replay_paste_node (node, snapshot);
      break;

    case SIT_COMPOSITE_NODE:
      replay_composite_node (node, snapshot);
      break;

    case SIT_ISOLATION_NODE:
      replay_isolation_node (node, snapshot);
      break;

    case SIT_DISPLACEMENT_NODE:
      replay_displacement_node (node, snapshot);
      break;

    case SIT_ARITHMETIC_NODE:
      replay_arithmetic_node (node, snapshot);
      break;

    case SIT_SUBSURFACE_NODE:
    case SIT_NOT_A_RENDER_NODE:
    default:
      g_assert_not_reached ();
    }
}
