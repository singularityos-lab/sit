/* sitatcontextprivate.h: Private header for SitATContext
 *
 * Copyright 2020  GNOME Foundation
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include "sitatcontext.h"

#include "sitaccessibleprivate.h"
#include "sitaccessibleattributesetprivate.h"
#include "sitaccessibletext.h"

G_BEGIN_DECLS

typedef enum {
  SIT_ACCESSIBLE_PROPERTY_CHANGE_AUTOCOMPLETE     = 1 << SIT_ACCESSIBLE_PROPERTY_AUTOCOMPLETE,
  SIT_ACCESSIBLE_PROPERTY_CHANGE_DESCRIPTION      = 1 << SIT_ACCESSIBLE_PROPERTY_DESCRIPTION,
  SIT_ACCESSIBLE_PROPERTY_CHANGE_HAS_POPUP        = 1 << SIT_ACCESSIBLE_PROPERTY_HAS_POPUP,
  SIT_ACCESSIBLE_PROPERTY_CHANGE_KEY_SHORTCUTS    = 1 << SIT_ACCESSIBLE_PROPERTY_KEY_SHORTCUTS,
  SIT_ACCESSIBLE_PROPERTY_CHANGE_LABEL            = 1 << SIT_ACCESSIBLE_PROPERTY_LABEL,
  SIT_ACCESSIBLE_PROPERTY_CHANGE_LEVEL            = 1 << SIT_ACCESSIBLE_PROPERTY_LEVEL,
  SIT_ACCESSIBLE_PROPERTY_CHANGE_MODAL            = 1 << SIT_ACCESSIBLE_PROPERTY_MODAL,
  SIT_ACCESSIBLE_PROPERTY_CHANGE_MULTI_LINE       = 1 << SIT_ACCESSIBLE_PROPERTY_MULTI_LINE,
  SIT_ACCESSIBLE_PROPERTY_CHANGE_MULTI_SELECTABLE = 1 << SIT_ACCESSIBLE_PROPERTY_MULTI_SELECTABLE,
  SIT_ACCESSIBLE_PROPERTY_CHANGE_ORIENTATION      = 1 << SIT_ACCESSIBLE_PROPERTY_ORIENTATION,
  SIT_ACCESSIBLE_PROPERTY_CHANGE_PLACEHOLDER      = 1 << SIT_ACCESSIBLE_PROPERTY_PLACEHOLDER,
  SIT_ACCESSIBLE_PROPERTY_CHANGE_READ_ONLY        = 1 << SIT_ACCESSIBLE_PROPERTY_READ_ONLY,
  SIT_ACCESSIBLE_PROPERTY_CHANGE_REQUIRED         = 1 << SIT_ACCESSIBLE_PROPERTY_REQUIRED,
  SIT_ACCESSIBLE_PROPERTY_CHANGE_ROLE_DESCRIPTION = 1 << SIT_ACCESSIBLE_PROPERTY_ROLE_DESCRIPTION,
  SIT_ACCESSIBLE_PROPERTY_CHANGE_SORT             = 1 << SIT_ACCESSIBLE_PROPERTY_SORT,
  SIT_ACCESSIBLE_PROPERTY_CHANGE_VALUE_MAX        = 1 << SIT_ACCESSIBLE_PROPERTY_VALUE_MAX,
  SIT_ACCESSIBLE_PROPERTY_CHANGE_VALUE_MIN        = 1 << SIT_ACCESSIBLE_PROPERTY_VALUE_MIN,
  SIT_ACCESSIBLE_PROPERTY_CHANGE_VALUE_NOW        = 1 << SIT_ACCESSIBLE_PROPERTY_VALUE_NOW,
  SIT_ACCESSIBLE_PROPERTY_CHANGE_VALUE_TEXT       = 1 << SIT_ACCESSIBLE_PROPERTY_VALUE_TEXT,
  SIT_ACCESSIBLE_PROPERTY_CHANGE_HELP_TEXT        = 1 << SIT_ACCESSIBLE_PROPERTY_HELP_TEXT,
} SitAccessiblePropertyChange;

typedef enum {
  SIT_ACCESSIBLE_RELATION_CHANGE_ACTIVE_DESCENDANT = 1 << SIT_ACCESSIBLE_RELATION_ACTIVE_DESCENDANT,
  SIT_ACCESSIBLE_RELATION_CHANGE_COL_COUNT         = 1 << SIT_ACCESSIBLE_RELATION_COL_COUNT,
  SIT_ACCESSIBLE_RELATION_CHANGE_COL_INDEX         = 1 << SIT_ACCESSIBLE_RELATION_COL_INDEX,
  SIT_ACCESSIBLE_RELATION_CHANGE_COL_INDEX_TEXT    = 1 << SIT_ACCESSIBLE_RELATION_COL_INDEX_TEXT,
  SIT_ACCESSIBLE_RELATION_CHANGE_COL_SPAN          = 1 << SIT_ACCESSIBLE_RELATION_COL_SPAN,
  SIT_ACCESSIBLE_RELATION_CHANGE_CONTROLS          = 1 << SIT_ACCESSIBLE_RELATION_CONTROLS,
  SIT_ACCESSIBLE_RELATION_CHANGE_DESCRIBED_BY      = 1 << SIT_ACCESSIBLE_RELATION_DESCRIBED_BY,
  SIT_ACCESSIBLE_RELATION_CHANGE_DETAILS           = 1 << SIT_ACCESSIBLE_RELATION_DETAILS,
  SIT_ACCESSIBLE_RELATION_CHANGE_ERROR_MESSAGE     = 1 << SIT_ACCESSIBLE_RELATION_ERROR_MESSAGE,
  SIT_ACCESSIBLE_RELATION_CHANGE_FLOW_TO           = 1 << SIT_ACCESSIBLE_RELATION_FLOW_TO,
  SIT_ACCESSIBLE_RELATION_CHANGE_LABELLED_BY       = 1 << SIT_ACCESSIBLE_RELATION_LABELLED_BY,
  SIT_ACCESSIBLE_RELATION_CHANGE_OWNS              = 1 << SIT_ACCESSIBLE_RELATION_OWNS,
  SIT_ACCESSIBLE_RELATION_CHANGE_POS_IN_SET        = 1 << SIT_ACCESSIBLE_RELATION_POS_IN_SET,
  SIT_ACCESSIBLE_RELATION_CHANGE_ROW_COUNT         = 1 << SIT_ACCESSIBLE_RELATION_ROW_COUNT,
  SIT_ACCESSIBLE_RELATION_CHANGE_ROW_INDEX         = 1 << SIT_ACCESSIBLE_RELATION_ROW_INDEX,
  SIT_ACCESSIBLE_RELATION_CHANGE_ROW_INDEX_TEXT    = 1 << SIT_ACCESSIBLE_RELATION_ROW_INDEX_TEXT,
  SIT_ACCESSIBLE_RELATION_CHANGE_ROW_SPAN          = 1 << SIT_ACCESSIBLE_RELATION_ROW_SPAN,
  SIT_ACCESSIBLE_RELATION_CHANGE_SET_SIZE          = 1 << SIT_ACCESSIBLE_RELATION_SET_SIZE,
  SIT_ACCESSIBLE_RELATION_CHANGE_LABEL_FOR         = 1 << SIT_ACCESSIBLE_RELATION_LABEL_FOR,
  SIT_ACCESSIBLE_RELATION_CHANGE_DESCRIPTION_FOR   = 1 << SIT_ACCESSIBLE_RELATION_DESCRIPTION_FOR,
  SIT_ACCESSIBLE_RELATION_CHANGE_CONTROLLED_BY     = 1 << SIT_ACCESSIBLE_RELATION_CONTROLLED_BY,
  SIT_ACCESSIBLE_RELATION_CHANGE_DETAILS_FOR       = 1 << SIT_ACCESSIBLE_RELATION_DETAILS_FOR,
  SIT_ACCESSIBLE_RELATION_CHANGE_ERROR_MESSAGE_FOR = 1 << SIT_ACCESSIBLE_RELATION_ERROR_MESSAGE_FOR,
  SIT_ACCESSIBLE_RELATION_CHANGE_FLOW_FROM = 1 << SIT_ACCESSIBLE_RELATION_FLOW_FROM,
} SitAccessibleRelationChange;

typedef enum {
  SIT_ACCESSIBLE_STATE_CHANGE_BUSY     = 1 << SIT_ACCESSIBLE_STATE_BUSY,
  SIT_ACCESSIBLE_STATE_CHANGE_CHECKED  = 1 << SIT_ACCESSIBLE_STATE_CHECKED,
  SIT_ACCESSIBLE_STATE_CHANGE_DISABLED = 1 << SIT_ACCESSIBLE_STATE_DISABLED,
  SIT_ACCESSIBLE_STATE_CHANGE_EXPANDED = 1 << SIT_ACCESSIBLE_STATE_EXPANDED,
  SIT_ACCESSIBLE_STATE_CHANGE_HIDDEN   = 1 << SIT_ACCESSIBLE_STATE_HIDDEN,
  SIT_ACCESSIBLE_STATE_CHANGE_INVALID  = 1 << SIT_ACCESSIBLE_STATE_INVALID,
  SIT_ACCESSIBLE_STATE_CHANGE_PRESSED  = 1 << SIT_ACCESSIBLE_STATE_PRESSED,
  SIT_ACCESSIBLE_STATE_CHANGE_SELECTED = 1 << SIT_ACCESSIBLE_STATE_SELECTED,
  SIT_ACCESSIBLE_STATE_CHANGE_VISITED = 1 << SIT_ACCESSIBLE_STATE_VISITED
} SitAccessibleStateChange;

struct _SitATContext
{
  GObject parent_instance;

  SitAccessibleRole accessible_role;
  SitAccessible *accessible;
  SitAccessible *accessible_parent;
  SitAccessible *next_accessible_sibling;
  SitDisplay *display;

  SitAccessibleAttributeSet *states;
  SitAccessibleAttributeSet *properties;
  SitAccessibleAttributeSet *relations;

  SitAccessibleStateChange updated_states;
  SitAccessiblePropertyChange updated_properties;
  SitAccessibleRelationChange updated_relations;
  SitAccessiblePlatformChange updated_platform;

  guint realized : 1;
};

struct _SitATContextClass
{
  GObjectClass parent_class;

  void (* state_change) (SitATContext                *self,
                         SitAccessibleStateChange     changed_states,
                         SitAccessiblePropertyChange  changed_properties,
                         SitAccessibleRelationChange  changed_relations,
                         SitAccessibleAttributeSet   *states,
                         SitAccessibleAttributeSet   *properties,
                         SitAccessibleAttributeSet   *relations);

  void (* platform_change) (SitATContext                *self,
                            SitAccessiblePlatformChange  changed_platform);

  void (* bounds_change) (SitATContext                *self);

  void (* child_change) (SitATContext             *self,
                         SitAccessibleChildChange  changed_child,
                         SitAccessible            *child);

  void (* realize)       (SitATContext *self);
  void (* unrealize)     (SitATContext *self);

  void (* announce)      (SitATContext *self,
                          const char   *message,
                          SitAccessibleAnnouncementPriority priority);

  /* Text interface */
  void (* update_caret_position) (SitATContext *self);
  void (* update_selection_bound) (SitATContext *self);
  void (* update_text_contents) (SitATContext *self,
                                 SitAccessibleTextContentChange change,
                                 unsigned int start,
                                 unsigned int end);
};

SitATContext *          sit_at_context_clone                    (SitATContext          *self,
                                                                 SitAccessibleRole      role,
                                                                 SitAccessible         *accessible,
                                                                 SitDisplay            *display);

void                    sit_at_context_set_display              (SitATContext          *self,
                                                                 SitDisplay            *display);
SitDisplay *            sit_at_context_get_display              (SitATContext          *self);
void                    sit_at_context_set_accessible_role      (SitATContext          *self,
                                                                 SitAccessibleRole      role);

void                    sit_at_context_realize                  (SitATContext          *self);
void                    sit_at_context_unrealize                (SitATContext          *self);
gboolean                sit_at_context_is_realized              (SitATContext          *self);

void                    sit_at_context_update                   (SitATContext          *self);

void                    sit_at_context_set_accessible_state     (SitATContext          *self,
                                                                 SitAccessibleState     state,
                                                                 SitAccessibleValue    *value);
gboolean                sit_at_context_has_accessible_state     (SitATContext          *self,
                                                                 SitAccessibleState     state);
SitAccessibleValue *    sit_at_context_get_accessible_state     (SitATContext          *self,
                                                                 SitAccessibleState     state);
void                    sit_at_context_set_accessible_property  (SitATContext          *self,
                                                                 SitAccessibleProperty  property,
                                                                 SitAccessibleValue    *value);
gboolean                sit_at_context_has_accessible_property  (SitATContext          *self,
                                                                 SitAccessibleProperty  property);
SitAccessibleValue *    sit_at_context_get_accessible_property  (SitATContext          *self,
                                                                 SitAccessibleProperty  property);
void                    sit_at_context_set_accessible_relation  (SitATContext          *self,
                                                                 SitAccessibleRelation  property,
                                                                 SitAccessibleValue    *value);
gboolean                sit_at_context_has_accessible_relation  (SitATContext          *self,
                                                                 SitAccessibleRelation  relation);
SitAccessibleValue *    sit_at_context_get_accessible_relation  (SitATContext          *self,
                                                                 SitAccessibleRelation  relation);

char *                  sit_at_context_get_name                 (SitATContext          *self);
char *                  sit_at_context_get_description          (SitATContext          *self);

void                    sit_at_context_platform_changed         (SitATContext                *self,
                                                                 SitAccessiblePlatformChange  change);
void                    sit_at_context_bounds_changed           (SitATContext                *self);
void                    sit_at_context_child_changed            (SitATContext                *self,
                                                                 SitAccessibleChildChange     change,
                                                                 SitAccessible               *child);

const char *    sit_accessible_property_get_attribute_name      (SitAccessibleProperty property);
const char *    sit_accessible_relation_get_attribute_name      (SitAccessibleRelation relation);
const char *    sit_accessible_state_get_attribute_name         (SitAccessibleState    state);

SitAccessible *
sit_at_context_get_accessible_parent (SitATContext *self);
void
sit_at_context_set_accessible_parent (SitATContext *self,
                                      SitAccessible *parent);
SitAccessible *
sit_at_context_get_next_accessible_sibling (SitATContext *self);
void
sit_at_context_set_next_accessible_sibling (SitATContext *self,
                                            SitAccessible *sibling);

void sit_at_context_announce (SitATContext                     *self,
                              const char                       *message,
                              SitAccessibleAnnouncementPriority priority);
void
sit_at_context_update_caret_position (SitATContext *self);
void
sit_at_context_update_selection_bound (SitATContext *self);
void
sit_at_context_update_text_contents (SitATContext *self,
                                     SitAccessibleTextContentChange change,
                                     unsigned int start,
                                     unsigned int end);

gboolean
sit_at_context_is_nested_button (SitATContext *self);

G_END_DECLS
