#pragma once

#include "sitstringfilter.h"

G_BEGIN_DECLS

char *   sit_string_filter_evaluate     (SitStringFilter *self,
                                         gpointer         item);
gboolean sit_string_filter_match_string (SitStringFilter *self,
                                         const char      *string);

G_END_DECLS
