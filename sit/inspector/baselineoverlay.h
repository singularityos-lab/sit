#pragma once

#include "inspectoroverlay.h"

G_BEGIN_DECLS

#define SIT_TYPE_BASELINE_OVERLAY             (sit_baseline_overlay_get_type ())
G_DECLARE_FINAL_TYPE (SitBaselineOverlay, sit_baseline_overlay, SIT, BASELINE_OVERLAY, SitInspectorOverlay)

SitInspectorOverlay *   sit_baseline_overlay_new                 (void);

G_END_DECLS



