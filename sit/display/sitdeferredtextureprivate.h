#pragma once

#include "sittextureprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_DEFERRED_TEXTURE (sit_deferred_texture_get_type ())

G_DECLARE_FINAL_TYPE (SitDeferredTexture, sit_deferred_texture, SIT, DEFERRED_TEXTURE, SitTexture)

SitTexture *sit_deferred_texture_try_new (GBytes *bytes);

G_END_DECLS
