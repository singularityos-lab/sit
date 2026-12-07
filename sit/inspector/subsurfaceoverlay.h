

#pragma once

#include "inspectoroverlay.h"

G_BEGIN_DECLS

#define SIT_TYPE_SUBSURFACE_OVERLAY             (sit_subsurface_overlay_get_type ())
G_DECLARE_FINAL_TYPE (SitSubsurfaceOverlay, sit_subsurface_overlay, SIT, SUBSURFACE_OVERLAY, SitInspectorOverlay)

SitInspectorOverlay *   sit_subsurface_overlay_new                 (void);

G_END_DECLS



