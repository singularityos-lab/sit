#pragma once

#include "sitsearchengineprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_SEARCH_ENGINE_SIT (sit_search_engine_sit_get_type ())
G_DECLARE_FINAL_TYPE (SitSearchEngineSit, sit_search_engine_sit, SIT, SEARCH_ENGINE_SIT, SitSearchEngine)

SitSearchEngine *sit_search_engine_sit_new (void);

G_END_DECLS
