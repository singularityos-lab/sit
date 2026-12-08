/* sitentrycompletion.h
 * Copyright (C) 2003  Kristian Rietveld  <kris@gtk.org>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/display.h>
#include <sit/deprecated/sittreemodel.h>
#include <sit/deprecated/sitliststore.h>
#include <sit/deprecated/sitcellarea.h>
#include <sit/deprecated/sittreeviewcolumn.h>
#include <sit/deprecated/sittreemodelfilter.h>

G_BEGIN_DECLS

#define SIT_TYPE_ENTRY_COMPLETION            (sit_entry_completion_get_type ())
#define SIT_ENTRY_COMPLETION(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_ENTRY_COMPLETION, SitEntryCompletion))
#define SIT_IS_ENTRY_COMPLETION(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_ENTRY_COMPLETION))

typedef struct _SitEntryCompletion            SitEntryCompletion;

/**
 * SitEntryCompletionMatchFunc:
 * @completion: the `SitEntryCompletion`
 * @key: the string to match, normalized and case-folded
 * @iter: a `SitTreeIter` indicating the row to match
 * @user_data: user data given to sit_entry_completion_set_match_func()
 *
 * A function which decides whether the row indicated by @iter matches
 * a given @key, and should be displayed as a possible completion for @key.
 *
 * Note that @key is normalized and case-folded (see g_utf8_normalize()
 * and g_utf8_casefold()). If this is not appropriate, match functions
 * have access to the unmodified key via
 * `sit_editable_get_text (SIT_EDITABLE (sit_entry_completion_get_entry ()))`.
 *
 * Returns: %TRUE if @iter should be displayed as a possible completion
 *   for @key
 *
 * Deprecated: 4.20: There is no replacement
 */
typedef gboolean (* SitEntryCompletionMatchFunc) (SitEntryCompletion *completion,
                                                  const char         *key,
                                                  SitTreeIter        *iter,
                                                  gpointer            user_data);


SIT_AVAILABLE_IN_ALL
GType               sit_entry_completion_get_type               (void) G_GNUC_CONST;
SIT_DEPRECATED_IN_4_10
SitEntryCompletion *sit_entry_completion_new                    (void);
SIT_DEPRECATED_IN_4_10
SitEntryCompletion *sit_entry_completion_new_with_area          (SitCellArea                 *area);

SIT_DEPRECATED_IN_4_10
SitWidget          *sit_entry_completion_get_entry              (SitEntryCompletion          *completion);

SIT_DEPRECATED_IN_4_10
void                sit_entry_completion_set_model              (SitEntryCompletion          *completion,
                                                                 SitTreeModel                *model);
SIT_DEPRECATED_IN_4_10
SitTreeModel       *sit_entry_completion_get_model              (SitEntryCompletion          *completion);

SIT_DEPRECATED_IN_4_10
void                sit_entry_completion_set_match_func         (SitEntryCompletion          *completion,
                                                                 SitEntryCompletionMatchFunc  func,
                                                                 gpointer                     func_data,
                                                                 GDestroyNotify               func_notify);
SIT_DEPRECATED_IN_4_10
void                sit_entry_completion_set_minimum_key_length (SitEntryCompletion          *completion,
                                                                 int                          length);
SIT_DEPRECATED_IN_4_10
int                 sit_entry_completion_get_minimum_key_length (SitEntryCompletion          *completion);
SIT_DEPRECATED_IN_4_10
char *             sit_entry_completion_compute_prefix         (SitEntryCompletion          *completion,
                                                                 const char                  *key);
SIT_DEPRECATED_IN_4_10
void                sit_entry_completion_complete               (SitEntryCompletion          *completion);
SIT_DEPRECATED_IN_4_10
void                sit_entry_completion_insert_prefix          (SitEntryCompletion          *completion);

SIT_DEPRECATED_IN_4_10
void                sit_entry_completion_set_inline_completion  (SitEntryCompletion          *completion,
                                                                 gboolean                     inline_completion);
SIT_DEPRECATED_IN_4_10
gboolean            sit_entry_completion_get_inline_completion  (SitEntryCompletion          *completion);
SIT_DEPRECATED_IN_4_10
void                sit_entry_completion_set_inline_selection  (SitEntryCompletion          *completion,
                                                                 gboolean                     inline_selection);
SIT_DEPRECATED_IN_4_10
gboolean            sit_entry_completion_get_inline_selection  (SitEntryCompletion          *completion);
SIT_DEPRECATED_IN_4_10
void                sit_entry_completion_set_popup_completion   (SitEntryCompletion          *completion,
                                                                 gboolean                     popup_completion);
SIT_DEPRECATED_IN_4_10
gboolean            sit_entry_completion_get_popup_completion   (SitEntryCompletion          *completion);
SIT_DEPRECATED_IN_4_10
void                sit_entry_completion_set_popup_set_width    (SitEntryCompletion          *completion,
                                                                 gboolean                     popup_set_width);
SIT_DEPRECATED_IN_4_10
gboolean            sit_entry_completion_get_popup_set_width    (SitEntryCompletion          *completion);
SIT_DEPRECATED_IN_4_10
void                sit_entry_completion_set_popup_single_match (SitEntryCompletion          *completion,
                                                                 gboolean                     popup_single_match);
SIT_DEPRECATED_IN_4_10
gboolean            sit_entry_completion_get_popup_single_match (SitEntryCompletion          *completion);

SIT_DEPRECATED_IN_4_10
const char          *sit_entry_completion_get_completion_prefix (SitEntryCompletion *completion);
/* convenience */
SIT_DEPRECATED_IN_4_10
void                sit_entry_completion_set_text_column        (SitEntryCompletion          *completion,
                                                                 int                          column);
SIT_DEPRECATED_IN_4_10
int                 sit_entry_completion_get_text_column        (SitEntryCompletion          *completion);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitEntryCompletion, g_object_unref)

G_END_DECLS

