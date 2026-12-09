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

#include <sit/css/sitcss.h>
#include "sit/css/sitcsstokenizerprivate.h"
#include "sit/css/sitcssparserprivate.h"
#include "sit/sitcountingbloomfilterprivate.h"
#include "sit/sitcsstypesprivate.h"

#define SIT_ARRAY_ELEMENT_TYPE gpointer
#define SIT_ARRAY_TYPE_NAME SitCssSelectorMatches
#define SIT_ARRAY_NAME sit_css_selector_matches
#define SIT_ARRAY_PREALLOC 32
#include "sit/display/sitarrayimpl.c"

G_BEGIN_DECLS

typedef union _SitCssSelector SitCssSelector;
typedef struct _SitCssSelectorTree SitCssSelectorTree;
typedef struct _SitCssSelectorTreeBuilder SitCssSelectorTreeBuilder;

SitCssSelector *  _sit_css_selector_parse           (SitCssParser           *parser);
void              _sit_css_selector_free            (SitCssSelector         *selector);

char *            _sit_css_selector_to_string       (const SitCssSelector   *selector);
void              _sit_css_selector_print           (const SitCssSelector   *selector,
                                                     GString                *str);

gboolean          sit_css_selector_matches          (const SitCssSelector   *selector,
						     SitCssNode             *node);
SitCssChange      _sit_css_selector_get_change      (const SitCssSelector   *selector);
int               _sit_css_selector_compare         (const SitCssSelector   *a,
                                                     const SitCssSelector   *b);

void         _sit_css_selector_tree_free             (SitCssSelectorTree       *tree);
void         _sit_css_selector_tree_match_all        (const SitCssSelectorTree *tree,
                                                      const SitCountingBloomFilter *filter,
                                                      SitCssNode               *node,
                                                      SitCssSelectorMatches    *out_tree_rules);
SitCssChange sit_css_selector_tree_get_change_all    (const SitCssSelectorTree *tree,
                                                      const SitCountingBloomFilter *filter,
						      SitCssNode               *node);
void         _sit_css_selector_tree_match_print      (const SitCssSelectorTree *tree,
						      GString                  *str);
gboolean     _sit_css_selector_tree_is_empty         (const SitCssSelectorTree *tree) G_GNUC_CONST;



SitCssSelectorTreeBuilder *_sit_css_selector_tree_builder_new   (void);
void                       _sit_css_selector_tree_builder_add   (SitCssSelectorTreeBuilder *builder,
								 SitCssSelector            *selectors,
								 SitCssSelectorTree       **selector_match,
								 gpointer                   match);
SitCssSelectorTree *       _sit_css_selector_tree_builder_build (SitCssSelectorTreeBuilder *builder);
void                       _sit_css_selector_tree_builder_free  (SitCssSelectorTreeBuilder *builder);

G_END_DECLS

