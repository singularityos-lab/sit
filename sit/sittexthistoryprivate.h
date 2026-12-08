/* Copyright (C) 2019 Red Hat, Inc.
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

G_BEGIN_DECLS

#define SIT_TYPE_TEXT_HISTORY (sit_text_history_get_type())

typedef struct _SitTextHistoryFuncs SitTextHistoryFuncs;

G_DECLARE_FINAL_TYPE (SitTextHistory, sit_text_history, SIT, TEXT_HISTORY, GObject)

struct _SitTextHistoryFuncs
{
  void (*change_state) (gpointer     funcs_data,
                        gboolean     is_modified,
                        gboolean     can_undo,
                        gboolean     can_redo);
  void (*insert)       (gpointer     funcs_data,
                        guint        begin,
                        guint        end,
                        const char  *text,
                        guint        len);
  void (*delete)       (gpointer     funcs_data,
                        guint        begin,
                        guint        end,
                        const char  *expected_text,
                        guint        len);
  void (*select)       (gpointer     funcs_data,
                        int          selection_insert,
                        int          selection_bound);
};

SitTextHistory *sit_text_history_new                       (const SitTextHistoryFuncs *funcs,
                                                            gpointer                   funcs_data);
void            sit_text_history_begin_user_action         (SitTextHistory            *self);
void            sit_text_history_end_user_action           (SitTextHistory            *self);
void            sit_text_history_begin_irreversible_action (SitTextHistory            *self);
void            sit_text_history_end_irreversible_action   (SitTextHistory            *self);
gboolean        sit_text_history_get_can_undo              (SitTextHistory            *self);
gboolean        sit_text_history_get_can_redo              (SitTextHistory            *self);
void            sit_text_history_undo                      (SitTextHistory            *self);
void            sit_text_history_redo                      (SitTextHistory            *self);
guint           sit_text_history_get_max_undo_levels       (SitTextHistory            *self);
void            sit_text_history_set_max_undo_levels       (SitTextHistory            *self,
                                                            guint                      max_undo_levels);
void            sit_text_history_modified_changed          (SitTextHistory            *self,
                                                            gboolean                   modified);
void            sit_text_history_selection_changed         (SitTextHistory            *self,
                                                            int                        selection_insert,
                                                            int                        selection_bound);
void            sit_text_history_text_inserted             (SitTextHistory            *self,
                                                            guint                      position,
                                                            const char                *text,
                                                            int                        len);
void            sit_text_history_text_deleted              (SitTextHistory            *self,
                                                            guint                      begin,
                                                            guint                      end,
                                                            const char                *text,
                                                            int                        len);
gboolean        sit_text_history_get_enabled               (SitTextHistory            *self);
GVariant       *sit_text_history_save                      (SitTextHistory            *self);
gboolean        sit_text_history_restore                   (SitTextHistory            *self,
                                                            GVariant                  *state);
void            sit_text_history_set_enabled               (SitTextHistory            *self,
                                                            gboolean                   enabled);

G_END_DECLS

