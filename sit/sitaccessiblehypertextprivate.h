/* sitaccessiblehypertextprivate.h: Private definitions for SitAccessibleHypertext
 *
 * SPDX-FileCopyrightText: 2025 Red Hat, Inc.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#pragma once

#include "sitaccessiblehypertext.h"

G_BEGIN_DECLS

unsigned int sit_accessible_hypertext_get_n_links (SitAccessibleHypertext *self);
SitAccessibleHyperlink *
             sit_accessible_hypertext_get_link    (SitAccessibleHypertext *self,
                                                   unsigned int            index);
unsigned int sit_accessible_hypertext_get_link_at (SitAccessibleHypertext *self,
                                                   unsigned int            offset);

unsigned int sit_accessible_hyperlink_get_index   (SitAccessibleHyperlink *self);
const char * sit_accessible_hyperlink_get_uri     (SitAccessibleHyperlink *self);
void         sit_accessible_hyperlink_get_extents (SitAccessibleHyperlink *self,
                                                   SitAccessibleTextRange *bounds);

G_END_DECLS
