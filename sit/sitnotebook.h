/* -*- Mode: C; c-file-style: "gnu"; tab-width: 8 -*- */
/* GTK - The GIMP Toolkit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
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

/*
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * SIT at ftp://ftp.gtk.org/pub/gtk/.
 */

#pragma once


#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>


G_BEGIN_DECLS

#define SIT_TYPE_NOTEBOOK                  (sit_notebook_get_type ())
#define SIT_NOTEBOOK(obj)                  (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_NOTEBOOK, SitNotebook))
#define SIT_IS_NOTEBOOK(obj)               (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_NOTEBOOK))

#define SIT_TYPE_NOTEBOOK_PAGE (sit_notebook_page_get_type ())
#define SIT_NOTEBOOK_PAGE(obj) (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_NOTEBOOK_PAGE, SitNotebookPage))
#define SIT_IS_NOTEBOOK_PAGE(obj) (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_NOTEBOOK_PAGE))

typedef struct _SitNotebookPage SitNotebookPage;

/**
 * SitNotebookTab:
 * @SIT_NOTEBOOK_TAB_FIRST: the first tab in the notebook
 * @SIT_NOTEBOOK_TAB_LAST: the last tab in the notebook
 *
 * The parameter used in the action signals of `SitNotebook`.
 */
typedef enum
{
  SIT_NOTEBOOK_TAB_FIRST,
  SIT_NOTEBOOK_TAB_LAST
} SitNotebookTab;

typedef struct _SitNotebook SitNotebook;

/***********************************************************
 *           Creation, insertion, deletion                 *
 ***********************************************************/

SIT_AVAILABLE_IN_ALL
GType   sit_notebook_get_type       (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitWidget * sit_notebook_new        (void);
SIT_AVAILABLE_IN_ALL
int sit_notebook_append_page        (SitNotebook *notebook,
				     SitWidget   *child,
				     SitWidget   *tab_label);
SIT_AVAILABLE_IN_ALL
int sit_notebook_append_page_menu   (SitNotebook *notebook,
				     SitWidget   *child,
				     SitWidget   *tab_label,
				     SitWidget   *menu_label);
SIT_AVAILABLE_IN_ALL
int sit_notebook_prepend_page       (SitNotebook *notebook,
				     SitWidget   *child,
				     SitWidget   *tab_label);
SIT_AVAILABLE_IN_ALL
int sit_notebook_prepend_page_menu  (SitNotebook *notebook,
				     SitWidget   *child,
				     SitWidget   *tab_label,
				     SitWidget   *menu_label);
SIT_AVAILABLE_IN_ALL
int sit_notebook_insert_page        (SitNotebook *notebook,
				     SitWidget   *child,
				     SitWidget   *tab_label,
				     int          position);
SIT_AVAILABLE_IN_ALL
int sit_notebook_insert_page_menu   (SitNotebook *notebook,
				     SitWidget   *child,
				     SitWidget   *tab_label,
				     SitWidget   *menu_label,
				     int          position);
SIT_AVAILABLE_IN_ALL
void sit_notebook_remove_page       (SitNotebook *notebook,
				     int          page_num);

/***********************************************************
 *           Tabs drag and drop                            *
 ***********************************************************/

SIT_AVAILABLE_IN_ALL
void         sit_notebook_set_group_name (SitNotebook *notebook,
                                          const char  *group_name);
SIT_AVAILABLE_IN_ALL
const char *sit_notebook_get_group_name  (SitNotebook *notebook);



/***********************************************************
 *            query, set current NotebookPage              *
 ***********************************************************/

SIT_AVAILABLE_IN_ALL
int        sit_notebook_get_current_page (SitNotebook *notebook);
SIT_AVAILABLE_IN_ALL
SitWidget* sit_notebook_get_nth_page     (SitNotebook *notebook,
					  int          page_num);
SIT_AVAILABLE_IN_ALL
int        sit_notebook_get_n_pages      (SitNotebook *notebook);
SIT_AVAILABLE_IN_ALL
int        sit_notebook_page_num         (SitNotebook *notebook,
					  SitWidget   *child);
SIT_AVAILABLE_IN_ALL
void       sit_notebook_set_current_page (SitNotebook *notebook,
					  int          page_num);
SIT_AVAILABLE_IN_ALL
void       sit_notebook_next_page        (SitNotebook *notebook);
SIT_AVAILABLE_IN_ALL
void       sit_notebook_prev_page        (SitNotebook *notebook);

/***********************************************************
 *            set Notebook, NotebookTab style              *
 ***********************************************************/

SIT_AVAILABLE_IN_ALL
void     sit_notebook_set_show_border      (SitNotebook     *notebook,
					    gboolean         show_border);
SIT_AVAILABLE_IN_ALL
gboolean sit_notebook_get_show_border      (SitNotebook     *notebook);
SIT_AVAILABLE_IN_ALL
void     sit_notebook_set_show_tabs        (SitNotebook     *notebook,
					    gboolean         show_tabs);
SIT_AVAILABLE_IN_ALL
gboolean sit_notebook_get_show_tabs        (SitNotebook     *notebook);
SIT_AVAILABLE_IN_ALL
void     sit_notebook_set_tab_pos          (SitNotebook     *notebook,
				            SitPositionType  pos);
SIT_AVAILABLE_IN_ALL
SitPositionType sit_notebook_get_tab_pos   (SitNotebook     *notebook);
SIT_AVAILABLE_IN_ALL
void     sit_notebook_set_scrollable       (SitNotebook     *notebook,
					    gboolean         scrollable);
SIT_AVAILABLE_IN_ALL
gboolean sit_notebook_get_scrollable       (SitNotebook     *notebook);

/***********************************************************
 *               enable/disable PopupMenu                  *
 ***********************************************************/

SIT_AVAILABLE_IN_ALL
void sit_notebook_popup_enable  (SitNotebook *notebook);
SIT_AVAILABLE_IN_ALL
void sit_notebook_popup_disable (SitNotebook *notebook);

/***********************************************************
 *             query/set NotebookPage Properties           *
 ***********************************************************/

SIT_AVAILABLE_IN_ALL
SitWidget * sit_notebook_get_tab_label    (SitNotebook *notebook,
					   SitWidget   *child);
SIT_AVAILABLE_IN_ALL
void sit_notebook_set_tab_label           (SitNotebook *notebook,
					   SitWidget   *child,
					   SitWidget   *tab_label);
SIT_AVAILABLE_IN_ALL
void          sit_notebook_set_tab_label_text (SitNotebook *notebook,
                                               SitWidget   *child,
                                               const char  *tab_text);
SIT_AVAILABLE_IN_ALL
const char * sit_notebook_get_tab_label_text  (SitNotebook *notebook,
                                               SitWidget   *child);
SIT_AVAILABLE_IN_ALL
SitWidget * sit_notebook_get_menu_label   (SitNotebook *notebook,
					   SitWidget   *child);
SIT_AVAILABLE_IN_ALL
void sit_notebook_set_menu_label          (SitNotebook *notebook,
					   SitWidget   *child,
					   SitWidget   *menu_label);
SIT_AVAILABLE_IN_ALL
void          sit_notebook_set_menu_label_text (SitNotebook *notebook,
                                                SitWidget   *child,
                                                const char  *menu_text);
SIT_AVAILABLE_IN_ALL
const char * sit_notebook_get_menu_label_text  (SitNotebook *notebook,
						SitWidget   *child);
SIT_AVAILABLE_IN_ALL
void sit_notebook_reorder_child           (SitNotebook *notebook,
					   SitWidget   *child,
					   int          position);
SIT_AVAILABLE_IN_ALL
gboolean sit_notebook_get_tab_reorderable (SitNotebook *notebook,
					   SitWidget   *child);
SIT_AVAILABLE_IN_ALL
void sit_notebook_set_tab_reorderable     (SitNotebook *notebook,
					   SitWidget   *child,
					   gboolean     reorderable);
SIT_AVAILABLE_IN_ALL
gboolean sit_notebook_get_tab_detachable  (SitNotebook *notebook,
					   SitWidget   *child);
SIT_AVAILABLE_IN_ALL
void sit_notebook_set_tab_detachable      (SitNotebook *notebook,
					   SitWidget   *child,
					   gboolean     detachable);
SIT_AVAILABLE_IN_ALL
void sit_notebook_detach_tab              (SitNotebook *notebook,
                                           SitWidget   *child);

SIT_AVAILABLE_IN_ALL
SitWidget* sit_notebook_get_action_widget (SitNotebook *notebook,
                                           SitPackType  pack_type);
SIT_AVAILABLE_IN_ALL
void       sit_notebook_set_action_widget (SitNotebook *notebook,
                                           SitWidget   *widget,
                                           SitPackType  pack_type);

SIT_AVAILABLE_IN_ALL
GType   sit_notebook_page_get_type  (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitNotebookPage *sit_notebook_get_page (SitNotebook *notebook,
                                        SitWidget   *child);
SIT_AVAILABLE_IN_ALL
SitWidget *sit_notebook_page_get_child (SitNotebookPage *page);
SIT_AVAILABLE_IN_ALL
GListModel *sit_notebook_get_pages (SitNotebook *notebook);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitNotebook, g_object_unref)

G_END_DECLS

