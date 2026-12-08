/*
 * Copyright (C) 2010 Openismus GmbH
 * Copyright (C) 2013 Red Hat, Inc.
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
 * License along with this library; if not, see <http://www.gnu.org/licenses/>.

 *
 * Authors:
 *      Tristan Van Berkom <tristanvb@openismus.com>
 *      Matthias Clasen <mclasen@redhat.com>
 *      William Jon McCann <jmccann@redhat.com>
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>

G_BEGIN_DECLS


#define SIT_TYPE_FLOW_BOX                  (sit_flow_box_get_type ())
#define SIT_FLOW_BOX(obj)                  (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_FLOW_BOX, SitFlowBox))
#define SIT_IS_FLOW_BOX(obj)               (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_FLOW_BOX))

typedef struct _SitFlowBox            SitFlowBox;
typedef struct _SitFlowBoxChild       SitFlowBoxChild;
typedef struct _SitFlowBoxChildClass  SitFlowBoxChildClass;

#define SIT_TYPE_FLOW_BOX_CHILD            (sit_flow_box_child_get_type ())
#define SIT_FLOW_BOX_CHILD(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_FLOW_BOX_CHILD, SitFlowBoxChild))
#define SIT_FLOW_BOX_CHILD_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_FLOW_BOX_CHILD, SitFlowBoxChildClass))
#define SIT_IS_FLOW_BOX_CHILD(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_FLOW_BOX_CHILD))
#define SIT_IS_FLOW_BOX_CHILD_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_FLOW_BOX_CHILD))
#define SIT_FLOW_BOX_CHILD_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), EG_TYPE_FLOW_BOX_CHILD, SitFlowBoxChildClass))

struct _SitFlowBoxChild
{
  /*< private >*/
  SitWidget parent_instance;
};

struct _SitFlowBoxChildClass
{
  /*< private >*/
  SitWidgetClass parent_class;

  /*< public >*/
  void (* activate) (SitFlowBoxChild *child);

  /*< private >*/
  gpointer padding[8];
};

/**
 * SitFlowBoxCreateWidgetFunc:
 * @item: (type GObject): the item from the model for which to create a widget for
 * @user_data: (closure): user data from sit_flow_box_bind_model()
 *
 * Called for flow boxes that are bound to a `GListModel`.
 *
 * This function is called for each item that gets added to the model.
 *
 * Returns: (transfer full): a `SitWidget` that represents @item
 */
typedef SitWidget * (*SitFlowBoxCreateWidgetFunc) (gpointer item,
                                                   gpointer  user_data);

GDK_AVAILABLE_IN_ALL
GType                 sit_flow_box_child_get_type            (void) G_GNUC_CONST;
GDK_AVAILABLE_IN_ALL
SitWidget*            sit_flow_box_child_new                 (void);

GDK_AVAILABLE_IN_ALL
void                  sit_flow_box_child_set_child          (SitFlowBoxChild *self,
                                                             SitWidget       *child);
GDK_AVAILABLE_IN_ALL
SitWidget *           sit_flow_box_child_get_child          (SitFlowBoxChild *self);

GDK_AVAILABLE_IN_ALL
int                   sit_flow_box_child_get_index           (SitFlowBoxChild *child);
GDK_AVAILABLE_IN_ALL
gboolean              sit_flow_box_child_is_selected         (SitFlowBoxChild *child);
GDK_AVAILABLE_IN_ALL
void                  sit_flow_box_child_changed             (SitFlowBoxChild *child);


GDK_AVAILABLE_IN_ALL
GType                 sit_flow_box_get_type                  (void) G_GNUC_CONST;

GDK_AVAILABLE_IN_ALL
SitWidget            *sit_flow_box_new                       (void);

GDK_AVAILABLE_IN_ALL
void                  sit_flow_box_bind_model                (SitFlowBox                 *box,
                                                              GListModel                 *model,
                                                              SitFlowBoxCreateWidgetFunc  create_widget_func,
                                                              gpointer                    user_data,
                                                              GDestroyNotify              user_data_free_func);

GDK_AVAILABLE_IN_ALL
void                  sit_flow_box_set_homogeneous           (SitFlowBox           *box,
                                                              gboolean              homogeneous);
GDK_AVAILABLE_IN_ALL
gboolean              sit_flow_box_get_homogeneous           (SitFlowBox           *box);
GDK_AVAILABLE_IN_ALL
void                  sit_flow_box_set_row_spacing           (SitFlowBox           *box,
                                                              guint                 spacing);
GDK_AVAILABLE_IN_ALL
guint                 sit_flow_box_get_row_spacing           (SitFlowBox           *box);

GDK_AVAILABLE_IN_ALL
void                  sit_flow_box_set_column_spacing        (SitFlowBox           *box,
                                                              guint                 spacing);
GDK_AVAILABLE_IN_ALL
guint                 sit_flow_box_get_column_spacing        (SitFlowBox           *box);

GDK_AVAILABLE_IN_ALL
void                  sit_flow_box_set_min_children_per_line (SitFlowBox           *box,
                                                              guint                 n_children);
GDK_AVAILABLE_IN_ALL
guint                 sit_flow_box_get_min_children_per_line (SitFlowBox           *box);

GDK_AVAILABLE_IN_ALL
void                  sit_flow_box_set_max_children_per_line (SitFlowBox           *box,
                                                              guint                 n_children);
GDK_AVAILABLE_IN_ALL
guint                 sit_flow_box_get_max_children_per_line (SitFlowBox           *box);
GDK_AVAILABLE_IN_ALL
void                  sit_flow_box_set_activate_on_single_click (SitFlowBox        *box,
                                                                 gboolean           single);
GDK_AVAILABLE_IN_ALL
gboolean              sit_flow_box_get_activate_on_single_click (SitFlowBox        *box);

GDK_AVAILABLE_IN_4_6
void                  sit_flow_box_prepend                      (SitFlowBox        *self,
                                                                 SitWidget         *child);
GDK_AVAILABLE_IN_4_6
void                  sit_flow_box_append                       (SitFlowBox        *self,
                                                                 SitWidget         *child);
GDK_AVAILABLE_IN_ALL
void                  sit_flow_box_insert                       (SitFlowBox        *box,
                                                                 SitWidget         *widget,
                                                                 int                position);
GDK_AVAILABLE_IN_ALL
void                  sit_flow_box_remove                       (SitFlowBox        *box,
                                                                 SitWidget         *widget);
GDK_AVAILABLE_IN_4_12
void                  sit_flow_box_remove_all                   (SitFlowBox        *box);

GDK_AVAILABLE_IN_ALL
SitFlowBoxChild      *sit_flow_box_get_child_at_index           (SitFlowBox        *box,
                                                                 int                idx);

GDK_AVAILABLE_IN_ALL
SitFlowBoxChild      *sit_flow_box_get_child_at_pos             (SitFlowBox        *box,
                                                                 int                x,
                                                                 int                y);

typedef void (* SitFlowBoxForeachFunc) (SitFlowBox      *box,
                                        SitFlowBoxChild *child,
                                        gpointer         user_data);

GDK_AVAILABLE_IN_ALL
void                  sit_flow_box_selected_foreach             (SitFlowBox        *box,
                                                                 SitFlowBoxForeachFunc func,
                                                                 gpointer           data);
GDK_AVAILABLE_IN_ALL
GList                *sit_flow_box_get_selected_children        (SitFlowBox        *box);
GDK_AVAILABLE_IN_ALL
void                  sit_flow_box_select_child                 (SitFlowBox        *box,
                                                                 SitFlowBoxChild   *child);
GDK_AVAILABLE_IN_ALL
void                  sit_flow_box_unselect_child               (SitFlowBox        *box,
                                                                 SitFlowBoxChild   *child);
GDK_AVAILABLE_IN_ALL
void                  sit_flow_box_select_all                   (SitFlowBox        *box);
GDK_AVAILABLE_IN_ALL
void                  sit_flow_box_unselect_all                 (SitFlowBox        *box);
GDK_AVAILABLE_IN_ALL
void                  sit_flow_box_set_selection_mode           (SitFlowBox        *box,
                                                                 SitSelectionMode   mode);
GDK_AVAILABLE_IN_ALL
SitSelectionMode      sit_flow_box_get_selection_mode           (SitFlowBox        *box);
GDK_AVAILABLE_IN_ALL
void                  sit_flow_box_set_hadjustment              (SitFlowBox        *box,
                                                                 SitAdjustment     *adjustment);
GDK_AVAILABLE_IN_ALL
void                  sit_flow_box_set_vadjustment              (SitFlowBox        *box,
                                                                 SitAdjustment     *adjustment);

typedef gboolean (*SitFlowBoxFilterFunc) (SitFlowBoxChild *child,
                                          gpointer         user_data);

GDK_AVAILABLE_IN_ALL
void                  sit_flow_box_set_filter_func              (SitFlowBox        *box,
                                                                 SitFlowBoxFilterFunc filter_func,
                                                                 gpointer             user_data,
                                                                 GDestroyNotify       destroy);
GDK_AVAILABLE_IN_ALL
void                  sit_flow_box_invalidate_filter            (SitFlowBox        *box);

typedef int (*SitFlowBoxSortFunc) (SitFlowBoxChild *child1,
                                   SitFlowBoxChild *child2,
                                   gpointer         user_data);

GDK_AVAILABLE_IN_ALL
void                  sit_flow_box_set_sort_func                (SitFlowBox        *box,
                                                                 SitFlowBoxSortFunc  sort_func,
                                                                 gpointer            user_data,
                                                                 GDestroyNotify      destroy);
GDK_AVAILABLE_IN_ALL
void                  sit_flow_box_invalidate_sort              (SitFlowBox         *box);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitFlowBox, g_object_unref)
G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitFlowBoxChild, g_object_unref)

G_END_DECLS


