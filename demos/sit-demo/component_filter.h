#pragma once

#include <sit/sit.h>

G_DECLARE_FINAL_TYPE (ComponentFilter, component_filter, COMPONENT, FILTER, SitWidget)

SitWidget *            component_filter_new                    (void);

SitComponentTransfer * component_filter_get_component_transfer (ComponentFilter *self);
