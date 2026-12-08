#pragma once

#include "sitlayoutmanager.h"

G_BEGIN_DECLS

void sit_layout_manager_set_widget (SitLayoutManager *manager,
                                    SitWidget        *widget);

void sit_layout_manager_remove_layout_child (SitLayoutManager *manager,
                                             SitWidget        *widget);

void sit_layout_manager_set_root (SitLayoutManager *manager,
                                  SitRoot          *root);

G_END_DECLS
