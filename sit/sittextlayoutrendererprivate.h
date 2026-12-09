/* SPDX-License-Identifier: LGPL-2.1-or-later */

#pragma once

#include "sit/render/sitrenderpangoprivate.h"
#include "sitwidget.h"

G_BEGIN_DECLS

#define SIT_TYPE_TEXT_LAYOUT_RENDERER (sit_text_layout_renderer_get_type ())

G_DECLARE_FINAL_TYPE (SitTextLayoutRenderer, sit_text_layout_renderer,
                      SIT, TEXT_LAYOUT_RENDERER, SitPangoRenderer)

typedef enum
{
  SIT_TEXT_LAYOUT_RENDERER_NORMAL,
  SIT_TEXT_LAYOUT_RENDERER_SELECTED,
  SIT_TEXT_LAYOUT_RENDERER_CURSOR
} SitTextLayoutRendererState;

struct _SitTextLayoutRenderer
{
  SitPangoRenderer            parent_instance;

  SitWidget                  *widget;
  SitRGBA                    *error_color;
  SitTextLayoutRendererState  state;
};

SitTextLayoutRenderer *sit_text_layout_renderer_acquire   (void);
void                   sit_text_layout_renderer_release   (SitTextLayoutRenderer      *renderer);
void                   sit_text_layout_renderer_set_state (SitTextLayoutRenderer      *renderer,
                                                           SitTextLayoutRendererState  state);

G_END_DECLS
