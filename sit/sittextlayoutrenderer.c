/* SPDX-License-Identifier: LGPL-2.1-or-later */

#include "config.h"

#include "sittextlayoutrendererprivate.h"

#include "sitcsscolorvalueprivate.h"
#include "sitcssshadowvalueprivate.h"
#include "sitcssstyleprivate.h"
#include "sittextlayoutprivate.h"
#include "sittextviewprivate.h"
#include "sitwidgetprivate.h"
#include "sit/display/sitrgbaprivate.h"

G_DEFINE_FINAL_TYPE (SitTextLayoutRenderer, sit_text_layout_renderer, SIT_TYPE_PANGO_RENDERER)

void
sit_text_layout_renderer_set_state (SitTextLayoutRenderer      *renderer,
                                    SitTextLayoutRendererState  state)
{
  g_return_if_fail (SIT_IS_TEXT_LAYOUT_RENDERER (renderer));

  renderer->state = state;
}

static void
text_renderer_set_rgba (SitTextLayoutRenderer *renderer,
                        PangoRenderPart        part,
                        const SitRGBA         *rgba)
{
  PangoRenderer *pango_renderer = PANGO_RENDERER (renderer);
  PangoColor color = { 0, };
  guint16 alpha;

  if (rgba)
    {
      color.red = (guint16)(rgba->red * 65535);
      color.green = (guint16)(rgba->green * 65535);
      color.blue = (guint16)(rgba->blue * 65535);
      alpha = (guint16)(rgba->alpha * 65535);
      pango_renderer_set_color (pango_renderer, part, &color);
      pango_renderer_set_alpha (pango_renderer, part, alpha);
    }
  else
    {
      pango_renderer_set_color (pango_renderer, part, NULL);
      pango_renderer_set_alpha (pango_renderer, part, 0);
    }
}

static SitTextAppearance *
get_item_appearance (PangoItem *item)
{
  GSList *tmp_list = item->analysis.extra_attrs;

  while (tmp_list)
    {
      PangoAttribute *attr = tmp_list->data;

      if (attr->klass->type == sit_text_attr_appearance_type)
        return &((SitTextAttrAppearance *)attr)->appearance;

      tmp_list = tmp_list->next;
    }

  return NULL;
}

static void
set_shadow_from_style (SitTextLayoutRenderer *renderer,
                       SitCssStyle           *style)
{
  SitPangoRenderer *crenderer = SIT_PANGO_RENDERER (renderer);
  SitCssValue *text_shadow;
  graphene_point_t offset;
  SitColor color;

  text_shadow = style ? style->used->text_shadow : NULL;

  if (text_shadow == NULL || sit_css_shadow_value_is_clear (text_shadow))
    {
      sit_pango_renderer_clear_shadow (crenderer);
      return;
    }

  sit_css_shadow_value_get_offset (text_shadow, 0, &offset);
  sit_css_shadow_value_get_color (text_shadow, 0, &color);
  sit_pango_renderer_set_shadow (crenderer,
                                 &offset,
                                 &color,
                                 sit_css_shadow_value_get_radius (text_shadow, 0));
  sit_color_finish (&color);
}

static void
sit_text_layout_renderer_prepare_run (PangoRenderer  *pango_renderer,
                                      PangoLayoutRun *run)
{
  SitTextLayoutRenderer *renderer = SIT_TEXT_LAYOUT_RENDERER (pango_renderer);
  const SitRGBA *bg_rgba = NULL;
  const SitRGBA *fg_rgba = NULL;
  SitTextAppearance *appearance;
  SitCssStyle *shadow_style;

  PANGO_RENDERER_CLASS (sit_text_layout_renderer_parent_class)->prepare_run (pango_renderer, run);

  appearance = get_item_appearance (run->item);

  if (appearance == NULL)
    return;

  if (appearance->draw_bg && renderer->state == SIT_TEXT_LAYOUT_RENDERER_NORMAL)
    bg_rgba = appearance->bg_rgba;
  else
    bg_rgba = NULL;

  text_renderer_set_rgba (renderer, PANGO_RENDER_PART_BACKGROUND, bg_rgba);

  if (renderer->state == SIT_TEXT_LAYOUT_RENDERER_SELECTED &&
      SIT_IS_TEXT_VIEW (renderer->widget))
    {
      SitCssNode *node;
      SitCssStyle *style;

      node = sit_text_view_get_selection_node ((SitTextView *)renderer->widget);
      style = sit_css_node_get_style (node);
      fg_rgba = sit_css_color_value_get_rgba (style->used->color);
    }
  else if (renderer->state == SIT_TEXT_LAYOUT_RENDERER_CURSOR && sit_widget_has_focus (renderer->widget))
    {
      SitCssNode *node;
      SitCssStyle *style;

      node = sit_widget_get_css_node (renderer->widget);
      style = sit_css_node_get_style (node);
      fg_rgba = sit_css_color_value_get_rgba (style->used->background_color);
    }
  else
    fg_rgba = appearance->fg_rgba;

  text_renderer_set_rgba (renderer, PANGO_RENDER_PART_FOREGROUND, fg_rgba);

  if (appearance->strikethrough_rgba)
    text_renderer_set_rgba (renderer, PANGO_RENDER_PART_STRIKETHROUGH, appearance->strikethrough_rgba);
  else
    text_renderer_set_rgba (renderer, PANGO_RENDER_PART_STRIKETHROUGH, fg_rgba);

  if (appearance->underline_rgba)
    text_renderer_set_rgba (renderer, PANGO_RENDER_PART_UNDERLINE, appearance->underline_rgba);
  else if (appearance->underline == PANGO_UNDERLINE_ERROR)
    {
      if (!renderer->error_color)
        {
          static const SitRGBA red = { 1, 0, 0, 1 };
          renderer->error_color = sit_rgba_copy (&red);
        }

      text_renderer_set_rgba (renderer, PANGO_RENDER_PART_UNDERLINE, renderer->error_color);
    }
  else
    text_renderer_set_rgba (renderer, PANGO_RENDER_PART_UNDERLINE, fg_rgba);

  shadow_style = NULL;
  if (SIT_IS_TEXT_VIEW (renderer->widget))
    {
      if (renderer->state == SIT_TEXT_LAYOUT_RENDERER_SELECTED)
        shadow_style = sit_css_node_get_style (sit_text_view_get_selection_node ((SitTextView *)renderer->widget));
      else if (renderer->state != SIT_TEXT_LAYOUT_RENDERER_CURSOR)
        shadow_style = sit_css_node_get_style (sit_widget_get_css_node (renderer->widget));
    }

  set_shadow_from_style (renderer, shadow_style);
}

static void
sit_text_layout_renderer_finalize (GObject *object)
{
  SitTextLayoutRenderer *renderer = SIT_TEXT_LAYOUT_RENDERER (object);

  g_clear_pointer (&renderer->error_color, sit_rgba_free);

  G_OBJECT_CLASS (sit_text_layout_renderer_parent_class)->finalize (object);
}

static void
sit_text_layout_renderer_init (SitTextLayoutRenderer *renderer G_GNUC_UNUSED)
{
}

static void
sit_text_layout_renderer_class_init (SitTextLayoutRendererClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  PangoRendererClass *renderer_class = PANGO_RENDERER_CLASS (klass);

  object_class->finalize = sit_text_layout_renderer_finalize;

  renderer_class->prepare_run = sit_text_layout_renderer_prepare_run;
}

static SitTextLayoutRenderer *cached_renderer = NULL; /* MT-safe */
G_LOCK_DEFINE_STATIC (cached_renderer);

SitTextLayoutRenderer *
sit_text_layout_renderer_acquire (void)
{
  SitTextLayoutRenderer *renderer;

  if (G_LIKELY (G_TRYLOCK (cached_renderer)))
    {
      if (G_UNLIKELY (!cached_renderer))
        {
          cached_renderer = g_object_new (SIT_TYPE_TEXT_LAYOUT_RENDERER, NULL);
          SIT_PANGO_RENDERER (cached_renderer)->is_cached_renderer = TRUE;
        }

      renderer = cached_renderer;

      renderer->state = SIT_TEXT_LAYOUT_RENDERER_NORMAL;
      sit_pango_renderer_reset (SIT_PANGO_RENDERER (renderer));
    }
  else
    {
      renderer = g_object_new (SIT_TYPE_TEXT_LAYOUT_RENDERER, NULL);
    }

  return renderer;
}

void
sit_text_layout_renderer_release (SitTextLayoutRenderer *renderer)
{
  if (G_LIKELY (SIT_PANGO_RENDERER (renderer)->is_cached_renderer))
    {
      renderer->widget = NULL;
      sit_pango_renderer_finish (SIT_PANGO_RENDERER (renderer));
      g_clear_pointer (&renderer->error_color, sit_rgba_free);

      G_UNLOCK (cached_renderer);
    }
  else
    g_object_unref (renderer);
}
