

#pragma once

#include "inspectoroverlay.h"

G_BEGIN_DECLS

#define SIT_TYPE_LAYOUT_OVERLAY             (sit_layout_overlay_get_type ())
G_DECLARE_FINAL_TYPE (SitLayoutOverlay, sit_layout_overlay, SIT, LAYOUT_OVERLAY, SitInspectorOverlay)

SitInspectorOverlay *   sit_layout_overlay_new                 (void);

G_END_DECLS



