/* sitentryprivate.h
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

#include "sitentry.h"

#include "deprecated/sitentrycompletion.h"
#include "siteventcontrollermotion.h"
#include "deprecated/sitliststore.h"
#include "deprecated/sittreemodelfilter.h"
#include "deprecated/sittreeviewcolumn.h"
#include "siteventcontrollerkey.h"
#include "sittextprivate.h"

G_BEGIN_DECLS

typedef struct _SitEntryCompletionClass       SitEntryCompletionClass;

struct _SitEntryCompletion
{
  GObject parent_instance;

  SitWidget *entry;

  SitWidget *tree_view;
  SitTreeViewColumn *column;
  SitTreeModelFilter *filter_model;
  SitCellArea *cell_area;

  SitEntryCompletionMatchFunc match_func;
  gpointer match_data;
  GDestroyNotify match_notify;

  int minimum_key_length;
  int text_column;

  char *case_normalized_key;

  SitEventController *entry_key_controller;
  SitEventController *entry_focus_controller;

  /* only used by SitEntry when attached: */
  SitWidget *popup_window;
  SitWidget *scrolled_window;

  gulong completion_timeout;
  gulong changed_id;

  GSignalGroup *insert_text_signal_group;

  int current_selected;

  guint first_sel_changed : 1;
  guint has_completion    : 1;
  guint inline_completion : 1;
  guint popup_completion  : 1;
  guint popup_set_width   : 1;
  guint popup_single_match : 1;
  guint inline_selection   : 1;
  guint has_grab           : 1;

  char *completion_prefix;

  GSource *check_completion_idle;
};

struct _SitEntryCompletionClass
{
  GObjectClass parent_class;

  gboolean (* match_selected)   (SitEntryCompletion *completion,
                                 SitTreeModel       *model,
                                 SitTreeIter        *iter);
  void     (* action_activated) (SitEntryCompletion *completion,
                                 int                 index_);
  gboolean (* insert_prefix)    (SitEntryCompletion *completion,
                                 const char         *prefix);
  gboolean (* cursor_on_match)  (SitEntryCompletion *completion,
                                 SitTreeModel       *model,
                                 SitTreeIter        *iter);
  void     (* no_matches)       (SitEntryCompletion *completion);
};

void     _sit_entry_completion_resize_popup (SitEntryCompletion *completion);
void     _sit_entry_completion_popdown      (SitEntryCompletion *completion);
void     _sit_entry_completion_connect      (SitEntryCompletion *completion,
                                             SitEntry           *entry);
void     _sit_entry_completion_disconnect   (SitEntryCompletion *completion);

SitEventController * sit_entry_get_key_controller (SitEntry *entry);
SitText *sit_entry_get_text_widget (SitEntry *entry);

gboolean sit_entry_activate_icon (SitEntry             *entry,
                                  SitEntryIconPosition  pos);

G_END_DECLS

