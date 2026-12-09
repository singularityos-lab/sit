/* GTK - The GIMP Toolkit
 * Copyright (C) 2011 Benjamin Otte <otte@gnome.org>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include <glib-object.h>

#include "sit/render/sitbitmaskprivate.h"
#include "sit/sitcssstaticstyleprivate.h"

#include "sit/css/sitcsssection.h"
#include "sit/css/sitcsstokenizerprivate.h"
#include "sit/css/sitcssvariablevalueprivate.h"


G_BEGIN_DECLS

typedef struct _SitCssLookup SitCssLookup;

typedef struct {
  SitCssSection     *section;
  SitCssValue       *value;
} SitCssLookupValue;

struct _SitCssLookup {
  SitBitmask *set_values;
  SitCssLookupValue  values[SIT_CSS_PROPERTY_N_PROPERTIES];
  GHashTable *custom_values;
};

void                    _sit_css_lookup_init                    (SitCssLookup               *lookup);
void                    _sit_css_lookup_destroy                 (SitCssLookup               *lookup);
gboolean                _sit_css_lookup_is_missing              (const SitCssLookup         *lookup,
                                                                 guint                       id);
void                    _sit_css_lookup_set                     (SitCssLookup               *lookup,
                                                                 guint                       id,
                                                                 SitCssSection              *section,
                                                                 SitCssValue                *value);
void                    _sit_css_lookup_set_custom              (SitCssLookup               *lookup,
                                                                 int                         id,
                                                                 SitCssVariableValue        *value);

static inline const SitBitmask *
_sit_css_lookup_get_set_values (const SitCssLookup *lookup)
{
  return lookup->set_values;
}

G_END_DECLS

