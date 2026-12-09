
#pragma once

#include "sitrendernode.h"

SitRenderNode * sit_render_node_deserialize_from_bytes  (GBytes            *bytes,
                                                         SitParseErrorFunc  error_func,
                                                         gpointer           user_data);
