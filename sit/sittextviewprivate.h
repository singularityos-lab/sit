/* sittextviewprivate.h: Private header for SitTextView
 *
 * Copyright (c) 2016  Emmanuele Bassi
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation; either version 2.1 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
 * or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Lesser General Public
 * License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include "sittextview.h"
#include "sittextattributesprivate.h"
#include "sittextlayoutprivate.h"
#include "sitcssnodeprivate.h"

G_BEGIN_DECLS

SitCssNode *    sit_text_view_get_text_node             (SitTextView *text_view);
SitCssNode *    sit_text_view_get_selection_node        (SitTextView *text_view);

SitTextAttributes * sit_text_view_get_default_attributes (SitTextView *text_view);

SitEventController *sit_text_view_get_key_controller    (SitTextView *text_view);

GHashTable *    sit_text_view_get_attributes_run        (SitTextView *self,
                                                         int          offset,
                                                         gboolean     include_defaults,
                                                         int         *start,
                                                         int         *end);
void            sit_text_view_add_default_attributes    (SitTextView *view,
                                                         GHashTable  *attributes);

SitTextLayout *
sit_text_view_get_layout (SitTextView *text_view);

G_END_DECLS

