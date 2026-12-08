#pragma once

#include "sitsectionmodel.h"

G_BEGIN_DECLS

void                    sit_list_model_get_section              (GListModel           *self,
                                                                 guint                 position,
                                                                 guint                *out_start,
                                                                 guint                *out_end);


G_END_DECLS

