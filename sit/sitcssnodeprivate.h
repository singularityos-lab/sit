/* GTK - The GIMP Toolkit
 * Copyright (C) 2014 Benjamin Otte <otte@gnome.org>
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

#include "sitcountingbloomfilterprivate.h"
#include "sitcssnodedeclarationprivate.h"
#include "sitcssnodestylecacheprivate.h"
#include "sitcssstylechangeprivate.h"
#include "sit/render/sitbitmaskprivate.h"
#include "sitcsstypesprivate.h"
#include "sitlistlistmodelprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_CSS_NODE           (sit_css_node_get_type ())
#define SIT_CSS_NODE(obj)           (G_TYPE_CHECK_INSTANCE_CAST (obj, SIT_TYPE_CSS_NODE, SitCssNode))
#define SIT_CSS_NODE_CLASS(cls)     (G_TYPE_CHECK_CLASS_CAST (cls, SIT_TYPE_CSS_NODE, SitCssNodeClass))
#define SIT_IS_CSS_NODE(obj)        (G_TYPE_CHECK_INSTANCE_TYPE (obj, SIT_TYPE_CSS_NODE))
#define SIT_IS_CSS_NODE_CLASS(obj)  (G_TYPE_CHECK_CLASS_TYPE (obj, SIT_TYPE_CSS_NODE))
#define SIT_CSS_NODE_GET_CLASS(obj) (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CSS_NODE, SitCssNodeClass))

typedef struct _SitCssNodeClass         SitCssNodeClass;

struct _SitCssNode
{
  GObject object;

  SitCssNode *parent;
  SitCssNode *previous_sibling;
  SitCssNode *next_sibling;
  SitCssNode *first_child;
  SitCssNode *last_child;

  SitListListModel *children_observer;

  SitCssNodeDeclaration *decl;
  SitCssStyle           *style;
  SitCssNodeStyleCache  *cache;                 /* cache for children to look up styles */

  SitCssChange           pending_changes;       /* changes that accumulated since the style was last computed */

  guint                  visible :1;            /* node will be skipped when validating or computing styles */
  guint                  invalid :1;            /* node or a child needs to be validated (even if just for animation) */
  guint                  needs_propagation :1;  /* children have state changes that need to be propagated to their siblings */
  /* Two invariants hold for this variable:
   * style_is_invalid == TRUE  =>  next_sibling->style_is_invalid == TRUE
   * style_is_invalid == FALSE =>  first_child->style_is_invalid == TRUE
   * So if a valid style is computed, one has to previously ensure that the parent's and the previous sibling's style
   * are valid. This allows both validation and invalidation to run in O(nodes-in-tree) */
  guint                  style_is_invalid :1;   /* the style needs to be recomputed */
};

struct _SitCssNodeClass
{
  GObjectClass object_class;

  void                  (* node_added)                  (SitCssNode            *cssnode,
                                                         SitCssNode            *child,
                                                         SitCssNode            *previous);
  void                  (* node_removed)                (SitCssNode            *cssnode,
                                                         SitCssNode            *child,
                                                         SitCssNode            *previous);
  void                  (* style_changed)               (SitCssNode            *cssnode,
                                                         SitCssStyleChange     *style_change);

  /* get style provider to use or NULL to use parent's */
  SitStyleProvider *    (* get_style_provider)          (SitCssNode            *cssnode);
  /* get frame clock or NULL (only relevant for root node) */
  SitFrameClock *       (* get_frame_clock)             (SitCssNode            *cssnode);
  SitCssStyle *         (* update_style)                (SitCssNode            *cssnode,
                                                         const SitCountingBloomFilter *filter,
                                                         SitCssChange           pending_changes,
                                                         gint64                 timestamp,
                                                         SitCssStyle           *old_style);
  void                  (* invalidate)                  (SitCssNode            *node);
  void                  (* queue_validate)              (SitCssNode            *node);
  void                  (* dequeue_validate)            (SitCssNode            *node);
  void                  (* validate)                    (SitCssNode            *node);
};

GType                   sit_css_node_get_type           (void) G_GNUC_CONST;

SitCssNode *            sit_css_node_new                (void);

void                    sit_css_node_set_parent         (SitCssNode            *cssnode,
                                                         SitCssNode            *parent);
void                    sit_css_node_insert_after       (SitCssNode            *parent,
                                                         SitCssNode            *cssnode,
                                                         SitCssNode            *previous_sibling);
void                    sit_css_node_insert_before      (SitCssNode            *parent,
                                                         SitCssNode            *cssnode,
                                                         SitCssNode            *next_sibling);

SitCssNode *            sit_css_node_get_parent         (SitCssNode            *cssnode) G_GNUC_PURE;
SitCssNode *            sit_css_node_get_first_child    (SitCssNode            *cssnode) G_GNUC_PURE;
SitCssNode *            sit_css_node_get_last_child     (SitCssNode            *cssnode) G_GNUC_PURE;
SitCssNode *            sit_css_node_get_previous_sibling(SitCssNode           *cssnode) G_GNUC_PURE;
SitCssNode *            sit_css_node_get_next_sibling   (SitCssNode            *cssnode) G_GNUC_PURE;

void                    sit_css_node_set_visible        (SitCssNode            *cssnode,
                                                         gboolean               visible);
gboolean                sit_css_node_get_visible        (SitCssNode            *cssnode) G_GNUC_PURE;

void                    sit_css_node_set_name           (SitCssNode            *cssnode,
                                                         GQuark                 name);
GQuark                  sit_css_node_get_name           (SitCssNode            *cssnode) G_GNUC_PURE;
void                    sit_css_node_set_id             (SitCssNode            *cssnode,
                                                         GQuark                 id);
GQuark                  sit_css_node_get_id             (SitCssNode            *cssnode) G_GNUC_PURE;
void                    sit_css_node_set_state          (SitCssNode            *cssnode,
                                                         SitStateFlags          state_flags);
SitStateFlags           sit_css_node_get_state          (SitCssNode            *cssnode) G_GNUC_PURE;
void                    sit_css_node_set_classes        (SitCssNode            *cssnode,
                                                         const char           **classes);
char **                 sit_css_node_get_classes        (SitCssNode            *cssnode);
gboolean                sit_css_node_add_class          (SitCssNode            *cssnode,
                                                         GQuark                 style_class);
gboolean                sit_css_node_remove_class       (SitCssNode            *cssnode,
                                                         GQuark                 style_class);
gboolean                sit_css_node_has_class          (SitCssNode            *cssnode,
                                                         GQuark                 style_class) G_GNUC_PURE;
const GQuark *          sit_css_node_list_classes       (SitCssNode            *cssnode,
                                                         guint                 *n_classes);

const SitCssNodeDeclaration *
                        sit_css_node_get_declaration    (SitCssNode            *cssnode) G_GNUC_PURE;
SitCssStyle *           sit_css_node_get_style          (SitCssNode            *cssnode) G_GNUC_PURE;


void                    sit_css_node_invalidate_style_provider
                                                        (SitCssNode            *cssnode);
void                    sit_css_node_invalidate_frame_clock
                                                        (SitCssNode            *cssnode,
                                                         gboolean               just_timestamp);
void                    sit_css_node_invalidate         (SitCssNode            *cssnode,
                                                         SitCssChange           change);
void                    sit_css_node_validate           (SitCssNode            *cssnode);

SitStyleProvider *      sit_css_node_get_style_provider (SitCssNode            *cssnode) G_GNUC_PURE;

typedef enum {
  SIT_CSS_NODE_PRINT_NONE         = 0,
  SIT_CSS_NODE_PRINT_RECURSE      = 1 << 0,
  SIT_CSS_NODE_PRINT_SHOW_STYLE   = 1 << 1,
  SIT_CSS_NODE_PRINT_SHOW_CHANGE  = 1 << 2
} SitCssNodePrintFlags;

void                    sit_css_node_print              (SitCssNode           *cssnode,
                                                         SitCssNodePrintFlags  flags,
                                                         GString              *string,
                                                         guint                 indent);

GListModel *            sit_css_node_observe_children   (SitCssNode                *cssnode);

G_END_DECLS

