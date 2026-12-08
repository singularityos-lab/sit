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
 * SIT at ftp:ftp.sit.org/pub/sit/.
 */

#include "config.h"

#include "sitnotebook.h"

#include "sitbox.h"
#include "sitboxlayout.h"
#include "sitbuildable.h"
#include "sitbutton.h"
#include "sitdroptarget.h"
#include "sitdragicon.h"
#include "sitdropcontrollermotion.h"
#include "siteventcontrollermotion.h"
#include "sitgestureclick.h"
#include "sitgizmoprivate.h"
#include "sitbuiltiniconprivate.h"
#include <glib/gi18n-lib.h>
#include "sitlabel.h"
#include "sitmain.h"
#include "sitmarshalers.h"
#include "sitpopovermenuprivate.h"
#include "sitorientable.h"
#include "sitsizerequest.h"
#include "sitprivate.h"
#include "sitselectionmodel.h"
#include "sitstack.h"
#include "sittypebuiltins.h"
#include "sitwidgetprivate.h"
#include "sitdragsourceprivate.h"
#include "sitwidgetpaintable.h"
#include "sitnative.h"

#include <stdio.h>
#include <string.h>
#include <math.h>

/**
 * SitNotebook:
 *
 * Switches between children using tabs.
 *
 * <picture>
 *   <source srcset="notebook-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitNotebook" src="notebook.png">
 * </picture>
 *
 * There are many configuration options for `SitNotebook`. Among
 * other things, you can choose on which edge the tabs appear
 * (see [method@Sit.Notebook.set_tab_pos]), whether, if there are
 * too many tabs to fit the notebook should be made bigger or scrolling
 * arrows added (see [method@Sit.Notebook.set_scrollable]), and whether
 * there will be a popup menu allowing the users to switch pages.
 * (see [method@Sit.Notebook.popup_enable]).
 *
 * # SitNotebook as SitBuildable
 *
 * The `SitNotebook` implementation of the `SitBuildable` interface
 * supports placing children into tabs by specifying “tab” as the
 * “type” attribute of a `<child>` element. Note that the content
 * of the tab must be created before the tab can be filled.
 * A tab child can be specified without specifying a `<child>`
 * type attribute.
 *
 * To add a child widget in the notebooks action area, specify
 * "action-start" or “action-end” as the “type” attribute of the
 * `<child>` element.
 *
 * An example of a UI definition fragment with `SitNotebook`:
 *
 * ```xml
 * <object class="SitNotebook">
 *   <child>
 *     <object class="SitLabel" id="notebook-content">
 *       <property name="label">Content</property>
 *     </object>
 *   </child>
 *   <child type="tab">
 *     <object class="SitLabel" id="notebook-tab">
 *       <property name="label">Tab</property>
 *     </object>
 *   </child>
 * </object>
 * ```
 *
 * # Shortcuts and Gestures
 *
 * `SitNotebook` supports the following keyboard shortcuts:
 *
 * - <kbd>Shift</kbd>+<kbd>F10</kbd> or <kbd>Menu</kbd> opens the context menu.
 * - <kbd>Home</kbd> moves the focus to the first tab.
 * - <kbd>End</kbd> moves the focus to the last tab.
 *
 * Additionally, the following signals have default keybindings:
 *
 * - [signal@Sit.Notebook::change-current-page]
 * - [signal@Sit.Notebook::focus-tab]
 * - [signal@Sit.Notebook::move-focus-out]
 * - [signal@Sit.Notebook::reorder-tab]
 * - [signal@Sit.Notebook::select-page]
 *
 * Tabs support drag-and-drop between notebooks sharing the same `group-name`,
 * or to new windows by handling the `::create-window` signal.
 *
 * # Actions
 *
 * `SitNotebook` defines a set of built-in actions:
 *
 * - `menu.popup` opens the tabs context menu.
 *
 * # CSS nodes
 *
 * ```
 * notebook
 * ├── header.top
 * │   ├── [<action widget>]
 * │   ├── tabs
 * │   │   ├── [arrow]
 * │   │   ├── tab
 * │   │   │   ╰── <tab label>
 * ┊   ┊   ┊
 * │   │   ├── tab[.reorderable-page]
 * │   │   │   ╰── <tab label>
 * │   │   ╰── [arrow]
 * │   ╰── [<action widget>]
 * │
 * ╰── stack
 *     ├── <child>
 *     ┊
 *     ╰── <child>
 * ```
 *
 * `SitNotebook` has a main CSS node with name `notebook`, a subnode
 * with name `header` and below that a subnode with name `tabs` which
 * contains one subnode per tab with name `tab`.
 *
 * If action widgets are present, their CSS nodes are placed next
 * to the `tabs` node. If the notebook is scrollable, CSS nodes with
 * name `arrow` are placed as first and last child of the `tabs` node.
 *
 * The main node gets the `.frame` style class when the notebook
 * has a border (see [method@Sit.Notebook.set_show_border]).
 *
 * The header node gets one of the style class `.top`, `.bottom`,
 * `.left` or `.right`, depending on where the tabs are placed. For
 * reorderable pages, the tab node gets the `.reorderable-page` class.
 *
 * A `tab` node gets the `.dnd` style class while it is moved with drag-and-drop.
 *
 * The nodes are always arranged from left-to-right, regardless of text direction.
 *
 * # Accessibility
 *
 * `SitNotebook` uses the following roles:
 *
 *  - [enum@Sit.AccessibleRole.group] for the notebook widget
 *  - [enum@Sit.AccessibleRole.tab_list] for the list of tabs
 *  - [enum@Sit.AccessibleRole.tab] role for each tab
 *  - [enum@Sit.AccessibleRole.tab_panel] for each page
 */

/**
 * SitNotebookPage:
 *
 * An auxiliary object used by `SitNotebook`.
 */

#define SCROLL_DELAY_FACTOR   5
#define SCROLL_THRESHOLD      12
#define DND_THRESHOLD_MULTIPLIER 4

#define TIMEOUT_INITIAL  500
#define TIMEOUT_REPEAT    50
#define TIMEOUT_EXPAND   500

typedef struct _SitNotebookPage SitNotebookPage;

typedef enum
{
  DRAG_OPERATION_NONE,
  DRAG_OPERATION_REORDER,
  DRAG_OPERATION_DETACH
} SitNotebookDragOperation;

enum {
  ACTION_WIDGET_START,
  ACTION_WIDGET_END,
  N_ACTION_WIDGETS
};

#define SIT_NOTEBOOK_CLASS(klass)          (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_NOTEBOOK, SitNotebookClass))
#define SIT_NOTEBOOK_GET_CLASS(obj)        (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_NOTEBOOK, SitNotebookClass))

typedef struct _SitNotebookClass         SitNotebookClass;

struct _SitNotebookClass
{
  SitWidgetClass parent_class;

  void (* switch_page)       (SitNotebook     *notebook,
                              SitWidget       *page,
                              guint            page_num);

  /* Action signals for keybindings */
  gboolean (* select_page)     (SitNotebook       *notebook,
                                gboolean           move_focus);
  gboolean (* focus_tab)       (SitNotebook       *notebook,
                                SitNotebookTab     type);
  gboolean (* change_current_page) (SitNotebook   *notebook,
                                int                offset);
  void (* move_focus_out)      (SitNotebook       *notebook,
                                SitDirectionType   direction);
  gboolean (* reorder_tab)     (SitNotebook       *notebook,
                                SitDirectionType   direction,
                                gboolean           move_to_last);
  /* More vfuncs */
  int (* insert_page)          (SitNotebook       *notebook,
                                SitWidget         *child,
                                SitWidget         *tab_label,
                                SitWidget         *menu_label,
                                int                position);

  SitNotebook * (* create_window) (SitNotebook    *notebook,
                                   SitWidget      *page);

  void (* page_reordered)      (SitNotebook     *notebook,
                                SitWidget       *child,
                                guint            page_num);

  void (* page_removed)        (SitNotebook     *notebook,
                                SitWidget       *child,
                                guint            page_num);

  void (* page_added)          (SitNotebook     *notebook,
                                SitWidget       *child,
                                guint            page_num);
};

struct _SitNotebook
{
  SitWidget container;

  SitNotebookDragOperation   operation;
  SitNotebookPage           *cur_page;
  SitNotebookPage           *detached_tab;
  SitWidget                 *action_widget[N_ACTION_WIDGETS];
  SitWidget                 *menu;
  SitWidget                 *menu_box;

  SitWidget                 *stack_widget;
  SitWidget                 *header_widget;
  SitWidget                 *tabs_widget;
  SitWidget                 *arrow_widget[4];

  GListModel    *pages;

  GList         *children;
  GList         *first_tab;             /* The first tab visible (for scrolling notebooks) */
  GList         *focus_tab;

  double         drag_begin_x;
  double         drag_begin_y;
  int            drag_offset_x;
  int            drag_offset_y;
  int            drag_surface_x;
  int            drag_surface_y;
  double         mouse_x;
  double         mouse_y;
  int            pressed_button;

  GQuark         group;

  guint          dnd_timer;
  guint                      switch_page_timer;
  SitNotebookPage           *switch_page;

  guint32        timer;

  guint          child_has_focus    : 1;
  guint          click_child        : 3;
  guint          remove_in_detach   : 1;
  guint          focus_out          : 1; /* Flag used by ::move-focus-out implementation */
  guint          has_scrolled       : 1;
  guint          need_timer         : 1;
  guint          show_border        : 1;
  guint          show_tabs          : 1;
  guint          scrollable         : 1;
  guint          tab_pos            : 2;
  guint          rootwindow_drop    : 1;
};

enum {
  SWITCH_PAGE,
  FOCUS_TAB,
  SELECT_PAGE,
  CHANGE_CURRENT_PAGE,
  MOVE_FOCUS_OUT,
  REORDER_TAB,
  PAGE_REORDERED,
  PAGE_REMOVED,
  PAGE_ADDED,
  CREATE_WINDOW,
  LAST_SIGNAL
};

enum {
  STEP_PREV,
  STEP_NEXT
};

typedef enum
{
  ARROW_LEFT_BEFORE,
  ARROW_RIGHT_BEFORE,
  ARROW_LEFT_AFTER,
  ARROW_RIGHT_AFTER,
  ARROW_NONE
} SitNotebookArrow;

typedef enum
{
  POINTER_BEFORE,
  POINTER_AFTER,
  POINTER_BETWEEN
} SitNotebookPointerPosition;

#define ARROW_IS_LEFT(arrow)  ((arrow) == ARROW_LEFT_BEFORE || (arrow) == ARROW_LEFT_AFTER)
#define ARROW_IS_BEFORE(arrow) ((arrow) == ARROW_LEFT_BEFORE || (arrow) == ARROW_RIGHT_BEFORE)

enum {
  PROP_0,
  PROP_TAB_POS,
  PROP_SHOW_TABS,
  PROP_SHOW_BORDER,
  PROP_SCROLLABLE,
  PROP_PAGE,
  PROP_ENABLE_POPUP,
  PROP_GROUP_NAME,
  PROP_PAGES,
  LAST_PROP
};

static GParamSpec *properties[LAST_PROP];

enum {
  CHILD_PROP_0,
  CHILD_PROP_TAB_LABEL,
  CHILD_PROP_MENU_LABEL,
  CHILD_PROP_POSITION,
  CHILD_PROP_TAB_EXPAND,
  CHILD_PROP_TAB_FILL,
  CHILD_PROP_REORDERABLE,
  CHILD_PROP_DETACHABLE,
  CHILD_PROP_CHILD,
  CHILD_PROP_TAB,
  CHILD_PROP_MENU,
};

#define SIT_NOTEBOOK_PAGE_FROM_LIST(_glist_)         ((SitNotebookPage *)(_glist_)->data)

#define NOTEBOOK_IS_TAB_LABEL_PARENT(_notebook_,_page_) \
  (g_object_get_data (G_OBJECT ((_page_)->tab_label), "notebook") == _notebook_)

struct _SitNotebookPage
{
  GObject instance;

  SitWidget *child;
  SitWidget *tab_label;
  SitWidget *menu_label;
  SitWidget *last_focus_child;  /* Last descendant of the page that had focus */

  SitWidget *tab_widget;        /* widget used for the tab itself */

  char *tab_text;
  char *menu_text;

  guint default_menu : 1;       /* If true, we create the menu label ourself */
  guint default_tab  : 1;       /* If true, we create the tab label ourself */
  guint expand       : 1;
  guint fill         : 1;
  guint reorderable  : 1;
  guint detachable   : 1;

  SitRequisition requisition;

  gulong mnemonic_activate_signal;
  gulong notify_visible_handler;
};

typedef struct _SitNotebookPageClass SitNotebookPageClass;
struct _SitNotebookPageClass
{
  GObjectClass parent_class;
};

G_DEFINE_TYPE (SitNotebookPage, sit_notebook_page, G_TYPE_OBJECT)

static void
sit_notebook_page_init (SitNotebookPage *page)
{
  page->default_tab = TRUE;
  page->default_menu = TRUE;
  page->fill = TRUE;
}

static void
sit_notebook_page_finalize (GObject *object)
{
  SitNotebookPage *page = SIT_NOTEBOOK_PAGE (object);

  g_clear_object (&page->child);
  g_clear_object (&page->tab_label);
  g_clear_object (&page->menu_label);

  g_free (page->tab_text);
  g_free (page->menu_text);

  G_OBJECT_CLASS (sit_notebook_page_parent_class)->finalize (object);
}


static void
sit_notebook_page_set_property (GObject      *object,
                                guint         property_id,
                                const GValue *value,
                                GParamSpec   *pspec)
{
  SitNotebookPage *page = SIT_NOTEBOOK_PAGE (object);

  switch (property_id)
    {
    case CHILD_PROP_CHILD:
      g_set_object (&page->child, g_value_get_object (value));
      break;

    case CHILD_PROP_TAB:
      g_set_object (&page->tab_label, g_value_get_object (value));
      page->default_tab = page->tab_label == NULL;
      break;

    case CHILD_PROP_MENU:
      g_set_object (&page->menu_label, g_value_get_object (value));
      /* Menu labels may never be parented. */
      if (page->menu_label && g_object_is_floating (page->menu_label))
        {
          g_object_ref_sink (page->menu_label);
          g_object_unref (page->menu_label);
        }
      page->default_menu = page->menu_label == NULL;
      break;

    case CHILD_PROP_TAB_LABEL:
      g_free (page->tab_text);
      page->tab_text = g_value_dup_string (value);
      if (page->default_tab && SIT_IS_LABEL (page->tab_label))
        sit_label_set_label (SIT_LABEL (page->tab_label), page->tab_text);
      break;

    case CHILD_PROP_MENU_LABEL:
      g_free (page->menu_text);
      page->menu_text = g_value_dup_string (value);
      if (page->default_menu && SIT_IS_LABEL (page->menu_label))
        sit_label_set_label (SIT_LABEL (page->menu_label), page->menu_text);
      break;

    case CHILD_PROP_POSITION:
      {
        SitNotebook *notebook = NULL;
        if (page->tab_widget)
          notebook = SIT_NOTEBOOK (g_object_get_data (G_OBJECT (page->tab_widget), "notebook"));

        if (notebook)
          sit_notebook_reorder_child (notebook, page->child, g_value_get_int (value));
      }
      break;

    case CHILD_PROP_TAB_EXPAND:
      if (page->expand != g_value_get_boolean (value))
        {
          page->expand = g_value_get_boolean (value);
          g_object_notify_by_pspec (object, pspec);
        }
      break;

    case CHILD_PROP_TAB_FILL:
      if (page->fill != g_value_get_boolean (value))
        {
          page->fill = g_value_get_boolean (value);
          g_object_notify_by_pspec (object, pspec);
        }
      break;

    case CHILD_PROP_REORDERABLE:
      if (page->reorderable != g_value_get_boolean (value))
        {
          page->reorderable = g_value_get_boolean (value);
          g_object_notify_by_pspec (object, pspec);
        }
      break;

    case CHILD_PROP_DETACHABLE:
      if (page->detachable != g_value_get_boolean (value))
        {
          page->detachable = g_value_get_boolean (value);
          g_object_notify_by_pspec (object, pspec);
        }
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_notebook_page_get_property (GObject    *object,
                                guint       property_id,
                                GValue     *value,
                                GParamSpec *pspec)
{
  SitNotebookPage *page = SIT_NOTEBOOK_PAGE (object);

  switch (property_id)
    {
    case CHILD_PROP_CHILD:
      g_value_set_object (value, page->child);
      break;

    case CHILD_PROP_TAB:
      g_value_set_object (value, page->tab_label);
      break;

    case CHILD_PROP_MENU:
      g_value_set_object (value, page->menu_label);
      break;

    case CHILD_PROP_TAB_LABEL:
      g_value_set_string (value, page->tab_text);
      break;

    case CHILD_PROP_MENU_LABEL:
      g_value_set_string (value, page->menu_text);
      break;

    case CHILD_PROP_POSITION:
      {
        SitNotebook *notebook = NULL;
        if (page->tab_widget)
          notebook = SIT_NOTEBOOK (g_object_get_data (G_OBJECT (page->tab_widget), "notebook"));

        if (notebook)
          g_value_set_int (value, g_list_index (notebook->children, page));
      }
      break;

    case CHILD_PROP_TAB_EXPAND:
        g_value_set_boolean (value, page->expand);
      break;

    case CHILD_PROP_TAB_FILL:
        g_value_set_boolean (value, page->fill);
      break;

    case CHILD_PROP_REORDERABLE:
      g_value_set_boolean (value, page->reorderable);
      break;

    case CHILD_PROP_DETACHABLE:
      g_value_set_boolean (value, page->detachable);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_notebook_page_class_init (SitNotebookPageClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);

  object_class->finalize = sit_notebook_page_finalize;
  object_class->get_property = sit_notebook_page_get_property;
  object_class->set_property = sit_notebook_page_set_property;

  /**
   * SitNotebookPage:child:
   *
   * The child for this page.
   */
  g_object_class_install_property (object_class,
                                   CHILD_PROP_CHILD,
                                   g_param_spec_object ("child", NULL, NULL,
                                                        SIT_TYPE_WIDGET,
                                                        SIT_PARAM_READWRITE|G_PARAM_CONSTRUCT_ONLY));

  /**
   * SitNotebookPage:tab:
   *
   * The tab widget for this page.
   */
  g_object_class_install_property (object_class,
                                   CHILD_PROP_TAB,
                                   g_param_spec_object ("tab", NULL, NULL,
                                                        SIT_TYPE_WIDGET,
                                                        SIT_PARAM_READWRITE|G_PARAM_CONSTRUCT_ONLY));

  /**
   * SitNotebookPage:menu:
   *
   * The label widget displayed in the child's menu entry.
   */
  g_object_class_install_property (object_class,
                                   CHILD_PROP_MENU,
                                   g_param_spec_object ("menu", NULL, NULL,
                                                        SIT_TYPE_WIDGET,
                                                        SIT_PARAM_READWRITE|G_PARAM_CONSTRUCT_ONLY));

  /**
   * SitNotebookPage:tab-label:
   *
   * The text of the tab widget.
   */
  g_object_class_install_property (object_class,
                                   CHILD_PROP_TAB_LABEL,
                                   g_param_spec_string ("tab-label", NULL, NULL,
                                                        NULL,
                                                         SIT_PARAM_READWRITE));

  /**
   * SitNotebookPage:menu-label:
   *
   * The text of the menu widget.
   */
  g_object_class_install_property (object_class,
                                   CHILD_PROP_MENU_LABEL,
                                   g_param_spec_string ("menu-label", NULL, NULL,
                                                        NULL,
                                                         SIT_PARAM_READWRITE));

  /**
   * SitNotebookPage:position:
   *
   * The index of the child in the parent.
   */
  g_object_class_install_property (object_class,
                                   CHILD_PROP_POSITION,
                                   g_param_spec_int ("position", NULL, NULL,
                                                     -1, G_MAXINT, 0,
                                                     SIT_PARAM_READWRITE));

  /**
   * SitNotebookPage:tab-expand:
   *
   * Whether to expand the child's tab.
   */
  g_object_class_install_property (object_class,
                                   CHILD_PROP_TAB_EXPAND,
                                   g_param_spec_boolean ("tab-expand", NULL, NULL,
                                                         FALSE,
                                                         SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitNotebookPage:tab-fill:
   *
   * Whether the child's tab should fill the allocated area.
   */
  g_object_class_install_property (object_class,
                                   CHILD_PROP_TAB_FILL,
                                   g_param_spec_boolean ("tab-fill", NULL, NULL,
                                                         TRUE,
                                                         SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitNotebookPage:reorderable:
   *
   * Whether the tab is reorderable by user action.
   */
  g_object_class_install_property (object_class,
                                   CHILD_PROP_REORDERABLE,
                                   g_param_spec_boolean ("reorderable", NULL, NULL,
                                                         FALSE,
                                                         SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitNotebookPage:detachable:
   *
   * Whether the tab is detachable.
   */
  g_object_class_install_property (object_class,
                                   CHILD_PROP_DETACHABLE,
                                   g_param_spec_boolean ("detachable", NULL, NULL,
                                                         FALSE,
                                                         SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));

}

#define SIT_TYPE_NOTEBOOK_ROOT_CONTENT (sit_notebook_root_content_get_type ())
#define SIT_NOTEBOOK_ROOT_CONTENT(obj) (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_NOTEBOOK_ROOT_CONTENT, SitNotebookRootContent))
#define SIT_IS_NOTEBOOK_ROOT_CONTENT(obj) (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_NOTEBOOK_ROOT_CONTENT))

typedef struct _SitNotebookRootContent SitNotebookRootContent;
typedef struct _SitNotebookRootContentClass SitNotebookRootContentClass;

struct _SitNotebookRootContent
{
  SitContentProvider parent_instance;

  SitNotebook *notebook;
};

struct _SitNotebookRootContentClass
{
  SitContentProviderClass parent_class;
};

static SitContentFormats *
sit_notebook_root_content_ref_formats (SitContentProvider *provider)
{
  return sit_content_formats_new ((const char *[1]) { "application/x-rootwindow-drop" }, 1);
}

GType sit_notebook_root_content_get_type (void);

G_DEFINE_TYPE (SitNotebookRootContent, sit_notebook_root_content, SIT_TYPE_CONTENT_PROVIDER)

static void
sit_notebook_root_content_write_mime_type_async (SitContentProvider     *provider,
                                                 const char             *mime_type,
                                                 GOutputStream          *stream,
                                                 int                     io_priority,
                                                 GCancellable           *cancellable,
                                                 GAsyncReadyCallback     callback,
                                                 gpointer                user_data)
{
  SitNotebookRootContent *self = SIT_NOTEBOOK_ROOT_CONTENT (provider);
  GTask *task;

  self->notebook->rootwindow_drop = TRUE;

  task = g_task_new (self, cancellable, callback, user_data);
  g_task_set_priority (task, io_priority);
  g_task_set_source_tag (task, sit_notebook_root_content_write_mime_type_async);
  g_task_return_boolean (task, TRUE);
  g_object_unref (task);
}

static gboolean
sit_notebook_root_content_write_mime_type_finish (SitContentProvider *provider,
                                                   GAsyncResult       *result,
                                                   GError            **error)
{
  return g_task_propagate_boolean (G_TASK (result), error);
}

static void
sit_notebook_root_content_finalize (GObject *object)
{
  SitNotebookRootContent *self = SIT_NOTEBOOK_ROOT_CONTENT (object);

  g_object_unref (self->notebook);

  G_OBJECT_CLASS (sit_notebook_root_content_parent_class)->finalize (object);
}

static void
sit_notebook_root_content_class_init (SitNotebookRootContentClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitContentProviderClass *provider_class = SIT_CONTENT_PROVIDER_CLASS (class);

  object_class->finalize = sit_notebook_root_content_finalize;

  provider_class->ref_formats = sit_notebook_root_content_ref_formats;
  provider_class->write_mime_type_async = sit_notebook_root_content_write_mime_type_async;
  provider_class->write_mime_type_finish = sit_notebook_root_content_write_mime_type_finish;
}

static void
sit_notebook_root_content_init (SitNotebookRootContent *self)
{
}

static SitContentProvider *
sit_notebook_root_content_new (SitNotebook *notebook)
{
  SitNotebookRootContent *result;

  result = g_object_new (SIT_TYPE_NOTEBOOK_ROOT_CONTENT, NULL);

  result->notebook = g_object_ref (notebook);

  return SIT_CONTENT_PROVIDER (result);
}

/*** SitNotebook Methods ***/
static gboolean sit_notebook_select_page         (SitNotebook      *notebook,
                                                  gboolean          move_focus);
static gboolean sit_notebook_focus_tab           (SitNotebook      *notebook,
                                                  SitNotebookTab    type);
static gboolean sit_notebook_change_current_page (SitNotebook      *notebook,
                                                  int               offset);
static void     sit_notebook_move_focus_out      (SitNotebook      *notebook,
                                                  SitDirectionType  direction_type);
static gboolean sit_notebook_reorder_tab         (SitNotebook      *notebook,
                                                  SitDirectionType  direction_type,
                                                  gboolean          move_to_last);
static void     sit_notebook_remove_tab_label    (SitNotebook      *notebook,
                                                  SitNotebookPage  *page);

/*** GObject Methods ***/
static void sit_notebook_set_property        (GObject         *object,
                                              guint            prop_id,
                                              const GValue    *value,
                                              GParamSpec      *pspec);
static void sit_notebook_get_property        (GObject         *object,
                                              guint            prop_id,
                                              GValue          *value,
                                              GParamSpec      *pspec);
static void sit_notebook_finalize            (GObject         *object);
static void sit_notebook_dispose             (GObject         *object);

/*** SitWidget Methods ***/
static void sit_notebook_unmap               (SitWidget        *widget);
static void sit_notebook_popup_menu          (SitWidget        *widget,
                                              const char       *action_name,
                                              GVariant         *parameters);
static void sit_notebook_motion              (SitEventController *controller,
                                             double              x,
                                              double              y,
                                              gpointer            user_data);
static void sit_notebook_state_flags_changed (SitWidget          *widget,
                                              SitStateFlags       previous_state);
static void sit_notebook_direction_changed   (SitWidget        *widget,
                                              SitTextDirection  previous_direction);
static gboolean sit_notebook_focus           (SitWidget        *widget,
                                              SitDirectionType  direction);
static gboolean sit_notebook_grab_focus      (SitWidget        *widget);
static void     sit_notebook_set_focus_child (SitWidget        *widget,
                                              SitWidget        *child);

/*** Drag and drop Methods ***/
static void sit_notebook_dnd_finished_cb     (SitDragOperation          *drag,
                                              SitWidget        *widget);
static void sit_notebook_drag_cancel_cb      (SitDragOperation          *drag,
                                              SitDragCancelReason reason,
                                              SitWidget        *widget);
static SitDragAction sit_notebook_drag_motion(SitDropTarget    *dest,
                                              double            x,
                                              double            y,
                                              SitNotebook      *notebook);
static gboolean sit_notebook_drag_drop       (SitDropTarget    *dest,
                                              const GValue     *value,
                                              double            x,
                                              double            y,
                                              SitNotebook      *notebook);

static void sit_notebook_remove              (SitNotebook      *notebook,
                                              SitWidget        *widget);

/*** SitNotebook Methods ***/
static int sit_notebook_real_insert_page     (SitNotebook      *notebook,
                                              SitWidget        *child,
                                              SitWidget        *tab_label,
                                              SitWidget        *menu_label,
                                              int               position);

static SitNotebook *sit_notebook_create_window (SitNotebook    *notebook,
                                                SitWidget      *page);

static void sit_notebook_measure_tabs        (SitGizmo         *gizmo,
                                              SitOrientation    orientation,
                                              int               for_size,
                                              int              *minimum,
                                              int              *natural,
                                              int              *minimum_baseline,
                                              int              *natural_baseline);
static void sit_notebook_allocate_tabs       (SitGizmo         *gizmo,
                                              int               width,
                                              int               height,
                                              int               baseline);
static void     sit_notebook_snapshot_tabs   (SitGizmo         *gizmo,
                                              SitSnapshot      *snapshot);

/*** SitNotebook Private Functions ***/
static void sit_notebook_real_remove         (SitNotebook      *notebook,
                                              GList            *list);
static void sit_notebook_update_labels       (SitNotebook      *notebook);
static int sit_notebook_timer                (SitNotebook      *notebook);
static void sit_notebook_set_scroll_timer    (SitNotebook *notebook);
static int sit_notebook_page_compare         (gconstpointer     a,
                                              gconstpointer     b);
static GList* sit_notebook_find_child        (SitNotebook      *notebook,
                                              SitWidget        *child);
static GList * sit_notebook_search_page      (SitNotebook      *notebook,
                                              GList            *list,
                                              int               direction,
                                              gboolean          find_visible);
static void  sit_notebook_child_reordered    (SitNotebook      *notebook,
                                              SitNotebookPage  *page);
static int sit_notebook_insert_notebook_page (SitNotebook     *notebook,
                                              SitNotebookPage *page,
                                              int              position);

/*** SitNotebook Size Allocate Functions ***/
static void sit_notebook_pages_allocate      (SitNotebook      *notebook,
                                              int               width,
                                              int               height);
static void sit_notebook_calc_tabs           (SitNotebook      *notebook,
                                              GList            *start,
                                              GList           **end,
                                              int              *tab_space,
                                              guint             direction);

/*** SitNotebook Page Switch Methods ***/
static void sit_notebook_real_switch_page    (SitNotebook      *notebook,
                                              SitWidget        *child,
                                              guint             page_num);

/*** SitNotebook Page Switch Functions ***/
static void sit_notebook_switch_page         (SitNotebook      *notebook,
                                              SitNotebookPage  *page);
static int sit_notebook_page_select          (SitNotebook      *notebook,
                                              gboolean          move_focus);
static void sit_notebook_switch_focus_tab    (SitNotebook      *notebook,
                                              GList            *new_child);
static void sit_notebook_menu_switch_page    (SitWidget        *widget,
                                              SitNotebookPage  *page);

/*** SitNotebook Menu Functions ***/
static void sit_notebook_menu_item_create    (SitNotebook      *notebook,
                                              SitNotebookPage  *page);
static void sit_notebook_menu_item_recreate  (SitNotebook      *notebook,
                                              GList            *list);
static void sit_notebook_menu_label_unparent (SitWidget        *widget);

static void sit_notebook_update_tab_pos      (SitNotebook      *notebook);

/*** SitNotebook Private Setters ***/
static gboolean sit_notebook_mnemonic_activate_switch_page (SitWidget *child,
                                                            gboolean overload,
                                                            gpointer data);

static gboolean focus_tabs_in  (SitNotebook      *notebook);
static gboolean focus_child_in (SitNotebook      *notebook,
                                SitDirectionType  direction);

static void stop_scrolling (SitNotebook *notebook);
static void do_detach_tab  (SitNotebook *from,
                            SitNotebook *to,
                            SitWidget   *child);

/* SitBuildable */
static void sit_notebook_buildable_init           (SitBuildableIface *iface);
static void sit_notebook_buildable_add_child      (SitBuildable *buildable,
                                                   SitBuilder   *builder,
                                                   GObject      *child,
                                                   const char   *type);

static void sit_notebook_gesture_pressed (SitGestureClick *gesture,
                                          int                   n_press,
                                          double                x,
                                          double                y,
                                          gpointer              user_data);
static void sit_notebook_gesture_released (SitGestureClick *gesture,
                                           int                   n_press,
                                           double                x,
                                           double                y,
                                           gpointer              user_data);
static void sit_notebook_gesture_cancel   (SitGestureClick  *gesture,
                                           SitEventSequence *sequence,
                                           SitNotebook      *notebook);

static guint notebook_signals[LAST_SIGNAL] = { 0 };

G_DEFINE_TYPE_WITH_CODE (SitNotebook, sit_notebook, SIT_TYPE_WIDGET,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
                                                sit_notebook_buildable_init))

static void
add_tab_bindings (SitWidgetClass   *widget_class,
                  SitModifierType   modifiers,
                  SitDirectionType  direction)
{
  sit_widget_class_add_binding_signal (widget_class,
                                       SIT_KEY_Tab, modifiers,
                                       "move-focus-out",
                                       "(i)", direction);
  sit_widget_class_add_binding_signal (widget_class,
                                       SIT_KEY_KP_Tab, modifiers,
                                       "move-focus-out",
                                       "(i)", direction);
}

static void
add_arrow_bindings (SitWidgetClass   *widget_class,
                    guint             keysym,
                    SitDirectionType  direction)
{
  guint keypad_keysym = keysym - SIT_KEY_Left + SIT_KEY_KP_Left;

  sit_widget_class_add_binding_signal (widget_class,
                                       keysym, SIT_CONTROL_MASK,
                                       "move-focus-out",
                                       "(i)", direction);
  sit_widget_class_add_binding_signal (widget_class,
                                       keypad_keysym, SIT_CONTROL_MASK,
                                       "move-focus-out",
                                       "(i)", direction);
}

static void
add_reorder_bindings (SitWidgetClass   *widget_class,
                      guint             keysym,
                      SitDirectionType  direction,
                      gboolean          move_to_last)
{
  guint keypad_keysym = keysym - SIT_KEY_Left + SIT_KEY_KP_Left;

  sit_widget_class_add_binding_signal (widget_class,
                                       keysym, SIT_ALT_MASK,
                                       "reorder-tab",
                                       "(ib)", direction, move_to_last);
  sit_widget_class_add_binding_signal (widget_class,
                                       keypad_keysym, SIT_ALT_MASK,
                                       "reorder-tab",
                                       "(ib)", direction, move_to_last);
}

static gboolean
sit_object_handled_accumulator (GSignalInvocationHint *ihint,
                                GValue                *return_accu,
                                const GValue          *handler_return,
                                gpointer               dummy)
{
  gboolean continue_emission;
  GObject *object;

  object = g_value_get_object (handler_return);
  g_value_set_object (return_accu, object);
  continue_emission = !object;

  return continue_emission;
}

static void
sit_notebook_compute_expand (SitWidget *widget,
                             gboolean  *hexpand_p,
                             gboolean  *vexpand_p)
{
  SitNotebook *notebook = SIT_NOTEBOOK (widget);
  gboolean hexpand;
  gboolean vexpand;
  GList *list;
  SitNotebookPage *page;

  hexpand = FALSE;
  vexpand = FALSE;

  for (list = notebook->children; list; list = list->next)
    {
      page = list->data;

      hexpand = hexpand ||
        sit_widget_compute_expand (page->child, SIT_ORIENTATION_HORIZONTAL);

      vexpand = vexpand ||
        sit_widget_compute_expand (page->child, SIT_ORIENTATION_VERTICAL);

      if (hexpand & vexpand)
        break;
    }

  *hexpand_p = hexpand;
  *vexpand_p = vexpand;
}

static void
sit_notebook_class_init (SitNotebookClass *class)
{
  GObjectClass   *gobject_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);

  gobject_class->set_property = sit_notebook_set_property;
  gobject_class->get_property = sit_notebook_get_property;
  gobject_class->finalize = sit_notebook_finalize;
  gobject_class->dispose = sit_notebook_dispose;

  widget_class->unmap = sit_notebook_unmap;
  widget_class->state_flags_changed = sit_notebook_state_flags_changed;
  widget_class->direction_changed = sit_notebook_direction_changed;
  widget_class->focus = sit_notebook_focus;
  widget_class->grab_focus = sit_notebook_grab_focus;
  widget_class->set_focus_child = sit_notebook_set_focus_child;
  widget_class->compute_expand = sit_notebook_compute_expand;

  class->switch_page = sit_notebook_real_switch_page;
  class->insert_page = sit_notebook_real_insert_page;

  class->focus_tab = sit_notebook_focus_tab;
  class->select_page = sit_notebook_select_page;
  class->change_current_page = sit_notebook_change_current_page;
  class->move_focus_out = sit_notebook_move_focus_out;
  class->reorder_tab = sit_notebook_reorder_tab;
  class->create_window = sit_notebook_create_window;

  /**
   * SitNotebook:page: (getter get_current_page) (setter set_current_page)
   *
   * The index of the current page.
   */
  properties[PROP_PAGE] =
      g_param_spec_int ("page", NULL, NULL,
                        -1, G_MAXINT,
                        -1,
                        SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitNotebook:tab-pos:
   *
   * Which side of the notebook holds the tabs.
   */
  properties[PROP_TAB_POS] =
      g_param_spec_enum ("tab-pos", NULL, NULL,
                         SIT_TYPE_POSITION_TYPE,
                         SIT_POS_TOP,
                         SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitNotebook:show-tabs:
   *
   * Whether tabs should be shown.
   */
  properties[PROP_SHOW_TABS] =
      g_param_spec_boolean ("show-tabs", NULL, NULL,
                            TRUE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitNotebook:show-border:
   *
   * Whether the border should be shown.
   */
  properties[PROP_SHOW_BORDER] =
      g_param_spec_boolean ("show-border", NULL, NULL,
                            TRUE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitNotebook:scrollable:
   *
   * If %TRUE, scroll arrows are added if there are too many pages to fit.
   */
  properties[PROP_SCROLLABLE] =
      g_param_spec_boolean ("scrollable", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitNotebook:enable-popup:
   *
   * If %TRUE, pressing the right mouse button on the notebook shows a page switching menu.
   */
  properties[PROP_ENABLE_POPUP] =
      g_param_spec_boolean ("enable-popup", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitNotebook:group-name:
   *
   * Group name for tab drag and drop.
   */
  properties[PROP_GROUP_NAME] =
      g_param_spec_string ("group-name", NULL, NULL,
                           NULL,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitNotebook:pages:
   *
   * A selection model with the pages.
   */
  properties[PROP_PAGES] =
      g_param_spec_object ("pages", NULL, NULL,
                           G_TYPE_LIST_MODEL,
                           SIT_PARAM_READABLE);

  g_object_class_install_properties (gobject_class, LAST_PROP, properties);

  /**
   * SitNotebook::switch-page:
   * @notebook: the object which received the signal.
   * @page: the new current page
   * @page_num: the index of the page
   *
   * Emitted when the user or a function changes the current page.
   */
  notebook_signals[SWITCH_PAGE] =
    g_signal_new (I_("switch-page"),
                  G_TYPE_FROM_CLASS (gobject_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitNotebookClass, switch_page),
                  NULL, NULL,
                  _sit_marshal_VOID__OBJECT_UINT,
                  G_TYPE_NONE, 2,
                  SIT_TYPE_WIDGET,
                  G_TYPE_UINT);
  g_signal_set_va_marshaller (notebook_signals[SWITCH_PAGE],
                              G_TYPE_FROM_CLASS (gobject_class),
                              _sit_marshal_VOID__OBJECT_UINTv);

  /**
   * SitNotebook::focus-tab:
   * @notebook: the notebook
   * @tab: the notebook tab
   *
   * Emitted when a tab should be focused.
   *
   * Returns: whether the tab has been focused
   */
  notebook_signals[FOCUS_TAB] =
    g_signal_new (I_("focus-tab"),
                  G_TYPE_FROM_CLASS (gobject_class),
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitNotebookClass, focus_tab),
                  NULL, NULL,
                  _sit_marshal_BOOLEAN__ENUM,
                  G_TYPE_BOOLEAN, 1,
                  SIT_TYPE_NOTEBOOK_TAB);
  g_signal_set_va_marshaller (notebook_signals[FOCUS_TAB],
                              G_TYPE_FROM_CLASS (gobject_class),
                              _sit_marshal_BOOLEAN__ENUMv);

  /**
   * SitNotebook::select-page:
   * @notebook: the notebook
   * @move_focus: whether to move focus
   *
   * Emitted when a page should be selected.
   *
   * The default binding for this signal is <kbd>␣</kbd>.
   *
   * Returns: whether the page was selected
   */
  notebook_signals[SELECT_PAGE] =
    g_signal_new (I_("select-page"),
                  G_TYPE_FROM_CLASS (gobject_class),
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitNotebookClass, select_page),
                  NULL, NULL,
                  _sit_marshal_BOOLEAN__BOOLEAN,
                  G_TYPE_BOOLEAN, 1,
                  G_TYPE_BOOLEAN);
  g_signal_set_va_marshaller (notebook_signals[SELECT_PAGE],
                              G_TYPE_FROM_CLASS (gobject_class),
                              _sit_marshal_BOOLEAN__BOOLEANv);

  /**
   * SitNotebook::change-current-page:
   * @notebook: the notebook
   * @page: the page index
   *
   * Emitted when the current page should be changed.
   *
   * The default bindings for this signal are
   * <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>PgUp</kbd>,
   * <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>PgDn</kbd>,
   * <kbd>Ctrl</kbd>+<kbd>PgUp</kbd> and <kbd>Ctrl</kbd>+<kbd>PgDn</kbd>.
   *
   * Returns: whether the page was changed
   */
  notebook_signals[CHANGE_CURRENT_PAGE] =
    g_signal_new (I_("change-current-page"),
                  G_TYPE_FROM_CLASS (gobject_class),
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitNotebookClass, change_current_page),
                  NULL, NULL,
                  _sit_marshal_BOOLEAN__INT,
                  G_TYPE_BOOLEAN, 1,
                  G_TYPE_INT);
  g_signal_set_va_marshaller (notebook_signals[CHANGE_CURRENT_PAGE],
                              G_TYPE_FROM_CLASS (gobject_class),
                              _sit_marshal_BOOLEAN__INTv);

  /**
   * SitNotebook::move-focus-out:
   * @notebook: the notebook
   * @direction: the direction to move the focus
   *
   * Emitted when focus was moved out.
   *
   * The default bindings for this signal are
   * <kbd>Ctrl</kbd>+<kbd>Tab</kbd>,
   * <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>Tab</kbd>,
   * <kbd>Ctrl</kbd>+<kbd>←</kbd>, <kbd>Ctrl</kbd>+<kbd>→</kbd>,
   * <kbd>Ctrl</kbd>+<kbd>↑</kbd> and <kbd>Ctrl</kbd>+<kbd>↓</kbd>.
   */
  notebook_signals[MOVE_FOCUS_OUT] =
    g_signal_new (I_("move-focus-out"),
                  G_TYPE_FROM_CLASS (gobject_class),
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitNotebookClass, move_focus_out),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 1,
                  SIT_TYPE_DIRECTION_TYPE);

  /**
   * SitNotebook::reorder-tab:
   * @notebook: the notebook
   * @direction: the direction to move the tab
   * @move_to_last: whether to move to the last position
   *
   * Emitted when the tab should be reordered.
   *
   * The default bindings for this signal are
   * <kbd>Alt</kbd>+<kbd>Home</kbd>, <kbd>Alt</kbd>+<kbd>End</kbd>,
   * <kbd>Alt</kbd>+<kbd>PgUp</kbd>, <kbd>Alt</kbd>+<kbd>PgDn</kbd>,
   * <kbd>Alt</kbd>+<kbd>←</kbd>, <kbd>Alt</kbd>+<kbd>→</kbd>,
   * <kbd>Alt</kbd>+<kbd>↑</kbd> and <kbd>Alt</kbd>+<kbd>↓</kbd>.
   *
   * Returns: whether the tab was moved.
   */
  notebook_signals[REORDER_TAB] =
    g_signal_new (I_("reorder-tab"),
                  G_TYPE_FROM_CLASS (gobject_class),
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitNotebookClass, reorder_tab),
                  NULL, NULL,
                  _sit_marshal_BOOLEAN__ENUM_BOOLEAN,
                  G_TYPE_BOOLEAN, 2,
                  SIT_TYPE_DIRECTION_TYPE,
                  G_TYPE_BOOLEAN);
  g_signal_set_va_marshaller (notebook_signals[REORDER_TAB],
                              G_TYPE_FROM_CLASS (gobject_class),
                              _sit_marshal_BOOLEAN__ENUM_BOOLEANv);
  /**
   * SitNotebook::page-reordered:
   * @notebook: the `SitNotebook`
   * @child: the child `SitWidget` affected
   * @page_num: the new page number for @child
   *
   * the ::page-reordered signal is emitted in the notebook
   * right after a page has been reordered.
   */
  notebook_signals[PAGE_REORDERED] =
    g_signal_new (I_("page-reordered"),
                  G_TYPE_FROM_CLASS (gobject_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitNotebookClass, page_reordered),
                  NULL, NULL,
                  _sit_marshal_VOID__OBJECT_UINT,
                  G_TYPE_NONE, 2,
                  SIT_TYPE_WIDGET,
                  G_TYPE_UINT);
  g_signal_set_va_marshaller (notebook_signals[PAGE_REORDERED],
                              G_TYPE_FROM_CLASS (gobject_class),
                              _sit_marshal_VOID__OBJECT_UINTv);
  /**
   * SitNotebook::page-removed:
   * @notebook: the `SitNotebook`
   * @child: the child `SitWidget` affected
   * @page_num: the @child page number
   *
   * the ::page-removed signal is emitted in the notebook
   * right after a page is removed from the notebook.
   */
  notebook_signals[PAGE_REMOVED] =
    g_signal_new (I_("page-removed"),
                  G_TYPE_FROM_CLASS (gobject_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitNotebookClass, page_removed),
                  NULL, NULL,
                  _sit_marshal_VOID__OBJECT_UINT,
                  G_TYPE_NONE, 2,
                  SIT_TYPE_WIDGET,
                  G_TYPE_UINT);
  g_signal_set_va_marshaller (notebook_signals[PAGE_REMOVED],
                              G_TYPE_FROM_CLASS (gobject_class),
                              _sit_marshal_VOID__OBJECT_UINTv);
  /**
   * SitNotebook::page-added:
   * @notebook: the `SitNotebook`
   * @child: the child `SitWidget` affected
   * @page_num: the new page number for @child
   *
   * the ::page-added signal is emitted in the notebook
   * right after a page is added to the notebook.
   */
  notebook_signals[PAGE_ADDED] =
    g_signal_new (I_("page-added"),
                  G_TYPE_FROM_CLASS (gobject_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitNotebookClass, page_added),
                  NULL, NULL,
                  _sit_marshal_VOID__OBJECT_UINT,
                  G_TYPE_NONE, 2,
                  SIT_TYPE_WIDGET,
                  G_TYPE_UINT);
  g_signal_set_va_marshaller (notebook_signals[PAGE_ADDED],
                              G_TYPE_FROM_CLASS (gobject_class),
                              _sit_marshal_VOID__OBJECT_UINTv);

  /**
   * SitNotebook::create-window:
   * @notebook: the `SitNotebook` emitting the signal
   * @page: the tab of @notebook that is being detached
   *
   * The ::create-window signal is emitted when a detachable
   * tab is dropped on the root window.
   *
   * A handler for this signal can create a window containing
   * a notebook where the tab will be attached. It is also
   * responsible for moving/resizing the window and adding the
   * necessary properties to the notebook (e.g. the
   * `SitNotebook`:group-name ).
   *
   * Returns: (nullable) (transfer none): a `SitNotebook` that
   *   @page should be added to
   */
  notebook_signals[CREATE_WINDOW] =
    g_signal_new (I_("create-window"),
                  G_TYPE_FROM_CLASS (gobject_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitNotebookClass, create_window),
                  sit_object_handled_accumulator, NULL,
                  _sit_marshal_OBJECT__OBJECT,
                  SIT_TYPE_NOTEBOOK, 1,
                  SIT_TYPE_WIDGET);
  g_signal_set_va_marshaller (notebook_signals[CREATE_WINDOW],
                              G_TYPE_FROM_CLASS (gobject_class),
                              _sit_marshal_OBJECT__OBJECTv);

  /**
   * SitNotebook|menu.popup:
   *
   * Opens the context menu.
   */
  sit_widget_class_install_action (widget_class, "menu.popup", NULL, sit_notebook_popup_menu);

  sit_widget_class_add_binding_signal (widget_class,
                                       SIT_KEY_space, 0,
                                       "select-page",
                                       "(b)", FALSE);
  sit_widget_class_add_binding_signal (widget_class,
                                       SIT_KEY_KP_Space, 0,
                                       "select-page",
                                       "(b)", FALSE);

  sit_widget_class_add_binding_signal (widget_class,
                                       SIT_KEY_Home, 0,
                                       "focus-tab",
                                       "(i)", SIT_NOTEBOOK_TAB_FIRST);
  sit_widget_class_add_binding_signal (widget_class,
                                       SIT_KEY_KP_Home, 0,
                                       "focus-tab",
                                       "(i)", SIT_NOTEBOOK_TAB_FIRST);
  sit_widget_class_add_binding_signal (widget_class,
                                       SIT_KEY_End, 0,
                                       "focus-tab",
                                       "(i)", SIT_NOTEBOOK_TAB_LAST);
  sit_widget_class_add_binding_signal (widget_class,
                                       SIT_KEY_KP_End, 0,
                                       "focus-tab",
                                       "(i)", SIT_NOTEBOOK_TAB_LAST);

  sit_widget_class_add_binding_action (widget_class,
                                       SIT_KEY_F10, SIT_SHIFT_MASK,
                                       "menu.popup",
                                       NULL);
  sit_widget_class_add_binding_action (widget_class,
                                       SIT_KEY_Menu, 0,
                                       "menu.popup",
                                       NULL);

  sit_widget_class_add_binding_signal (widget_class,
                                       SIT_KEY_Page_Up, SIT_CONTROL_MASK,
                                       "change-current-page",
                                       "(i)", -1);
  sit_widget_class_add_binding_signal (widget_class,
                                       SIT_KEY_Page_Down, SIT_CONTROL_MASK,
                                       "change-current-page",
                                       "(i)", 1);

  sit_widget_class_add_binding_signal (widget_class,
                                       SIT_KEY_Page_Up, SIT_CONTROL_MASK | SIT_ALT_MASK,
                                       "change-current-page",
                                       "(i)", -1);
  sit_widget_class_add_binding_signal (widget_class,
                                       SIT_KEY_Page_Down, SIT_CONTROL_MASK | SIT_ALT_MASK,
                                       "change-current-page",
                                       "(i)", 1);

  add_arrow_bindings (widget_class, SIT_KEY_Up, SIT_DIR_UP);
  add_arrow_bindings (widget_class, SIT_KEY_Down, SIT_DIR_DOWN);
  add_arrow_bindings (widget_class, SIT_KEY_Left, SIT_DIR_LEFT);
  add_arrow_bindings (widget_class, SIT_KEY_Right, SIT_DIR_RIGHT);

  add_reorder_bindings (widget_class, SIT_KEY_Up, SIT_DIR_UP, FALSE);
  add_reorder_bindings (widget_class, SIT_KEY_Down, SIT_DIR_DOWN, FALSE);
  add_reorder_bindings (widget_class, SIT_KEY_Left, SIT_DIR_LEFT, FALSE);
  add_reorder_bindings (widget_class, SIT_KEY_Right, SIT_DIR_RIGHT, FALSE);
  add_reorder_bindings (widget_class, SIT_KEY_Home, SIT_DIR_LEFT, TRUE);
  add_reorder_bindings (widget_class, SIT_KEY_Home, SIT_DIR_UP, TRUE);
  add_reorder_bindings (widget_class, SIT_KEY_End, SIT_DIR_RIGHT, TRUE);
  add_reorder_bindings (widget_class, SIT_KEY_End, SIT_DIR_DOWN, TRUE);

  add_tab_bindings (widget_class, SIT_CONTROL_MASK, SIT_DIR_TAB_FORWARD);
  add_tab_bindings (widget_class, SIT_CONTROL_MASK | SIT_SHIFT_MASK, SIT_DIR_TAB_BACKWARD);

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BOX_LAYOUT);
  sit_widget_class_set_css_name (widget_class, I_("notebook"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_GROUP);
}

static void
sit_notebook_init (SitNotebook *notebook)
{
  SitEventController *controller;
  SitGesture *gesture;
  SitLayoutManager *layout;
  SitDropTarget *dest;

  notebook->cur_page = NULL;
  notebook->children = NULL;
  notebook->first_tab = NULL;
  notebook->focus_tab = NULL;
  notebook->menu = NULL;

  notebook->show_tabs = TRUE;
  notebook->show_border = TRUE;
  notebook->tab_pos = SIT_POS_TOP;
  notebook->scrollable = FALSE;
  notebook->click_child = ARROW_NONE;
  notebook->need_timer = 0;
  notebook->child_has_focus = FALSE;
  notebook->focus_out = FALSE;

  notebook->group = 0;
  notebook->pressed_button = 0;
  notebook->dnd_timer = 0;
  notebook->operation = DRAG_OPERATION_NONE;
  notebook->detached_tab = NULL;
  notebook->has_scrolled = FALSE;

  sit_widget_set_focusable (SIT_WIDGET (notebook), TRUE);

  notebook->header_widget = g_object_new (SIT_TYPE_BOX,
                                          "css-name", "header",
                                          NULL);
  sit_widget_add_css_class (notebook->header_widget, "top");
  sit_widget_set_visible (notebook->header_widget, FALSE);
  sit_widget_set_parent (notebook->header_widget, SIT_WIDGET (notebook));

  notebook->tabs_widget = sit_gizmo_new_with_role ("tabs",
                                                   SIT_ACCESSIBLE_ROLE_TAB_LIST,
                                                   sit_notebook_measure_tabs,
                                                   sit_notebook_allocate_tabs,
                                                   sit_notebook_snapshot_tabs,
                                                   NULL,
                                                   (SitGizmoFocusFunc)sit_widget_focus_self,
                                                   (SitGizmoGrabFocusFunc)sit_widget_grab_focus_self);
  sit_widget_set_hexpand (notebook->tabs_widget, TRUE);
  sit_box_append (SIT_BOX (notebook->header_widget), notebook->tabs_widget);

  notebook->stack_widget = sit_stack_new ();
  sit_widget_set_hexpand (notebook->stack_widget, TRUE);
  sit_widget_set_vexpand (notebook->stack_widget, TRUE);
  sit_widget_set_parent (notebook->stack_widget, SIT_WIDGET (notebook));

  dest = sit_drop_target_new (SIT_TYPE_NOTEBOOK_PAGE, SIT_ACTION_MOVE);
  sit_drop_target_set_preload (dest, TRUE);
  g_signal_connect (dest, "motion", G_CALLBACK (sit_notebook_drag_motion), notebook);
  g_signal_connect (dest, "drop", G_CALLBACK (sit_notebook_drag_drop), notebook);
  sit_widget_add_controller (SIT_WIDGET (notebook->tabs_widget), SIT_EVENT_CONTROLLER (dest));

  gesture = sit_gesture_click_new ();
  sit_gesture_single_set_button (SIT_GESTURE_SINGLE (gesture), 0);
  sit_event_controller_set_propagation_phase (SIT_EVENT_CONTROLLER (gesture), SIT_PHASE_CAPTURE);
  g_signal_connect (gesture, "pressed", G_CALLBACK (sit_notebook_gesture_pressed), notebook);
  g_signal_connect (gesture, "released", G_CALLBACK (sit_notebook_gesture_released), notebook);
  g_signal_connect (gesture, "cancel", G_CALLBACK (sit_notebook_gesture_cancel), notebook);
  sit_widget_add_controller (SIT_WIDGET (notebook), SIT_EVENT_CONTROLLER (gesture));

  controller = sit_event_controller_motion_new ();
  g_signal_connect (controller, "motion", G_CALLBACK (sit_notebook_motion), notebook);
  sit_widget_add_controller (SIT_WIDGET (notebook), controller);

  sit_widget_add_css_class (SIT_WIDGET (notebook), "frame");

  layout = sit_widget_get_layout_manager (SIT_WIDGET (notebook));
  sit_orientable_set_orientation (SIT_ORIENTABLE (layout), SIT_ORIENTATION_VERTICAL);
}

static SitBuildableIface *parent_buildable_iface;

static void
sit_notebook_buildable_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);

  iface->add_child = sit_notebook_buildable_add_child;
}

static void
sit_notebook_buildable_add_child (SitBuildable  *buildable,
                                  SitBuilder    *builder,
                                  GObject       *child,
                                  const char    *type)
{
  SitNotebook *notebook = SIT_NOTEBOOK (buildable);

  if (SIT_IS_NOTEBOOK_PAGE (child))
    {
      sit_notebook_insert_notebook_page (notebook, SIT_NOTEBOOK_PAGE (child), -1);
    }
  else if (SIT_IS_WIDGET (child))
    {
      if (type && strcmp (type, "tab") == 0)
        {
          SitWidget * page;

          page = sit_notebook_get_nth_page (notebook, -1);
          /* To set the tab label widget, we must have already a child
           * inside the tab container. */
          g_assert (page != NULL);
          /* warn when Glade tries to overwrite label */
          if (sit_notebook_get_tab_label (notebook, page))
            g_warning ("Overriding tab label for notebook");
          sit_notebook_set_tab_label (notebook, page, SIT_WIDGET (child));
        }
      else if (type && strcmp (type, "action-start") == 0)
        {
          sit_notebook_set_action_widget (notebook, SIT_WIDGET (child), SIT_PACK_START);
        }
      else if (type && strcmp (type, "action-end") == 0)
        {
          sit_notebook_set_action_widget (notebook, SIT_WIDGET (child), SIT_PACK_END);
        }
      else if (!type)
        sit_notebook_append_page (notebook, SIT_WIDGET (child), NULL);
      else
        SIT_BUILDER_WARN_INVALID_CHILD_TYPE (notebook, type);
    }
  else
    {
      parent_buildable_iface->add_child (buildable, builder, child, type);
    }
}

static gboolean
sit_notebook_has_current_page (SitNotebook *notebook)
{
  return notebook->cur_page &&
         sit_widget_get_visible (notebook->cur_page->child);
}

static gboolean
sit_notebook_select_page (SitNotebook *notebook,
                          gboolean     move_focus)
{
  if (sit_widget_is_focus (SIT_WIDGET (notebook)) && notebook->show_tabs)
    {
      sit_notebook_page_select (notebook, move_focus);
      return TRUE;
    }
  else
    return FALSE;
}

static gboolean
sit_notebook_focus_tab (SitNotebook       *notebook,
                        SitNotebookTab     type)
{
  GList *list;

  if (sit_widget_is_focus (SIT_WIDGET (notebook)) && notebook->show_tabs)
    {
      switch (type)
        {
        case SIT_NOTEBOOK_TAB_FIRST:
          list = sit_notebook_search_page (notebook, NULL, STEP_NEXT, TRUE);
          if (list)
            sit_notebook_switch_focus_tab (notebook, list);
          break;
        case SIT_NOTEBOOK_TAB_LAST:
          list = sit_notebook_search_page (notebook, NULL, STEP_PREV, TRUE);
          if (list)
            sit_notebook_switch_focus_tab (notebook, list);
          break;

        default:
          break;
        }

      return TRUE;
    }
  else
    return FALSE;
}

static gboolean
sit_notebook_change_current_page (SitNotebook *notebook,
                                  int          offset)
{
  GList *current = NULL;

  if (!notebook->show_tabs)
    return FALSE;

  if (notebook->cur_page)
    current = g_list_find (notebook->children, notebook->cur_page);

  while (offset != 0)
    {
      current = sit_notebook_search_page (notebook, current,
                                          offset < 0 ? STEP_PREV : STEP_NEXT,
                                          TRUE);

      if (!current)
        {
          current = sit_notebook_search_page (notebook, NULL,
                                              offset < 0 ? STEP_PREV : STEP_NEXT,
                                              TRUE);
        }

      offset += offset < 0 ? 1 : -1;
    }

  if (current)
    sit_notebook_switch_page (notebook, current->data);
  else
    sit_widget_error_bell (SIT_WIDGET (notebook));

  return TRUE;
}

static SitDirectionType
get_effective_direction (SitNotebook      *notebook,
                         SitDirectionType  direction)
{
  /* Remap the directions into the effective direction it would be for a
   * SIT_POS_TOP notebook
   */

#define D(rest) SIT_DIR_##rest

  static const SitDirectionType translate_direction[2][4][6] = {
    /* LEFT */   {{ D(TAB_FORWARD),  D(TAB_BACKWARD), D(LEFT), D(RIGHT), D(UP),   D(DOWN) },
    /* RIGHT */  { D(TAB_BACKWARD), D(TAB_FORWARD),  D(LEFT), D(RIGHT), D(DOWN), D(UP)   },
    /* TOP */    { D(TAB_FORWARD),  D(TAB_BACKWARD), D(UP),   D(DOWN),  D(LEFT), D(RIGHT) },
    /* BOTTOM */ { D(TAB_BACKWARD), D(TAB_FORWARD),  D(DOWN), D(UP),    D(LEFT), D(RIGHT) }},
    /* LEFT */  {{ D(TAB_BACKWARD), D(TAB_FORWARD),  D(LEFT), D(RIGHT), D(DOWN), D(UP)   },
    /* RIGHT */  { D(TAB_FORWARD),  D(TAB_BACKWARD), D(LEFT), D(RIGHT), D(UP),   D(DOWN) },
    /* TOP */    { D(TAB_FORWARD),  D(TAB_BACKWARD), D(UP),   D(DOWN),  D(RIGHT), D(LEFT) },
    /* BOTTOM */ { D(TAB_BACKWARD), D(TAB_FORWARD),  D(DOWN), D(UP),    D(RIGHT), D(LEFT) }},
  };

#undef D

  int text_dir = sit_widget_get_direction (SIT_WIDGET (notebook)) == SIT_TEXT_DIR_RTL ? 1 : 0;

  return translate_direction[text_dir][notebook->tab_pos][direction];
}

static SitPositionType
get_effective_tab_pos (SitNotebook *notebook)
{
  if (sit_widget_get_direction (SIT_WIDGET (notebook)) == SIT_TEXT_DIR_RTL)
    {
      switch (notebook->tab_pos)
        {
        case SIT_POS_LEFT:
          return SIT_POS_RIGHT;
        case SIT_POS_RIGHT:
          return SIT_POS_LEFT;
        default: ;
        }
    }

  return notebook->tab_pos;
}

static void
sit_notebook_move_focus_out (SitNotebook      *notebook,
                             SitDirectionType  direction_type)
{
  SitDirectionType effective_direction = get_effective_direction (notebook, direction_type);
  SitWidget *toplevel;

  if (sit_widget_get_focus_child (SIT_WIDGET (notebook)) && effective_direction == SIT_DIR_UP)
    if (focus_tabs_in (notebook))
      return;
  if (sit_widget_is_focus (SIT_WIDGET (notebook)) && effective_direction == SIT_DIR_DOWN)
    if (focus_child_in (notebook, SIT_DIR_TAB_FORWARD))
      return;

  /* At this point, we know we should be focusing out of the notebook entirely. We
   * do this by setting a flag, then propagating the focus motion to the notebook.
   */
  toplevel = SIT_WIDGET (sit_widget_get_root (SIT_WIDGET (notebook)));
  if (!SIT_IS_ROOT (toplevel))
    return;

  g_object_ref (notebook);

  notebook->focus_out = TRUE;
  g_signal_emit_by_name (toplevel, "move-focus", direction_type);
  notebook->focus_out = FALSE;

  g_object_unref (notebook);
}

static int
reorder_tab (SitNotebook *notebook, GList *position, GList *tab)
{
  GList *elem;

  if (position == tab)
    return g_list_position (notebook->children, tab);

  /* check that we aren't inserting the tab in the
   * same relative position, taking packing into account */
  elem = (position) ? position->prev : g_list_last (notebook->children);

  if (elem == tab)
    return g_list_position (notebook->children, tab);

  /* now actually reorder the tab */
  if (notebook->first_tab == tab)
    notebook->first_tab = sit_notebook_search_page (notebook, notebook->first_tab,
                                                    STEP_NEXT, TRUE);

  notebook->children = g_list_remove_link (notebook->children, tab);

  if (!position)
    elem = g_list_last (notebook->children);
  else
    {
      elem = position->prev;
      position->prev = tab;
    }

  if (elem)
    elem->next = tab;
  else
    notebook->children = tab;

  tab->prev = elem;
  tab->next = position;

  return g_list_position (notebook->children, tab);
}

static gboolean
sit_notebook_reorder_tab (SitNotebook      *notebook,
                          SitDirectionType  direction_type,
                          gboolean          move_to_last)
{
  SitDirectionType effective_direction = get_effective_direction (notebook, direction_type);
  GList *last, *child, *element;
  int page_num, old_page_num, i;

  if (!sit_widget_is_focus (SIT_WIDGET (notebook)) || !notebook->show_tabs)
    return FALSE;

  if (!sit_notebook_has_current_page (notebook) ||
      !notebook->cur_page->reorderable)
    return FALSE;

  if (effective_direction != SIT_DIR_LEFT &&
      effective_direction != SIT_DIR_RIGHT)
    return FALSE;

  if (move_to_last)
    {
      child = notebook->focus_tab;

      do
        {
          last = child;
          child = sit_notebook_search_page (notebook, last,
                                            (effective_direction == SIT_DIR_RIGHT) ? STEP_NEXT : STEP_PREV,
                                            TRUE);
        }
      while (child);

      child = last;
    }
  else
    child = sit_notebook_search_page (notebook, notebook->focus_tab,
                                      (effective_direction == SIT_DIR_RIGHT) ? STEP_NEXT : STEP_PREV,
                                      TRUE);

  if (!child || child->data == notebook->cur_page)
    return FALSE;

  old_page_num = g_list_position (notebook->children, notebook->focus_tab);
  if (effective_direction == SIT_DIR_RIGHT)
    page_num = reorder_tab (notebook, child->next, notebook->focus_tab);
  else
    page_num = reorder_tab (notebook, child, notebook->focus_tab);

  sit_notebook_child_reordered (notebook, notebook->focus_tab->data);
  for (element = notebook->children, i = 0; element; element = element->next, i++)
    {
      if (MIN (old_page_num, page_num) <= i && i <= MAX (old_page_num, page_num))
        g_object_notify (G_OBJECT (element->data), "position");
    }
  g_signal_emit (notebook,
                 notebook_signals[PAGE_REORDERED],
                 0,
                 ((SitNotebookPage *) notebook->focus_tab->data)->child,
                 page_num);

  return TRUE;
}

/**
 * sit_notebook_new:
 *
 * Creates a new `SitNotebook` widget with no pages.

 * Returns: the newly created `SitNotebook`
 */
SitWidget*
sit_notebook_new (void)
{
  return g_object_new (SIT_TYPE_NOTEBOOK, NULL);
}

/* Private GObject Methods :
 *
 * sit_notebook_set_property
 * sit_notebook_get_property
 */
static void
sit_notebook_set_property (GObject         *object,
                           guint            prop_id,
                           const GValue    *value,
                           GParamSpec      *pspec)
{
  SitNotebook *notebook;

  notebook = SIT_NOTEBOOK (object);

  switch (prop_id)
    {
    case PROP_SHOW_TABS:
      sit_notebook_set_show_tabs (notebook, g_value_get_boolean (value));
      break;
    case PROP_SHOW_BORDER:
      sit_notebook_set_show_border (notebook, g_value_get_boolean (value));
      break;
    case PROP_SCROLLABLE:
      sit_notebook_set_scrollable (notebook, g_value_get_boolean (value));
      break;
    case PROP_ENABLE_POPUP:
      if (g_value_get_boolean (value))
        sit_notebook_popup_enable (notebook);
      else
        sit_notebook_popup_disable (notebook);
      break;
    case PROP_PAGE:
      sit_notebook_set_current_page (notebook, g_value_get_int (value));
      break;
    case PROP_TAB_POS:
      sit_notebook_set_tab_pos (notebook, g_value_get_enum (value));
      break;
    case PROP_GROUP_NAME:
      sit_notebook_set_group_name (notebook, g_value_get_string (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_notebook_get_property (GObject         *object,
                           guint            prop_id,
                           GValue          *value,
                           GParamSpec      *pspec)
{
  SitNotebook *notebook = SIT_NOTEBOOK (object);

  switch (prop_id)
    {
    case PROP_SHOW_TABS:
      g_value_set_boolean (value, notebook->show_tabs);
      break;
    case PROP_SHOW_BORDER:
      g_value_set_boolean (value, notebook->show_border);
      break;
    case PROP_SCROLLABLE:
      g_value_set_boolean (value, notebook->scrollable);
      break;
    case PROP_ENABLE_POPUP:
      g_value_set_boolean (value, notebook->menu != NULL);
      break;
    case PROP_PAGE:
      g_value_set_int (value, sit_notebook_get_current_page (notebook));
      break;
    case PROP_TAB_POS:
      g_value_set_enum (value, notebook->tab_pos);
      break;
    case PROP_GROUP_NAME:
      g_value_set_string (value, sit_notebook_get_group_name (notebook));
      break;
    case PROP_PAGES:
      g_value_take_object (value, sit_notebook_get_pages (notebook));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

/* Private SitWidget Methods :
 *
 * sit_notebook_map
 * sit_notebook_unmap
 * sit_notebook_snapshot
 * sit_notebook_popup_menu
 * sit_notebook_drag_begin
 * sit_notebook_drag_end
 * sit_notebook_drag_failed
 * sit_notebook_drag_motion
 * sit_notebook_drag_drop
 * sit_notebook_drag_data_get
 */

static void
sit_notebook_finalize (GObject *object)
{
  SitNotebook *notebook = SIT_NOTEBOOK (object);

  sit_widget_unparent (notebook->header_widget);
  sit_widget_unparent (notebook->stack_widget);

  G_OBJECT_CLASS (sit_notebook_parent_class)->finalize (object);
}

static void
sit_notebook_dispose (GObject *object)
{
  SitNotebook *notebook = SIT_NOTEBOOK (object);
  GList *l = notebook->children;

  if (notebook->pages)
    g_list_model_items_changed (G_LIST_MODEL (notebook->pages), 0, g_list_length (notebook->children), 0);

  while (l != NULL)
    {
      SitNotebookPage *page = l->data;
      l = l->next;

      sit_notebook_remove (notebook, page->child);
    }

  G_OBJECT_CLASS (sit_notebook_parent_class)->dispose (object);
}

static gboolean
sit_notebook_get_tab_area_position (SitNotebook     *notebook,
                                    graphene_rect_t *rectangle)
{
  if (notebook->show_tabs && sit_notebook_has_current_page (notebook))
    {
      return sit_widget_compute_bounds (notebook->header_widget,
                                        SIT_WIDGET (notebook),
                                        rectangle);
    }
  else
    {
      graphene_rect_init_from_rect (rectangle, graphene_rect_zero ());
    }

  return FALSE;
}

static void
sit_notebook_unmap (SitWidget *widget)
{
  SitNotebook *notebook = SIT_NOTEBOOK (widget);

  stop_scrolling (notebook);

  SIT_WIDGET_CLASS (sit_notebook_parent_class)->unmap (widget);
}

static void
sit_notebook_distribute_arrow_width (SitNotebook *notebook,
                                     SitPackType  type,
                                     int          size,
                                     int         *out_left,
                                     int         *out_right)
{
  SitRequestedSize sizes[2];

  if (notebook->arrow_widget[2 * type + 1] == NULL)
    {
      if (notebook->arrow_widget[2 * type] == NULL)
        *out_left = 0;
      else
        *out_left = size;
      *out_right = 0;
    }
  else if (notebook->arrow_widget[2 * type] == NULL)
    {
      *out_left = 0;
      *out_right = size;
    }
  else
    {
      sit_widget_measure (notebook->arrow_widget[2 * type],
                          SIT_ORIENTATION_HORIZONTAL,
                          -1,
                          &sizes[0].minimum_size, &sizes[0].natural_size,
                          NULL, NULL);
      sit_widget_measure (notebook->arrow_widget[2 * type + 1],
                          SIT_ORIENTATION_HORIZONTAL,
                          -1,
                          &sizes[1].minimum_size, &sizes[1].natural_size,
                          NULL, NULL);

      size -= sizes[0].minimum_size + sizes[1].minimum_size;
      size = sit_distribute_natural_allocation (size, G_N_ELEMENTS (sizes), sizes);

      *out_left = sizes[0].minimum_size + size / 2;
      *out_right = sizes[1].minimum_size + (size + 1) / 2;
    }
}

static void
sit_notebook_measure_arrows (SitNotebook    *notebook,
                             SitPackType     type,
                             SitOrientation  orientation,
                             int             for_size,
                             int            *minimum,
                             int            *natural,
                             int            *minimum_baseline,
                             int            *natural_baseline)
{
  int child1_min, child1_nat;
  int child2_min, child2_nat;

  if (orientation == SIT_ORIENTATION_HORIZONTAL)
    {
      if (notebook->arrow_widget[2 * type])
        {
          sit_widget_measure (notebook->arrow_widget[2 * type],
                              orientation,
                              for_size,
                              &child1_min, &child1_nat,
                              NULL, NULL);
        }
      else
        {
          child1_min = child1_nat = 0;
        }
      if (notebook->arrow_widget[2 * type + 1])
        {
          sit_widget_measure (notebook->arrow_widget[2 * type + 1],
                              orientation,
                              for_size,
                              &child2_min, &child2_nat,
                              NULL, NULL);
        }
      else
        {
          child2_min = child2_nat = 0;
        }
      *minimum = child1_min + child2_min;
      *natural = child1_nat + child2_nat;
      if (minimum_baseline)
        *minimum_baseline = -1;
      if (natural_baseline)
        *natural_baseline = -1;
    }
  else
    {
      int child1_size, child2_size;

      if (for_size > -1)
        sit_notebook_distribute_arrow_width (notebook, type, for_size, &child1_size, &child2_size);
      else
        child1_size = child2_size = for_size;

      if (notebook->arrow_widget[2 * type])
        {
          sit_widget_measure (notebook->arrow_widget[2 * type],
                              orientation,
                              child1_size,
                              &child1_min, &child1_nat,
                              NULL, NULL);
        }
      else
        {
          child1_min = child1_nat = 0;
        }
      if (notebook->arrow_widget[2 * type + 1])
        {
          sit_widget_measure (notebook->arrow_widget[2 * type + 1],
                              orientation,
                              child2_size,
                              &child2_min, &child2_nat,
                              NULL, NULL);
        }
      else
        {
          child2_min = child2_nat = 0;
        }
      *minimum = MAX (child1_min, child2_min);
      *natural = MAX (child1_nat, child2_nat);
      if (minimum_baseline)
        *minimum_baseline = -1;
      if (natural_baseline)
        *natural_baseline = -1;
    }
}

static void
sit_notebook_get_preferred_tabs_size (SitNotebook    *notebook,
                                      SitRequisition *requisition)
{
  int tab_width = 0;
  int tab_height = 0;
  int tab_max = 0;
  guint vis_pages = 0;
  GList *children;
  SitNotebookPage *page;


  for (children = notebook->children; children;
       children = children->next)
    {
      page = children->data;

      if (sit_widget_get_visible (page->child))
        {
          vis_pages++;

          if (!sit_widget_get_visible (page->tab_label))
            sit_widget_set_visible (page->tab_label, TRUE);

          sit_widget_measure (page->tab_widget,
                              SIT_ORIENTATION_HORIZONTAL,
                              -1,
                              &page->requisition.width, NULL,
                              NULL, NULL);
          sit_widget_measure (page->tab_widget,
                              SIT_ORIENTATION_VERTICAL,
                              page->requisition.width,
                              &page->requisition.height, NULL,
                              NULL, NULL);

          switch (notebook->tab_pos)
            {
            case SIT_POS_TOP:
            case SIT_POS_BOTTOM:
              tab_height = MAX (tab_height, page->requisition.height);
              tab_max = MAX (tab_max, page->requisition.width);
              break;
            case SIT_POS_LEFT:
            case SIT_POS_RIGHT:
              tab_width = MAX (tab_width, page->requisition.width);
              tab_max = MAX (tab_max, page->requisition.height);
              break;
            default:
              g_assert_not_reached ();
              break;
            }
        }
      else if (sit_widget_get_visible (page->tab_label))
        sit_widget_set_visible (page->tab_label, FALSE);
    }

  children = notebook->children;

  if (vis_pages)
    {
      switch (notebook->tab_pos)
        {
        case SIT_POS_TOP:
        case SIT_POS_BOTTOM:
          if (tab_height == 0)
            break;

          if (notebook->scrollable)
            {
              int arrow_height, unused;
              sit_notebook_measure_arrows (notebook,
                                           SIT_PACK_START,
                                           SIT_ORIENTATION_VERTICAL,
                                           -1,
                                           &arrow_height, &unused,
                                           NULL, NULL);
              tab_height = MAX (tab_height, arrow_height);
              sit_notebook_measure_arrows (notebook,
                                           SIT_PACK_END,
                                           SIT_ORIENTATION_VERTICAL,
                                           -1,
                                           &arrow_height, &unused,
                                           NULL, NULL);
              tab_height = MAX (tab_height, arrow_height);
            }

          while (children)
            {
              page = children->data;
              children = children->next;

              if (!sit_widget_get_visible (page->child))
                continue;

              tab_width += page->requisition.width;
              page->requisition.height = tab_height;
            }

          if (notebook->scrollable)
            {
              int start_arrow_width, end_arrow_width, unused;

              sit_notebook_measure_arrows (notebook,
                                           SIT_PACK_START,
                                           SIT_ORIENTATION_HORIZONTAL,
                                           tab_height,
                                           &start_arrow_width, &unused,
                                           NULL, NULL);
              sit_notebook_measure_arrows (notebook,
                                           SIT_PACK_END,
                                           SIT_ORIENTATION_HORIZONTAL,
                                           tab_height,
                                           &end_arrow_width, &unused,
                                           NULL, NULL);
              tab_width = MIN (tab_width,
                               tab_max + start_arrow_width + end_arrow_width);
            }

          requisition->width = tab_width;

          requisition->height = tab_height;
          break;
        case SIT_POS_LEFT:
        case SIT_POS_RIGHT:
          if (tab_width == 0)
            break;

          if (notebook->scrollable)
            {
              int arrow_width, unused;
              sit_notebook_measure_arrows (notebook,
                                           SIT_PACK_START,
                                           SIT_ORIENTATION_HORIZONTAL,
                                           -1,
                                           &arrow_width, &unused,
                                           NULL, NULL);
              tab_width = MAX (tab_width, arrow_width);
              sit_notebook_measure_arrows (notebook,
                                           SIT_PACK_END,
                                           SIT_ORIENTATION_HORIZONTAL,
                                           -1,
                                           &arrow_width, &unused,
                                           NULL, NULL);
              tab_width = MAX (tab_width, arrow_width);
            }

          while (children)
            {
              page = children->data;
              children = children->next;

              if (!sit_widget_get_visible (page->child))
                continue;

              page->requisition.width = tab_width;

              tab_height += page->requisition.height;
            }

          if (notebook->scrollable)
            {
              int start_arrow_height, end_arrow_height, unused;

              sit_notebook_measure_arrows (notebook,
                                           SIT_PACK_START,
                                           SIT_ORIENTATION_VERTICAL,
                                           tab_width,
                                           &start_arrow_height, &unused,
                                           NULL, NULL);
              sit_notebook_measure_arrows (notebook,
                                           SIT_PACK_END,
                                           SIT_ORIENTATION_VERTICAL,
                                           tab_width,
                                           &end_arrow_height, &unused,
                                           NULL, NULL);
              tab_height = MIN (tab_height, tab_max + start_arrow_height + end_arrow_height);
            }

          requisition->height = tab_height;
          requisition->height = MAX (requisition->height, tab_max);

          requisition->width = tab_width;
          break;
        default:
          g_assert_not_reached ();
          requisition->width = 0;
          requisition->height = 0;
        }
    }
  else
    {
      requisition->width = 0;
      requisition->height = 0;
    }
}

static void
sit_notebook_measure_tabs (SitGizmo       *gizmo,
                           SitOrientation  orientation,
                           int             size,
                           int            *minimum,
                           int            *natural,
                           int            *minimum_baseline,
                           int            *natural_baseline)
{
  SitWidget *widget = sit_widget_get_parent (SIT_WIDGET (gizmo));
  SitNotebook *notebook = SIT_NOTEBOOK (sit_widget_get_parent (widget));
  SitRequisition tabs_requisition = { 0 };

  sit_notebook_get_preferred_tabs_size (notebook, &tabs_requisition);
  if (orientation == SIT_ORIENTATION_HORIZONTAL)
    {
      *minimum = tabs_requisition.width;
      *natural = tabs_requisition.width;
    }
  else
    {
      *minimum = tabs_requisition.height;
      *natural = tabs_requisition.height;
    }
}

static void
sit_notebook_allocate_tabs (SitGizmo *gizmo,
                            int       width,
                            int       height,
                            int       baseline)
{
  SitWidget *widget = sit_widget_get_parent (SIT_WIDGET (gizmo));
  SitNotebook *notebook = SIT_NOTEBOOK (sit_widget_get_parent (widget));

  sit_notebook_pages_allocate (notebook, width, height);
}

static gboolean
sit_notebook_show_arrows (SitNotebook *notebook)
{
  GList *children;

  if (!notebook->scrollable)
    return FALSE;

  children = notebook->children;
  while (children)
    {
      SitNotebookPage *page = children->data;

      if (!sit_widget_get_child_visible (page->tab_widget))
        return TRUE;

      children = children->next;
    }

  return FALSE;
}

static SitNotebookArrow
sit_notebook_get_arrow (SitNotebook *notebook,
                        int          x,
                        int          y)
{
  int i;

  if (sit_notebook_show_arrows (notebook))
    {
      for (i = 0; i < 4; i++)
        {
          graphene_rect_t arrow_bounds;

          if (notebook->arrow_widget[i] == NULL)
            continue;

          if (!sit_widget_compute_bounds (notebook->arrow_widget[i],
                                          SIT_WIDGET (notebook),
                                          &arrow_bounds))
            continue;

          if (graphene_rect_contains_point (&arrow_bounds,
                                            &(graphene_point_t){x, y}))
            return i;
        }
    }

  return ARROW_NONE;
}

static void
sit_notebook_do_arrow (SitNotebook     *notebook,
                       SitNotebookArrow arrow)
{
  SitWidget *widget = SIT_WIDGET (notebook);
  gboolean is_rtl, left;

  is_rtl = sit_widget_get_direction (widget) == SIT_TEXT_DIR_RTL;
  left = (ARROW_IS_LEFT (arrow) && !is_rtl) ||
         (!ARROW_IS_LEFT (arrow) && is_rtl);

  if (!notebook->focus_tab ||
      sit_notebook_search_page (notebook, notebook->focus_tab,
                                left ? STEP_PREV : STEP_NEXT,
                                TRUE))
    {
      sit_notebook_change_current_page (notebook, left ? -1 : 1);
      sit_widget_grab_focus (widget);
    }
}

static gboolean
sit_notebook_arrow_button_press (SitNotebook      *notebook,
                                 SitNotebookArrow  arrow,
                                 int               button)
{
  SitWidget *widget = SIT_WIDGET (notebook);
  gboolean is_rtl = sit_widget_get_direction (widget) == SIT_TEXT_DIR_RTL;
  gboolean left = (ARROW_IS_LEFT (arrow) && !is_rtl) ||
                  (!ARROW_IS_LEFT (arrow) && is_rtl);

  if (notebook->pressed_button)
    return FALSE;

  if (!sit_widget_has_focus (widget))
    sit_widget_grab_focus (widget);

  notebook->pressed_button = button;
  notebook->click_child = arrow;

  if (button == SIT_BUTTON_PRIMARY)
    {
      sit_notebook_do_arrow (notebook, arrow);
      sit_notebook_set_scroll_timer (notebook);
    }
  else if (button == SIT_BUTTON_MIDDLE)
    sit_notebook_page_select (notebook, TRUE);
  else if (button == SIT_BUTTON_SECONDARY)
    sit_notebook_switch_focus_tab (notebook,
                                   sit_notebook_search_page (notebook,
                                                             NULL,
                                                             left ? STEP_NEXT : STEP_PREV,
                                                             TRUE));

  return TRUE;
}

static gboolean
sit_notebook_page_tab_label_is_visible (SitNotebookPage *page)
{
  return page->tab_label &&
         sit_widget_get_visible (page->tab_widget) &&
         sit_widget_get_child_visible (page->tab_widget) &&
         sit_widget_get_visible (page->tab_label) &&
         sit_widget_get_child_visible (page->tab_label);
}

static gboolean
in_tabs (SitNotebook *notebook,
         double       x,
         double       y)
{
  graphene_rect_t tabs_bounds;

  if (!sit_widget_compute_bounds (notebook->tabs_widget, SIT_WIDGET (notebook), &tabs_bounds))
    return FALSE;

  return graphene_rect_contains_point (&tabs_bounds,
                                       &(graphene_point_t){x, y});
}

static GList*
get_tab_at_pos (SitNotebook *notebook,
                double       x,
                double       y)
{
  SitNotebookPage *page;
  GList *children;

  for (children = notebook->children; children; children = children->next)
    {
      graphene_rect_t bounds;

      page = children->data;

      if (!sit_notebook_page_tab_label_is_visible (page))
        continue;

      if (!sit_widget_compute_bounds (page->tab_widget, SIT_WIDGET (notebook), &bounds))
        continue;

      if (graphene_rect_contains_point (&bounds, &(graphene_point_t){x, y}))
        return children;
    }

  return NULL;
}

static void
sit_notebook_gesture_pressed (SitGestureClick *gesture,
                              int                   n_press,
                              double                x,
                              double                y,
                              gpointer              user_data)
{
  SitNotebook *notebook = user_data;
  SitWidget *widget = user_data;
  SitEventSequence *sequence;
  SitNotebookArrow arrow;
  SitNotebookPage *page;
  SitEvent *event;
  guint button;
  GList *tab;

  sequence = sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (gesture));
  button = sit_gesture_single_get_current_button (SIT_GESTURE_SINGLE (gesture));
  event = sit_gesture_get_last_event (SIT_GESTURE (gesture), sequence);

  if (!notebook->children)
    return;

  arrow = sit_notebook_get_arrow (notebook, x, y);
  if (arrow != ARROW_NONE)
    {
      sit_notebook_arrow_button_press (notebook, arrow, button);
      sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_CLAIMED);
      return;
    }

  if (in_tabs (notebook, x, y) && notebook->menu && sit_event_triggers_context_menu (event))
    {
      SitRectangle rect;

      rect.x = x;
      rect.y = y;
      rect.width = 1;
      rect.height = 1;
      sit_popover_set_pointing_to (SIT_POPOVER (notebook->menu), &rect);
      sit_popover_popup (SIT_POPOVER (notebook->menu));
      return;
    }

  if (button != SIT_BUTTON_PRIMARY)
    return;

  if ((tab = get_tab_at_pos (notebook, x, y)) != NULL)
    {
      gboolean page_changed, was_focus;

      page = tab->data;
      page_changed = page != notebook->cur_page;
      was_focus = sit_widget_is_focus (widget);

      sit_notebook_switch_focus_tab (notebook, tab);
      sit_widget_grab_focus (widget);

      if (page_changed && !was_focus)
        sit_widget_child_focus (page->child, SIT_DIR_TAB_FORWARD);

      /* save press to possibly begin a drag */
      if (page->reorderable || page->detachable)
        {
          graphene_rect_t tab_bounds;

          notebook->pressed_button = button;

          notebook->mouse_x = x;
          notebook->mouse_y = y;

          notebook->drag_begin_x = notebook->mouse_x;
          notebook->drag_begin_y = notebook->mouse_y;

          /* tab bounds get set to empty, which is fine */
          notebook->drag_offset_x = notebook->drag_begin_x;
          notebook->drag_offset_y = notebook->drag_begin_y;
          if (sit_widget_compute_bounds (page->tab_widget, SIT_WIDGET (notebook), &tab_bounds))
            {
              notebook->drag_offset_x -= tab_bounds.origin.x;
              notebook->drag_offset_y -= tab_bounds.origin.y;
            }
        }
    }
}

static void
sit_notebook_popup_menu (SitWidget  *widget,
                         const char *action_name,
                         GVariant   *parameters)
{
  SitNotebook *notebook = SIT_NOTEBOOK (widget);

  if (notebook->menu)
    sit_popover_popup (SIT_POPOVER (notebook->menu));
}

static void
stop_scrolling (SitNotebook *notebook)
{

  if (notebook->timer)
    {
      g_source_remove (notebook->timer);
      notebook->timer = 0;
      notebook->need_timer = FALSE;
    }
  notebook->click_child = ARROW_NONE;
  notebook->pressed_button = 0;
}

static GList*
get_drop_position (SitNotebook *notebook)
{
  GList *children, *last_child;
  SitNotebookPage *page;
  gboolean is_rtl;
  int x, y;

  x = notebook->mouse_x;
  y = notebook->mouse_y;

  is_rtl = sit_widget_get_direction ((SitWidget *) notebook) == SIT_TEXT_DIR_RTL;
  last_child = NULL;

  for (children = notebook->children; children; children = children->next)
    {
      page = children->data;

      if ((notebook->operation != DRAG_OPERATION_REORDER || page != notebook->cur_page) &&
          sit_widget_get_visible (page->child) &&
          page->tab_label &&
          sit_widget_get_mapped (page->tab_label))
        {
          graphene_rect_t tab_bounds;

          if (!sit_widget_compute_bounds (page->tab_widget, SIT_WIDGET (notebook), &tab_bounds))
            continue;

          switch (notebook->tab_pos)
            {
            case SIT_POS_TOP:
            case SIT_POS_BOTTOM:
              if (!is_rtl)
                {
                  if (tab_bounds.origin.x + tab_bounds.size.width / 2 > x)
                    return children;
                }
              else
                {
                  if (tab_bounds.origin.x + tab_bounds.size.width / 2 < x)
                    return children;
                }
              break;

            case SIT_POS_LEFT:
            case SIT_POS_RIGHT:
              if (tab_bounds.origin.y + tab_bounds.size.height / 2 > y)
                return children;
              break;

            default:
              g_assert_not_reached ();
              break;
            }

          last_child = children->next;
        }
    }

  return last_child;
}

static void
tab_drag_begin (SitNotebook     *notebook,
                SitNotebookPage *page)
{
  sit_widget_add_css_class (page->tab_widget, "dnd");
}

/* This function undoes the reparenting that happens both when drag_surface
 * is shown for reordering and when the DnD icon is shown for detaching
 */
static void
tab_drag_end (SitNotebook     *notebook,
              SitNotebookPage *page)
{
  if (!NOTEBOOK_IS_TAB_LABEL_PARENT (notebook, page))
    {
      g_object_ref (page->tab_label);
      sit_box_remove (SIT_BOX (sit_widget_get_parent (page->tab_label)), page->tab_label);
      sit_widget_set_parent (page->tab_label, page->tab_widget);
      g_object_unref (page->tab_label);
    }

  sit_widget_remove_css_class (page->tab_widget, "dnd");
}

static void
sit_notebook_stop_reorder (SitNotebook *notebook)
{
  SitNotebookPage *page;

  if (notebook->operation == DRAG_OPERATION_DETACH)
    page = notebook->detached_tab;
  else
    page = notebook->cur_page;

  if (!page || !page->tab_label)
    return;

  notebook->pressed_button = 0;

  if (page->reorderable || page->detachable)
    {
      if (notebook->operation == DRAG_OPERATION_REORDER)
        {
          int old_page_num, page_num, i;
          GList *element;

          element = get_drop_position (notebook);
          old_page_num = g_list_position (notebook->children, notebook->focus_tab);
          page_num = reorder_tab (notebook, element, notebook->focus_tab);
          sit_notebook_child_reordered (notebook, page);

          if (notebook->has_scrolled || old_page_num != page_num)
            {
              for (element = notebook->children, i = 0; element; element = element->next, i++)
                {
                  if (MIN (old_page_num, page_num) <= i && i <= MAX (old_page_num, page_num))
                    g_object_notify (G_OBJECT (element->data), "position");
                }
              g_signal_emit (notebook,
                             notebook_signals[PAGE_REORDERED], 0,
                             page->child, page_num);
            }
        }

      notebook->has_scrolled = FALSE;

      tab_drag_end (notebook, page);

      notebook->operation = DRAG_OPERATION_NONE;

      if (notebook->dnd_timer)
        {
          g_source_remove (notebook->dnd_timer);
          notebook->dnd_timer = 0;
        }

      sit_widget_queue_allocate (SIT_WIDGET (notebook));
    }
}

static void
sit_notebook_gesture_released (SitGestureClick *gesture,
                               int              n_press,
                               double           x,
                               double           y,
                               gpointer         user_data)
{
  SitNotebook *notebook = user_data;
  SitEventSequence *sequence;
  SitEvent *event;
  guint button;

  sequence = sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (gesture));
  button = sit_gesture_single_get_current_button (SIT_GESTURE_SINGLE (gesture));
  event = sit_gesture_get_last_event (SIT_GESTURE (gesture), sequence);

  if (!event)
    return;

  if (notebook->pressed_button != button)
    return;

  if (notebook->operation == DRAG_OPERATION_REORDER &&
      notebook->cur_page &&
      notebook->cur_page->reorderable)
    sit_notebook_stop_reorder (notebook);

  stop_scrolling (notebook);
}

static void
sit_notebook_gesture_cancel (SitGestureClick  *gesture,
                             SitEventSequence *sequence,
                             SitNotebook      *notebook)
{
  sit_notebook_stop_reorder (notebook);
  stop_scrolling (notebook);
}

static SitNotebookPointerPosition
get_pointer_position (SitNotebook *notebook)
{
  SitWidget *widget = SIT_WIDGET (notebook);
  graphene_rect_t area;
  int width, height;
  gboolean is_rtl;

  if (!notebook->scrollable)
    return POINTER_BETWEEN;

  sit_notebook_get_tab_area_position (notebook, &area);
  width = area.size.width;
  height = area.size.height;

  if (notebook->tab_pos == SIT_POS_TOP ||
      notebook->tab_pos == SIT_POS_BOTTOM)
    {
      int x = notebook->mouse_x;

      is_rtl = sit_widget_get_direction (widget) == SIT_TEXT_DIR_RTL;

      if (x > width - SCROLL_THRESHOLD)
        return (is_rtl) ? POINTER_BEFORE : POINTER_AFTER;
      else if (x < SCROLL_THRESHOLD)
        return (is_rtl) ? POINTER_AFTER : POINTER_BEFORE;
      else
        return POINTER_BETWEEN;
    }
  else
    {
      int y = notebook->mouse_y;

      if (y > height - SCROLL_THRESHOLD)
        return POINTER_AFTER;
      else if (y < SCROLL_THRESHOLD)
        return POINTER_BEFORE;
      else
        return POINTER_BETWEEN;
    }
}

static gboolean
scroll_notebook_timer (gpointer data)
{
  SitNotebook *notebook = SIT_NOTEBOOK (data);
  SitNotebookPointerPosition pointer_position;
  GList *element, *first_tab;

  pointer_position = get_pointer_position (notebook);

  element = get_drop_position (notebook);
  reorder_tab (notebook, element, notebook->focus_tab);
  first_tab = sit_notebook_search_page (notebook, notebook->first_tab,
                                        (pointer_position == POINTER_BEFORE) ? STEP_PREV : STEP_NEXT,
                                        TRUE);
  if (first_tab && notebook->cur_page)
    {
      notebook->first_tab = first_tab;

      sit_widget_queue_allocate (notebook->tabs_widget);
    }

  return TRUE;
}

static gboolean
check_threshold (SitNotebook *notebook,
                 int          current_x,
                 int          current_y)
{
  int dnd_threshold;
  graphene_rect_t rectangle;
  SitSettings *settings;

  settings = sit_widget_get_settings (SIT_WIDGET (notebook));
  g_object_get (G_OBJECT (settings), "sit-dnd-drag-threshold", &dnd_threshold, NULL);

  /* we want a large threshold */
  dnd_threshold *= DND_THRESHOLD_MULTIPLIER;

  sit_notebook_get_tab_area_position (notebook, &rectangle);
  graphene_rect_inset (&rectangle, -dnd_threshold, -dnd_threshold);

  /* The negation here is important! */
  return !graphene_rect_contains_point (&rectangle, &(graphene_point_t){current_x, current_y});
}

static void
sit_notebook_motion (SitEventController *controller,
                     double              x,
                     double              y,
                     gpointer            user_data)
{
  SitWidget *widget = SIT_WIDGET (user_data);
  SitNotebook *notebook = SIT_NOTEBOOK (widget);
  SitNotebookPage *page;
  guint state;

  page = notebook->cur_page;
  if (!page)
    return;

  state = sit_event_controller_get_current_event_state (controller);

  if (!(state & SIT_BUTTON1_MASK) &&
      notebook->pressed_button != 0)
    {
      sit_notebook_stop_reorder (notebook);
      stop_scrolling (notebook);
    }

  notebook->mouse_x = x;
  notebook->mouse_y = y;

  if (notebook->pressed_button == 0)
    return;

  if (page->detachable &&
      check_threshold (notebook, notebook->mouse_x, notebook->mouse_y))
    {
      SitSurface *surface;
      SitDevice *device;
      SitContentProvider *content;
      SitDragOperation *drag;
      SitPaintable *paintable;

      notebook->detached_tab = notebook->cur_page;

      surface = sit_native_get_surface (sit_widget_get_native (SIT_WIDGET (notebook)));
      device = sit_event_controller_get_current_event_device (controller);

      content = sit_content_provider_new_union ((SitContentProvider *[2]) {
                                                  sit_notebook_root_content_new (notebook),
                                                  sit_content_provider_new_typed (SIT_TYPE_NOTEBOOK_PAGE, notebook->cur_page)
                                                }, 2);
      drag = sit_drag_operation_begin (surface, device, content, SIT_ACTION_MOVE, notebook->drag_begin_x, notebook->drag_begin_y);
      g_object_unref (content);

      g_signal_connect (drag, "dnd-finished", G_CALLBACK (sit_notebook_dnd_finished_cb), notebook);
      g_signal_connect (drag, "cancel", G_CALLBACK (sit_notebook_drag_cancel_cb), notebook);

      paintable = sit_widget_paintable_new (notebook->detached_tab->tab_widget);
      sit_drag_icon_set_from_paintable (drag, paintable, -2, -2);
      g_object_unref (paintable);

      if (notebook->dnd_timer)
        {
          g_source_remove (notebook->dnd_timer);
          notebook->dnd_timer = 0;
        }

      notebook->operation = DRAG_OPERATION_DETACH;
      tab_drag_end (notebook, notebook->cur_page);

      g_object_set_data (G_OBJECT (drag), "sit-notebook-drag-origin", notebook);

      g_object_unref (drag);

      return;
    }

  if (page->reorderable &&
      (notebook->operation == DRAG_OPERATION_REORDER ||
       sit_drag_check_threshold_double (widget,
                                        notebook->drag_begin_x,
                                        notebook->drag_begin_y,
                                        notebook->mouse_x,
                                        notebook->mouse_y)))
    {
      SitNotebookPointerPosition pointer_position = get_pointer_position (notebook);

      if (pointer_position != POINTER_BETWEEN &&
          sit_notebook_show_arrows (notebook))
        {
          /* scroll tabs */
          if (!notebook->dnd_timer)
            {
              notebook->has_scrolled = TRUE;
              notebook->dnd_timer = g_timeout_add (TIMEOUT_REPEAT * SCROLL_DELAY_FACTOR,
                                               scroll_notebook_timer,
                                               notebook);
              sit_source_set_static_name_by_id (notebook->dnd_timer, "[sit] scroll_notebook_timer");
            }
        }
      else
        {
          if (notebook->dnd_timer)
            {
              g_source_remove (notebook->dnd_timer);
              notebook->dnd_timer = 0;
            }
        }

      if (notebook->operation != DRAG_OPERATION_REORDER)
        {
          notebook->operation = DRAG_OPERATION_REORDER;
          tab_drag_begin (notebook, page);
        }
    }

  if (notebook->operation == DRAG_OPERATION_REORDER)
    sit_widget_queue_allocate (notebook->tabs_widget);
}

static void
update_arrow_state (SitNotebook *notebook)
{
  int i;
  gboolean is_rtl, left;

  is_rtl = sit_widget_get_direction (SIT_WIDGET (notebook)) == SIT_TEXT_DIR_RTL;

  for (i = 0; i < 4; i++)
    {
      gboolean sensitive = TRUE;

      if (notebook->arrow_widget[i] == NULL)
        continue;

      left = (ARROW_IS_LEFT (i) && !is_rtl) ||
             (!ARROW_IS_LEFT (i) && is_rtl);

      if (notebook->focus_tab &&
          !sit_notebook_search_page (notebook, notebook->focus_tab,
                                     left ? STEP_PREV : STEP_NEXT, TRUE))
        {
          sensitive = FALSE;
        }

      sit_widget_set_sensitive (notebook->arrow_widget[i], sensitive);
    }
}

static void
sit_notebook_state_flags_changed (SitWidget     *widget,
                                  SitStateFlags  previous_state)
{
  if (!sit_widget_is_sensitive (widget))
    stop_scrolling (SIT_NOTEBOOK (widget));
}

static void
sit_notebook_arrow_drag_enter (SitDropControllerMotion *motion,
                               double                   x,
                               double                   y,
                               SitNotebook             *notebook)
{
  SitWidget *arrow_widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (motion));
  guint arrow;

  for (arrow = 0; arrow < 4; arrow++)
    {
      if (notebook->arrow_widget[arrow] == arrow_widget)
        break;
    }

  g_assert (arrow != ARROW_NONE);

  notebook->click_child = arrow;
  sit_notebook_set_scroll_timer (notebook);
}

static void
sit_notebook_arrow_drag_leave (SitDropTarget *target,
                               SitDropOperation       *drop,
                               SitNotebook   *notebook)
{
  stop_scrolling (notebook);
}

static void
update_arrow_nodes (SitNotebook *notebook)
{
  gboolean arrow[4];
  const char *up_icon_name;
  const char *down_icon_name;
  int i;

  if (notebook->tab_pos == SIT_POS_LEFT ||
      notebook->tab_pos == SIT_POS_RIGHT)
    {
      up_icon_name = "pan-down-symbolic";
      down_icon_name = "pan-up-symbolic";
    }
  else if (sit_widget_get_direction (SIT_WIDGET (notebook)) == SIT_TEXT_DIR_LTR)
    {
      up_icon_name = "pan-end-symbolic";
      down_icon_name = "pan-start-symbolic";
    }
  else
    {
      up_icon_name = "pan-start-symbolic";
      down_icon_name = "pan-end-symbolic";
    }

  arrow[0] = TRUE;
  arrow[1] = FALSE;
  arrow[2] = FALSE;
  arrow[3] = TRUE;

  for (i = 0; i < 4; i++)
    {
      if (notebook->scrollable && arrow[i])
        {
          if (notebook->arrow_widget[i] == NULL)
            {
              SitWidget *next_widget;
              SitEventController *controller;

              switch (i)
                {
                case 0:
                  if (notebook->arrow_widget[1])
                    {
                      next_widget = notebook->arrow_widget[1];
                      break;
                    }
                  G_GNUC_FALLTHROUGH;
                case 1:
                  if (notebook->children)
                    {
                      SitNotebookPage *page = notebook->children->data;
                      next_widget = page->tab_widget;
                      break;
                    }
                  if (notebook->arrow_widget[2])
                    {
                      next_widget = notebook->arrow_widget[2];
                      break;
                    }
                  G_GNUC_FALLTHROUGH;
                case 2:
                  if (notebook->arrow_widget[3])
                    {
                      next_widget = notebook->arrow_widget[3];
                      break;
                    }
                  G_GNUC_FALLTHROUGH;
                case 3:
                  next_widget = NULL;
                  break;

                default:
                  g_assert_not_reached ();
                  next_widget = NULL;
                  break;
                }

              notebook->arrow_widget[i] = g_object_new (SIT_TYPE_BUTTON,
                                                        "css-name", "arrow",
                                                        NULL);
              controller = sit_drop_controller_motion_new ();
              g_signal_connect (controller, "enter", G_CALLBACK (sit_notebook_arrow_drag_enter), notebook);
              g_signal_connect (controller, "leave", G_CALLBACK (sit_notebook_arrow_drag_leave), notebook);
              sit_widget_add_controller (notebook->arrow_widget[i], controller);

              if (i == ARROW_LEFT_BEFORE || i == ARROW_LEFT_AFTER)
                {
                  sit_widget_add_css_class (notebook->arrow_widget[i], "down");
                  sit_widget_insert_after (notebook->arrow_widget[i], notebook->tabs_widget, next_widget);
                }
              else
                {
                  sit_widget_add_css_class (notebook->arrow_widget[i], "up");
                  sit_widget_insert_before (notebook->arrow_widget[i], notebook->tabs_widget, next_widget);
                }
           }

          if (i == ARROW_LEFT_BEFORE || i == ARROW_LEFT_AFTER)
            sit_button_set_icon_name (SIT_BUTTON (notebook->arrow_widget[i]), down_icon_name);
          else
            sit_button_set_icon_name (SIT_BUTTON (notebook->arrow_widget[i]), up_icon_name);

          if (i == ARROW_LEFT_BEFORE || i == ARROW_LEFT_AFTER)
            sit_accessible_update_property (SIT_ACCESSIBLE (notebook->arrow_widget[i]),
                                            SIT_ACCESSIBLE_PROPERTY_LABEL, _("Previous tab"),
                                            -1);
          else
            sit_accessible_update_property (SIT_ACCESSIBLE (notebook->arrow_widget[i]),
                                            SIT_ACCESSIBLE_PROPERTY_LABEL, _("Next tab"),
                                            -1);
        }
      else
        {
          g_clear_pointer (&notebook->arrow_widget[i], sit_widget_unparent);
        }
    }
}

static void
sit_notebook_direction_changed (SitWidget        *widget,
                                SitTextDirection  previous_direction)
{
  update_arrow_nodes (SIT_NOTEBOOK (widget));
}

static void
sit_notebook_dnd_finished_cb (SitDragOperation   *drag,
                              SitWidget *widget)
{
  SitNotebook *notebook = SIT_NOTEBOOK (widget);

  sit_notebook_stop_reorder (notebook);

  if (notebook->rootwindow_drop)
    {
      SitNotebook *dest_notebook = NULL;

      g_signal_emit (notebook, notebook_signals[CREATE_WINDOW], 0,
                     notebook->detached_tab->child, &dest_notebook);

      if (dest_notebook)
        do_detach_tab (notebook, dest_notebook, notebook->detached_tab->child);

      notebook->rootwindow_drop = FALSE;
    }
  else if (notebook->detached_tab)
    {
      sit_notebook_switch_page (notebook, notebook->detached_tab);
    }

  notebook->operation = DRAG_OPERATION_NONE;
}

static SitNotebook *
sit_notebook_create_window (SitNotebook *notebook,
                            SitWidget   *page)
{
  return NULL;
}

static void
sit_notebook_drag_cancel_cb (SitDragOperation             *drag,
                             SitDragCancelReason  reason,
                             SitWidget           *widget)
{
  SitNotebook *notebook = SIT_NOTEBOOK (widget);

  notebook->rootwindow_drop = FALSE;

  if (reason == SIT_DRAG_CANCEL_NO_TARGET)
    {
      SitNotebook *dest_notebook = NULL;

      g_signal_emit (notebook, notebook_signals[CREATE_WINDOW], 0,
                     notebook->detached_tab->child, &dest_notebook);

      if (dest_notebook)
        do_detach_tab (notebook, dest_notebook, notebook->detached_tab->child);
    }
}

static gboolean
sit_notebook_switch_page_timeout (gpointer data)
{
  SitNotebook *notebook = SIT_NOTEBOOK (data);
  SitNotebookPage *switch_page;

  notebook->switch_page_timer = 0;

  switch_page = notebook->switch_page;
  notebook->switch_page = NULL;

  if (switch_page)
    {
      /* FIXME: hack, we don't want the
       * focus to move from the source widget
       */
      notebook->child_has_focus = FALSE;
      sit_notebook_switch_focus_tab (notebook,
                                     g_list_find (notebook->children,
                                                  switch_page));
    }

  return FALSE;
}

static gboolean
sit_notebook_can_drag_from (SitNotebook     *self,
                            SitNotebook     *other,
                            SitNotebookPage *page)
{
  /* always allow dragging inside self */
  if (self == other)
    return TRUE;

  /* if the groups don't match, fail */
  if (self->group == 0 ||
      self->group != other->group)
    return FALSE;

  /* Check that the dragged page is not a parent of the notebook
   * being dragged into */
  if (SIT_WIDGET (self) == page->child ||
      sit_widget_is_ancestor (SIT_WIDGET (self), SIT_WIDGET (page->child)) ||
      SIT_WIDGET (self) == page->tab_label ||
      sit_widget_is_ancestor (SIT_WIDGET (self), SIT_WIDGET (page->tab_label)))
    return FALSE;

  return TRUE;
}

static SitDragAction
sit_notebook_drag_motion (SitDropTarget *dest,
                          double         x,
                          double         y,
                          SitNotebook   *notebook)
{
  SitDragOperation *drag = sit_drop_operation_get_drag (sit_drop_target_get_current_drop (dest));
  SitNotebook *source;

  notebook->mouse_x = x;
  notebook->mouse_y = y;

  if (!drag)
    return 0;

  source = SIT_NOTEBOOK (g_object_get_data (G_OBJECT (drag), "sit-notebook-drag-origin"));
  g_assert (source->cur_page != NULL);

  if (!sit_notebook_can_drag_from (notebook, source, source->cur_page))
    return 0;

  return SIT_ACTION_MOVE;
}

static gboolean
sit_notebook_drag_drop (SitDropTarget *dest,
                        const GValue  *value,
                        double         x,
                        double         y,
                        SitNotebook   *self)
{
  SitDragOperation *drag = sit_drop_operation_get_drag (sit_drop_target_get_current_drop (dest));
  SitNotebook *source;
  SitNotebookPage *page = g_value_get_object (value);

  source = drag ? g_object_get_data (G_OBJECT (drag), "sit-notebook-drag-origin") : NULL;

  if (!source || !sit_notebook_can_drag_from (self, source, source->cur_page))
    return FALSE;

  self->mouse_x = x;
  self->mouse_y = y;

  do_detach_tab (source, self, page->child);

  return TRUE;
}

/**
 * sit_notebook_detach_tab:
 * @notebook: a `SitNotebook`
 * @child: a child
 *
 * Removes the child from the notebook.
 *
 * This function is very similar to [method@Sit.Notebook.remove_page],
 * but additionally informs the notebook that the removal
 * is happening as part of a tab DND operation, which should
 * not be cancelled.
 */
void
sit_notebook_detach_tab (SitNotebook *notebook,
                         SitWidget   *child)
{
  notebook->remove_in_detach = TRUE;
  sit_notebook_remove (notebook, child);
  notebook->remove_in_detach = FALSE;
}

static void
do_detach_tab (SitNotebook *from,
               SitNotebook *to,
               SitWidget   *child)
{
  SitWidget *tab_label, *menu_label;
  gboolean tab_expand, tab_fill, reorderable, detachable;
  GList *element;
  int page_num;
  SitNotebookPage *page;

  menu_label = sit_notebook_get_menu_label (from, child);

  if (menu_label)
    g_object_ref (menu_label);

  tab_label = sit_notebook_get_tab_label (from, child);

  if (tab_label)
    g_object_ref (tab_label);

  g_object_ref (child);

  page = sit_notebook_get_page (from, child);
  g_object_get (page,
                "tab-expand", &tab_expand,
                "tab-fill", &tab_fill,
                "reorderable", &reorderable,
                "detachable", &detachable,
                NULL);

  sit_notebook_detach_tab (from, child);

  element = get_drop_position (to);
  page_num = g_list_position (to->children, element);
  sit_notebook_insert_page_menu (to, child, tab_label, menu_label, page_num);

  page = sit_notebook_get_page (to, child);
  g_object_set (page,
                "tab-expand", tab_expand,
                "tab-fill", tab_fill,
                "reorderable", reorderable,
                "detachable", detachable,
                NULL);

  if (child)
    g_object_unref (child);

  if (tab_label)
    g_object_unref (tab_label);

  if (menu_label)
    g_object_unref (menu_label);

  sit_notebook_set_current_page (to, page_num);
}

/* Private methods:
 *
 * sit_notebook_remove
 * sit_notebook_focus
 * sit_notebook_set_focus_child
 */
static void
sit_notebook_remove (SitNotebook *notebook,
                     SitWidget   *widget)
{
  SitNotebookPage *page;
  GList *children, *list;
  int page_num = 0;

  children = notebook->children;
  while (children)
    {
      page = children->data;

      if (page->child == widget)
        break;

      page_num++;
      children = children->next;
    }

  if (children == NULL)
    return;

  g_object_ref (widget);

  list = children->next;
  sit_notebook_real_remove (notebook, children);

  while (list)
    {
      g_object_notify (G_OBJECT (list->data), "position");
      list = list->next;
    }

  g_signal_emit (notebook,
                 notebook_signals[PAGE_REMOVED],
                 0,
                 widget,
                 page_num);

  g_object_unref (widget);
}

static gboolean
focus_tabs_in (SitNotebook *notebook)
{
  if (notebook->show_tabs && sit_notebook_has_current_page (notebook))
    {
      sit_widget_grab_focus (SIT_WIDGET (notebook));
      sit_notebook_set_focus_child (SIT_WIDGET (notebook), NULL);
      sit_notebook_switch_focus_tab (notebook,
                                     g_list_find (notebook->children,
                                                  notebook->cur_page));

      return TRUE;
    }
  else
    return FALSE;
}

static gboolean
focus_tabs_move (SitNotebook     *notebook,
                 SitDirectionType direction,
                 int              search_direction)
{
  GList *new_page;

  new_page = sit_notebook_search_page (notebook, notebook->focus_tab,
                                       search_direction, TRUE);
  if (!new_page)
    {
      new_page = sit_notebook_search_page (notebook, NULL,
                                           search_direction, TRUE);
    }

  if (new_page)
    sit_notebook_switch_focus_tab (notebook, new_page);
  else
    sit_widget_error_bell (SIT_WIDGET (notebook));

  return TRUE;
}

static gboolean
focus_child_in (SitNotebook      *notebook,
                SitDirectionType  direction)
{
  if (notebook->cur_page)
    return sit_widget_child_focus (notebook->cur_page->child, direction);
  else
    return FALSE;
}

static gboolean
focus_action_in (SitNotebook      *notebook,
                 int               action,
                 SitDirectionType  direction)
{
  if (notebook->action_widget[action] &&
      sit_widget_get_visible (notebook->action_widget[action]))
    return sit_widget_child_focus (notebook->action_widget[action], direction);
  else
    return FALSE;
}

/* Focus in the notebook can either be on the pages, or on
 * the tabs or on the action_widgets.
 */
static gboolean
sit_notebook_focus (SitWidget        *widget,
                    SitDirectionType  direction)
{
  SitNotebook *notebook = SIT_NOTEBOOK (widget);
  SitWidget *old_focus_child;
  SitDirectionType effective_direction;
  int first_action;
  int last_action;

  gboolean widget_is_focus;

  if (notebook->tab_pos == SIT_POS_TOP ||
      notebook->tab_pos == SIT_POS_LEFT)
    {
      first_action = ACTION_WIDGET_START;
      last_action = ACTION_WIDGET_END;
    }
  else
    {
      first_action = ACTION_WIDGET_END;
      last_action = ACTION_WIDGET_START;
    }

  if (notebook->focus_out)
    {
      notebook->focus_out = FALSE; /* Clear this to catch the wrap-around case */
      return FALSE;
    }

  widget_is_focus = sit_widget_is_focus (widget);
  old_focus_child = sit_widget_get_focus_child (widget);
  if (old_focus_child)
    old_focus_child = sit_widget_get_focus_child (old_focus_child);

  effective_direction = get_effective_direction (notebook, direction);

  if (old_focus_child)          /* Focus on page child or action widget */
    {
      if (sit_widget_child_focus (old_focus_child, direction))
        return TRUE;

      if (old_focus_child == notebook->action_widget[ACTION_WIDGET_START])
        {
          switch ((guint) effective_direction)
            {
            case SIT_DIR_DOWN:
              return focus_child_in (notebook, SIT_DIR_TAB_FORWARD);
            case SIT_DIR_RIGHT:
              return focus_tabs_in (notebook);
            case SIT_DIR_LEFT:
              return FALSE;
            case SIT_DIR_UP:
              return FALSE;
            default:
              switch ((guint) direction)
                {
                case SIT_DIR_TAB_FORWARD:
                  if ((notebook->tab_pos == SIT_POS_RIGHT || notebook->tab_pos == SIT_POS_BOTTOM) &&
                      focus_child_in (notebook, direction))
                    return TRUE;
                  return focus_tabs_in (notebook);
                case SIT_DIR_TAB_BACKWARD:
                  return FALSE;
                default:
                  g_assert_not_reached ();
                  break;
                }
            }
        }
      else if (old_focus_child == notebook->action_widget[ACTION_WIDGET_END])
        {
          switch ((guint) effective_direction)
            {
            case SIT_DIR_DOWN:
              return focus_child_in (notebook, SIT_DIR_TAB_FORWARD);
            case SIT_DIR_RIGHT:
              return FALSE;
            case SIT_DIR_LEFT:
              return focus_tabs_in (notebook);
            case SIT_DIR_UP:
              return FALSE;
            default:
              switch ((guint) direction)
                {
                case SIT_DIR_TAB_FORWARD:
                  return FALSE;
                case SIT_DIR_TAB_BACKWARD:
                  if ((notebook->tab_pos == SIT_POS_TOP || notebook->tab_pos == SIT_POS_LEFT) &&
                      focus_child_in (notebook, direction))
                    return TRUE;
                  return focus_tabs_in (notebook);
                default:
                  g_assert_not_reached ();
                  break;
                }
            }
        }
      else
        {
          switch ((guint) effective_direction)
            {
            case SIT_DIR_TAB_BACKWARD:
            case SIT_DIR_UP:
              /* Focus onto the tabs */
              return focus_tabs_in (notebook);
            case SIT_DIR_DOWN:
            case SIT_DIR_LEFT:
            case SIT_DIR_RIGHT:
              return FALSE;
            case SIT_DIR_TAB_FORWARD:
              return focus_action_in (notebook, last_action, direction);
            default:
              break;
            }
        }
    }
  else if (widget_is_focus)     /* Focus was on tabs */
    {
      switch ((guint) effective_direction)
        {
        case SIT_DIR_TAB_BACKWARD:
              return focus_action_in (notebook, first_action, direction);
        case SIT_DIR_UP:
          return FALSE;
        case SIT_DIR_TAB_FORWARD:
          if (focus_child_in (notebook, SIT_DIR_TAB_FORWARD))
            return TRUE;
          return focus_action_in (notebook, last_action, direction);
        case SIT_DIR_DOWN:
          /* We use TAB_FORWARD rather than direction so that we focus a more
           * predictable widget for the user; users may be using arrow focusing
           * in this situation even if they don't usually use arrow focusing.
           */
          return focus_child_in (notebook, SIT_DIR_TAB_FORWARD);
        case SIT_DIR_LEFT:
          return focus_tabs_move (notebook, direction, STEP_PREV);
        case SIT_DIR_RIGHT:
          return focus_tabs_move (notebook, direction, STEP_NEXT);
        default:
          break;
        }
    }
  else /* Focus was not on widget */
    {
      switch ((guint) effective_direction)
        {
        case SIT_DIR_TAB_FORWARD:
        case SIT_DIR_DOWN:
          if (focus_action_in (notebook, first_action, direction))
            return TRUE;
          if (focus_tabs_in (notebook))
            return TRUE;
          if (focus_action_in (notebook, last_action, direction))
            return TRUE;
          if (focus_child_in (notebook, direction))
            return TRUE;
          return FALSE;
        case SIT_DIR_TAB_BACKWARD:
          if (focus_action_in (notebook, last_action, direction))
            return TRUE;
          if (focus_child_in (notebook, direction))
            return TRUE;
          if (focus_tabs_in (notebook))
            return TRUE;
          if (focus_action_in (notebook, first_action, direction))
            return TRUE;
          return FALSE;
        case SIT_DIR_UP:
        case SIT_DIR_LEFT:
        case SIT_DIR_RIGHT:
          return focus_child_in (notebook, direction);
        default:
          break;
        }
    }

  g_assert_not_reached ();
  return FALSE;
}

static gboolean
sit_notebook_grab_focus (SitWidget *widget)
{
  SitNotebook *notebook = SIT_NOTEBOOK (widget);

  if (notebook->show_tabs)
    return sit_widget_grab_focus_self (widget);
  else
    return sit_widget_grab_focus_child (widget);
}

static void
sit_notebook_set_focus_child (SitWidget *widget,
                              SitWidget *child)
{
  SitNotebook *notebook = SIT_NOTEBOOK (widget);
  SitWidget *page_child;
  SitWidget *toplevel;

  /* If the old focus widget was within a page of the notebook,
   * (child may either be NULL or not in this case), record it
   * for future use if we switch to the page with a mnemonic.
   */

  toplevel = SIT_WIDGET (sit_widget_get_root (widget));
  if (SIT_IS_WINDOW (toplevel))
    {
      page_child = sit_window_get_focus (SIT_WINDOW (toplevel));
      while (page_child)
        {
          if (sit_widget_get_parent (page_child) == widget)
            {
              GList *list = sit_notebook_find_child (notebook, page_child);
              if (list != NULL)
                {
                  SitNotebookPage *page = list->data;

                  if (page->last_focus_child)
                    g_object_remove_weak_pointer (G_OBJECT (page->last_focus_child), (gpointer *)&page->last_focus_child);

                  page->last_focus_child = sit_window_get_focus (SIT_WINDOW (toplevel));
                  g_object_add_weak_pointer (G_OBJECT (page->last_focus_child), (gpointer *)&page->last_focus_child);

                  break;
                }
            }

          page_child = sit_widget_get_parent (page_child);
        }
    }

  if (child)
    {
      g_return_if_fail (SIT_IS_WIDGET (child));

      notebook->child_has_focus = TRUE;
      if (!notebook->focus_tab)
        {
          GList *children;
          SitNotebookPage *page;

          children = notebook->children;
          while (children)
            {
              page = children->data;
              if (page->child == child || page->tab_label == child)
                sit_notebook_switch_focus_tab (notebook, children);
              children = children->next;
            }
        }
    }
  else
    notebook->child_has_focus = FALSE;

  SIT_WIDGET_CLASS (sit_notebook_parent_class)->set_focus_child (widget, child);
}

/* Private SitNotebook Methods:
 *
 * sit_notebook_real_insert_page
 */
static void
page_visible_cb (SitWidget  *child,
                 GParamSpec *arg,
                 gpointer    data)
{
  SitNotebook *notebook = SIT_NOTEBOOK (data);
  GList *list = sit_notebook_find_child (notebook, SIT_WIDGET (child));
  SitNotebookPage *page = list->data;
  GList *next = NULL;

  if (notebook->menu && page->menu_label)
    {
      SitWidget *parent = sit_widget_get_parent (page->menu_label);
      if (parent)
        sit_widget_set_visible (parent, sit_widget_get_visible (child));
    }

  sit_widget_set_visible (page->tab_widget, sit_widget_get_visible (child));

  if (notebook->cur_page == page)
    {
      if (!sit_widget_get_visible (child))
        {
          list = g_list_find (notebook->children, notebook->cur_page);
          if (list)
            {
              next = sit_notebook_search_page (notebook, list, STEP_NEXT, TRUE);
              if (!next)
                next = sit_notebook_search_page (notebook, list, STEP_PREV, TRUE);
            }

          if (next)
            sit_notebook_switch_page (notebook, SIT_NOTEBOOK_PAGE_FROM_LIST (next));
        }
      sit_widget_set_visible (notebook->header_widget, notebook->show_tabs && sit_notebook_has_current_page (notebook));
    }

  if (!sit_notebook_has_current_page (notebook) && sit_widget_get_visible (child))
    {
      sit_notebook_switch_page (notebook, page);
      /* focus_tab is set in the switch_page method */
      sit_notebook_switch_focus_tab (notebook, notebook->focus_tab);
    }
}

static void
measure_tab (SitGizmo       *gizmo,
             SitOrientation  orientation,
             int             for_size,
             int            *minimum,
             int            *natural,
             int            *minimum_baseline,
             int            *natural_baseline)
{
  SitNotebook *notebook = g_object_get_data (G_OBJECT (gizmo), "notebook");
  GList *l;
  SitNotebookPage *page = NULL;

  for (l = notebook->children; l; l = l->next)
    {
      SitNotebookPage *p = SIT_NOTEBOOK_PAGE_FROM_LIST (l);
      if (p->tab_widget == SIT_WIDGET (gizmo))
        {
          page = p;
          break;
        }
    }

  g_assert (page != NULL);

  sit_widget_measure (page->tab_label,
                      orientation,
                      for_size,
                      minimum, natural,
                      minimum_baseline, natural_baseline);
}

static void
allocate_tab (SitGizmo *gizmo,
              int       width,
              int       height,
              int       baseline)
{
  SitNotebook *notebook = g_object_get_data (G_OBJECT (gizmo), "notebook");
  GList *l;
  SitNotebookPage *page = NULL;
  SitAllocation child_allocation;

  for (l = notebook->children; l; l = l->next)
    {
      SitNotebookPage *p = SIT_NOTEBOOK_PAGE_FROM_LIST (l);
      if (p->tab_widget == SIT_WIDGET (gizmo))
        {
          page = p;
          break;
        }
    }

  g_assert (page != NULL);

  child_allocation = (SitAllocation) {0, 0, width, height};

  if (!page->fill)
    {
      if (notebook->tab_pos == SIT_POS_TOP || notebook->tab_pos == SIT_POS_BOTTOM)
        {
          sit_widget_measure (page->tab_label, SIT_ORIENTATION_HORIZONTAL, height,
                              NULL, &child_allocation.width, NULL, NULL);
          if (child_allocation.width > width)
            child_allocation.width = width;
          else
            child_allocation.x += (width - child_allocation.width) / 2;

        }
      else
        {
          sit_widget_measure (page->tab_label, SIT_ORIENTATION_VERTICAL, width,
                              NULL, &child_allocation.height, NULL, NULL);

          if (child_allocation.height > height)
            child_allocation.height = height;
          else
            child_allocation.y += (height - child_allocation.height) / 2;
        }
    }

  sit_widget_size_allocate (page->tab_label, &child_allocation, baseline);
}

static void
sit_notebook_tab_drop_enter (SitEventController *controller,
                             double              x,
                             double              y,
                             SitNotebookPage    *page)
{
  SitWidget *widget = sit_event_controller_get_widget (controller);
  SitNotebook *notebook = g_object_get_data (G_OBJECT (widget), "notebook");

  g_assert (!notebook->switch_page_timer);

  notebook->switch_page = page;

  notebook->switch_page_timer = g_timeout_add (TIMEOUT_EXPAND, sit_notebook_switch_page_timeout, notebook);
  sit_source_set_static_name_by_id (notebook->switch_page_timer, "[sit] sit_notebook_switch_page_timeout");
}

static void
sit_notebook_tab_drop_leave (SitEventController *controller,
                             SitNotebookPage    *page)
{
  SitWidget *widget = sit_event_controller_get_widget (controller);
  SitNotebook *notebook = g_object_get_data (G_OBJECT (widget), "notebook");

  g_clear_handle_id (&notebook->switch_page_timer, g_source_remove);
}

static int
sit_notebook_insert_notebook_page (SitNotebook *notebook,
                                   SitNotebookPage *page,
                                   int position)
{
  int nchildren;
  GList *list;
  SitWidget *sibling;
  SitEventController *controller;
  SitStackPage *stack_page;

  nchildren = g_list_length (notebook->children);
  if ((position < 0) || (position > nchildren))
    position = nchildren;

  notebook->children = g_list_insert (notebook->children, g_object_ref (page), position);

  if (position < nchildren)
    sibling = SIT_NOTEBOOK_PAGE_FROM_LIST (g_list_nth (notebook->children, position))->tab_widget;
  else if (notebook->arrow_widget[ARROW_LEFT_AFTER])
    sibling = notebook->arrow_widget[ARROW_LEFT_AFTER];
  else
  sibling = notebook->arrow_widget[ARROW_RIGHT_AFTER];

  page->tab_widget = sit_gizmo_new_with_role ("tab",
                                              SIT_ACCESSIBLE_ROLE_TAB,
                                              measure_tab,
                                              allocate_tab,
                                              NULL,
                                              NULL,
                                              NULL,
                                              NULL);
  g_object_set_data (G_OBJECT (page->tab_widget), "notebook", notebook);
  sit_widget_insert_before (page->tab_widget, notebook->tabs_widget, sibling);
  controller = sit_drop_controller_motion_new ();
  g_signal_connect (controller, "enter", G_CALLBACK (sit_notebook_tab_drop_enter), page);
  g_signal_connect (controller, "leave", G_CALLBACK (sit_notebook_tab_drop_leave), page);
  sit_widget_add_controller (page->tab_widget, controller);

  page->expand = FALSE;
  page->fill = TRUE;

  if (notebook->menu)
    sit_notebook_menu_item_create (notebook, page);

  sit_stack_add_named (SIT_STACK (notebook->stack_widget), page->child, NULL);

  if (page->tab_label)
    {
      sit_widget_set_parent (page->tab_label, page->tab_widget);
      sit_accessible_update_relation (SIT_ACCESSIBLE (page->tab_widget),
                                      SIT_ACCESSIBLE_RELATION_LABELLED_BY, page->tab_label, NULL,
                                      -1);
      g_object_set_data (G_OBJECT (page->tab_label), "notebook", notebook);
    }

  stack_page = sit_stack_get_page (SIT_STACK (notebook->stack_widget), page->child);
  sit_accessible_update_relation (SIT_ACCESSIBLE (page->tab_widget),
                                  SIT_ACCESSIBLE_RELATION_CONTROLS, stack_page, NULL,
                                  -1);
  sit_accessible_update_relation (SIT_ACCESSIBLE (stack_page),
                                  SIT_ACCESSIBLE_RELATION_LABELLED_BY, page->tab_widget, NULL,
                                  -1);

  sit_accessible_update_state (SIT_ACCESSIBLE (page->tab_widget),
                               SIT_ACCESSIBLE_STATE_SELECTED, FALSE,
                               -1);

  sit_notebook_update_labels (notebook);

  if (!notebook->first_tab)
    notebook->first_tab = notebook->children;

  if (page->tab_label)
    {
      sit_widget_set_visible (page->tab_label,
                              notebook->show_tabs && sit_widget_get_visible (page->child));

    page->mnemonic_activate_signal =
      g_signal_connect (page->tab_label,
                        "mnemonic-activate",
                        G_CALLBACK (sit_notebook_mnemonic_activate_switch_page),
                        notebook);
    }

  page->notify_visible_handler = g_signal_connect (page->child, "notify::visible",
                                                   G_CALLBACK (page_visible_cb), notebook);

  g_signal_emit (notebook, notebook_signals[PAGE_ADDED], 0, page->child, position);

  if (!sit_notebook_has_current_page (notebook))
    {
      sit_notebook_switch_page (notebook, page);
      /* focus_tab is set in the switch_page method */
      sit_notebook_switch_focus_tab (notebook, notebook->focus_tab);
    }

  g_object_notify (G_OBJECT (page), "tab-expand");
  g_object_notify (G_OBJECT (page), "tab-fill");
  g_object_notify (G_OBJECT (page), "tab-label");
  g_object_notify (G_OBJECT (page), "menu-label");

  list = g_list_nth (notebook->children, position);
  while (list)
    {
      g_object_notify (G_OBJECT (list->data), "position");
      list = list->next;
    }

  update_arrow_state (notebook);

  if (notebook->pages)
    g_list_model_items_changed (notebook->pages, position, 0, 1);

  /* The page-added handler might have reordered the pages, re-get the position */
  return sit_notebook_page_num (notebook, page->child);
}

static int
sit_notebook_real_insert_page (SitNotebook *notebook,
                               SitWidget   *child,
                               SitWidget   *tab_label,
                               SitWidget   *menu_label,
                               int          position)
{
  SitNotebookPage *page;
  int ret;

  page = g_object_new (SIT_TYPE_NOTEBOOK_PAGE,
                       "child", child,
                       "tab", tab_label,
                       "menu", menu_label,
                       NULL);

  ret = sit_notebook_insert_notebook_page (notebook, page, position);

  g_object_unref (page);

  return ret;
}

static gboolean
sit_notebook_timer (SitNotebook *notebook)
{
  gboolean retval = FALSE;

  if (notebook->timer)
    {
      sit_notebook_do_arrow (notebook, notebook->click_child);

      if (notebook->need_timer)
        {
          notebook->need_timer = FALSE;
          notebook->timer = g_timeout_add (TIMEOUT_REPEAT * SCROLL_DELAY_FACTOR,
                                       (GSourceFunc) sit_notebook_timer,
                                       notebook);
          sit_source_set_static_name_by_id (notebook->timer, "[sit] sit_notebook_timer");
        }
      else
        retval = TRUE;
    }

  return retval;
}

static void
sit_notebook_set_scroll_timer (SitNotebook *notebook)
{
  if (!notebook->timer)
    {
      notebook->timer = g_timeout_add (TIMEOUT_INITIAL,
                                   (GSourceFunc) sit_notebook_timer,
                                   notebook);
      sit_source_set_static_name_by_id (notebook->timer, "[sit] sit_notebook_timer");
      notebook->need_timer = TRUE;
    }
}

static int
sit_notebook_page_compare (gconstpointer a,
                           gconstpointer b)
{
  return (((SitNotebookPage *) a)->child != b);
}

static GList*
sit_notebook_find_child (SitNotebook *notebook,
                         SitWidget   *child)
{
  return g_list_find_custom (notebook->children,
                             child,
                             sit_notebook_page_compare);
}

static void
sit_notebook_remove_tab_label (SitNotebook     *notebook,
                               SitNotebookPage *page)
{
  if (page->tab_label)
    {
      if (page->mnemonic_activate_signal)
        g_signal_handler_disconnect (page->tab_label,
                                     page->mnemonic_activate_signal);
      page->mnemonic_activate_signal = 0;

      if (sit_widget_get_native (page->tab_label) != sit_widget_get_native (SIT_WIDGET (notebook)) ||
          !NOTEBOOK_IS_TAB_LABEL_PARENT (notebook, page))
        {
          SitWidget *parent;

          /* we hit this condition during dnd of a detached tab */
          parent = sit_widget_get_parent (page->tab_label);
          if (SIT_IS_WINDOW (parent))
            sit_box_remove (SIT_BOX (parent), page->tab_label);
          else
            sit_widget_unparent (page->tab_label);
        }
      else
        {
          sit_widget_unparent (page->tab_label);
        }

      g_clear_object (&page->tab_label);
    }
}

static void
sit_notebook_real_remove (SitNotebook *notebook,
                          GList       *list)
{
  SitNotebookPage *page;
  GList * next_list;
  int need_resize = FALSE;
  SitWidget *tab_label;
  gboolean destroying;
  int position;

  page = list->data;

  destroying = sit_widget_in_destruction (SIT_WIDGET (notebook));

  next_list = sit_notebook_search_page (notebook, list, STEP_NEXT, TRUE);
  if (!next_list)
    next_list = sit_notebook_search_page (notebook, list, STEP_PREV, TRUE);

  notebook->children = g_list_remove_link (notebook->children, list);

  if (notebook->cur_page == list->data)
    {
      notebook->cur_page = NULL;
      if (next_list && !destroying)
        sit_notebook_switch_page (notebook, SIT_NOTEBOOK_PAGE_FROM_LIST (next_list));
      if (notebook->operation == DRAG_OPERATION_REORDER && !notebook->remove_in_detach)
        sit_notebook_stop_reorder (notebook);
    }

  if (notebook->detached_tab == list->data)
    notebook->detached_tab = NULL;

  if (notebook->switch_page == page)
    notebook->switch_page = NULL;

  if (list == notebook->first_tab)
    notebook->first_tab = next_list;
  if (list == notebook->focus_tab && !destroying)
    sit_notebook_switch_focus_tab (notebook, next_list);

  position = g_list_index (notebook->children, page);

  g_signal_handler_disconnect (page->child, page->notify_visible_handler);

  if (sit_widget_get_visible (page->child) &&
      sit_widget_get_visible (SIT_WIDGET (notebook)))
    need_resize = TRUE;

  sit_stack_remove (SIT_STACK (notebook->stack_widget), page->child);

  tab_label = page->tab_label;
  if (tab_label)
    {
      g_object_ref (tab_label);
      sit_notebook_remove_tab_label (notebook, page);
      if (destroying)
        sit_widget_unparent (tab_label);
      g_object_unref (tab_label);
    }

  if (notebook->menu)
    {
      SitWidget *parent = sit_widget_get_parent (page->menu_label);

      if (parent)
        sit_notebook_menu_label_unparent (parent);
      sit_popover_set_child (SIT_POPOVER (notebook->menu), NULL);

      sit_widget_queue_resize (notebook->menu);
    }

  g_list_free (list);

  if (page->last_focus_child)
    {
      g_object_remove_weak_pointer (G_OBJECT (page->last_focus_child), (gpointer *)&page->last_focus_child);
      page->last_focus_child = NULL;
    }

  sit_widget_unparent (page->tab_widget);

  g_object_unref (page);

  sit_notebook_update_labels (notebook);
  if (need_resize)
    sit_widget_queue_resize (SIT_WIDGET (notebook));

  if (notebook->pages)
    g_list_model_items_changed (notebook->pages, position, 1, 0);
}

static void
sit_notebook_update_labels (SitNotebook *notebook)
{
  SitNotebookPage *page;
  GList *list;
  char string[32];
  int page_num = 1;

  if (!notebook->show_tabs && !notebook->menu)
    return;

  for (list = sit_notebook_search_page (notebook, NULL, STEP_NEXT, FALSE);
       list;
       list = sit_notebook_search_page (notebook, list, STEP_NEXT, FALSE))
    {
      const char *text;
      page = list->data;
      g_snprintf (string, sizeof (string), _("Page %u"), page_num++);
      if (page->tab_text)
        text = page->tab_text;
      else
        text = string;

      sit_accessible_update_property (SIT_ACCESSIBLE (page->tab_widget),
                                SIT_ACCESSIBLE_PROPERTY_LABEL, text,
                                -1);

      if (notebook->show_tabs)
        {
          if (page->default_tab)
            {
              if (!page->tab_label)
                {
                  page->tab_label = sit_label_new ("");
                  g_object_ref_sink (page->tab_label);
                  g_object_set_data (G_OBJECT (page->tab_label), "notebook", notebook);
                  sit_widget_set_parent (page->tab_label, page->tab_widget);
                }
              sit_label_set_text (SIT_LABEL (page->tab_label), text);
            }

          if (page->child && page->tab_label)
            sit_widget_set_visible (page->tab_label, sit_widget_get_visible (page->child));
        }

      if (notebook->menu && page->default_menu)
        {
          if (page->menu_text)
            text = page->menu_text;
          else if (SIT_IS_LABEL (page->tab_label))
            text = sit_label_get_text (SIT_LABEL (page->tab_label));
          else
            text = string;
          sit_label_set_text (SIT_LABEL (page->menu_label), text);
        }
    }
}

static GList *
sit_notebook_search_page (SitNotebook *notebook,
                          GList       *list,
                          int          direction,
                          gboolean     find_visible)
{
  SitNotebookPage *page = NULL;
  GList *old_list = NULL;

  if (list)
    page = list->data;

  if (!page || direction == STEP_NEXT)
    {
      if (list)
        {
          old_list = list;
          list = list->next;
        }
      else
        list = notebook->children;

      while (list)
        {
          page = list->data;
          if (direction == STEP_NEXT &&
              (!find_visible ||
               (sit_widget_get_visible (page->child) &&
                (!page->tab_label || NOTEBOOK_IS_TAB_LABEL_PARENT (notebook, page)))))
            return list;
          old_list = list;
          list = list->next;
        }
      list = old_list;
    }
  else
    {
      list = list->prev;
    }
  while (list)
    {
      page = list->data;
      if (direction == STEP_PREV &&
          (!find_visible ||
           (sit_widget_get_visible (page->child) &&
            (!page->tab_label || NOTEBOOK_IS_TAB_LABEL_PARENT (notebook, page)))))
        return list;
      list = list->prev;
    }
  return NULL;
}

static void
sit_notebook_snapshot_tabs (SitGizmo    *gizmo,
                            SitSnapshot *snapshot)
{
  SitWidget *widget = sit_widget_get_parent (SIT_WIDGET (gizmo));
  SitNotebook *notebook = SIT_NOTEBOOK (sit_widget_get_parent (widget));
  SitNotebookPage *page;
  GList *children;
  gboolean showarrow;
  int step = STEP_PREV;
  gboolean is_rtl;
  SitPositionType tab_pos;
  guint i;

  is_rtl = sit_widget_get_direction (widget) == SIT_TEXT_DIR_RTL;
  tab_pos = get_effective_tab_pos (notebook);
  showarrow = FALSE;

  if (!sit_notebook_has_current_page (notebook))
    return;

  if (!notebook->first_tab)
    notebook->first_tab = notebook->children;

  if (!NOTEBOOK_IS_TAB_LABEL_PARENT (notebook, notebook->cur_page) ||
      !sit_widget_get_mapped (notebook->cur_page->tab_label))
    {
      step = STEP_PREV;
    }
  else
    {
      switch (tab_pos)
        {
        case SIT_POS_TOP:
        case SIT_POS_BOTTOM:
          step = is_rtl ? STEP_PREV : STEP_NEXT;
          break;
        case SIT_POS_LEFT:
        case SIT_POS_RIGHT:
          step = STEP_PREV;
          break;
        default:
          g_assert_not_reached ();
          break;
        }
    }

  for (children = notebook->children; children; children = children->next)
    {
      page = children->data;

      if (!sit_widget_get_visible (page->child) ||
          page == notebook->detached_tab)
        continue;

      if (!sit_widget_get_mapped (page->tab_label))
        showarrow = TRUE;

      /* No point in keeping searching */
      if (showarrow)
        break;
    }

  for (children = sit_notebook_search_page (notebook, NULL, step, TRUE);
       children;
       children = sit_notebook_search_page (notebook, children, step, TRUE))
    {
      page = children->data;

      if (page == notebook->cur_page)
        break;

      if (!sit_notebook_page_tab_label_is_visible (page))
        continue;

      sit_widget_snapshot_child (SIT_WIDGET (gizmo), page->tab_widget, snapshot);
    }

  if (children != NULL)
    {
      GList *other_order = NULL;

      for (children = sit_notebook_search_page (notebook, children, step, TRUE);
           children;
           children = sit_notebook_search_page (notebook, children, step, TRUE))
        {
          page = children->data;

          if (!sit_notebook_page_tab_label_is_visible (page))
            continue;

          other_order = g_list_prepend (other_order, page);
        }

      /* draw them with the opposite order */
      for (children = other_order; children; children = children->next)
        {
          page = children->data;
          sit_widget_snapshot_child (SIT_WIDGET (gizmo), page->tab_widget, snapshot);
        }

      g_list_free (other_order);
    }

  if (showarrow && notebook->scrollable)
    {
      for (i = 0; i < 4; i++)
        {
          if (notebook->arrow_widget[i] == NULL)
            continue;

          sit_widget_snapshot_child (SIT_WIDGET (gizmo), notebook->arrow_widget[i], snapshot);
        }
    }

  if (notebook->operation != DRAG_OPERATION_DETACH)
    sit_widget_snapshot_child (SIT_WIDGET (gizmo), notebook->cur_page->tab_widget, snapshot);
}

/* Private SitNotebook Size Allocate Functions:
 *
 * sit_notebook_calculate_shown_tabs
 * sit_notebook_calculate_tabs_allocation
 * sit_notebook_calc_tabs
 */
static void
sit_notebook_allocate_arrows (SitNotebook   *notebook,
                              SitAllocation *allocation)
{
  SitAllocation arrow_allocation;
  int size1, size2, min, nat;
  guint i, ii;

  switch (notebook->tab_pos)
    {
    case SIT_POS_TOP:
    case SIT_POS_BOTTOM:
      arrow_allocation.y = allocation->y;
      arrow_allocation.height = allocation->height;
      for (i = 0; i < 4; i++)
        {
          ii = i < 2 ? i : i ^ 1;

          if (notebook->arrow_widget[ii] == NULL)
            continue;

          sit_widget_measure (notebook->arrow_widget[ii],
                              SIT_ORIENTATION_HORIZONTAL,
                              allocation->height,
                              &min, &nat,
                              NULL, NULL);
          if (i < 2)
            {
              arrow_allocation.x = allocation->x;
              arrow_allocation.width = min;
              sit_widget_size_allocate (notebook->arrow_widget[ii],
                                        &arrow_allocation,
                                        -1);
              allocation->x += min;
              allocation->width -= min;
            }
          else
            {
              arrow_allocation.x = allocation->x + allocation->width - min;
              arrow_allocation.width = min;
              sit_widget_size_allocate (notebook->arrow_widget[ii],
                                        &arrow_allocation,
                                        -1);
              allocation->width -= min;
            }
        }
      break;

    case SIT_POS_LEFT:
    case SIT_POS_RIGHT:
      if (notebook->arrow_widget[0] || notebook->arrow_widget[1])
        {
          sit_notebook_measure_arrows (notebook,
                                       SIT_PACK_START,
                                       SIT_ORIENTATION_VERTICAL,
                                       allocation->width,
                                       &min, &nat,
                                       NULL, NULL);
          sit_notebook_distribute_arrow_width (notebook, SIT_PACK_START, allocation->width, &size1, &size2);
          arrow_allocation.x = allocation->x;
          arrow_allocation.y = allocation->y;
          arrow_allocation.width = size1;
          arrow_allocation.height = min;
          if (notebook->arrow_widget[0])
            sit_widget_size_allocate (notebook->arrow_widget[0], &arrow_allocation, -1);
          arrow_allocation.x += size1;
          arrow_allocation.width = size2;
          if (notebook->arrow_widget[1])
            sit_widget_size_allocate (notebook->arrow_widget[1], &arrow_allocation, -1);
          allocation->y += min;
          allocation->height -= min;
        }
      if (notebook->arrow_widget[2] || notebook->arrow_widget[3])
        {
          sit_notebook_measure_arrows (notebook,
                                       SIT_PACK_END,
                                       SIT_ORIENTATION_VERTICAL,
                                       allocation->width,
                                       &min, &nat,
                                       NULL, NULL);
          sit_notebook_distribute_arrow_width (notebook, SIT_PACK_END, allocation->width, &size1, &size2);
          arrow_allocation.x = allocation->x;
          arrow_allocation.y = allocation->y + allocation->height - min;
          arrow_allocation.width = size1;
          arrow_allocation.height = min;
          if (notebook->arrow_widget[2])
            sit_widget_size_allocate (notebook->arrow_widget[2], &arrow_allocation, -1);
          arrow_allocation.x += size1;
          arrow_allocation.width = size2;
          if (notebook->arrow_widget[3])
            sit_widget_size_allocate (notebook->arrow_widget[3], &arrow_allocation, -1);
          allocation->height -= min;
        }
      break;

    default:
      g_assert_not_reached ();
      break;
    }
}


static void
sit_notebook_tab_space (SitNotebook   *notebook,
                        int            notebook_width,
                        int            notebook_height,
                        gboolean      *show_arrows,
                        SitAllocation *tabs_allocation,
                        int           *tab_space)
{
  GList *children;
  SitPositionType tab_pos = get_effective_tab_pos (notebook);

  children = notebook->children;

  *tabs_allocation = (SitAllocation) {0, 0, notebook_width, notebook_height};

  switch (tab_pos)
    {
    case SIT_POS_TOP:
    case SIT_POS_BOTTOM:
      while (children)
        {
          SitNotebookPage *page;

          page = children->data;
          children = children->next;

          if (NOTEBOOK_IS_TAB_LABEL_PARENT (notebook, page) &&
              sit_widget_get_visible (page->child))
            *tab_space += page->requisition.width;
        }
      break;
    case SIT_POS_RIGHT:
    case SIT_POS_LEFT:
      while (children)
        {
          SitNotebookPage *page;

          page = children->data;
          children = children->next;

          if (NOTEBOOK_IS_TAB_LABEL_PARENT (notebook, page) &&
              sit_widget_get_visible (page->child))
            *tab_space += page->requisition.height;
        }
      break;

    default:
      g_assert_not_reached ();
      break;
    }

  if (!notebook->scrollable)
    *show_arrows = FALSE;
  else
    {
      switch (tab_pos)
        {
        case SIT_POS_TOP:
        case SIT_POS_BOTTOM:
          if (*tab_space > tabs_allocation->width)
            {
              *show_arrows = TRUE;

              sit_notebook_allocate_arrows (notebook, tabs_allocation);

              *tab_space = tabs_allocation->width;
            }
          break;
        case SIT_POS_LEFT:
        case SIT_POS_RIGHT:
          if (*tab_space > tabs_allocation->height)
            {
              *show_arrows = TRUE;

              sit_notebook_allocate_arrows (notebook, tabs_allocation);

              *tab_space = tabs_allocation->height;
            }
          break;

        default:
          g_assert_not_reached ();
          break;
        }
    }
}

static void
sit_notebook_calculate_shown_tabs (SitNotebook          *notebook,
                                   gboolean              show_arrows,
                                   const SitAllocation  *tabs_allocation,
                                   int                   tab_space,
                                   GList               **last_child,
                                   int                  *n,
                                   int                  *remaining_space)
{
  GList *children;
  SitNotebookPage *page;

  if (show_arrows) /* first_tab <- focus_tab */
    {
      *remaining_space = tab_space;

      if (NOTEBOOK_IS_TAB_LABEL_PARENT (notebook, notebook->cur_page) &&
          sit_widget_get_visible (notebook->cur_page->child))
        {
          sit_notebook_calc_tabs (notebook,
                                  notebook->focus_tab,
                                  &(notebook->focus_tab),
                                  remaining_space, STEP_NEXT);
        }

      if (tab_space <= 0 || *remaining_space <= 0)
        {
          /* show 1 tab */
          notebook->first_tab = notebook->focus_tab;
          *last_child = sit_notebook_search_page (notebook, notebook->focus_tab,
                                                  STEP_NEXT, TRUE);
          *n = 1;
        }
      else
        {
          children = NULL;

          if (notebook->first_tab && notebook->first_tab != notebook->focus_tab)
            {
              /* Is first_tab really predecessor of focus_tab? */
              page = notebook->first_tab->data;
              if (NOTEBOOK_IS_TAB_LABEL_PARENT (notebook, page) &&
                  sit_widget_get_visible (page->child))
                for (children = notebook->focus_tab;
                     children && children != notebook->first_tab;
                     children = sit_notebook_search_page (notebook,
                                                          children,
                                                          STEP_PREV,
                                                          TRUE));
            }

          if (!children)
            {
              if (NOTEBOOK_IS_TAB_LABEL_PARENT (notebook, notebook->cur_page))
                notebook->first_tab = notebook->focus_tab;
              else
                notebook->first_tab = sit_notebook_search_page (notebook, notebook->focus_tab,
                                                            STEP_NEXT, TRUE);
            }
          else
            /* calculate shown tabs counting backwards from the focus tab */
            sit_notebook_calc_tabs (notebook,
                                    sit_notebook_search_page (notebook,
                                                              notebook->focus_tab,
                                                              STEP_PREV,
                                                              TRUE),
                                    &(notebook->first_tab),
                                    remaining_space,
                                    STEP_PREV);

          if (*remaining_space < 0)
            {
              notebook->first_tab =
                sit_notebook_search_page (notebook, notebook->first_tab,
                                          STEP_NEXT, TRUE);
              if (!notebook->first_tab)
                notebook->first_tab = notebook->focus_tab;

              *last_child = sit_notebook_search_page (notebook, notebook->focus_tab,
                                                      STEP_NEXT, TRUE);
            }
          else /* focus_tab -> end */
            {
              if (!notebook->first_tab)
                notebook->first_tab = sit_notebook_search_page (notebook,
                                                            NULL,
                                                            STEP_NEXT,
                                                            TRUE);
              children = NULL;
              sit_notebook_calc_tabs (notebook,
                                      sit_notebook_search_page (notebook,
                                                                notebook->focus_tab,
                                                                STEP_NEXT,
                                                                TRUE),
                                      &children,
                                      remaining_space,
                                      STEP_NEXT);

              if (*remaining_space <= 0)
                *last_child = children;
              else /* start <- first_tab */
                {
                  *last_child = NULL;
                  children = NULL;

                  sit_notebook_calc_tabs (notebook,
                                          sit_notebook_search_page (notebook,
                                                                    notebook->first_tab,
                                                                    STEP_PREV,
                                                                    TRUE),
                                          &children,
                                          remaining_space,
                                          STEP_PREV);

                  if (*remaining_space == 0)
                    notebook->first_tab = children;
                  else
                    notebook->first_tab = sit_notebook_search_page(notebook,
                                                               children,
                                                               STEP_NEXT,
                                                               TRUE);
                }
            }

          if (*remaining_space < 0)
            {
              /* calculate number of tabs */
              *remaining_space = - (*remaining_space);
              *n = 0;

              for (children = notebook->first_tab;
                   children && children != *last_child;
                   children = sit_notebook_search_page (notebook, children,
                                                        STEP_NEXT, TRUE))
                (*n)++;
            }
          else
            *remaining_space = 0;
        }

      /* unmap all non-visible tabs */
      for (children = sit_notebook_search_page (notebook, NULL,
                                                STEP_NEXT, TRUE);
           children && children != notebook->first_tab;
           children = sit_notebook_search_page (notebook, children,
                                                STEP_NEXT, TRUE))
        {
          page = children->data;

          if (page->tab_label &&
              NOTEBOOK_IS_TAB_LABEL_PARENT (notebook, page))
            sit_widget_set_child_visible (page->tab_widget, FALSE);
        }

      for (children = *last_child; children;
           children = sit_notebook_search_page (notebook, children,
                                                STEP_NEXT, TRUE))
        {
          page = children->data;

          if (page->tab_label &&
              NOTEBOOK_IS_TAB_LABEL_PARENT (notebook, page))
            sit_widget_set_child_visible (page->tab_widget, FALSE);
        }
    }
  else /* !show_arrows */
    {
      SitOrientation tab_expand_orientation;
      *n = 0;

      if (notebook->tab_pos == SIT_POS_TOP || notebook->tab_pos == SIT_POS_BOTTOM)
        {
          tab_expand_orientation = SIT_ORIENTATION_HORIZONTAL;
          *remaining_space = tabs_allocation->width - tab_space;
        }
      else
        {
          tab_expand_orientation = SIT_ORIENTATION_VERTICAL;
          *remaining_space = tabs_allocation->height - tab_space;
        }
      children = notebook->children;
      notebook->first_tab = sit_notebook_search_page (notebook, NULL,
                                                  STEP_NEXT, TRUE);
      while (children)
        {
          page = children->data;
          children = children->next;

          if (!NOTEBOOK_IS_TAB_LABEL_PARENT (notebook, page) ||
              !sit_widget_get_visible (page->child))
            continue;

          if (page->expand ||
              (sit_widget_compute_expand (page->tab_label, tab_expand_orientation)))
            (*n)++;
        }
    }
}

static gboolean
get_allocate_at_bottom (SitWidget *widget,
                        int        search_direction)
{
  gboolean is_rtl = (sit_widget_get_direction (widget) == SIT_TEXT_DIR_RTL);
  SitPositionType tab_pos = get_effective_tab_pos (SIT_NOTEBOOK (widget));

  switch (tab_pos)
    {
    case SIT_POS_TOP:
    case SIT_POS_BOTTOM:
      if (!is_rtl)
        return (search_direction == STEP_PREV);
      else
        return (search_direction == STEP_NEXT);

    case SIT_POS_RIGHT:
    case SIT_POS_LEFT:
      return (search_direction == STEP_PREV);

    default:
      g_assert_not_reached ();
      return FALSE;
    }
}

static void
sit_notebook_calculate_tabs_allocation (SitNotebook          *notebook,
                                        GList               **children,
                                        GList                *last_child,
                                        gboolean              showarrow,
                                        int                   direction,
                                        int                  *remaining_space,
                                        int                  *expanded_tabs,
                                        const SitAllocation  *allocation)
{
  SitWidget *widget;
  SitNotebookPage *page;
  gboolean allocate_at_bottom;
  int tab_extra_space;
  SitPositionType tab_pos;
  int left_x, right_x, top_y, bottom_y, anchor;
  gboolean gap_left, packing_changed;
  SitAllocation child_allocation;
  SitOrientation tab_expand_orientation;
  graphene_rect_t drag_bounds;

  g_assert (notebook->cur_page != NULL);

  widget = SIT_WIDGET (notebook);
  tab_pos = get_effective_tab_pos (notebook);
  allocate_at_bottom = get_allocate_at_bottom (widget, direction);

  child_allocation = *allocation;

  switch (tab_pos)
    {
    case SIT_POS_BOTTOM:
    case SIT_POS_TOP:
      if (allocate_at_bottom)
        child_allocation.x += allocation->width;
      anchor = child_allocation.x;
      break;

    case SIT_POS_RIGHT:
    case SIT_POS_LEFT:
      if (allocate_at_bottom)
        child_allocation.y += allocation->height;
      anchor = child_allocation.y;
      break;

    default:
      g_assert_not_reached ();
      anchor = 0;
      break;
    }

  if (!sit_widget_compute_bounds (notebook->cur_page->tab_widget, notebook->cur_page->tab_widget, &drag_bounds))
    graphene_rect_init_from_rect (&drag_bounds, graphene_rect_zero ());

  left_x   = CLAMP (notebook->mouse_x - notebook->drag_offset_x,
                    allocation->x, allocation->x + allocation->width - drag_bounds.size.width);
  top_y    = CLAMP (notebook->mouse_y - notebook->drag_offset_y,
                    allocation->y, allocation->y + allocation->height - drag_bounds.size.height);
  right_x  = left_x + drag_bounds.size.width;
  bottom_y = top_y + drag_bounds.size.height;
  gap_left = packing_changed = FALSE;

  if (notebook->tab_pos == SIT_POS_TOP || notebook->tab_pos == SIT_POS_BOTTOM)
    tab_expand_orientation = SIT_ORIENTATION_HORIZONTAL;
  else
    tab_expand_orientation = SIT_ORIENTATION_VERTICAL;

  while (*children && *children != last_child)
    {
      page = (*children)->data;

      if (direction == STEP_NEXT)
        *children = sit_notebook_search_page (notebook, *children, direction, TRUE);
      else
        {
          *children = (*children)->next;
          continue;
        }

      if (!NOTEBOOK_IS_TAB_LABEL_PARENT (notebook, page))
        continue;

      tab_extra_space = 0;
      if (*expanded_tabs && (showarrow || page->expand || sit_widget_compute_expand (page->tab_label, tab_expand_orientation)))
        {
          tab_extra_space = *remaining_space / *expanded_tabs;
          *remaining_space -= tab_extra_space;
          (*expanded_tabs)--;
        }

      switch (tab_pos)
        {
        case SIT_POS_TOP:
        case SIT_POS_BOTTOM:
          child_allocation.width = MAX (1, page->requisition.width + tab_extra_space);

          /* make sure that the reordered tab doesn't go past the last position */
          if (notebook->operation == DRAG_OPERATION_REORDER &&
              !gap_left && packing_changed)
            {
              if (!allocate_at_bottom)
                {
                  if (left_x >= anchor)
                    {
                      left_x = notebook->drag_surface_x = anchor;
                      anchor += drag_bounds.size.width;
                    }
                }
              else
                {
                  if (right_x <= anchor)
                    {
                      anchor -= drag_bounds.size.width;
                      left_x = notebook->drag_surface_x = anchor;
                    }
                }

              gap_left = TRUE;
            }

          if (notebook->operation == DRAG_OPERATION_REORDER && page == notebook->cur_page)
            {
              notebook->drag_surface_x = left_x;
              notebook->drag_surface_y = child_allocation.y;
            }
          else
            {
              if (allocate_at_bottom)
                anchor -= child_allocation.width;

              if (notebook->operation == DRAG_OPERATION_REORDER)
                {
                  if (!allocate_at_bottom &&
                      left_x >= anchor &&
                      left_x <= anchor + child_allocation.width / 2)
                    anchor += drag_bounds.size.width;
                  else if (allocate_at_bottom &&
                           right_x >= anchor + child_allocation.width / 2 &&
                           right_x <= anchor + child_allocation.width)
                    anchor -= drag_bounds.size.width;
                }

              child_allocation.x = anchor;
            }

          break;
        case SIT_POS_LEFT:
        case SIT_POS_RIGHT:
          child_allocation.height = MAX (1, page->requisition.height + tab_extra_space);

          /* make sure that the reordered tab doesn't go past the last position */
          if (notebook->operation == DRAG_OPERATION_REORDER &&
              !gap_left && packing_changed)
            {
              if (!allocate_at_bottom && top_y >= anchor)
                {
                  top_y = notebook->drag_surface_y = anchor;
                  anchor += drag_bounds.size.height;
                }

              gap_left = TRUE;
            }

          if (notebook->operation == DRAG_OPERATION_REORDER && page == notebook->cur_page)
            {
              notebook->drag_surface_x = child_allocation.x;
              notebook->drag_surface_y = top_y;
            }
          else
            {
              if (allocate_at_bottom)
                anchor -= child_allocation.height;

              if (notebook->operation == DRAG_OPERATION_REORDER)
                {
                  if (!allocate_at_bottom &&
                      top_y >= anchor &&
                      top_y <= anchor + child_allocation.height / 2)
                    anchor += drag_bounds.size.height;
                  else if (allocate_at_bottom &&
                           bottom_y >= anchor + child_allocation.height / 2 &&
                           bottom_y <= anchor + child_allocation.height)
                    anchor -= drag_bounds.size.height;
                }

              child_allocation.y = anchor;
            }
          break;

        default:
          g_assert_not_reached ();
          break;
        }

      /* set child visible */
      if (page->tab_label)
        sit_widget_set_child_visible (page->tab_widget, TRUE);

      if (page == notebook->cur_page && notebook->operation == DRAG_OPERATION_REORDER)
        {
          SitAllocation fixed_allocation = { notebook->drag_surface_x, notebook->drag_surface_y,
                                             child_allocation.width, child_allocation.height };
          sit_widget_size_allocate (page->tab_widget, &fixed_allocation, -1);
        }
      else if (page == notebook->detached_tab && notebook->operation == DRAG_OPERATION_DETACH)
        {
          /* needs to be allocated at 0,0
           * to be shown in the drag window */
          SitAllocation fixed_allocation = { 0, 0, child_allocation.width, child_allocation.height };
          sit_widget_size_allocate (page->tab_widget, &fixed_allocation, -1);
        }
      else if (sit_notebook_page_tab_label_is_visible (page))
        {
          sit_widget_size_allocate (page->tab_widget, &child_allocation, -1);
        }

      /* calculate whether to leave a gap based on reorder operation or not */
      switch (tab_pos)
        {
        case SIT_POS_TOP:
        case SIT_POS_BOTTOM:
          if (notebook->operation != DRAG_OPERATION_REORDER || page != notebook->cur_page)
            {
              if (notebook->operation == DRAG_OPERATION_REORDER)
                {
                  if (!allocate_at_bottom &&
                      left_x >  anchor + child_allocation.width / 2 &&
                      left_x <= anchor + child_allocation.width)
                    anchor += drag_bounds.size.width;
                  else if (allocate_at_bottom &&
                           right_x >= anchor &&
                           right_x <= anchor + child_allocation.width / 2)
                    anchor -= drag_bounds.size.width;
                }

              if (!allocate_at_bottom)
                anchor += child_allocation.width;
            }

          break;
        case SIT_POS_LEFT:
        case SIT_POS_RIGHT:
          if (notebook->operation != DRAG_OPERATION_REORDER || page != notebook->cur_page)
            {
              if (notebook->operation == DRAG_OPERATION_REORDER)
                {
                  if (!allocate_at_bottom &&
                      top_y >= anchor + child_allocation.height / 2 &&
                      top_y <= anchor + child_allocation.height)
                    anchor += drag_bounds.size.height;
                  else if (allocate_at_bottom &&
                           bottom_y >= anchor &&
                           bottom_y <= anchor + child_allocation.height / 2)
                    anchor -= drag_bounds.size.height;
                }

              if (!allocate_at_bottom)
                anchor += child_allocation.height;
            }

          break;
        default:
          g_assert_not_reached ();
      break;
        }
    }

  /* Don't move the current tab past the last position during tabs reordering */
  if (notebook->operation == DRAG_OPERATION_REORDER &&
      direction == STEP_NEXT)
    {
      switch (tab_pos)
        {
        case SIT_POS_TOP:
        case SIT_POS_BOTTOM:
          if (allocate_at_bottom)
            anchor -= drag_bounds.size.width;

          if ((!allocate_at_bottom && notebook->drag_surface_x > anchor) ||
              (allocate_at_bottom && notebook->drag_surface_x < anchor))
            notebook->drag_surface_x = anchor;
          break;
        case SIT_POS_LEFT:
        case SIT_POS_RIGHT:
          if (allocate_at_bottom)
            anchor -= drag_bounds.size.height;

          if ((!allocate_at_bottom && notebook->drag_surface_y > anchor) ||
              (allocate_at_bottom && notebook->drag_surface_y < anchor))
            notebook->drag_surface_y = anchor;
          break;
        default:
          g_assert_not_reached ();
          break;
        }
    }
}

static void
sit_notebook_pages_allocate (SitNotebook *notebook,
                             int          width,
                             int          height)
{
  GList *children = NULL;
  GList *last_child = NULL;
  gboolean showarrow = FALSE;
  SitAllocation tabs_allocation;
  int tab_space, remaining_space;
  int expanded_tabs;

  if (!notebook->show_tabs || !sit_notebook_has_current_page (notebook))
    return;

  tab_space = remaining_space = 0;
  expanded_tabs = 1;

  sit_notebook_tab_space (notebook, width, height,
                          &showarrow, &tabs_allocation, &tab_space);

  sit_notebook_calculate_shown_tabs (notebook, showarrow,
                                     &tabs_allocation, tab_space, &last_child,
                                     &expanded_tabs, &remaining_space);

  children = notebook->first_tab;
  sit_notebook_calculate_tabs_allocation (notebook, &children, last_child,
                                          showarrow, STEP_NEXT,
                                          &remaining_space, &expanded_tabs, &tabs_allocation);
  if (children && children != last_child)
    {
      children = notebook->children;
      sit_notebook_calculate_tabs_allocation (notebook, &children, last_child,
                                              showarrow, STEP_PREV,
                                              &remaining_space, &expanded_tabs, &tabs_allocation);
    }

  if (!notebook->first_tab)
    notebook->first_tab = notebook->children;
}

static void
sit_notebook_calc_tabs (SitNotebook  *notebook,
                        GList        *start,
                        GList       **end,
                        int          *tab_space,
                        guint         direction)
{
  SitNotebookPage *page = NULL;
  GList *children;
  GList *last_calculated_child = NULL;
  SitPositionType tab_pos = get_effective_tab_pos (notebook);

  if (!start)
    return;

  children = start;

  switch (tab_pos)
    {
    case SIT_POS_TOP:
    case SIT_POS_BOTTOM:
      while (children)
        {
          page = children->data;
          if (NOTEBOOK_IS_TAB_LABEL_PARENT (notebook, page) &&
              sit_widget_get_visible (page->child))
            {
              *tab_space -= page->requisition.width;
              if (*tab_space < 0 || children == *end)
                {
                  if (*tab_space < 0)
                    {
                      *tab_space = - (*tab_space +
                                      page->requisition.width);

                      if (*tab_space == 0 && direction == STEP_PREV)
                        children = last_calculated_child;

                      *end = children;
                    }
                  return;
                }

              last_calculated_child = children;
            }
          if (direction == STEP_NEXT)
            children = children->next;
          else
            children = children->prev;
        }
      break;
    case SIT_POS_LEFT:
    case SIT_POS_RIGHT:
      while (children)
        {
          page = children->data;
          if (NOTEBOOK_IS_TAB_LABEL_PARENT (notebook, page) &&
              sit_widget_get_visible (page->child))
            {
              *tab_space -= page->requisition.height;
              if (*tab_space < 0 || children == *end)
                {
                  if (*tab_space < 0)
                    {
                      *tab_space = - (*tab_space + page->requisition.height);

                      if (*tab_space == 0 && direction == STEP_PREV)
                        children = last_calculated_child;

                      *end = children;
                    }
                  return;
                }

              last_calculated_child = children;
            }
          if (direction == STEP_NEXT)
            children = children->next;
          else
            children = children->prev;
        }
      break;
    default:
      g_assert_not_reached ();
      break;
    }
}

/* Private SitNotebook Page Switch Methods:
 *
 * sit_notebook_real_switch_page
 */
static void
sit_notebook_real_switch_page (SitNotebook     *notebook,
                               SitWidget*       child,
                               guint            page_num)
{
  GList *list = sit_notebook_find_child (notebook, SIT_WIDGET (child));
  SitNotebookPage *page = SIT_NOTEBOOK_PAGE_FROM_LIST (list);
  gboolean child_has_focus;

  if (notebook->cur_page == page || !sit_widget_get_visible (SIT_WIDGET (child)))
    return;

  /* save the value here, changing visibility changes focus */
  child_has_focus = notebook->child_has_focus;

  if (notebook->cur_page)
    {
      SitRoot *root = sit_widget_get_root (SIT_WIDGET (notebook));
      SitWidget *focus = NULL;
      if (root)
        focus = sit_root_get_focus (root);
      if (focus)
        child_has_focus = sit_widget_is_ancestor (focus, notebook->cur_page->child);
      sit_widget_unset_state_flags (notebook->cur_page->tab_widget, SIT_STATE_FLAG_CHECKED);

      sit_accessible_update_state (SIT_ACCESSIBLE (notebook->cur_page->tab_widget),
                                   SIT_ACCESSIBLE_STATE_SELECTED, FALSE,
                                   -1);
    }

  notebook->cur_page = page;
  sit_widget_set_state_flags (page->tab_widget, SIT_STATE_FLAG_CHECKED, FALSE);
  sit_widget_set_visible (notebook->header_widget, notebook->show_tabs);

  if (sit_widget_get_realized (SIT_WIDGET (notebook)))
    sit_widget_realize_at_context (notebook->cur_page->tab_widget);

  sit_accessible_update_state (SIT_ACCESSIBLE (notebook->cur_page->tab_widget),
                               SIT_ACCESSIBLE_STATE_SELECTED, TRUE,
                               -1);

  if (!notebook->focus_tab ||
      notebook->focus_tab->data != (gpointer) notebook->cur_page)
    notebook->focus_tab =
      g_list_find (notebook->children, notebook->cur_page);

  sit_stack_set_visible_child (SIT_STACK (notebook->stack_widget), notebook->cur_page->child);
  sit_widget_set_child_visible (notebook->cur_page->tab_widget, TRUE);

  /* If the focus was on the previous page, move it to the first
   * element on the new page, if possible, or if not, to the
   * notebook itself.
   */
  if (child_has_focus)
    {
      if (notebook->cur_page->last_focus_child &&
          sit_widget_is_ancestor (notebook->cur_page->last_focus_child, notebook->cur_page->child))
        sit_widget_grab_focus (notebook->cur_page->last_focus_child);
      else
        if (!sit_widget_child_focus (notebook->cur_page->child, SIT_DIR_TAB_FORWARD))
          sit_widget_grab_focus (SIT_WIDGET (notebook));
    }

  update_arrow_state (notebook);

  sit_widget_queue_resize (SIT_WIDGET (notebook));
  sit_widget_queue_resize (notebook->tabs_widget);
  g_object_notify_by_pspec (G_OBJECT (notebook), properties[PROP_PAGE]);
}

/* Private SitNotebook Page Switch Functions:
 *
 * sit_notebook_switch_page
 * sit_notebook_page_select
 * sit_notebook_switch_focus_tab
 * sit_notebook_menu_switch_page
 */
static void
sit_notebook_switch_page (SitNotebook     *notebook,
                          SitNotebookPage *page)
{
  guint page_num;

  if (notebook->cur_page == page)
    return;

  page_num = g_list_index (notebook->children, page);

  g_signal_emit (notebook,
                 notebook_signals[SWITCH_PAGE],
                 0,
                 page->child,
                 page_num);
}

static int
sit_notebook_page_select (SitNotebook *notebook,
                          gboolean     move_focus)
{
  SitNotebookPage *page;
  SitDirectionType dir;
  SitPositionType tab_pos = get_effective_tab_pos (notebook);

  if (!notebook->focus_tab)
    return FALSE;

  page = notebook->focus_tab->data;
  sit_notebook_switch_page (notebook, page);

  if (move_focus)
    {
      switch (tab_pos)
        {
        case SIT_POS_TOP:
          dir = SIT_DIR_DOWN;
          break;
        case SIT_POS_BOTTOM:
          dir = SIT_DIR_UP;
          break;
        case SIT_POS_LEFT:
          dir = SIT_DIR_RIGHT;
          break;
        case SIT_POS_RIGHT:
          dir = SIT_DIR_LEFT;
          break;
        default:
          g_assert_not_reached ();
          dir = SIT_DIR_DOWN;
          break;
        }

      if (sit_widget_child_focus (page->child, dir))
        return TRUE;
    }
  return FALSE;
}

static void
sit_notebook_switch_focus_tab (SitNotebook *notebook,
                               GList       *new_child)
{
  SitNotebookPage *page;

  if (notebook->focus_tab == new_child)
    return;

  notebook->focus_tab = new_child;

  if (!notebook->show_tabs || !notebook->focus_tab)
    return;

  page = notebook->focus_tab->data;
  sit_notebook_switch_page (notebook, page);
}

static void
sit_notebook_menu_switch_page (SitWidget       *widget,
                               SitNotebookPage *page)
{
  SitNotebook *notebook;
  GList *children;
  guint page_num;

  notebook = SIT_NOTEBOOK (sit_widget_get_ancestor (widget, SIT_TYPE_NOTEBOOK));

  sit_popover_popdown (SIT_POPOVER (notebook->menu));

  if (notebook->cur_page == page)
    return;

  page_num = 0;
  children = notebook->children;
  while (children && children->data != page)
    {
      children = children->next;
      page_num++;
    }

  g_signal_emit (notebook,
                 notebook_signals[SWITCH_PAGE],
                 0,
                 page->child,
                 page_num);
}

/* Private SitNotebook Menu Functions:
 *
 * sit_notebook_menu_item_create
 * sit_notebook_menu_item_recreate
 * sit_notebook_menu_label_unparent
 */
static void
sit_notebook_menu_item_create (SitNotebook *notebook,
                               SitNotebookPage *page)
{
  SitWidget *menu_item;

  if (page->default_menu)
    {
      if (SIT_IS_LABEL (page->tab_label))
        page->menu_label = sit_label_new (sit_label_get_text (SIT_LABEL (page->tab_label)));
      else
        page->menu_label = sit_label_new ("");
      g_object_ref_sink (page->menu_label);
      sit_widget_set_halign (page->menu_label, SIT_ALIGN_START);
      sit_widget_set_valign (page->menu_label, SIT_ALIGN_CENTER);
    }

  menu_item = sit_button_new ();
  sit_button_set_has_frame (SIT_BUTTON (menu_item), FALSE);
  sit_button_set_child (SIT_BUTTON (menu_item), page->menu_label);
  sit_box_append (SIT_BOX (notebook->menu_box), menu_item);
  g_signal_connect (menu_item, "clicked",
                    G_CALLBACK (sit_notebook_menu_switch_page), page);
  if (!sit_widget_get_visible (page->child))
    sit_widget_set_visible (menu_item, FALSE);
}

static void
sit_notebook_menu_item_recreate (SitNotebook *notebook,
                                 GList       *list)
{
  SitNotebookPage *page = list->data;
  SitWidget *menu_item = sit_widget_get_parent (page->menu_label);

  sit_button_set_child (SIT_BUTTON (menu_item), NULL);
  sit_box_remove (SIT_BOX (notebook->menu_box), menu_item);
  sit_notebook_menu_item_create (notebook, page);
}

static void
sit_notebook_menu_label_unparent (SitWidget *widget)
{
  sit_button_set_child (SIT_BUTTON (widget), NULL);
}

/* Public SitNotebook Page Insert/Remove Methods :
 *
 * sit_notebook_append_page
 * sit_notebook_append_page_menu
 * sit_notebook_prepend_page
 * sit_notebook_prepend_page_menu
 * sit_notebook_insert_page
 * sit_notebook_insert_page_menu
 * sit_notebook_remove_page
 */
/**
 * sit_notebook_append_page:
 * @notebook: a `SitNotebook`
 * @child: the `SitWidget` to use as the contents of the page
 * @tab_label: (nullable): the `SitWidget` to be used as the label
 *   for the page, or %NULL to use the default label, “page N”
 *
 * Appends a page to @notebook.
 *
 * Returns: the index (starting from 0) of the appended
 *   page in the notebook, or -1 if function fails
 */
int
sit_notebook_append_page (SitNotebook *notebook,
                          SitWidget   *child,
                          SitWidget   *tab_label)
{
  g_return_val_if_fail (SIT_IS_NOTEBOOK (notebook), -1);
  g_return_val_if_fail (SIT_IS_WIDGET (child), -1);
  g_return_val_if_fail (tab_label == NULL || SIT_IS_WIDGET (tab_label), -1);

  return sit_notebook_insert_page_menu (notebook, child, tab_label, NULL, -1);
}

/**
 * sit_notebook_append_page_menu:
 * @notebook: a `SitNotebook`
 * @child: the `SitWidget` to use as the contents of the page
 * @tab_label: (nullable): the `SitWidget` to be used as the label
 *   for the page, or %NULL to use the default label, “page N”
 * @menu_label: (nullable): the widget to use as a label for the
 *   page-switch menu, if that is enabled. If %NULL, and @tab_label
 *   is a `SitLabel` or %NULL, then the menu label will be a newly
 *   created label with the same text as @tab_label; if @tab_label
 *   is not a `SitLabel`, @menu_label must be specified if the
 *   page-switch menu is to be used.
 *
 * Appends a page to @notebook, specifying the widget to use as the
 * label in the popup menu.
 *
 * Returns: the index (starting from 0) of the appended
 *   page in the notebook, or -1 if function fails
 */
int
sit_notebook_append_page_menu (SitNotebook *notebook,
                               SitWidget   *child,
                               SitWidget   *tab_label,
                               SitWidget   *menu_label)
{
  g_return_val_if_fail (SIT_IS_NOTEBOOK (notebook), -1);
  g_return_val_if_fail (SIT_IS_WIDGET (child), -1);
  g_return_val_if_fail (tab_label == NULL || SIT_IS_WIDGET (tab_label), -1);
  g_return_val_if_fail (menu_label == NULL || SIT_IS_WIDGET (menu_label), -1);

  return sit_notebook_insert_page_menu (notebook, child, tab_label, menu_label, -1);
}

/**
 * sit_notebook_prepend_page:
 * @notebook: a `SitNotebook`
 * @child: the `SitWidget` to use as the contents of the page
 * @tab_label: (nullable): the `SitWidget` to be used as the label
 *   for the page, or %NULL to use the default label, “page N”
 *
 * Prepends a page to @notebook.
 *
 * Returns: the index (starting from 0) of the prepended
 *   page in the notebook, or -1 if function fails
 */
int
sit_notebook_prepend_page (SitNotebook *notebook,
                           SitWidget   *child,
                           SitWidget   *tab_label)
{
  g_return_val_if_fail (SIT_IS_NOTEBOOK (notebook), -1);
  g_return_val_if_fail (SIT_IS_WIDGET (child), -1);
  g_return_val_if_fail (tab_label == NULL || SIT_IS_WIDGET (tab_label), -1);

  return sit_notebook_insert_page_menu (notebook, child, tab_label, NULL, 0);
}

/**
 * sit_notebook_prepend_page_menu:
 * @notebook: a `SitNotebook`
 * @child: the `SitWidget` to use as the contents of the page
 * @tab_label: (nullable): the `SitWidget` to be used as the label
 *   for the page, or %NULL to use the default label, “page N”
 * @menu_label: (nullable): the widget to use as a label for the
 *   page-switch menu, if that is enabled. If %NULL, and @tab_label
 *   is a `SitLabel` or %NULL, then the menu label will be a newly
 *   created label with the same text as @tab_label; if @tab_label
 *   is not a `SitLabel`, @menu_label must be specified if the
 *   page-switch menu is to be used.
 *
 * Prepends a page to @notebook, specifying the widget to use as the
 * label in the popup menu.
 *
 * Returns: the index (starting from 0) of the prepended
 *   page in the notebook, or -1 if function fails
 */
int
sit_notebook_prepend_page_menu (SitNotebook *notebook,
                                SitWidget   *child,
                                SitWidget   *tab_label,
                                SitWidget   *menu_label)
{
  g_return_val_if_fail (SIT_IS_NOTEBOOK (notebook), -1);
  g_return_val_if_fail (SIT_IS_WIDGET (child), -1);
  g_return_val_if_fail (tab_label == NULL || SIT_IS_WIDGET (tab_label), -1);
  g_return_val_if_fail (menu_label == NULL || SIT_IS_WIDGET (menu_label), -1);

  return sit_notebook_insert_page_menu (notebook, child, tab_label, menu_label, 0);
}

/**
 * sit_notebook_insert_page:
 * @notebook: a `SitNotebook`
 * @child: the `SitWidget` to use as the contents of the page
 * @tab_label: (nullable): the `SitWidget` to be used as the label
 *   for the page, or %NULL to use the default label, “page N”
 * @position: the index (starting at 0) at which to insert the page,
 *   or -1 to append the page after all other pages
 *
 * Insert a page into @notebook at the given position.
 *
 * Returns: the index (starting from 0) of the inserted
 *   page in the notebook, or -1 if function fails
 */
int
sit_notebook_insert_page (SitNotebook *notebook,
                          SitWidget   *child,
                          SitWidget   *tab_label,
                          int          position)
{
  g_return_val_if_fail (SIT_IS_NOTEBOOK (notebook), -1);
  g_return_val_if_fail (SIT_IS_WIDGET (child), -1);
  g_return_val_if_fail (tab_label == NULL || SIT_IS_WIDGET (tab_label), -1);

  return sit_notebook_insert_page_menu (notebook, child, tab_label, NULL, position);
}


static int
sit_notebook_page_compare_tab (gconstpointer a,
                               gconstpointer b)
{
  return (((SitNotebookPage *) a)->tab_label != b);
}

static gboolean
sit_notebook_mnemonic_activate_switch_page (SitWidget *child,
                                            gboolean overload,
                                            gpointer data)
{
  SitNotebook *notebook = SIT_NOTEBOOK (data);
  GList *list;

  list = g_list_find_custom (notebook->children, child,
                             sit_notebook_page_compare_tab);
  if (list)
    {
      SitNotebookPage *page = list->data;

      sit_widget_grab_focus (SIT_WIDGET (notebook));    /* Do this first to avoid focusing new page */
      sit_notebook_switch_page (notebook, page);
      focus_tabs_in (notebook);
    }

  return TRUE;
}

/**
 * sit_notebook_insert_page_menu:
 * @notebook: a `SitNotebook`
 * @child: the `SitWidget` to use as the contents of the page
 * @tab_label: (nullable): the `SitWidget` to be used as the label
 *   for the page, or %NULL to use the default label, “page N”
 * @menu_label: (nullable): the widget to use as a label for the
 *   page-switch menu, if that is enabled. If %NULL, and @tab_label
 *   is a `SitLabel` or %NULL, then the menu label will be a newly
 *   created label with the same text as @tab_label; if @tab_label
 *   is not a `SitLabel`, @menu_label must be specified if the
 *   page-switch menu is to be used.
 * @position: the index (starting at 0) at which to insert the page,
 *   or -1 to append the page after all other pages.
 *
 * Insert a page into @notebook at the given position, specifying
 * the widget to use as the label in the popup menu.
 *
 * Returns: the index (starting from 0) of the inserted
 *   page in the notebook
 */
int
sit_notebook_insert_page_menu (SitNotebook *notebook,
                               SitWidget   *child,
                               SitWidget   *tab_label,
                               SitWidget   *menu_label,
                               int          position)
{
  SitNotebookClass *class;

  g_return_val_if_fail (SIT_IS_NOTEBOOK (notebook), -1);
  g_return_val_if_fail (SIT_IS_WIDGET (child), -1);
  g_return_val_if_fail (tab_label == NULL || SIT_IS_WIDGET (tab_label), -1);
  g_return_val_if_fail (menu_label == NULL || SIT_IS_WIDGET (menu_label), -1);

  class = SIT_NOTEBOOK_GET_CLASS (notebook);

  return (class->insert_page) (notebook, child, tab_label, menu_label, position);
}

/**
 * sit_notebook_remove_page:
 * @notebook: a `SitNotebook`
 * @page_num: the index of a notebook page, starting
 *   from 0. If -1, the last page will be removed.
 *
 * Removes a page from the notebook given its index
 * in the notebook.
 */
void
sit_notebook_remove_page (SitNotebook *notebook,
                          int          page_num)
{
  GList *list = NULL;

  g_return_if_fail (SIT_IS_NOTEBOOK (notebook));

  if (page_num >= 0)
    list = g_list_nth (notebook->children, page_num);
  else
    list = g_list_last (notebook->children);

  if (list)
    sit_notebook_remove (notebook, ((SitNotebookPage *) list->data)->child);
}

/* Public SitNotebook Page Switch Methods :
 * sit_notebook_get_current_page
 * sit_notebook_page_num
 * sit_notebook_set_current_page
 * sit_notebook_next_page
 * sit_notebook_prev_page
 */

/**
 * sit_notebook_get_current_page: (get-property page)
 * @notebook: a `SitNotebook`
 *
 * Returns the page number of the current page.
 *
 * Returns: the index (starting from 0) of the current
 *   page in the notebook. If the notebook has no pages,
 *   then -1 will be returned.
 */
int
sit_notebook_get_current_page (SitNotebook *notebook)
{
  g_return_val_if_fail (SIT_IS_NOTEBOOK (notebook), -1);

  if (!notebook->cur_page)
    return -1;

  return g_list_index (notebook->children, notebook->cur_page);
}

/**
 * sit_notebook_get_nth_page:
 * @notebook: a `SitNotebook`
 * @page_num: the index of a page in the notebook, or -1
 *   to get the last page
 *
 * Returns the child widget contained in page number @page_num.
 *
 * Returns: (nullable) (transfer none): the child widget, or %NULL if @page_num
 * is out of bounds
 */
SitWidget*
sit_notebook_get_nth_page (SitNotebook *notebook,
                           int          page_num)
{
  SitNotebookPage *page;
  GList *list;

  g_return_val_if_fail (SIT_IS_NOTEBOOK (notebook), NULL);

  if (page_num >= 0)
    list = g_list_nth (notebook->children, page_num);
  else
    list = g_list_last (notebook->children);

  if (list)
    {
      page = list->data;
      return page->child;
    }

  return NULL;
}

/**
 * sit_notebook_get_n_pages:
 * @notebook: a `SitNotebook`
 *
 * Gets the number of pages in a notebook.
 *
 * Returns: the number of pages in the notebook
 */
int
sit_notebook_get_n_pages (SitNotebook *notebook)
{
  g_return_val_if_fail (SIT_IS_NOTEBOOK (notebook), 0);

  return g_list_length (notebook->children);
}

/**
 * sit_notebook_page_num:
 * @notebook: a `SitNotebook`
 * @child: a `SitWidget`
 *
 * Finds the index of the page which contains the given child
 * widget.
 *
 * Returns: the index of the page containing @child, or
 *   -1 if @child is not in the notebook
 */
int
sit_notebook_page_num (SitNotebook      *notebook,
                       SitWidget        *child)
{
  GList *children;
  int num;

  g_return_val_if_fail (SIT_IS_NOTEBOOK (notebook), -1);

  num = 0;
  children = notebook->children;
  while (children)
    {
      SitNotebookPage *page =  children->data;

      if (page->child == child)
        return num;

      children = children->next;
      num++;
    }

  return -1;
}

/**
 * sit_notebook_set_current_page: (set-property page)
 * @notebook: a `SitNotebook`
 * @page_num: index of the page to switch to, starting from 0.
 *   If negative, the last page will be used. If greater
 *   than the number of pages in the notebook, nothing
 *   will be done.
 *
 * Switches to the page number @page_num.
 *
 * Note that due to historical reasons, SitNotebook refuses
 * to switch to a page unless the child widget is visible.
 * Therefore, it is recommended to show child widgets before
 * adding them to a notebook.
 */
void
sit_notebook_set_current_page (SitNotebook *notebook,
                               int          page_num)
{
  GList *list;

  g_return_if_fail (SIT_IS_NOTEBOOK (notebook));

  if (page_num < 0)
    page_num = g_list_length (notebook->children) - 1;

  list = g_list_nth (notebook->children, page_num);
  if (list)
    sit_notebook_switch_page (notebook, SIT_NOTEBOOK_PAGE_FROM_LIST (list));
}

/**
 * sit_notebook_next_page:
 * @notebook: a `SitNotebook`
 *
 * Switches to the next page.
 *
 * Nothing happens if the current page is the last page.
 */
void
sit_notebook_next_page (SitNotebook *notebook)
{
  GList *list;

  g_return_if_fail (SIT_IS_NOTEBOOK (notebook));

  list = g_list_find (notebook->children, notebook->cur_page);
  if (!list)
    return;

  list = sit_notebook_search_page (notebook, list, STEP_NEXT, TRUE);
  if (!list)
    return;

  sit_notebook_switch_page (notebook, SIT_NOTEBOOK_PAGE_FROM_LIST (list));
}

/**
 * sit_notebook_prev_page:
 * @notebook: a `SitNotebook`
 *
 * Switches to the previous page.
 *
 * Nothing happens if the current page is the first page.
 */
void
sit_notebook_prev_page (SitNotebook *notebook)
{
  GList *list;

  g_return_if_fail (SIT_IS_NOTEBOOK (notebook));

  list = g_list_find (notebook->children, notebook->cur_page);
  if (!list)
    return;

  list = sit_notebook_search_page (notebook, list, STEP_PREV, TRUE);
  if (!list)
    return;

  sit_notebook_switch_page (notebook, SIT_NOTEBOOK_PAGE_FROM_LIST (list));
}

/* Public SitNotebook/Tab Style Functions
 *
 * sit_notebook_set_show_border
 * sit_notebook_get_show_border
 * sit_notebook_set_show_tabs
 * sit_notebook_get_show_tabs
 * sit_notebook_set_tab_pos
 * sit_notebook_get_tab_pos
 * sit_notebook_set_scrollable
 * sit_notebook_get_scrollable
 */
/**
 * sit_notebook_set_show_border:
 * @notebook: a `SitNotebook`
 * @show_border: %TRUE if a bevel should be drawn around the notebook
 *
 * Sets whether a bevel will be drawn around the notebook pages.
 *
 * This only has a visual effect when the tabs are not shown.
 */
void
sit_notebook_set_show_border (SitNotebook *notebook,
                              gboolean     show_border)
{
  g_return_if_fail (SIT_IS_NOTEBOOK (notebook));

  if (notebook->show_border != show_border)
    {
      notebook->show_border = show_border;

      if (show_border)
        sit_widget_add_css_class (SIT_WIDGET (notebook), "frame");
      else
        sit_widget_remove_css_class (SIT_WIDGET (notebook), "frame");

      g_object_notify_by_pspec (G_OBJECT (notebook), properties[PROP_SHOW_BORDER]);
    }
}

/**
 * sit_notebook_get_show_border:
 * @notebook: a `SitNotebook`
 *
 * Returns whether a bevel will be drawn around the notebook pages.
 *
 * Returns: %TRUE if the bevel is drawn
 */
gboolean
sit_notebook_get_show_border (SitNotebook *notebook)
{
  g_return_val_if_fail (SIT_IS_NOTEBOOK (notebook), FALSE);

  return notebook->show_border;
}

/**
 * sit_notebook_set_show_tabs:
 * @notebook: a `SitNotebook`
 * @show_tabs: %TRUE if the tabs should be shown
 *
 * Sets whether to show the tabs for the notebook or not.
 */
void
sit_notebook_set_show_tabs (SitNotebook *notebook,
                            gboolean     show_tabs)
{
  SitNotebookPage *page;
  GList *children;
  int i;

  g_return_if_fail (SIT_IS_NOTEBOOK (notebook));

  show_tabs = show_tabs != FALSE;

  if (notebook->show_tabs == show_tabs)
    return;

  notebook->show_tabs = show_tabs;
  children = notebook->children;

  if (!show_tabs)
    {
      while (children)
        {
          page = children->data;
          children = children->next;
          if (page->default_tab)
            sit_notebook_remove_tab_label (notebook, page);
          else
            sit_widget_set_visible (page->tab_label, FALSE);
        }
    }
  else
    {
      sit_notebook_update_labels (notebook);
    }
  sit_widget_set_visible (notebook->header_widget, show_tabs);

  for (i = 0; i < N_ACTION_WIDGETS; i++)
    {
      if (notebook->action_widget[i])
        sit_widget_set_child_visible (notebook->action_widget[i], show_tabs);
    }

  sit_notebook_update_tab_pos (notebook);
  sit_widget_queue_resize (SIT_WIDGET (notebook));

  g_object_notify_by_pspec (G_OBJECT (notebook), properties[PROP_SHOW_TABS]);
}

/**
 * sit_notebook_get_show_tabs:
 * @notebook: a `SitNotebook`
 *
 * Returns whether the tabs of the notebook are shown.
 *
 * Returns: %TRUE if the tabs are shown
 */
gboolean
sit_notebook_get_show_tabs (SitNotebook *notebook)
{
  g_return_val_if_fail (SIT_IS_NOTEBOOK (notebook), FALSE);

  return notebook->show_tabs;
}

static void
sit_notebook_update_tab_pos (SitNotebook *notebook)
{
  SitLayoutManager *layout;
  SitPositionType tab_pos;
  const char *tab_pos_names[] = {
    "left", "right", "top", "bottom",
  };
  int i;

  tab_pos = get_effective_tab_pos (notebook);

  for (i = 0; i < G_N_ELEMENTS (tab_pos_names); i++)
    {
      if (tab_pos == i)
        sit_widget_add_css_class (notebook->header_widget, tab_pos_names[i]);
      else
        sit_widget_remove_css_class (notebook->header_widget, tab_pos_names[i]);
    }

  layout = sit_widget_get_layout_manager (SIT_WIDGET (notebook));

  switch (tab_pos)
    {
    case SIT_POS_TOP:
      sit_widget_set_hexpand (notebook->tabs_widget, TRUE);
      sit_widget_set_vexpand (notebook->tabs_widget, FALSE);
      sit_widget_set_hexpand (notebook->header_widget, TRUE);
      sit_widget_set_vexpand (notebook->header_widget, FALSE);
      if (notebook->show_tabs)
        {
          sit_widget_insert_before (notebook->header_widget, SIT_WIDGET (notebook), notebook->stack_widget);
        }

      sit_orientable_set_orientation (SIT_ORIENTABLE (layout), SIT_ORIENTATION_VERTICAL);
      sit_orientable_set_orientation (SIT_ORIENTABLE (notebook->header_widget), SIT_ORIENTATION_HORIZONTAL);
      break;

    case SIT_POS_BOTTOM:
      sit_widget_set_hexpand (notebook->tabs_widget, TRUE);
      sit_widget_set_vexpand (notebook->tabs_widget, FALSE);
      sit_widget_set_hexpand (notebook->header_widget, TRUE);
      sit_widget_set_vexpand (notebook->header_widget, FALSE);
      if (notebook->show_tabs)
        {
          sit_widget_insert_after (notebook->header_widget, SIT_WIDGET (notebook), notebook->stack_widget);
        }

      sit_orientable_set_orientation (SIT_ORIENTABLE (layout), SIT_ORIENTATION_VERTICAL);
      sit_orientable_set_orientation (SIT_ORIENTABLE (notebook->header_widget), SIT_ORIENTATION_HORIZONTAL);
      break;

    case SIT_POS_LEFT:
      sit_widget_set_hexpand (notebook->tabs_widget, FALSE);
      sit_widget_set_vexpand (notebook->tabs_widget, TRUE);
      sit_widget_set_hexpand (notebook->header_widget, FALSE);
      sit_widget_set_vexpand (notebook->header_widget, TRUE);
      if (notebook->show_tabs)
        {
          sit_widget_insert_before (notebook->header_widget, SIT_WIDGET (notebook), notebook->stack_widget);
        }

      sit_orientable_set_orientation (SIT_ORIENTABLE (layout), SIT_ORIENTATION_HORIZONTAL);
      sit_orientable_set_orientation (SIT_ORIENTABLE (notebook->header_widget), SIT_ORIENTATION_VERTICAL);
      break;

    case SIT_POS_RIGHT:
      sit_widget_set_hexpand (notebook->tabs_widget, FALSE);
      sit_widget_set_vexpand (notebook->tabs_widget, TRUE);
      sit_widget_set_hexpand (notebook->header_widget, FALSE);
      sit_widget_set_vexpand (notebook->header_widget, TRUE);
      if (notebook->show_tabs)
        {
          sit_widget_insert_after (notebook->header_widget, SIT_WIDGET (notebook), notebook->stack_widget);
        }

      sit_orientable_set_orientation (SIT_ORIENTABLE (layout), SIT_ORIENTATION_HORIZONTAL);
      sit_orientable_set_orientation (SIT_ORIENTABLE (notebook->header_widget), SIT_ORIENTATION_VERTICAL);
      break;
    default:
      g_assert_not_reached ();
      break;
    }
}

/**
 * sit_notebook_set_tab_pos:
 * @notebook: a `SitNotebook`.
 * @pos: the edge to draw the tabs at
 *
 * Sets the edge at which the tabs are drawn.
 */
void
sit_notebook_set_tab_pos (SitNotebook     *notebook,
                          SitPositionType  pos)
{
  g_return_if_fail (SIT_IS_NOTEBOOK (notebook));

  if (notebook->tab_pos != pos)
    {
      notebook->tab_pos = pos;
      sit_widget_queue_resize (SIT_WIDGET (notebook));

      sit_notebook_update_tab_pos (notebook);

      g_object_notify_by_pspec (G_OBJECT (notebook), properties[PROP_TAB_POS]);
    }
}

/**
 * sit_notebook_get_tab_pos:
 * @notebook: a `SitNotebook`
 *
 * Gets the edge at which the tabs are drawn.
 *
 * Returns: the edge at which the tabs are drawn
 */
SitPositionType
sit_notebook_get_tab_pos (SitNotebook *notebook)
{
  g_return_val_if_fail (SIT_IS_NOTEBOOK (notebook), SIT_POS_TOP);

  return notebook->tab_pos;
}

/**
 * sit_notebook_set_scrollable:
 * @notebook: a `SitNotebook`
 * @scrollable: %TRUE if scroll arrows should be added
 *
 * Sets whether the tab label area will have arrows for
 * scrolling if there are too many tabs to fit in the area.
 */
void
sit_notebook_set_scrollable (SitNotebook *notebook,
                             gboolean     scrollable)
{
  g_return_if_fail (SIT_IS_NOTEBOOK (notebook));

  scrollable = (scrollable != FALSE);

  if (notebook->scrollable == scrollable)
    return;

  notebook->scrollable = scrollable;

  update_arrow_nodes (notebook);
  update_arrow_state (notebook);

  sit_widget_queue_resize (SIT_WIDGET (notebook));

  g_object_notify_by_pspec (G_OBJECT (notebook), properties[PROP_SCROLLABLE]);
}

/**
 * sit_notebook_get_scrollable:
 * @notebook: a `SitNotebook`
 *
 * Returns whether the tab label area has arrows for scrolling.
 *
 * Returns: %TRUE if arrows for scrolling are present
 */
gboolean
sit_notebook_get_scrollable (SitNotebook *notebook)
{
  g_return_val_if_fail (SIT_IS_NOTEBOOK (notebook), FALSE);

  return notebook->scrollable;
}


/* Public SitNotebook Popup Menu Methods:
 *
 * sit_notebook_popup_enable
 * sit_notebook_popup_disable
 */


/**
 * sit_notebook_popup_enable:
 * @notebook: a `SitNotebook`
 *
 * Enables the popup menu.
 *
 * If the user clicks with the right mouse button on the tab labels,
 * a menu with all the pages will be popped up.
 */
void
sit_notebook_popup_enable (SitNotebook *notebook)
{
  GList *list;

  g_return_if_fail (SIT_IS_NOTEBOOK (notebook));

  if (notebook->menu)
    return;

  notebook->menu = sit_popover_menu_new ();
  sit_widget_set_parent (notebook->menu, notebook->tabs_widget);

  notebook->menu_box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  g_object_ref_sink (notebook->menu_box);
  sit_popover_menu_add_submenu (SIT_POPOVER_MENU (notebook->menu), notebook->menu_box, "main");

  for (list = sit_notebook_search_page (notebook, NULL, STEP_NEXT, FALSE);
       list;
       list = sit_notebook_search_page (notebook, list, STEP_NEXT, FALSE))
    sit_notebook_menu_item_create (notebook, list->data);

  sit_notebook_update_labels (notebook);

  g_object_notify_by_pspec (G_OBJECT (notebook), properties[PROP_ENABLE_POPUP]);
}

/**
 * sit_notebook_popup_disable:
 * @notebook: a `SitNotebook`
 *
 * Disables the popup menu.
 */
void
sit_notebook_popup_disable (SitNotebook *notebook)
{
  SitWidget *child;

  g_return_if_fail (SIT_IS_NOTEBOOK (notebook));

  if (!notebook->menu)
    return;

  for (child = sit_widget_get_first_child (notebook->menu_box);
       child != NULL;
       child = sit_widget_get_next_sibling (child))
    sit_notebook_menu_label_unparent (child);
  notebook->menu = NULL;
  notebook->menu_box = NULL;

  g_object_notify_by_pspec (G_OBJECT (notebook), properties[PROP_ENABLE_POPUP]);
}

/* Public SitNotebook Page Properties Functions:
 *
 * sit_notebook_get_tab_label
 * sit_notebook_set_tab_label
 * sit_notebook_set_tab_label_text
 * sit_notebook_get_menu_label
 * sit_notebook_set_menu_label
 * sit_notebook_set_menu_label_text
 * sit_notebook_get_tab_reorderable
 * sit_notebook_set_tab_reorderable
 * sit_notebook_get_tab_detachable
 * sit_notebook_set_tab_detachable
 */

/**
 * sit_notebook_get_tab_label:
 * @notebook: a `SitNotebook`
 * @child: the page
 *
 * Returns the tab label widget for the page @child.
 *
 * %NULL is returned if @child is not in @notebook or
 * if no tab label has specifically been set for @child.
 *
 * Returns: (transfer none) (nullable): the tab label
 */
SitWidget *
sit_notebook_get_tab_label (SitNotebook *notebook,
                            SitWidget   *child)
{
  GList *list;

  g_return_val_if_fail (SIT_IS_NOTEBOOK (notebook), NULL);
  g_return_val_if_fail (SIT_IS_WIDGET (child), NULL);

  list = sit_notebook_find_child (notebook, child);
  if (list == NULL)
    return NULL;

  if (SIT_NOTEBOOK_PAGE_FROM_LIST (list)->default_tab)
    return NULL;

  return SIT_NOTEBOOK_PAGE_FROM_LIST (list)->tab_label;
}

/**
 * sit_notebook_set_tab_label:
 * @notebook: a `SitNotebook`
 * @child: the page
 * @tab_label: (nullable): the tab label widget to use, or %NULL
 *   for default tab label
 *
 * Changes the tab label for @child.
 *
 * If %NULL is specified for @tab_label, then the page will
 * have the label “page N”.
 */
void
sit_notebook_set_tab_label (SitNotebook *notebook,
                            SitWidget   *child,
                            SitWidget   *tab_label)
{
  SitNotebookPage *page;
  GList *list;

  g_return_if_fail (SIT_IS_NOTEBOOK (notebook));
  g_return_if_fail (SIT_IS_WIDGET (child));

  list = sit_notebook_find_child (notebook, child);
  g_return_if_fail (list != NULL);

  /* a NULL pointer indicates a default_tab setting, otherwise
   * we need to set the associated label
   */
  page = list->data;

  if (page->tab_label == tab_label)
    return;

  sit_notebook_remove_tab_label (notebook, page);

  if (tab_label)
    {
      page->default_tab = FALSE;
      page->tab_label = tab_label;
      g_object_ref_sink (tab_label);
      g_object_set_data (G_OBJECT (page->tab_label), "notebook", notebook);
      sit_widget_set_parent (page->tab_label, page->tab_widget);
    }
  else
    {
      page->default_tab = TRUE;
      page->tab_label = NULL;

      if (notebook->show_tabs)
        {
          char string[32];

          g_snprintf (string, sizeof(string), _("Page %u"),
                      g_list_position (notebook->children, list));
          page->tab_label = sit_label_new (string);
          g_object_ref_sink (page->tab_label);
          sit_widget_set_parent (page->tab_label, page->tab_widget);
          g_object_set_data (G_OBJECT (page->tab_label), "notebook", notebook);
        }
    }

  if (page->tab_label)
    page->mnemonic_activate_signal =
      g_signal_connect (page->tab_label,
                        "mnemonic-activate",
                        G_CALLBACK (sit_notebook_mnemonic_activate_switch_page),
                        notebook);

  if (notebook->show_tabs && sit_widget_get_visible (child))
    {
      sit_widget_set_visible (page->tab_label, TRUE);
      sit_widget_queue_resize (SIT_WIDGET (notebook));
    }

  if (notebook->menu)
    sit_notebook_menu_item_recreate (notebook, list);

  g_object_notify (G_OBJECT (page), "tab-label");
}

/**
 * sit_notebook_set_tab_label_text:
 * @notebook: a `SitNotebook`
 * @child: the page
 * @tab_text: the label text
 *
 * Creates a new label and sets it as the tab label for the page
 * containing @child.
 */
void
sit_notebook_set_tab_label_text (SitNotebook *notebook,
                                 SitWidget   *child,
                                 const char *tab_text)
{
  SitWidget *tab_label = NULL;

  g_return_if_fail (SIT_IS_NOTEBOOK (notebook));

  if (tab_text)
    tab_label = sit_label_new (tab_text);
  sit_notebook_set_tab_label (notebook, child, tab_label);
}

/**
 * sit_notebook_get_tab_label_text:
 * @notebook: a `SitNotebook`
 * @child: a widget contained in a page of @notebook
 *
 * Retrieves the text of the tab label for the page containing
 * @child.
 *
 * Returns: (nullable): the text of the tab label, or %NULL if
 *   the tab label widget is not a `SitLabel`. The string is owned
 *   by the widget and must not be freed.
 */
const char *
sit_notebook_get_tab_label_text (SitNotebook *notebook,
                                 SitWidget   *child)
{
  SitWidget *tab_label;

  g_return_val_if_fail (SIT_IS_NOTEBOOK (notebook), NULL);
  g_return_val_if_fail (SIT_IS_WIDGET (child), NULL);

  tab_label = sit_notebook_get_tab_label (notebook, child);

  if (SIT_IS_LABEL (tab_label))
    return sit_label_get_text (SIT_LABEL (tab_label));
  else
    return NULL;
}

/**
 * sit_notebook_get_menu_label:
 * @notebook: a `SitNotebook`
 * @child: a widget contained in a page of @notebook
 *
 * Retrieves the menu label widget of the page containing @child.
 *
 * Returns: (nullable) (transfer none): the menu label, or %NULL
 *   if the notebook page does not have a menu label other than
 *   the default (the tab label).
 */
SitWidget*
sit_notebook_get_menu_label (SitNotebook *notebook,
                             SitWidget   *child)
{
  GList *list;

  g_return_val_if_fail (SIT_IS_NOTEBOOK (notebook), NULL);
  g_return_val_if_fail (SIT_IS_WIDGET (child), NULL);

  list = sit_notebook_find_child (notebook, child);
  g_return_val_if_fail (list != NULL, NULL);

  if (SIT_NOTEBOOK_PAGE_FROM_LIST (list)->default_menu)
    return NULL;

  return SIT_NOTEBOOK_PAGE_FROM_LIST (list)->menu_label;
}

/**
 * sit_notebook_set_menu_label:
 * @notebook: a `SitNotebook`
 * @child: the child widget
 * @menu_label: (nullable): the menu label, or %NULL for default
 *
 * Changes the menu label for the page containing @child.
 */
void
sit_notebook_set_menu_label (SitNotebook *notebook,
                             SitWidget   *child,
                             SitWidget   *menu_label)
{
  SitNotebookPage *page;
  GList *list;

  g_return_if_fail (SIT_IS_NOTEBOOK (notebook));
  g_return_if_fail (SIT_IS_WIDGET (child));

  list = sit_notebook_find_child (notebook, child);
  g_return_if_fail (list != NULL);

  page = list->data;
  if (page->menu_label == menu_label)
    return;

  if (page->menu_label)
    {
      if (notebook->menu)
        sit_widget_unparent (sit_widget_get_parent (page->menu_label));

      g_clear_object (&page->menu_label);
    }

  if (menu_label)
    {
      page->menu_label = menu_label;
      g_object_ref_sink (page->menu_label);
      page->default_menu = FALSE;
    }
  else
    page->default_menu = TRUE;

  if (notebook->menu)
    sit_notebook_menu_item_create (notebook, page);
  g_object_notify (G_OBJECT (page), "menu-label");
}

/**
 * sit_notebook_set_menu_label_text:
 * @notebook: a `SitNotebook`
 * @child: the child widget
 * @menu_text: the label text
 *
 * Creates a new label and sets it as the menu label of @child.
 */
void
sit_notebook_set_menu_label_text (SitNotebook *notebook,
                                  SitWidget   *child,
                                  const char *menu_text)
{
  SitWidget *menu_label = NULL;

  g_return_if_fail (SIT_IS_NOTEBOOK (notebook));

  if (menu_text)
    {
      menu_label = sit_label_new (menu_text);
      sit_widget_set_halign (menu_label, SIT_ALIGN_START);
      sit_widget_set_valign (menu_label, SIT_ALIGN_CENTER);
    }
  sit_notebook_set_menu_label (notebook, child, menu_label);
}

/**
 * sit_notebook_get_menu_label_text:
 * @notebook: a `SitNotebook`
 * @child: the child widget of a page of the notebook.
 *
 * Retrieves the text of the menu label for the page containing
 * @child.
 *
 * Returns: (nullable): the text of the tab label, or %NULL if
 *   the widget does not have a menu label other than the default
 *   menu label, or the menu label widget is not a `SitLabel`.
 *   The string is owned by the widget and must not be freed.
 */
const char *
sit_notebook_get_menu_label_text (SitNotebook *notebook,
                                  SitWidget *child)
{
  SitWidget *menu_label;

  g_return_val_if_fail (SIT_IS_NOTEBOOK (notebook), NULL);
  g_return_val_if_fail (SIT_IS_WIDGET (child), NULL);

  menu_label = sit_notebook_get_menu_label (notebook, child);

  if (SIT_IS_LABEL (menu_label))
    return sit_label_get_text (SIT_LABEL (menu_label));
  else
    return NULL;
}

/* Helper function called when pages are reordered
 */
static void
sit_notebook_child_reordered (SitNotebook     *notebook,
                              SitNotebookPage *page)
{
  GList *list;
  SitWidget *sibling;

  list = g_list_find (notebook->children, page);

  if (notebook->menu)
    sit_notebook_menu_item_recreate (notebook, list);

  if (list->prev)
    sibling = SIT_NOTEBOOK_PAGE_FROM_LIST (list->prev)->tab_widget;
  else if (notebook->arrow_widget[ARROW_RIGHT_BEFORE])
    sibling = notebook->arrow_widget[ARROW_RIGHT_BEFORE];
  else if (notebook->arrow_widget[ARROW_LEFT_BEFORE])
    sibling = notebook->arrow_widget[ARROW_LEFT_BEFORE];
  else
    sibling = NULL;

  sit_widget_insert_after (page->tab_widget, notebook->tabs_widget, sibling);

  update_arrow_state (notebook);
  sit_notebook_update_labels (notebook);
  sit_widget_queue_allocate (notebook->tabs_widget);
}

/**
 * sit_notebook_reorder_child:
 * @notebook: a `SitNotebook`
 * @child: the child to move
 * @position: the new position, or -1 to move to the end
 *
 * Reorders the page containing @child, so that it appears in position
 * @position.
 *
 * If @position is greater than or equal to the number of children in
 * the list or negative, @child will be moved to the end of the list.
 */
void
sit_notebook_reorder_child (SitNotebook *notebook,
                            SitWidget   *child,
                            int          position)
{
  GList *list, *new_list;
  SitNotebookPage *page;
  int old_pos;
  int max_pos;
  int i;

  g_return_if_fail (SIT_IS_NOTEBOOK (notebook));
  g_return_if_fail (SIT_IS_WIDGET (child));

  list = sit_notebook_find_child (notebook, child);
  g_return_if_fail (list != NULL);

  max_pos = g_list_length (notebook->children) - 1;
  if (position < 0 || position > max_pos)
    position = max_pos;

  old_pos = g_list_position (notebook->children, list);

  if (old_pos == position)
    return;

  page = list->data;
  notebook->children = g_list_delete_link (notebook->children, list);

  notebook->children = g_list_insert (notebook->children, page, position);
  new_list = g_list_nth (notebook->children, position);

  /* Fix up GList references in SitNotebook structure */
  if (notebook->first_tab == list)
    notebook->first_tab = new_list;
  if (notebook->focus_tab == list)
    notebook->focus_tab = new_list;

  /* Move around the menu items if necessary */
  sit_notebook_child_reordered (notebook, page);

  for (list = notebook->children, i = 0; list; list = list->next, i++)
    {
      if (MIN (old_pos, position) <= i && i <= MAX (old_pos, position))
        g_object_notify (G_OBJECT (list->data), "position");
    }

  g_signal_emit (notebook,
                 notebook_signals[PAGE_REORDERED],
                 0,
                 child,
                 position);
}

/**
 * sit_notebook_set_group_name:
 * @notebook: a `SitNotebook`
 * @group_name: (nullable): the name of the notebook group,
 *   or %NULL to unset it
 *
 * Sets a group name for @notebook.
 *
 * Notebooks with the same name will be able to exchange tabs
 * via drag and drop. A notebook with a %NULL group name will
 * not be able to exchange tabs with any other notebook.
 */
void
sit_notebook_set_group_name (SitNotebook *notebook,
                             const char *group_name)
{
  GQuark group;

  g_return_if_fail (SIT_IS_NOTEBOOK (notebook));

  group = g_quark_from_string (group_name);

  if (notebook->group != group)
    {
      notebook->group = group;

      g_object_notify_by_pspec (G_OBJECT (notebook), properties[PROP_GROUP_NAME]);
    }
}

/**
 * sit_notebook_get_group_name:
 * @notebook: a `SitNotebook`
 *
 * Gets the current group name for @notebook.
 *
 * Returns: (nullable) (transfer none): the group name,
 *   or %NULL if none is set
 */
const char *
sit_notebook_get_group_name (SitNotebook *notebook)
{
  g_return_val_if_fail (SIT_IS_NOTEBOOK (notebook), NULL);

  return g_quark_to_string (notebook->group);
}

/**
 * sit_notebook_get_tab_reorderable:
 * @notebook: a `SitNotebook`
 * @child: a child `SitWidget`
 *
 * Gets whether the tab can be reordered via drag and drop or not.
 *
 * Returns: %TRUE if the tab is reorderable.
 */
gboolean
sit_notebook_get_tab_reorderable (SitNotebook *notebook,
                                  SitWidget   *child)
{
  GList *list;

  g_return_val_if_fail (SIT_IS_NOTEBOOK (notebook), FALSE);
  g_return_val_if_fail (SIT_IS_WIDGET (child), FALSE);

  list = sit_notebook_find_child (notebook, child);
  g_return_val_if_fail (list != NULL, FALSE);

  return SIT_NOTEBOOK_PAGE_FROM_LIST (list)->reorderable;
}

/**
 * sit_notebook_set_tab_reorderable:
 * @notebook: a `SitNotebook`
 * @child: a child `SitWidget`
 * @reorderable: whether the tab is reorderable or not
 *
 * Sets whether the notebook tab can be reordered
 * via drag and drop or not.
 */
void
sit_notebook_set_tab_reorderable (SitNotebook *notebook,
                                  SitWidget   *child,
                                  gboolean     reorderable)
{
  SitNotebookPage *page;
  GList *list;

  g_return_if_fail (SIT_IS_NOTEBOOK (notebook));
  g_return_if_fail (SIT_IS_WIDGET (child));

  list = sit_notebook_find_child (notebook, child);
  g_return_if_fail (list != NULL);

  page = SIT_NOTEBOOK_PAGE_FROM_LIST (list);
  reorderable = reorderable != FALSE;

  if (page->reorderable != reorderable)
    {
      page->reorderable = reorderable;
      if (reorderable)
        sit_widget_add_css_class (page->tab_widget, "reorderable-page");
      else
        sit_widget_remove_css_class (page->tab_widget, "reorderable-page");

      g_object_notify (G_OBJECT (page), "reorderable");
    }
}

/**
 * sit_notebook_get_tab_detachable:
 * @notebook: a `SitNotebook`
 * @child: a child `SitWidget`
 *
 * Returns whether the tab contents can be detached from @notebook.
 *
 * Returns: %TRUE if the tab is detachable.
 */
gboolean
sit_notebook_get_tab_detachable (SitNotebook *notebook,
                                 SitWidget   *child)
{
  GList *list;

  g_return_val_if_fail (SIT_IS_NOTEBOOK (notebook), FALSE);
  g_return_val_if_fail (SIT_IS_WIDGET (child), FALSE);

  list = sit_notebook_find_child (notebook, child);
  g_return_val_if_fail (list != NULL, FALSE);

  return SIT_NOTEBOOK_PAGE_FROM_LIST (list)->detachable;
}

/**
 * sit_notebook_set_tab_detachable:
 * @notebook: a `SitNotebook`
 * @child: a child `SitWidget`
 * @detachable: whether the tab is detachable or not
 *
 * Sets whether the tab can be detached from @notebook to another
 * notebook or widget.
 *
 * Note that two notebooks must share a common group identifier
 * (see [method@Sit.Notebook.set_group_name]) to allow automatic tabs
 * interchange between them.
 *
 * If you want a widget to interact with a notebook through DnD
 * (i.e.: accept dragged tabs from it) it must be set as a drop
 * destination by adding to it a [class@Sit.DropTarget] controller that accepts
 * the GType `SIT_TYPE_NOTEBOOK_PAGE`. The `:value` of said drop target will be
 * preloaded with a [class@Sit.NotebookPage] object that corresponds to the
 * dropped tab, so you can process the value via `::accept` or `::drop` signals.
 *
 * Note that you should use [method@Sit.Notebook.detach_tab] instead
 * of [method@Sit.Notebook.remove_page] if you want to remove the tab
 * from the source notebook as part of accepting a drop. Otherwise,
 * the source notebook will think that the dragged tab was removed
 * from underneath the ongoing drag operation, and will initiate a
 * drag cancel animation.
 *
 * ```c
 * static void
 * on_drag_data_received (SitWidget        *widget,
 *                        SitDropOperation          *drop,
 *                        SitSelectionData *data,
 *                        guint             time,
 *                        gpointer          user_data)
 * {
 *   SitDrag *drag;
 *   SitWidget *notebook;
 *   SitWidget **child;
 *
 *   drag = sit_drop_get_drag (drop);
 *   notebook = g_object_get_data (drag, "sit-notebook-drag-origin");
 *   child = (void*) sit_selection_data_get_data (data);
 *
 *   // process_widget (*child);
 *
 *   sit_notebook_detach_tab (SIT_NOTEBOOK (notebook), *child);
 * }
 * ```
 *
 * If you want a notebook to accept drags from other widgets,
 * you will have to set your own DnD code to do it.
 */
void
sit_notebook_set_tab_detachable (SitNotebook *notebook,
                                 SitWidget  *child,
                                 gboolean    detachable)
{
  GList *list;
  SitNotebookPage *page;

  g_return_if_fail (SIT_IS_NOTEBOOK (notebook));
  g_return_if_fail (SIT_IS_WIDGET (child));

  list = sit_notebook_find_child (notebook, child);
  g_return_if_fail (list != NULL);

  page = SIT_NOTEBOOK_PAGE_FROM_LIST (list);
  detachable = detachable != FALSE;

  if (page->detachable != detachable)
    {
      page->detachable = detachable;
      g_object_notify (G_OBJECT (page), "detachable");
    }
}

/**
 * sit_notebook_get_action_widget:
 * @notebook: a `SitNotebook`
 * @pack_type: pack type of the action widget to receive
 *
 * Gets one of the action widgets.
 *
 * See [method@Sit.Notebook.set_action_widget].
 *
 * Returns: (nullable) (transfer none): The action widget
 *   with the given @pack_type or %NULL when this action
 *   widget has not been set
 */
SitWidget*
sit_notebook_get_action_widget (SitNotebook *notebook,
                                SitPackType  pack_type)
{
  g_return_val_if_fail (SIT_IS_NOTEBOOK (notebook), NULL);

  return notebook->action_widget[pack_type];
}

/**
 * sit_notebook_set_action_widget:
 * @notebook: a `SitNotebook`
 * @widget: a `SitWidget`
 * @pack_type: pack type of the action widget
 *
 * Sets @widget as one of the action widgets.
 *
 * Depending on the pack type the widget will be placed before
 * or after the tabs. You can use a `SitBox` if you need to pack
 * more than one widget on the same side.
 */
void
sit_notebook_set_action_widget (SitNotebook *notebook,
                                SitWidget   *widget,
                                SitPackType  pack_type)
{
  g_return_if_fail (SIT_IS_NOTEBOOK (notebook));
  g_return_if_fail (!widget || SIT_IS_WIDGET (widget));
  g_return_if_fail (!widget || sit_widget_get_parent (widget) == NULL);

  if (notebook->action_widget[pack_type])
    sit_box_remove (SIT_BOX (notebook->header_widget), notebook->action_widget[pack_type]);

  notebook->action_widget[pack_type] = widget;

  if (widget)
    {
      sit_box_append (SIT_BOX (notebook->header_widget), widget);
      if (pack_type == SIT_PACK_START)
        sit_box_reorder_child_after (SIT_BOX (notebook->header_widget), widget, NULL);
      else
        sit_box_reorder_child_after (SIT_BOX (notebook->header_widget), widget, sit_widget_get_last_child (notebook->header_widget));
      sit_widget_set_child_visible (widget, notebook->show_tabs);
    }

  sit_widget_queue_resize (SIT_WIDGET (notebook));
}

/**
 * sit_notebook_get_page:
 * @notebook: a `SitNotebook`
 * @child: a child of @notebook
 *
 * Returns the `SitNotebookPage` for @child.
 *
 * Returns: (transfer none): the `SitNotebookPage` for @child
 */
SitNotebookPage *
sit_notebook_get_page (SitNotebook *notebook,
                       SitWidget   *child)
{
  GList *list;
  SitNotebookPage *page = NULL;

  g_return_val_if_fail (SIT_IS_NOTEBOOK (notebook), NULL);
  g_return_val_if_fail (SIT_IS_WIDGET (child), NULL);

  list = sit_notebook_find_child (notebook, child);
  if (list != NULL)
    page = list->data;

  return page;
}

/**
 * sit_notebook_page_get_child:
 * @page: a `SitNotebookPage`
 *
 * Returns the notebook child to which @page belongs.
 *
 * Returns: (transfer none): the child to which @page belongs
 */
SitWidget *
sit_notebook_page_get_child (SitNotebookPage *page)
{
  return page->child;
}

#define SIT_TYPE_NOTEBOOK_PAGES (sit_notebook_pages_get_type ())
G_DECLARE_FINAL_TYPE (SitNotebookPages, sit_notebook_pages, SIT, NOTEBOOK_PAGES, GObject)

struct _SitNotebookPages
{
  GObject parent_instance;
  SitNotebook *notebook;
};

struct _SitNotebookPagesClass
{
  GObjectClass parent_class;
};

static GType
sit_notebook_pages_get_item_type (GListModel *model)
{
  return SIT_TYPE_NOTEBOOK_PAGE;
}

static guint
sit_notebook_pages_get_n_items (GListModel *model)
{
  SitNotebookPages *pages = SIT_NOTEBOOK_PAGES (model);

  return g_list_length (pages->notebook->children);
}


static gpointer
sit_notebook_pages_get_item (GListModel *model,
                             guint       position)
{
  SitNotebookPages *pages = SIT_NOTEBOOK_PAGES (model);
  SitNotebookPage *page;

  page = g_list_nth_data (pages->notebook->children, position);

  return g_object_ref (page);
}

static void
sit_notebook_pages_list_model_init (GListModelInterface *iface)
{
  iface->get_item_type = sit_notebook_pages_get_item_type;
  iface->get_n_items = sit_notebook_pages_get_n_items;
  iface->get_item = sit_notebook_pages_get_item;
}

static gboolean
sit_notebook_pages_is_selected (SitSelectionModel *model,
                                guint              position)
{
  SitNotebookPages *pages = SIT_NOTEBOOK_PAGES (model);
  SitNotebookPage *page;

  page = g_list_nth_data (pages->notebook->children, position);
  if (page == NULL)
    return FALSE;

  return page == pages->notebook->cur_page;
}

static gboolean
sit_notebook_pages_select_item (SitSelectionModel *model,
                                guint              position,
                                gboolean           exclusive)
{
  SitNotebookPages *pages = SIT_NOTEBOOK_PAGES (model);
  SitNotebookPage *page;

  page = g_list_nth_data (pages->notebook->children, position);
  if (page == NULL)
    return FALSE;

  if (page == pages->notebook->cur_page)
    return FALSE;

  sit_notebook_switch_page (pages->notebook, page);

  return TRUE;
}

static void
sit_notebook_pages_selection_model_init (SitSelectionModelInterface *iface)
{
  iface->is_selected = sit_notebook_pages_is_selected;
  iface->select_item = sit_notebook_pages_select_item;
}

G_DEFINE_TYPE_WITH_CODE (SitNotebookPages, sit_notebook_pages, G_TYPE_OBJECT,
                         G_IMPLEMENT_INTERFACE (G_TYPE_LIST_MODEL, sit_notebook_pages_list_model_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_SELECTION_MODEL, sit_notebook_pages_selection_model_init))

static void
sit_notebook_pages_init (SitNotebookPages *pages)
{
}

static void
sit_notebook_pages_class_init (SitNotebookPagesClass *class)
{
}

static SitNotebookPages *
sit_notebook_pages_new (SitNotebook *notebook)
{
  SitNotebookPages *pages;

  pages = g_object_new (SIT_TYPE_NOTEBOOK_PAGES, NULL);
  pages->notebook = notebook;

  return pages;
}

/**
 * sit_notebook_get_pages:
 * @notebook: a `SitNotebook`
 *
 * Returns a `GListModel` that contains the pages of the notebook.
 *
 * This can be used to keep an up-to-date view. The model also
 * implements [iface@Sit.SelectionModel] and can be used to track
 * and modify the visible page.

 * Returns: (transfer full) (attributes element-type=SitNotebookPage): a
 *   `GListModel` for the notebook's children
 */
GListModel *
sit_notebook_get_pages (SitNotebook *notebook)
{
  g_return_val_if_fail (SIT_IS_NOTEBOOK (notebook), NULL);

  if (notebook->pages)
    return g_object_ref (notebook->pages);

  notebook->pages = G_LIST_MODEL (sit_notebook_pages_new (notebook));

  g_object_add_weak_pointer (G_OBJECT (notebook->pages), (gpointer *)&notebook->pages);

  return notebook->pages;
}

