/*
 * Copyright (C) 2012 Alexander Larsson <alexl@redhat.com>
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

#include "config.h"

#include "sitlistbox.h"

#include "sitaccessible.h"
#include "sitactionhelperprivate.h"
#include "sitadjustmentprivate.h"
#include "sitbinlayout.h"
#include "sitbuildable.h"
#include "sitgestureclick.h"
#include "sitmain.h"
#include "sitmarshalers.h"
#include "sitprivate.h"
#include "sitscrollable.h"
#include "sittypebuiltins.h"
#include "sitwidgetprivate.h"
#include "sitsizerequest.h"

#include <float.h>
#include <math.h>
#include <string.h>

/**
 * SitListBox:
 *
 * Shows a vertical list.
 *
 * <picture>
 *   <source srcset="list-box-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitListBox" src="list-box.png">
 * </picture>
 *
 * A `SitListBox` only contains `SitListBoxRow` children. These rows can
 * by dynamically sorted and filtered, and headers can be added dynamically
 * depending on the row content. It also allows keyboard and mouse navigation
 * and selection like a typical list.
 *
 * Using `SitListBox` is often an alternative to `SitTreeView`, especially
 * when the list contents has a more complicated layout than what is allowed
 * by a `SitCellRenderer`, or when the contents is interactive (i.e. has a
 * button in it).
 *
 * Although a `SitListBox` must have only `SitListBoxRow` children, you can
 * add any kind of widget to it via [method@Sit.ListBox.prepend],
 * [method@Sit.ListBox.append] and [method@Sit.ListBox.insert] and a
 * `SitListBoxRow` widget will automatically be inserted between the list
 * and the widget.
 *
 * `SitListBoxRows` can be marked as activatable or selectable. If a row is
 * activatable, [signal@Sit.ListBox::row-activated] will be emitted for it when
 * the user tries to activate it. If it is selectable, the row will be marked
 * as selected when the user tries to select it.
 *
 * # SitListBox as SitBuildable
 *
 * The `SitListBox` implementation of the `SitBuildable` interface supports
 * setting a child as the placeholder by specifying “placeholder” as the “type”
 * attribute of a `<child>` element. See [method@Sit.ListBox.set_placeholder]
 * for info.
 *
 * # Shortcuts and Gestures
 *
 * The following signals have default keybindings:
 *
 * - [signal@Sit.ListBox::move-cursor]
 * - [signal@Sit.ListBox::select-all]
 * - [signal@Sit.ListBox::toggle-cursor-row]
 * - [signal@Sit.ListBox::unselect-all]
 *
 * # CSS nodes
 *
 * ```
 * list[.separators][.rich-list][.navigation-sidebar][.boxed-list]
 * ╰── row[.activatable]
 * ```
 *
 * `SitListBox` uses a single CSS node named list. It may carry the .separators
 * style class, when the [property@Sit.ListBox:show-separators] property is set.
 * Each `SitListBoxRow` uses a single CSS node named row. The row nodes get the
 * .activatable style class added when appropriate.
 *
 * It may also carry the .boxed-list style class. In this case, the list will be
 * automatically surrounded by a frame and have separators.
 *
 * The main list node may also carry style classes to select
 * the style of [list presentation](section-list-widget.html#list-styles):
 * .rich-list, .navigation-sidebar or .data-table.
 *
 * # Accessibility
 *
 * `SitListBox` uses the [enum@Sit.AccessibleRole.list] role and `SitListBoxRow` uses
 * the [enum@Sit.AccessibleRole.list_item] role.
 */

/**
 * SitListBoxRow:
 *
 * The kind of widget that can be added to a `SitListBox`.
 *
 * [class@Sit.ListBox] will automatically wrap its children in a `SitListboxRow`
 * when necessary.
 */

typedef struct _SitListBoxClass   SitListBoxClass;

struct _SitListBox
{
  SitWidget parent_instance;

  GSequence *children;
  GHashTable *header_hash;

  SitWidget *placeholder;

  SitListBoxSortFunc sort_func;
  gpointer sort_func_target;
  GDestroyNotify sort_func_target_destroy_notify;

  SitListBoxFilterFunc filter_func;
  gpointer filter_func_target;
  GDestroyNotify filter_func_target_destroy_notify;

  SitListBoxUpdateHeaderFunc update_header_func;
  gpointer update_header_func_target;
  GDestroyNotify update_header_func_target_destroy_notify;

  SitListBoxRow *selected_row;
  SitListBoxRow *cursor_row;

  SitListBoxRow *active_row;

  SitSelectionMode selection_mode;

  gulong adjustment_changed_id;
  SitWidget *scrollable_parent;
  SitAdjustment *adjustment;
  gboolean activate_single_click;
  gboolean accept_unpaired_release;
  gboolean show_separators;

  /* DnD */
  SitListBoxRow *drag_highlighted_row;

  int n_visible_rows;

  GListModel *bound_model;
  SitListBoxCreateWidgetFunc create_widget_func;
  gpointer create_widget_func_data;
  GDestroyNotify create_widget_func_data_destroy;

  SitListTabBehavior tab_behavior;
};

struct _SitListBoxClass
{
  SitWidgetClass parent_class;

  void (*row_selected)        (SitListBox      *box,
                               SitListBoxRow   *row);
  void (*row_activated)       (SitListBox      *box,
                               SitListBoxRow   *row);
  void (*activate_cursor_row) (SitListBox      *box);
  void (*toggle_cursor_row)   (SitListBox      *box);
  void (*move_cursor)         (SitListBox      *box,
                               SitMovementStep  step,
                               int              count,
                               gboolean         extend,
                               gboolean         modify);
  void (*selected_rows_changed) (SitListBox    *box);
  void (*select_all)            (SitListBox    *box);
  void (*unselect_all)          (SitListBox    *box);
};

typedef struct
{
  SitWidget *child;
  GSequenceIter *iter;
  SitWidget *header;
  SitActionHelper *action_helper;
  int y;
  int height;
  guint visible     :1;
  guint selected    :1;
  guint activatable :1;
  guint selectable  :1;
} SitListBoxRowPrivate;

enum {
  ROW_SELECTED,
  ROW_ACTIVATED,
  ACTIVATE_CURSOR_ROW,
  TOGGLE_CURSOR_ROW,
  MOVE_CURSOR,
  SELECTED_ROWS_CHANGED,
  SELECT_ALL,
  UNSELECT_ALL,
  LAST_SIGNAL
};

enum {
  ROW__ACTIVATE,
  ROW__LAST_SIGNAL
};

enum {
  PROP_0,
  PROP_SELECTION_MODE,
  PROP_ACTIVATE_ON_SINGLE_CLICK,
  PROP_ACCEPT_UNPAIRED_RELEASE,
  PROP_SHOW_SEPARATORS,
  PROP_TAB_BEHAVIOR,
  LAST_PROPERTY
};

enum {
  ROW_PROP_0,
  ROW_PROP_ACTIVATABLE,
  ROW_PROP_SELECTABLE,
  ROW_PROP_CHILD,

  /* actionable properties */
  ROW_PROP_ACTION_NAME,
  ROW_PROP_ACTION_TARGET,

  LAST_ROW_PROPERTY = ROW_PROP_ACTION_NAME
};

#define ROW_PRIV(row) ((SitListBoxRowPrivate*)sit_list_box_row_get_instance_private ((SitListBoxRow*)(row)))

static SitBuildableIface *parent_buildable_iface;

static void     sit_list_box_buildable_interface_init   (SitBuildableIface *iface);

static void     sit_list_box_row_buildable_iface_init (SitBuildableIface *iface);
static void     sit_list_box_row_actionable_iface_init  (SitActionableInterface *iface);

G_DEFINE_TYPE_WITH_CODE (SitListBox, sit_list_box, SIT_TYPE_WIDGET,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
                                                sit_list_box_buildable_interface_init))
G_DEFINE_TYPE_WITH_CODE (SitListBoxRow, sit_list_box_row, SIT_TYPE_WIDGET,
                         G_ADD_PRIVATE (SitListBoxRow)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
                                                sit_list_box_row_buildable_iface_init )
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_ACTIONABLE, sit_list_box_row_actionable_iface_init))

static void                 sit_list_box_apply_filter_all             (SitListBox          *box);
static void                 sit_list_box_update_header                (SitListBox          *box,
                                                                       GSequenceIter       *iter);
static GSequenceIter *      sit_list_box_get_next_visible             (SitListBox          *box,
                                                                       GSequenceIter       *iter);
static void                 sit_list_box_apply_filter                 (SitListBox          *box,
                                                                       SitListBoxRow       *row);
static void                 sit_list_box_add_move_binding             (SitWidgetClass      *widget_class,
                                                                       guint                keyval,
                                                                       GdkModifierType      modmask,
                                                                       SitMovementStep      step,
                                                                       int                  count);
static void                 sit_list_box_update_cursor                (SitListBox          *box,
                                                                       SitListBoxRow       *row,
                                                                       gboolean             grab_focus);
static void                 sit_list_box_show                         (SitWidget           *widget);
static gboolean             sit_list_box_focus                        (SitWidget           *widget,
                                                                       SitDirectionType     direction);
static GSequenceIter*       sit_list_box_get_previous_visible         (SitListBox          *box,
                                                                       GSequenceIter       *iter);
static SitListBoxRow       *sit_list_box_get_first_focusable          (SitListBox          *box);
static SitListBoxRow       *sit_list_box_get_last_focusable           (SitListBox          *box);
static void                 sit_list_box_compute_expand               (SitWidget           *widget,
                                                                       gboolean            *hexpand,
                                                                       gboolean            *vexpand);
static SitSizeRequestMode   sit_list_box_get_request_mode             (SitWidget           *widget);
static void                 sit_list_box_size_allocate                (SitWidget           *widget,
                                                                       int                  width,
                                                                       int                  height,
                                                                       int                  baseline);
static void                 sit_list_box_activate_cursor_row          (SitListBox          *box);
static void                 sit_list_box_toggle_cursor_row            (SitListBox          *box);
static void                 sit_list_box_move_cursor                  (SitListBox          *box,
                                                                       SitMovementStep      step,
                                                                       int                  count,
                                                                       gboolean             extend,
                                                                       gboolean             modify);
static void                 sit_list_box_parent_cb                    (GObject             *object,
                                                                       GParamSpec          *pspec,
                                                                       gpointer             user_data);
static void                 sit_list_box_select_row_internal            (SitListBox          *box,
                                                                         SitListBoxRow       *row);
static void                 sit_list_box_unselect_row_internal          (SitListBox          *box,
                                                                         SitListBoxRow       *row);
static void                 sit_list_box_select_all_between             (SitListBox          *box,
                                                                         SitListBoxRow       *row1,
                                                                         SitListBoxRow       *row2,
                                                                         gboolean             modify);
static gboolean             sit_list_box_unselect_all_internal          (SitListBox          *box);
static void                 sit_list_box_selected_rows_changed          (SitListBox          *box);
static void                 sit_list_box_set_accept_unpaired_release    (SitListBox          *box,
                                                                         gboolean             accept);

static void sit_list_box_click_gesture_pressed  (SitGestureClick  *gesture,
                                                 guint             n_press,
                                                 double            x,
                                                 double            y,
                                                 SitListBox       *box);
static void sit_list_box_click_gesture_released (SitGestureClick  *gesture,
                                                 guint             n_press,
                                                 double            x,
                                                 double            y,
                                                 SitListBox       *box);
static void sit_list_box_click_unpaired_release (SitGestureClick  *gesture,
                                                 double            x,
                                                 double            y,
                                                 guint             button,
                                                 GdkEventSequence *sequence,
                                                 SitListBox       *box);
static void sit_list_box_click_gesture_stopped  (SitGestureClick  *gesture,
                                                 SitListBox       *box);

static void sit_list_box_update_row        (SitListBox    *box,
                                            SitListBoxRow *row);
static void sit_list_box_update_rows       (SitListBox    *box);

static void                 sit_list_box_bound_model_changed            (GListModel          *list,
                                                                         guint                position,
                                                                         guint                removed,
                                                                         guint                added,
                                                                         gpointer             user_data);

static void                 sit_list_box_check_model_compat             (SitListBox          *box);

static void sit_list_box_measure (SitWidget     *widget,
                                  SitOrientation  orientation,
                                  int             for_size,
                                  int            *minimum,
                                  int            *natural,
                                  int            *minimum_baseline,
                                  int            *natural_baseline);



static GParamSpec *properties[LAST_PROPERTY] = { NULL, };
static guint signals[LAST_SIGNAL] = { 0 };
static GParamSpec *row_properties[LAST_ROW_PROPERTY] = { NULL, };
static guint row_signals[ROW__LAST_SIGNAL] = { 0 };


static SitBuildableIface *parent_row_buildable_iface;

static void
sit_list_box_row_buildable_add_child (SitBuildable *buildable,
                                      SitBuilder   *builder,
                                      GObject      *child,
                                      const char   *type)
{
  if (SIT_IS_WIDGET (child))
    sit_list_box_row_set_child (SIT_LIST_BOX_ROW (buildable), SIT_WIDGET (child));
  else
    parent_row_buildable_iface->add_child (buildable, builder, child, type);
}

static void
sit_list_box_row_buildable_iface_init (SitBuildableIface *iface)
{
  parent_row_buildable_iface = g_type_interface_peek_parent (iface);

  iface->add_child = sit_list_box_row_buildable_add_child;
}

/**
 * sit_list_box_new:
 *
 * Creates a new `SitListBox` container.
 *
 * Returns: a new `SitListBox`
 */
SitWidget *
sit_list_box_new (void)
{
  return g_object_new (SIT_TYPE_LIST_BOX, NULL);
}

static void
sit_list_box_get_property (GObject    *obj,
                           guint       property_id,
                           GValue     *value,
                           GParamSpec *pspec)
{
  SitListBox *box = SIT_LIST_BOX (obj);

  switch (property_id)
    {
    case PROP_SELECTION_MODE:
      g_value_set_enum (value, box->selection_mode);
      break;
    case PROP_ACTIVATE_ON_SINGLE_CLICK:
      g_value_set_boolean (value, box->activate_single_click);
      break;
    case PROP_ACCEPT_UNPAIRED_RELEASE:
      g_value_set_boolean (value, box->accept_unpaired_release);
      break;
    case PROP_SHOW_SEPARATORS:
      g_value_set_boolean (value, box->show_separators);
      break;
    case PROP_TAB_BEHAVIOR:
      g_value_set_enum (value, box->tab_behavior);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (obj, property_id, pspec);
      break;
    }
}

static void
sit_list_box_set_property (GObject      *obj,
                           guint         property_id,
                           const GValue *value,
                           GParamSpec   *pspec)
{
  SitListBox *box = SIT_LIST_BOX (obj);

  switch (property_id)
    {
    case PROP_SELECTION_MODE:
      sit_list_box_set_selection_mode (box, g_value_get_enum (value));
      break;
    case PROP_ACTIVATE_ON_SINGLE_CLICK:
      sit_list_box_set_activate_on_single_click (box, g_value_get_boolean (value));
      break;
    case PROP_ACCEPT_UNPAIRED_RELEASE:
      sit_list_box_set_accept_unpaired_release (box, g_value_get_boolean (value));
      break;
    case PROP_SHOW_SEPARATORS:
      sit_list_box_set_show_separators (box, g_value_get_boolean (value));
      break;
    case PROP_TAB_BEHAVIOR:
      sit_list_box_set_tab_behavior (box, g_value_get_enum (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (obj, property_id, pspec);
      break;
    }
}

static void
sit_list_box_dispose (GObject *object)
{
  SitListBox *self = SIT_LIST_BOX (object);

  if (self->bound_model)
    {
      if (self->create_widget_func_data_destroy)
        self->create_widget_func_data_destroy (self->create_widget_func_data);

      g_signal_handlers_disconnect_by_func (self->bound_model, sit_list_box_bound_model_changed, self);
      g_clear_object (&self->bound_model);
    }

  sit_list_box_remove_all (self);

  G_OBJECT_CLASS (sit_list_box_parent_class)->dispose (object);
}

static void
sit_list_box_finalize (GObject *obj)
{
  SitListBox *box = SIT_LIST_BOX (obj);

  if (box->sort_func_target_destroy_notify != NULL)
    box->sort_func_target_destroy_notify (box->sort_func_target);
  if (box->filter_func_target_destroy_notify != NULL)
    box->filter_func_target_destroy_notify (box->filter_func_target);
  if (box->update_header_func_target_destroy_notify != NULL)
    box->update_header_func_target_destroy_notify (box->update_header_func_target);

  g_clear_object (&box->adjustment);
  g_clear_object (&box->drag_highlighted_row);

  g_sequence_free (box->children);
  g_hash_table_unref (box->header_hash);

  G_OBJECT_CLASS (sit_list_box_parent_class)->finalize (obj);
}

static void
sit_list_box_class_init (SitListBoxClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->get_property = sit_list_box_get_property;
  object_class->set_property = sit_list_box_set_property;
  object_class->dispose = sit_list_box_dispose;
  object_class->finalize = sit_list_box_finalize;

  widget_class->show = sit_list_box_show;
  widget_class->focus = sit_list_box_focus;
  widget_class->grab_focus = sit_widget_grab_focus_self;
  widget_class->compute_expand = sit_list_box_compute_expand;
  widget_class->get_request_mode = sit_list_box_get_request_mode;
  widget_class->measure = sit_list_box_measure;
  widget_class->size_allocate = sit_list_box_size_allocate;
  klass->activate_cursor_row = sit_list_box_activate_cursor_row;
  klass->toggle_cursor_row = sit_list_box_toggle_cursor_row;
  klass->move_cursor = sit_list_box_move_cursor;
  klass->select_all = sit_list_box_select_all;
  klass->unselect_all = sit_list_box_unselect_all;
  klass->selected_rows_changed = sit_list_box_selected_rows_changed;

  /**
   * SitListBox:selection-mode:
   *
   * The selection mode used by the list box.
   */
  properties[PROP_SELECTION_MODE] =
    g_param_spec_enum ("selection-mode", NULL, NULL,
                       SIT_TYPE_SELECTION_MODE,
                       SIT_SELECTION_SINGLE,
                       G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

    /**
   * SitListBox:activate-on-single-click:
   *
   * Determines whether children can be activated with a single
   * click, or require a double-click.
   */
  properties[PROP_ACTIVATE_ON_SINGLE_CLICK] =
    g_param_spec_boolean ("activate-on-single-click", NULL, NULL,
                          TRUE,
                          G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitListBox:accept-unpaired-release:
   *
   * Whether to accept unpaired release events.
   */
  properties[PROP_ACCEPT_UNPAIRED_RELEASE] =
    g_param_spec_boolean ("accept-unpaired-release", NULL, NULL,
                          FALSE,
                          G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);


  /**
   * SitListBox:show-separators:
   *
   * Whether to show separators between rows.
   */
  properties[PROP_SHOW_SEPARATORS] =
    g_param_spec_boolean ("show-separators", NULL, NULL,
                          FALSE,
                          G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

                          /**
                           * SitListBox:tab-behavior:
                           * 
                           * Behavior of the <kbd>Tab</kbd> key
                           *
                           * Since: 4.18 
                           */
                          properties[PROP_TAB_BEHAVIOR] =
                            g_param_spec_enum ("tab-behavior", NULL, NULL,
                                               SIT_TYPE_LIST_TAB_BEHAVIOR,
                                               SIT_LIST_TAB_ALL,
                                               G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, LAST_PROPERTY, properties);

  /**
   * SitListBox::row-selected:
   * @box: the `SitListBox`
   * @row: (nullable): the selected row
   *
   * Emitted when a new row is selected, or (with a %NULL @row)
   * when the selection is cleared.
   *
   * When the @box is using %SIT_SELECTION_MULTIPLE, this signal will not
   * give you the full picture of selection changes, and you should use
   * the [signal@Sit.ListBox::selected-rows-changed] signal instead.
   */
  signals[ROW_SELECTED] =
    g_signal_new (I_("row-selected"),
                  SIT_TYPE_LIST_BOX,
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitListBoxClass, row_selected),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 1,
                  SIT_TYPE_LIST_BOX_ROW);

  /**
   * SitListBox::selected-rows-changed:
   * @box: the `SitListBox` on which the signal is emitted
   *
   * Emitted when the set of selected rows changes.
   */
  signals[SELECTED_ROWS_CHANGED] = g_signal_new (I_("selected-rows-changed"),
                                                 SIT_TYPE_LIST_BOX,
                                                 G_SIGNAL_RUN_FIRST,
                                                 G_STRUCT_OFFSET (SitListBoxClass, selected_rows_changed),
                                                 NULL, NULL,
                                                 NULL,
                                                 G_TYPE_NONE, 0);

  /**
   * SitListBox::select-all:
   * @box: the `SitListBox` on which the signal is emitted
   *
   * Emitted to select all children of the box, if the selection
   * mode permits it.
   *
   * This is a [keybinding signal](class.SignalAction.html).
   *
   * The default binding for this signal is <kbd>Ctrl</kbd>-<kbd>a</kbd>.
   */
  signals[SELECT_ALL] = g_signal_new (I_("select-all"),
                                      SIT_TYPE_LIST_BOX,
                                      G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                                      G_STRUCT_OFFSET (SitListBoxClass, select_all),
                                      NULL, NULL,
                                      NULL,
                                      G_TYPE_NONE, 0);

  /**
   * SitListBox::unselect-all:
   * @box: the `SitListBox` on which the signal is emitted
   *
   * Emitted to unselect all children of the box, if the selection
   * mode permits it.
   *
   * This is a [keybinding signal](class.SignalAction.html).
   *
   * The default binding for this signal is
   * <kbd>Ctrl</kbd>-<kbd>Shift</kbd>-<kbd>a</kbd>.
   */
  signals[UNSELECT_ALL] = g_signal_new (I_("unselect-all"),
                                        SIT_TYPE_LIST_BOX,
                                        G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                                        G_STRUCT_OFFSET (SitListBoxClass, unselect_all),
                                        NULL, NULL,
                                        NULL,
                                        G_TYPE_NONE, 0);

  /**
   * SitListBox::row-activated:
   * @box: the `SitListBox`
   * @row: the activated row
   *
   * Emitted when a row has been activated by the user.
   */
  signals[ROW_ACTIVATED] =
    g_signal_new (I_("row-activated"),
                  SIT_TYPE_LIST_BOX,
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitListBoxClass, row_activated),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 1,
                  SIT_TYPE_LIST_BOX_ROW);

  /**
   * SitListBox::activate-cursor-row:
   * @box: the list box
   *
   * Emitted when the cursor row is activated.
   */
  signals[ACTIVATE_CURSOR_ROW] =
    g_signal_new (I_("activate-cursor-row"),
                  SIT_TYPE_LIST_BOX,
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitListBoxClass, activate_cursor_row),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  /**
   * SitListBox::toggle-cursor-row:
   * @box: the list box
   *
   * Emitted when the cursor row is toggled.
   *
   * The default bindings for this signal is <kbd>Ctrl</kbd>+<kbd>␣</kbd>.
   */
  signals[TOGGLE_CURSOR_ROW] =
    g_signal_new (I_("toggle-cursor-row"),
                  SIT_TYPE_LIST_BOX,
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitListBoxClass, toggle_cursor_row),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);
  /**
   * SitListBox::move-cursor:
   * @box: the list box on which the signal is emitted
   * @step: the granularity of the move, as a `SitMovementStep`
   * @count: the number of @step units to move
   * @extend: whether to extend the selection
   * @modify: whether to modify the selection
   *
   * Emitted when the user initiates a cursor movement.
   *
   * The default bindings for this signal come in two variants, the variant with
   * the Shift modifier extends the selection, the variant without the Shift
   * modifier does not. There are too many key combinations to list them all
   * here.
   *
   * - <kbd>←</kbd>, <kbd>→</kbd>, <kbd>↑</kbd>, <kbd>↓</kbd>
   *   move by individual children
   * - <kbd>Home</kbd>, <kbd>End</kbd> move to the ends of the box
   * - <kbd>PgUp</kbd>, <kbd>PgDn</kbd> move vertically by pages
   */
  signals[MOVE_CURSOR] =
    g_signal_new (I_("move-cursor"),
                  SIT_TYPE_LIST_BOX,
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitListBoxClass, move_cursor),
                  NULL, NULL,
                  _sit_marshal_VOID__ENUM_INT_BOOLEAN_BOOLEAN,
                  G_TYPE_NONE, 4,
                  SIT_TYPE_MOVEMENT_STEP, G_TYPE_INT, G_TYPE_BOOLEAN, G_TYPE_BOOLEAN);
  g_signal_set_va_marshaller (signals[MOVE_CURSOR],
                              G_TYPE_FROM_CLASS (klass),
                              _sit_marshal_VOID__ENUM_INT_BOOLEAN_BOOLEANv);

  sit_widget_class_set_activate_signal (widget_class, signals[ACTIVATE_CURSOR_ROW]);

  sit_list_box_add_move_binding (widget_class, GDK_KEY_Home, 0,
                                 SIT_MOVEMENT_BUFFER_ENDS, -1);
  sit_list_box_add_move_binding (widget_class, GDK_KEY_KP_Home, 0,
                                 SIT_MOVEMENT_BUFFER_ENDS, -1);
  sit_list_box_add_move_binding (widget_class, GDK_KEY_End, 0,
                                 SIT_MOVEMENT_BUFFER_ENDS, 1);
  sit_list_box_add_move_binding (widget_class, GDK_KEY_KP_End, 0,
                                 SIT_MOVEMENT_BUFFER_ENDS, 1);
  sit_list_box_add_move_binding (widget_class, GDK_KEY_Up, 0,
                                 SIT_MOVEMENT_DISPLAY_LINES, -1);
  sit_list_box_add_move_binding (widget_class, GDK_KEY_KP_Up, 0,
                                 SIT_MOVEMENT_DISPLAY_LINES, -1);
  sit_list_box_add_move_binding (widget_class, GDK_KEY_Down, 0,
                                 SIT_MOVEMENT_DISPLAY_LINES, 1);
  sit_list_box_add_move_binding (widget_class, GDK_KEY_KP_Down, 0,
                                 SIT_MOVEMENT_DISPLAY_LINES, 1);
  sit_list_box_add_move_binding (widget_class, GDK_KEY_Page_Up, 0,
                                 SIT_MOVEMENT_PAGES, -1);
  sit_list_box_add_move_binding (widget_class, GDK_KEY_KP_Page_Up, 0,
                                 SIT_MOVEMENT_PAGES, -1);
  sit_list_box_add_move_binding (widget_class, GDK_KEY_Page_Down, 0,
                                 SIT_MOVEMENT_PAGES, 1);
  sit_list_box_add_move_binding (widget_class, GDK_KEY_KP_Page_Down, 0,
                                 SIT_MOVEMENT_PAGES, 1);

  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_space, GDK_CONTROL_MASK,
                                       "toggle-cursor-row",
                                       NULL);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_KP_Space, GDK_CONTROL_MASK,
                                       "toggle-cursor-row",
                                       NULL);

#ifdef __APPLE__
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_a, GDK_META_MASK,
                                       "select-all",
                                       NULL);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_a, GDK_META_MASK | GDK_SHIFT_MASK,
                                       "unselect-all",
                                       NULL);
#else
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_a, GDK_CONTROL_MASK,
                                       "select-all",
                                       NULL);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_a, GDK_CONTROL_MASK | GDK_SHIFT_MASK,
                                       "unselect-all",
                                       NULL);
#endif

  sit_widget_class_set_css_name (widget_class, I_("list"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_LIST);
}

static void
sit_list_box_init (SitListBox *box)
{
  SitWidget *widget = SIT_WIDGET (box);
  SitGesture *gesture;

  sit_widget_set_focusable (SIT_WIDGET (box), TRUE);

  box->selection_mode = SIT_SELECTION_SINGLE;
  box->activate_single_click = TRUE;

  box->children = g_sequence_new (NULL);
  box->header_hash = g_hash_table_new_full (g_direct_hash, g_direct_equal, NULL, NULL);

  gesture = sit_gesture_click_new ();
  sit_event_controller_set_propagation_phase (SIT_EVENT_CONTROLLER (gesture),
                                              SIT_PHASE_BUBBLE);
  sit_gesture_single_set_touch_only (SIT_GESTURE_SINGLE (gesture),
                                     FALSE);
  sit_gesture_single_set_button (SIT_GESTURE_SINGLE (gesture),
                                 GDK_BUTTON_PRIMARY);
  g_signal_connect (gesture, "pressed",
                    G_CALLBACK (sit_list_box_click_gesture_pressed), box);
  g_signal_connect (gesture, "released",
                    G_CALLBACK (sit_list_box_click_gesture_released), box);
  g_signal_connect (gesture, "stopped",
                    G_CALLBACK (sit_list_box_click_gesture_stopped), box);
  g_signal_connect (gesture, "unpaired-release",
                    G_CALLBACK (sit_list_box_click_unpaired_release), box);
  sit_widget_add_controller (widget, SIT_EVENT_CONTROLLER (gesture));

  g_signal_connect (box, "notify::parent", G_CALLBACK (sit_list_box_parent_cb), NULL);
}

/**
 * sit_list_box_get_selected_row:
 * @box: a `SitListBox`
 *
 * Gets the selected row, or %NULL if no rows are selected.
 *
 * Note that the box may allow multiple selection, in which
 * case you should use [method@Sit.ListBox.selected_foreach] to
 * find all selected rows.
 *
 * Returns: (transfer none) (nullable): the selected row
 */
SitListBoxRow *
sit_list_box_get_selected_row (SitListBox *box)
{
  g_return_val_if_fail (SIT_IS_LIST_BOX (box), NULL);

  return box->selected_row;
}

/**
 * sit_list_box_get_row_at_index:
 * @box: a `SitListBox`
 * @index_: the index of the row
 *
 * Gets the n-th child in the list (not counting headers).
 *
 * If @index_ is negative or larger than the number of items in the
 * list, %NULL is returned.
 *
 * Returns: (transfer none) (nullable): the child `SitWidget`
 */
SitListBoxRow *
sit_list_box_get_row_at_index (SitListBox *box,
                               int         index_)
{
  GSequenceIter *iter;

  g_return_val_if_fail (SIT_IS_LIST_BOX (box), NULL);

  iter = g_sequence_get_iter_at_pos (box->children, index_);
  if (!g_sequence_iter_is_end (iter))
    return g_sequence_get (iter);

  return NULL;
}

static int
row_y_cmp_func (gconstpointer a,
                gconstpointer b,
                gpointer      user_data)
{
  int y = GPOINTER_TO_INT (b);
  SitListBoxRowPrivate *row_priv = ROW_PRIV (a);


  if (y < row_priv->y)
    return 1;
  else if (y >= row_priv->y + row_priv->height)
    return -1;

  return 0;
}

/**
 * sit_list_box_get_row_at_y:
 * @box: a `SitListBox`
 * @y: position
 *
 * Gets the row at the @y position.
 *
 * Returns: (transfer none) (nullable): the row
 */
SitListBoxRow *
sit_list_box_get_row_at_y (SitListBox *box,
                           int         y)
{
  GSequenceIter *iter;

  g_return_val_if_fail (SIT_IS_LIST_BOX (box), NULL);

  iter = g_sequence_lookup (box->children,
                            GINT_TO_POINTER (y),
                            row_y_cmp_func,
                            NULL);

  if (iter)
    return SIT_LIST_BOX_ROW (g_sequence_get (iter));

  return NULL;
}

/**
 * sit_list_box_select_row:
 * @box: a `SitListBox`
 * @row: (nullable): The row to select
 *
 * Make @row the currently selected row.
 */
void
sit_list_box_select_row (SitListBox    *box,
                         SitListBoxRow *row)
{
  gboolean dirty = FALSE;

  g_return_if_fail (SIT_IS_LIST_BOX (box));
  g_return_if_fail (row == NULL || SIT_IS_LIST_BOX_ROW (row));

  if (row)
    sit_list_box_select_row_internal (box, row);
  else
    dirty = sit_list_box_unselect_all_internal (box);

  if (dirty)
    {
      g_signal_emit (box, signals[ROW_SELECTED], 0, NULL);
      g_signal_emit (box, signals[SELECTED_ROWS_CHANGED], 0);
    }
}

/**
 * sit_list_box_unselect_row:
 * @box: a `SitListBox`
 * @row: the row to unselect
 *
 * Unselects a single row of @box, if the selection mode allows it.
 */
void
sit_list_box_unselect_row (SitListBox    *box,
                           SitListBoxRow *row)
{
  g_return_if_fail (SIT_IS_LIST_BOX (box));
  g_return_if_fail (SIT_IS_LIST_BOX_ROW (row));

  sit_list_box_unselect_row_internal (box, row);
}

/**
 * sit_list_box_select_all:
 * @box: a `SitListBox`
 *
 * Select all children of @box, if the selection mode allows it.
 */
void
sit_list_box_select_all (SitListBox *box)
{
  g_return_if_fail (SIT_IS_LIST_BOX (box));

  if (box->selection_mode != SIT_SELECTION_MULTIPLE)
    return;

  if (g_sequence_get_length (box->children) > 0)
    {
      sit_list_box_select_all_between (box, NULL, NULL, FALSE);
      g_signal_emit (box, signals[SELECTED_ROWS_CHANGED], 0);
    }
}

/**
 * sit_list_box_unselect_all:
 * @box: a `SitListBox`
 *
 * Unselect all children of @box, if the selection mode allows it.
 */
void
sit_list_box_unselect_all (SitListBox *box)
{
  gboolean dirty = FALSE;

  g_return_if_fail (SIT_IS_LIST_BOX (box));

  if (box->selection_mode == SIT_SELECTION_BROWSE)
    return;

  dirty = sit_list_box_unselect_all_internal (box);

  if (dirty)
    {
      g_signal_emit (box, signals[ROW_SELECTED], 0, NULL);
      g_signal_emit (box, signals[SELECTED_ROWS_CHANGED], 0);
    }
}

static void
sit_list_box_selected_rows_changed (SitListBox *box)
{
}

/**
 * SitListBoxForeachFunc:
 * @box: a `SitListBox`
 * @row: a `SitListBoxRow`
 * @user_data: (closure): user data
 *
 * A function used by sit_list_box_selected_foreach().
 *
 * It will be called on every selected child of the @box.
 */

/**
 * sit_list_box_selected_foreach:
 * @box: a `SitListBox`
 * @func: (scope call): the function to call for each selected child
 * @data: user data to pass to the function
 *
 * Calls a function for each selected child.
 *
 * Note that the selection cannot be modified from within this function.
 */
void
sit_list_box_selected_foreach (SitListBox            *box,
                               SitListBoxForeachFunc  func,
                               gpointer               data)
{
  SitListBoxRow *row;
  GSequenceIter *iter;

  g_return_if_fail (SIT_IS_LIST_BOX (box));

  for (iter = g_sequence_get_begin_iter (box->children);
       !g_sequence_iter_is_end (iter);
       iter = g_sequence_iter_next (iter))
    {
      row = g_sequence_get (iter);
      if (sit_list_box_row_is_selected (row))
        (*func) (box, row, data);
    }
}

/**
 * sit_list_box_get_selected_rows:
 * @box: a `SitListBox`
 *
 * Creates a list of all selected children.
 *
 * Returns: (element-type SitListBoxRow) (transfer container):
 *   A `GList` containing the `SitWidget` for each selected child.
 *   Free with g_list_free() when done.
 */
GList *
sit_list_box_get_selected_rows (SitListBox *box)
{
  SitListBoxRow *row;
  GSequenceIter *iter;
  GList *selected = NULL;

  g_return_val_if_fail (SIT_IS_LIST_BOX (box), NULL);

  for (iter = g_sequence_get_begin_iter (box->children);
       !g_sequence_iter_is_end (iter);
       iter = g_sequence_iter_next (iter))
    {
      row = g_sequence_get (iter);
      if (sit_list_box_row_is_selected (row))
        selected = g_list_prepend (selected, row);
    }

  return g_list_reverse (selected);
}

/**
 * sit_list_box_set_placeholder:
 * @box: a `SitListBox`
 * @placeholder: (nullable): a `SitWidget`
 *
 * Sets the placeholder widget that is shown in the list when
 * it doesn't display any visible children.
 */
void
sit_list_box_set_placeholder (SitListBox *box,
                              SitWidget  *placeholder)
{
  g_return_if_fail (SIT_IS_LIST_BOX (box));

  if (box->placeholder)
    {
      sit_widget_unparent (box->placeholder);
      sit_widget_queue_resize (SIT_WIDGET (box));
    }

  box->placeholder = placeholder;

  if (placeholder)
    {
      sit_widget_set_parent (placeholder, SIT_WIDGET (box));
      sit_widget_set_child_visible (placeholder,
                                    box->n_visible_rows == 0);
    }
}


/**
 * sit_list_box_set_adjustment:
 * @box: a `SitListBox`
 * @adjustment: (nullable): the adjustment
 *
 * Sets the adjustment (if any) that the widget uses to
 * for vertical scrolling.
 *
 * For instance, this is used to get the page size for
 * PageUp/Down key handling.
 *
 * In the normal case when the @box is packed inside
 * a `SitScrolledWindow` the adjustment from that will
 * be picked up automatically, so there is no need
 * to manually do that.
 */
void
sit_list_box_set_adjustment (SitListBox    *box,
                             SitAdjustment *adjustment)
{
  g_return_if_fail (SIT_IS_LIST_BOX (box));
  g_return_if_fail (adjustment == NULL || SIT_IS_ADJUSTMENT (adjustment));

  if (adjustment)
    g_object_ref_sink (adjustment);
  if (box->adjustment)
    g_object_unref (box->adjustment);
  box->adjustment = adjustment;
}

/**
 * sit_list_box_get_adjustment:
 * @box: a `SitListBox`
 *
 * Gets the adjustment (if any) that the widget uses to
 * for vertical scrolling.
 *
 * Returns: (transfer none) (nullable): the adjustment
 */
SitAdjustment *
sit_list_box_get_adjustment (SitListBox *box)
{
  g_return_val_if_fail (SIT_IS_LIST_BOX (box), NULL);

  return box->adjustment;
}

static void
adjustment_changed (GObject    *object,
                    GParamSpec *pspec,
                    gpointer    data)
{
  SitAdjustment *adjustment;

  adjustment = sit_scrollable_get_vadjustment (SIT_SCROLLABLE (object));
  sit_list_box_set_adjustment (SIT_LIST_BOX (data), adjustment);
}

static void
sit_list_box_parent_cb (GObject    *object,
                        GParamSpec *pspec,
                        gpointer    user_data)
{
  SitListBox *box = SIT_LIST_BOX (object);
  SitWidget *parent;

  parent = sit_widget_get_parent (SIT_WIDGET (object));

  if (box->adjustment_changed_id != 0 &&
      box->scrollable_parent != NULL)
    {
      g_signal_handler_disconnect (box->scrollable_parent,
                                   box->adjustment_changed_id);
    }

  if (parent && SIT_IS_SCROLLABLE (parent))
    {
      adjustment_changed (G_OBJECT (parent), NULL, object);
      box->scrollable_parent = parent;
      box->adjustment_changed_id = g_signal_connect (parent, "notify::vadjustment",
                                                      G_CALLBACK (adjustment_changed), object);
    }
  else
    {
      sit_list_box_set_adjustment (SIT_LIST_BOX (object), NULL);
      box->adjustment_changed_id = 0;
      box->scrollable_parent = NULL;
    }
}

/**
 * sit_list_box_set_selection_mode:
 * @box: a `SitListBox`
 * @mode: The `SitSelectionMode`
 *
 * Sets how selection works in the listbox.
 */
void
sit_list_box_set_selection_mode (SitListBox       *box,
                                 SitSelectionMode  mode)
{
  gboolean dirty = FALSE;

  g_return_if_fail (SIT_IS_LIST_BOX (box));

  if (box->selection_mode == mode)
    return;

  if (mode == SIT_SELECTION_NONE ||
      box->selection_mode == SIT_SELECTION_MULTIPLE)
    dirty = sit_list_box_unselect_all_internal (box);

  box->selection_mode = mode;

  sit_list_box_update_rows (box);

  sit_accessible_update_property (SIT_ACCESSIBLE (box),
                                  SIT_ACCESSIBLE_PROPERTY_MULTI_SELECTABLE, mode == SIT_SELECTION_MULTIPLE,
                                  -1);

  g_object_notify_by_pspec (G_OBJECT (box), properties[PROP_SELECTION_MODE]);

  if (dirty)
    {
      g_signal_emit (box, signals[ROW_SELECTED], 0, NULL);
      g_signal_emit (box, signals[SELECTED_ROWS_CHANGED], 0);
    }
}

/**
 * sit_list_box_get_selection_mode:
 * @box: a `SitListBox`
 *
 * Gets the selection mode of the listbox.
 *
 * Returns: a `SitSelectionMode`
 */
SitSelectionMode
sit_list_box_get_selection_mode (SitListBox *box)
{
  g_return_val_if_fail (SIT_IS_LIST_BOX (box), SIT_SELECTION_NONE);

  return box->selection_mode;
}

/**
 * sit_list_box_set_filter_func:
 * @box: a `SitListBox`
 * @filter_func: (nullable) (scope notified) (closure user_data) (destroy destroy): callback
 *   that lets you filter which rows to show
 * @user_data: user data passed to @filter_func
 * @destroy: destroy notifier for @user_data
 *
 * By setting a filter function on the @box one can decide dynamically which
 * of the rows to show.
 *
 * For instance, to implement a search function on a list that
 * filters the original list to only show the matching rows.
 *
 * The @filter_func will be called for each row after the call, and
 * it will continue to be called each time a row changes (via
 * [method@Sit.ListBoxRow.changed]) or when [method@Sit.ListBox.invalidate_filter]
 * is called.
 *
 * Note that using a filter function is incompatible with using a model
 * (see [method@Sit.ListBox.bind_model]).
 */
void
sit_list_box_set_filter_func (SitListBox           *box,
                              SitListBoxFilterFunc  filter_func,
                              gpointer              user_data,
                              GDestroyNotify        destroy)
{
  g_return_if_fail (SIT_IS_LIST_BOX (box));

  if (box->filter_func_target_destroy_notify != NULL)
    box->filter_func_target_destroy_notify (box->filter_func_target);

  box->filter_func = filter_func;
  box->filter_func_target = user_data;
  box->filter_func_target_destroy_notify = destroy;

  sit_list_box_check_model_compat (box);

  sit_list_box_invalidate_filter (box);
}

/**
 * sit_list_box_set_header_func:
 * @box: a `SitListBox`
 * @update_header: (nullable) (scope notified) (closure user_data) (destroy destroy): callback
 *   that lets you add row headers
 * @user_data: user data passed to @update_header
 * @destroy: destroy notifier for @user_data
 *
 * Sets a header function.
 *
 * By setting a header function on the @box one can dynamically add headers
 * in front of rows, depending on the contents of the row and its position
 * in the list.
 *
 * For instance, one could use it to add headers in front of the first item
 * of a new kind, in a list sorted by the kind.
 *
 * The @update_header can look at the current header widget using
 * [method@Sit.ListBoxRow.get_header] and either update the state of the widget
 * as needed, or set a new one using [method@Sit.ListBoxRow.set_header]. If no
 * header is needed, set the header to %NULL.
 *
 * Note that you may get many calls @update_header to this for a particular
 * row when e.g. changing things that don’t affect the header. In this case
 * it is important for performance to not blindly replace an existing header
 * with an identical one.
 *
 * The @update_header function will be called for each row after the call,
 * and it will continue to be called each time a row changes (via
 * [method@Sit.ListBoxRow.changed]) and when the row before changes (either
 * by [method@Sit.ListBoxRow.changed] on the previous row, or when the previous
 * row becomes a different row). It is also called for all rows when
 * [method@Sit.ListBox.invalidate_headers] is called.
 */
void
sit_list_box_set_header_func (SitListBox                 *box,
                              SitListBoxUpdateHeaderFunc  update_header,
                              gpointer                    user_data,
                              GDestroyNotify              destroy)
{
  g_return_if_fail (SIT_IS_LIST_BOX (box));

  if (box->update_header_func_target_destroy_notify != NULL)
    box->update_header_func_target_destroy_notify (box->update_header_func_target);

  box->update_header_func = update_header;
  box->update_header_func_target = user_data;
  box->update_header_func_target_destroy_notify = destroy;
  sit_list_box_invalidate_headers (box);
}

/**
 * sit_list_box_invalidate_filter:
 * @box: a `SitListBox`
 *
 * Update the filtering for all rows.
 *
 * Call this when result
 * of the filter function on the @box is changed due
 * to an external factor. For instance, this would be used
 * if the filter function just looked for a specific search
 * string and the entry with the search string has changed.
 */
void
sit_list_box_invalidate_filter (SitListBox *box)
{
  g_return_if_fail (SIT_IS_LIST_BOX (box));

  sit_list_box_apply_filter_all (box);
  sit_list_box_invalidate_headers (box);
  sit_widget_queue_resize (SIT_WIDGET (box));
}

static int
do_sort (SitListBoxRow *a,
         SitListBoxRow *b,
         SitListBox    *box)
{
  return box->sort_func (a, b, box->sort_func_target);
}

static void
sit_list_box_reorder_foreach (gpointer data,
                              gpointer user_data)
{
  SitWidget **previous = user_data;
  SitWidget *row = data;

  if (*previous)
    sit_widget_insert_after (row, _sit_widget_get_parent (row), *previous);

  *previous = row;
}

/**
 * sit_list_box_invalidate_sort:
 * @box: a `SitListBox`
 *
 * Update the sorting for all rows.
 *
 * Call this when result
 * of the sort function on the @box is changed due
 * to an external factor.
 */
void
sit_list_box_invalidate_sort (SitListBox *box)
{
  SitWidget *previous = NULL;

  g_return_if_fail (SIT_IS_LIST_BOX (box));

  if (box->sort_func == NULL)
    return;

  g_sequence_sort (box->children, (GCompareDataFunc)do_sort, box);
  g_sequence_foreach (box->children, sit_list_box_reorder_foreach, &previous);

  sit_list_box_invalidate_headers (box);
  sit_widget_queue_resize (SIT_WIDGET (box));
}

static void
sit_list_box_do_reseparate (SitListBox *box)
{
  GSequenceIter *iter;

  for (iter = g_sequence_get_begin_iter (box->children);
       !g_sequence_iter_is_end (iter);
       iter = g_sequence_iter_next (iter))
    sit_list_box_update_header (box, iter);

  sit_widget_queue_resize (SIT_WIDGET (box));
}


/**
 * sit_list_box_invalidate_headers:
 * @box: a `SitListBox`
 *
 * Update the separators for all rows.
 *
 * Call this when result
 * of the header function on the @box is changed due
 * to an external factor.
 */
void
sit_list_box_invalidate_headers (SitListBox *box)
{
  g_return_if_fail (SIT_IS_LIST_BOX (box));

  if (!sit_widget_get_visible (SIT_WIDGET (box)))
    return;

  sit_list_box_do_reseparate (box);
}

/**
 * sit_list_box_set_sort_func:
 * @box: a `SitListBox`
 * @sort_func: (nullable) (scope notified) (closure user_data) (destroy destroy): the sort function
 * @user_data: user data passed to @sort_func
 * @destroy: destroy notifier for @user_data
 *
 * Sets a sort function.
 *
 * By setting a sort function on the @box one can dynamically reorder
 * the rows of the list, based on the contents of the rows.
 *
 * The @sort_func will be called for each row after the call, and will
 * continue to be called each time a row changes (via
 * [method@Sit.ListBoxRow.changed]) and when [method@Sit.ListBox.invalidate_sort]
 * is called.
 *
 * Note that using a sort function is incompatible with using a model
 * (see [method@Sit.ListBox.bind_model]).
 */
void
sit_list_box_set_sort_func (SitListBox         *box,
                            SitListBoxSortFunc  sort_func,
                            gpointer            user_data,
                            GDestroyNotify      destroy)
{
  g_return_if_fail (SIT_IS_LIST_BOX (box));

  if (box->sort_func_target_destroy_notify != NULL)
    box->sort_func_target_destroy_notify (box->sort_func_target);

  box->sort_func = sort_func;
  box->sort_func_target = user_data;
  box->sort_func_target_destroy_notify = destroy;

  sit_list_box_check_model_compat (box);

  sit_list_box_invalidate_sort (box);
}

static void
sit_list_box_got_row_changed (SitListBox    *box,
                              SitListBoxRow *row)
{
  SitListBoxRowPrivate *row_priv = ROW_PRIV (row);
  GSequenceIter *prev_next, *next;

  g_return_if_fail (SIT_IS_LIST_BOX (box));
  g_return_if_fail (SIT_IS_LIST_BOX_ROW (row));

  prev_next = sit_list_box_get_next_visible (box, row_priv->iter);
  if (box->sort_func != NULL)
    {
      g_sequence_sort_changed (row_priv->iter,
                               (GCompareDataFunc)do_sort,
                               box);
      sit_widget_queue_resize (SIT_WIDGET (box));
    }
  sit_list_box_apply_filter (box, row);
  if (sit_widget_get_visible (SIT_WIDGET (box)))
    {
      next = sit_list_box_get_next_visible (box, row_priv->iter);
      sit_list_box_update_header (box, row_priv->iter);
      sit_list_box_update_header (box, next);
      sit_list_box_update_header (box, prev_next);
    }
}

/**
 * sit_list_box_set_activate_on_single_click:
 * @box: a `SitListBox`
 * @single: a boolean
 *
 * If @single is %TRUE, rows will be activated when you click on them,
 * otherwise you need to double-click.
 */
void
sit_list_box_set_activate_on_single_click (SitListBox *box,
                                           gboolean    single)
{
  g_return_if_fail (SIT_IS_LIST_BOX (box));

  single = single != FALSE;

  if (box->activate_single_click == single)
    return;

  box->activate_single_click = single;

  g_object_notify_by_pspec (G_OBJECT (box), properties[PROP_ACTIVATE_ON_SINGLE_CLICK]);
}

/**
 * sit_list_box_get_activate_on_single_click:
 * @box: a `SitListBox`
 *
 * Returns whether rows activate on single clicks.
 *
 * Returns: %TRUE if rows are activated on single click, %FALSE otherwise
 */
gboolean
sit_list_box_get_activate_on_single_click (SitListBox *box)
{
  g_return_val_if_fail (SIT_IS_LIST_BOX (box), FALSE);

  return box->activate_single_click;
}

void
sit_list_box_set_accept_unpaired_release (SitListBox *box,
                                          gboolean    accept)
{
  if (box->accept_unpaired_release == accept)
    return;

  box->accept_unpaired_release = accept;

  g_object_notify_by_pspec (G_OBJECT (box), properties[PROP_ACCEPT_UNPAIRED_RELEASE]);
}

static void
sit_list_box_add_move_binding (SitWidgetClass  *widget_class,
                               guint            keyval,
                               GdkModifierType  modmask,
                               SitMovementStep  step,
                               int              count)
{
  sit_widget_class_add_binding_signal (widget_class,
                                       keyval, modmask,
                                       "move-cursor",
                                       "(iibb)", step, count, FALSE, FALSE);
  sit_widget_class_add_binding_signal (widget_class,
                                       keyval, modmask | GDK_SHIFT_MASK,
                                       "move-cursor",
                                       "(iibb)", step, count, TRUE, FALSE);
  sit_widget_class_add_binding_signal (widget_class,
                                       keyval, modmask | GDK_CONTROL_MASK,
                                       "move-cursor",
                                       "(iibb)", step, count, FALSE, TRUE);
  sit_widget_class_add_binding_signal (widget_class,
                                       keyval, modmask | GDK_SHIFT_MASK | GDK_CONTROL_MASK,
                                       "move-cursor",
                                       "(iibb)", step, count, TRUE, TRUE);
}

static void
ensure_row_visible (SitListBox    *box,
                    SitListBoxRow *row)
{
  SitWidget *header;
  int y, height;
  graphene_rect_t rect;

  if (!box->adjustment)
    return;

  if (!sit_widget_compute_bounds (SIT_WIDGET (row), SIT_WIDGET (box), &rect))
    return;

  y = rect.origin.y;
  height = rect.size.height;

  /* If the row has a header, we want to ensure that it is visible as well. */
  header = ROW_PRIV (row)->header;
  if (SIT_IS_WIDGET (header) && sit_widget_is_drawable (header))
    {
      if (sit_widget_compute_bounds (header, SIT_WIDGET (box), &rect))
        {
          y = rect.origin.y;
          height += rect.size.height;
        }
    }

  sit_adjustment_clamp_page (box->adjustment, y, y + height);
}

static void
sit_list_box_update_cursor (SitListBox    *box,
                            SitListBoxRow *row,
                            gboolean grab_focus)
{
  box->cursor_row = row;
  ensure_row_visible (box, row);
  if (grab_focus)
    {
      SitWidget *focus;

      focus = sit_root_get_focus (sit_widget_get_root (SIT_WIDGET (box)));
      if (!focus || !sit_widget_is_ancestor (focus, SIT_WIDGET (row)))
        sit_widget_grab_focus (SIT_WIDGET (row));
    }
  sit_widget_queue_draw (SIT_WIDGET (row));
}

static SitListBox *
sit_list_box_row_get_box (SitListBoxRow *row)
{
  SitWidget *parent;

  parent = sit_widget_get_parent (SIT_WIDGET (row));
  if (parent && SIT_IS_LIST_BOX (parent))
    return SIT_LIST_BOX (parent);

  return NULL;
}

static gboolean
row_is_visible (SitListBoxRow *row)
{
  return ROW_PRIV (row)->visible;
}

static gboolean
sit_list_box_row_set_selected (SitListBoxRow *row,
                               gboolean       selected)
{
  if (!ROW_PRIV (row)->selectable)
    return FALSE;

  if (ROW_PRIV (row)->selected != selected)
    {
      ROW_PRIV (row)->selected = selected;
      if (selected)
        sit_widget_set_state_flags (SIT_WIDGET (row),
                                    SIT_STATE_FLAG_SELECTED, FALSE);
      else
        sit_widget_unset_state_flags (SIT_WIDGET (row),
                                      SIT_STATE_FLAG_SELECTED);

      sit_accessible_update_state (SIT_ACCESSIBLE (row),
                                   SIT_ACCESSIBLE_STATE_SELECTED, selected,
                                   -1);

      return TRUE;
    }

  return FALSE;
}

static gboolean
sit_list_box_unselect_all_internal (SitListBox *box)
{
  SitListBoxRow *row;
  GSequenceIter *iter;
  gboolean dirty = FALSE;

  if (box->selection_mode == SIT_SELECTION_NONE)
    return FALSE;

  for (iter = g_sequence_get_begin_iter (box->children);
       !g_sequence_iter_is_end (iter);
       iter = g_sequence_iter_next (iter))
    {
      row = g_sequence_get (iter);
      dirty |= sit_list_box_row_set_selected (row, FALSE);
    }

  box->selected_row = NULL;

  return dirty;
}

static void
sit_list_box_unselect_row_internal (SitListBox    *box,
                                    SitListBoxRow *row)
{
  if (!ROW_PRIV (row)->selected)
    return;

  if (box->selection_mode == SIT_SELECTION_NONE)
    return;
  else if (box->selection_mode != SIT_SELECTION_MULTIPLE)
    sit_list_box_unselect_all_internal (box);
  else
    sit_list_box_row_set_selected (row, FALSE);

  g_signal_emit (box, signals[ROW_SELECTED], 0, NULL);
  g_signal_emit (box, signals[SELECTED_ROWS_CHANGED], 0);
}

static void
sit_list_box_select_row_internal (SitListBox    *box,
                                  SitListBoxRow *row)
{
  if (!ROW_PRIV (row)->selectable)
    return;

  if (ROW_PRIV (row)->selected)
    return;

  if (box->selection_mode == SIT_SELECTION_NONE)
    return;

  if (box->selection_mode != SIT_SELECTION_MULTIPLE)
    sit_list_box_unselect_all_internal (box);

  sit_list_box_row_set_selected (row, TRUE);
  box->selected_row = row;

  g_signal_emit (box, signals[ROW_SELECTED], 0, row);
  g_signal_emit (box, signals[SELECTED_ROWS_CHANGED], 0);
}

static void
sit_list_box_select_all_between (SitListBox    *box,
                                 SitListBoxRow *row1,
                                 SitListBoxRow *row2,
                                 gboolean       modify)
{
  GSequenceIter *iter, *iter1, *iter2;

  if (row1)
    iter1 = ROW_PRIV (row1)->iter;
  else
    iter1 = g_sequence_get_begin_iter (box->children);

  if (row2)
    iter2 = ROW_PRIV (row2)->iter;
  else
    iter2 = g_sequence_get_end_iter (box->children);

  if (g_sequence_iter_compare (iter2, iter1) < 0)
    {
      iter = iter1;
      iter1 = iter2;
      iter2 = iter;
    }

  for (iter = iter1;
       !g_sequence_iter_is_end (iter);
       iter = g_sequence_iter_next (iter))
    {
      SitListBoxRow *row;

      row = SIT_LIST_BOX_ROW (g_sequence_get (iter));
      if (row_is_visible (row))
        {
          if (modify)
            sit_list_box_row_set_selected (row, !ROW_PRIV (row)->selected);
          else
            sit_list_box_row_set_selected (row, TRUE);
        }

      if (g_sequence_iter_compare (iter, iter2) == 0)
        break;
    }
}

#define sit_list_box_update_selection(b,r,m,e) \
  sit_list_box_update_selection_full((b), (r), (m), (e), TRUE)
static void
sit_list_box_update_selection_full (SitListBox    *box,
                                    SitListBoxRow *row,
                                    gboolean       modify,
                                    gboolean       extend,
                                    gboolean       grab_cursor)
{
  sit_list_box_update_cursor (box, row, grab_cursor);

  if (box->selection_mode == SIT_SELECTION_NONE)
    return;

  if (!ROW_PRIV (row)->selectable)
    return;

  if (box->selection_mode == SIT_SELECTION_BROWSE)
    {
      sit_list_box_unselect_all_internal (box);
      sit_list_box_row_set_selected (row, TRUE);
      box->selected_row = row;
      g_signal_emit (box, signals[ROW_SELECTED], 0, row);
    }
  else if (box->selection_mode == SIT_SELECTION_SINGLE)
    {
      gboolean was_selected;

      was_selected = ROW_PRIV (row)->selected;
      sit_list_box_unselect_all_internal (box);
      sit_list_box_row_set_selected (row, modify ? !was_selected : TRUE);
      box->selected_row = ROW_PRIV (row)->selected ? row : NULL;
      g_signal_emit (box, signals[ROW_SELECTED], 0, box->selected_row);
    }
  else /* SIT_SELECTION_MULTIPLE */
    {
      if (extend)
        {
          SitListBoxRow *selected_row;

          selected_row = box->selected_row;

          sit_list_box_unselect_all_internal (box);

          if (selected_row == NULL)
            {
              sit_list_box_row_set_selected (row, TRUE);
              box->selected_row = row;
              g_signal_emit (box, signals[ROW_SELECTED], 0, row);
            }
          else
            {
              sit_list_box_select_all_between (box, selected_row, row, FALSE);
              box->selected_row = selected_row;
            }
        }
      else
        {
          if (modify)
            {
              sit_list_box_row_set_selected (row, !ROW_PRIV (row)->selected);
              g_signal_emit (box, signals[ROW_SELECTED], 0, ROW_PRIV (row)->selected ? row
                                                                                     : NULL);
            }
          else
            {
              sit_list_box_unselect_all_internal (box);
              sit_list_box_row_set_selected (row, !ROW_PRIV (row)->selected);
              box->selected_row = row;
              g_signal_emit (box, signals[ROW_SELECTED], 0, row);
            }
        }
    }

  g_signal_emit (box, signals[SELECTED_ROWS_CHANGED], 0);
}

static void
sit_list_box_activate (SitListBox    *box,
                       SitListBoxRow *row)
{
  if (!sit_list_box_row_get_activatable (row))
    return;

  if (ROW_PRIV (row)->action_helper)
    sit_action_helper_activate (ROW_PRIV (row)->action_helper);
  else
    g_signal_emit (box, signals[ROW_ACTIVATED], 0, row);
}

#define sit_list_box_select_and_activate(b,r) \
  sit_list_box_select_and_activate_full ((b), (r), TRUE)
static void
sit_list_box_select_and_activate_full (SitListBox    *box,
                                       SitListBoxRow *row,
                                       gboolean       grab_focus)
{
  if (row != NULL)
    {
      sit_list_box_select_row_internal (box, row);
      sit_list_box_update_cursor (box, row, grab_focus);
      sit_list_box_activate (box, row);
    }
}

static void
sit_list_box_click_gesture_pressed (SitGestureClick *gesture,
                                    guint            n_press,
                                    double           x,
                                    double           y,
                                    SitListBox      *box)
{
  SitListBoxRow *row;

  box->active_row = NULL;
  row = sit_list_box_get_row_at_y (box, y);

  if (row != NULL && sit_widget_is_sensitive (SIT_WIDGET (row)))
    {
      box->active_row = row;

      if (n_press == 2 && !box->activate_single_click)
        sit_list_box_activate (box, row);
    }
}

static void
sit_list_box_click_unpaired_release (SitGestureClick  *gesture,
                                     double            x,
                                     double            y,
                                     guint             button,
                                     GdkEventSequence *sequence,
                                     SitListBox       *box)
{
  SitListBoxRow *row;

  if (!box->activate_single_click || !box->accept_unpaired_release)
    return;

  row = sit_list_box_get_row_at_y (box, y);

  if (row)
    sit_list_box_select_and_activate (box, row);
}

static void
sit_list_box_click_gesture_released (SitGestureClick *gesture,
                                     guint            n_press,
                                     double           x,
                                     double           y,
                                     SitListBox      *box)
{
  /* Take a ref to protect against reentrancy
   * (the activation may destroy the widget)
   */
  g_object_ref (box);

  if (box->active_row != NULL &&
      box->active_row == sit_list_box_get_row_at_y (box, y))
    {
      gboolean focus_on_click = sit_widget_get_focus_on_click (SIT_WIDGET (box->active_row));

      if (n_press == 1 && box->activate_single_click)
        sit_list_box_select_and_activate_full (box, box->active_row, focus_on_click);
      else
        {
          GdkEventSequence *sequence;
          GdkInputSource source;
          GdkEvent *event;
          GdkModifierType state;
          gboolean extend;
          gboolean modify;

          /* With touch, we default to modifying the selection.
           * You can still clear the selection and start over
           * by holding Ctrl.
           */
          sequence = sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (gesture));
          event = sit_gesture_get_last_event (SIT_GESTURE (gesture), sequence);
          state = gdk_event_get_modifier_state (event);
          extend = (state & GDK_SHIFT_MASK) != 0;
          modify = (state & GDK_CONTROL_MASK) != 0;
#ifdef __APPLE__
          modify = modify | ((state & GDK_META_MASK) != 0);
#endif
          source = gdk_device_get_source (gdk_event_get_device (event));

          if (source == GDK_SOURCE_TOUCHSCREEN)
            modify = !modify;

          sit_list_box_update_selection_full (box, box->active_row, modify, extend, focus_on_click);
        }
    }

  if (box->active_row)
    {
      box->active_row = NULL;
    }

  g_object_unref (box);
}

static void
sit_list_box_click_gesture_stopped (SitGestureClick *gesture,
                                    SitListBox      *box)
{
  if (box->active_row)
    {
      box->active_row = NULL;
      sit_widget_queue_draw (SIT_WIDGET (box));
    }
}

static void
sit_list_box_show (SitWidget *widget)
{
  sit_list_box_do_reseparate (SIT_LIST_BOX (widget));

  SIT_WIDGET_CLASS (sit_list_box_parent_class)->show (widget);
}

static gboolean
sit_list_box_focus (SitWidget        *widget,
                    SitDirectionType  direction)
{
  SitListBox *box = SIT_LIST_BOX (widget);
  SitWidget *focus_child;
  SitListBoxRow *next_focus_row;
  SitWidget *row;
  SitWidget *header;

  focus_child = sit_widget_get_focus_child (widget);

  next_focus_row = NULL;
  if (focus_child != NULL)
    {
      GSequenceIter *i;

      if (sit_widget_child_focus (focus_child, direction))
        return TRUE;

      if (direction == SIT_DIR_UP || (direction == SIT_DIR_TAB_BACKWARD && box->tab_behavior == SIT_LIST_TAB_ALL))
        {
          if (SIT_IS_LIST_BOX_ROW (focus_child))
            {
              header = ROW_PRIV (SIT_LIST_BOX_ROW (focus_child))->header;
              if (header && sit_widget_child_focus (header, direction))
                return TRUE;
            }

          if (SIT_IS_LIST_BOX_ROW (focus_child))
            row = focus_child;
          else
            row = g_hash_table_lookup (box->header_hash, focus_child);

          if (SIT_IS_LIST_BOX_ROW (row))
            i = sit_list_box_get_previous_visible (box, ROW_PRIV (SIT_LIST_BOX_ROW (row))->iter);
          else
            i = NULL;

          while (i != NULL)
            {
              if (sit_widget_get_sensitive (g_sequence_get (i)))
                {
                  next_focus_row = g_sequence_get (i);
                  break;
                }

              i = sit_list_box_get_previous_visible (box, i);
            }
        }
      else if (direction == SIT_DIR_DOWN || (direction == SIT_DIR_TAB_FORWARD && box->tab_behavior == SIT_LIST_TAB_ALL))
        {
          if (SIT_IS_LIST_BOX_ROW (focus_child))
            i = sit_list_box_get_next_visible (box, ROW_PRIV (SIT_LIST_BOX_ROW (focus_child))->iter);
          else
            {
              row = g_hash_table_lookup (box->header_hash, focus_child);
              if (SIT_IS_LIST_BOX_ROW (row))
                i = ROW_PRIV (SIT_LIST_BOX_ROW (row))->iter;
              else
                i = NULL;
            }

          while (i != NULL && !g_sequence_iter_is_end (i))
            {
              if (sit_widget_get_sensitive (g_sequence_get (i)))
                {
                  next_focus_row = g_sequence_get (i);
                  break;
                }

              i = sit_list_box_get_next_visible (box, i);
            }
        }
    }
  else
    {
      /* No current focus row */
      switch (direction)
        {
        case SIT_DIR_UP:
        case SIT_DIR_TAB_BACKWARD:
          next_focus_row = box->selected_row;
          if (next_focus_row == NULL)
            next_focus_row = sit_list_box_get_last_focusable (box);
          break;
        case SIT_DIR_DOWN:
        case SIT_DIR_TAB_FORWARD:
        case SIT_DIR_LEFT:
        case SIT_DIR_RIGHT:
        default:
          next_focus_row = box->selected_row;
          if (next_focus_row == NULL)
            next_focus_row = sit_list_box_get_first_focusable (box);
          break;
        }
    }

  if (next_focus_row == NULL)
    {
      if (direction == SIT_DIR_UP || direction == SIT_DIR_DOWN)
        {
          if (sit_widget_keynav_failed (SIT_WIDGET (box), direction))
            return TRUE;
        }

      return FALSE;
    }

  if (direction == SIT_DIR_DOWN || direction == SIT_DIR_TAB_FORWARD)
    {
      header = ROW_PRIV (next_focus_row)->header;
      if (header && sit_widget_child_focus (header, direction))
        return TRUE;
    }

  if (sit_widget_child_focus (SIT_WIDGET (next_focus_row), direction))
    return TRUE;

  return FALSE;
}

static void
list_box_add_visible_rows (SitListBox *box,
                           int         n)
{
  int was_zero;

  was_zero = box->n_visible_rows == 0;
  box->n_visible_rows += n;

  if (box->placeholder &&
      (was_zero || box->n_visible_rows == 0))
    sit_widget_set_child_visible (SIT_WIDGET (box->placeholder),
                                  box->n_visible_rows == 0);
}

/* Children are visible if they are shown by the app (visible)
 * and not filtered out (child_visible) by the listbox
 */
static void
update_row_is_visible (SitListBox    *box,
                       SitListBoxRow *row)
{
  SitListBoxRowPrivate *row_priv = ROW_PRIV (row);
  gboolean was_visible;

  was_visible = row_priv->visible;

  row_priv->visible =
    sit_widget_get_visible (SIT_WIDGET (row)) &&
    sit_widget_get_child_visible (SIT_WIDGET (row));

  if (was_visible && !row_priv->visible)
    list_box_add_visible_rows (box, -1);
  if (!was_visible && row_priv->visible)
    list_box_add_visible_rows (box, 1);
}

static void
sit_list_box_apply_filter (SitListBox    *box,
                           SitListBoxRow *row)
{
  gboolean do_show;

  do_show = TRUE;
  if (box->filter_func != NULL)
    do_show = box->filter_func (row, box->filter_func_target);

  sit_widget_set_child_visible (SIT_WIDGET (row), do_show);

  update_row_is_visible (box, row);
}

static void
sit_list_box_apply_filter_all (SitListBox *box)
{
  SitListBoxRow *row;
  GSequenceIter *iter;

  for (iter = g_sequence_get_begin_iter (box->children);
       !g_sequence_iter_is_end (iter);
       iter = g_sequence_iter_next (iter))
    {
      row = g_sequence_get (iter);
      sit_list_box_apply_filter (box, row);
    }
}

static SitListBoxRow *
sit_list_box_get_first_focusable (SitListBox *box)
{
  SitListBoxRow *row;
  GSequenceIter *iter;

  for (iter = g_sequence_get_begin_iter (box->children);
       !g_sequence_iter_is_end (iter);
       iter = g_sequence_iter_next (iter))
    {
        row = g_sequence_get (iter);
        if (row_is_visible (row) && sit_widget_is_sensitive (SIT_WIDGET (row)))
          return row;
    }

  return NULL;
}

static SitListBoxRow *
sit_list_box_get_last_focusable (SitListBox *box)
{
  SitListBoxRow *row;
  GSequenceIter *iter;

  iter = g_sequence_get_end_iter (box->children);
  while (!g_sequence_iter_is_begin (iter))
    {
      iter = g_sequence_iter_prev (iter);
      row = g_sequence_get (iter);
      if (row_is_visible (row) && sit_widget_is_sensitive (SIT_WIDGET (row)))
        return row;
    }

  return NULL;
}

static GSequenceIter *
sit_list_box_get_previous_visible (SitListBox    *box,
                                   GSequenceIter *iter)
{
  SitListBoxRow *row;

  if (g_sequence_iter_is_begin (iter))
    return NULL;

  do
    {
      iter = g_sequence_iter_prev (iter);
      row = g_sequence_get (iter);
      if (row_is_visible (row))
        return iter;
    }
  while (!g_sequence_iter_is_begin (iter));

  return NULL;
}

static GSequenceIter *
sit_list_box_get_next_visible (SitListBox    *box,
                               GSequenceIter *iter)
{
  SitListBoxRow *row;

  if (g_sequence_iter_is_end (iter))
    return iter;

  do
    {
      iter = g_sequence_iter_next (iter);
      if (!g_sequence_iter_is_end (iter))
        {
        row = g_sequence_get (iter);
        if (row_is_visible (row))
          return iter;
        }
    }
  while (!g_sequence_iter_is_end (iter));

  return iter;
}

static GSequenceIter *
sit_list_box_get_last_visible (SitListBox    *box,
                               GSequenceIter *iter)
{
  GSequenceIter *next = NULL;

  if (g_sequence_iter_is_end (iter))
    return NULL;

  do
    {
      next = sit_list_box_get_next_visible (box, iter);

      if (!g_sequence_iter_is_end (next))
        iter = next;
    }
  while (!g_sequence_iter_is_end (next));

  return iter;
}

static void
sit_list_box_update_header (SitListBox    *box,
                            GSequenceIter *iter)
{
  SitListBoxRow *row;
  GSequenceIter *before_iter;
  SitListBoxRow *before_row;
  SitWidget *old_header, *new_header;

  if (iter == NULL || g_sequence_iter_is_end (iter))
    return;

  row = g_sequence_get (iter);
  g_object_ref (row);

  before_iter = sit_list_box_get_previous_visible (box, iter);
  before_row = NULL;
  if (before_iter != NULL)
    {
      before_row = g_sequence_get (before_iter);
      if (before_row)
        g_object_ref (before_row);
    }

  if (box->update_header_func != NULL &&
      row_is_visible (row))
    {
      old_header = ROW_PRIV (row)->header;
      if (old_header)
        g_object_ref (old_header);
      box->update_header_func (row,
                                before_row,
                                box->update_header_func_target);
      new_header = ROW_PRIV (row)->header;
      if (old_header != new_header)
        {
          if (old_header != NULL &&
              g_hash_table_lookup (box->header_hash, old_header) == row)
            {
              /* Only unparent the @old_header if it hasn’t been re-used as the
               * header for a different row. */
              sit_widget_unparent (old_header);
              g_hash_table_remove (box->header_hash, old_header);
            }
          if (new_header != NULL)
            {
              g_hash_table_insert (box->header_hash, new_header, row);
              sit_widget_unparent (new_header);
              sit_widget_set_parent (new_header, SIT_WIDGET (box));
            }
          sit_widget_queue_resize (SIT_WIDGET (box));
        }
      if (old_header)
        g_object_unref (old_header);
    }
  else
    {
      if (ROW_PRIV (row)->header != NULL)
        {
          g_hash_table_remove (box->header_hash, ROW_PRIV (row)->header);
          sit_widget_unparent (ROW_PRIV (row)->header);
          sit_list_box_row_set_header (row, NULL);
          sit_widget_queue_resize (SIT_WIDGET (box));
        }
    }
  if (before_row)
    g_object_unref (before_row);
  g_object_unref (row);
}

static void
sit_list_box_row_visibility_changed (SitListBox    *box,
                                     SitListBoxRow *row)
{
  update_row_is_visible (box, row);

  if (sit_widget_get_visible (SIT_WIDGET (box)) &&
      ROW_PRIV (row)->iter)
    {
      sit_list_box_update_header (box, ROW_PRIV (row)->iter);
      sit_list_box_update_header (box,
                                  sit_list_box_get_next_visible (box, ROW_PRIV (row)->iter));
    }
}

/**
 * sit_list_box_remove:
 * @box: a `SitListBox`
 * @child: the child to remove
 *
 * Removes a child from @box.
 */
void
sit_list_box_remove (SitListBox *box,
                     SitWidget  *child)
{
  SitWidget *widget;
  gboolean was_visible;
  gboolean was_selected;
  SitListBoxRow *row;
  GSequenceIter *iter;
  GSequenceIter *next;

  g_return_if_fail (SIT_IS_LIST_BOX (box));
  g_return_if_fail (SIT_IS_WIDGET (child));

  widget = SIT_WIDGET (box);
  was_visible = sit_widget_get_visible (child);

  if (child == box->placeholder)
    {
      sit_widget_unparent (child);
      box->placeholder = NULL;
      if (was_visible && sit_widget_get_visible (widget))
        sit_widget_queue_resize (widget);

      return;
    }

  if (!SIT_IS_LIST_BOX_ROW (child))
    {
      row = g_hash_table_lookup (box->header_hash, child);
      if (row != NULL)
        {
          g_hash_table_remove (box->header_hash, child);
          g_clear_object (&ROW_PRIV (row)->header);
          sit_widget_unparent (child);
          if (was_visible && sit_widget_get_visible (widget))
            sit_widget_queue_resize (widget);
        }
      else
        {
          g_warning ("Tried to remove non-child %p", child);
        }
      return;
    }

  row = SIT_LIST_BOX_ROW (child);
  iter = ROW_PRIV (row)->iter;
  ROW_PRIV (row)->iter = NULL;

  if (g_sequence_iter_get_sequence (iter) != box->children)
    {
      g_warning ("Tried to remove non-child %p", child);
      return;
    }

  was_selected = ROW_PRIV (row)->selected;

  if (ROW_PRIV (row)->visible)
    list_box_add_visible_rows (box, -1);

  if (ROW_PRIV (row)->header != NULL)
    {
      g_hash_table_remove (box->header_hash, ROW_PRIV (row)->header);
      sit_widget_unparent (ROW_PRIV (row)->header);
      g_clear_object (&ROW_PRIV (row)->header);
    }

  if (row == box->selected_row)
    box->selected_row = NULL;
  if (row == box->cursor_row)
    box->cursor_row = NULL;
  if (row == box->active_row)
    box->active_row = NULL;

  if (row == box->drag_highlighted_row)
    sit_list_box_drag_unhighlight_row (box);

  next = sit_list_box_get_next_visible (box, iter);
  sit_widget_unparent (child);
  g_sequence_remove (iter);

  /* After unparenting, those values are garbage */
  iter = NULL;
  row = NULL;
  child = NULL;

  if (sit_widget_get_visible (widget))
    sit_list_box_update_header (box, next);

  if (was_visible && sit_widget_get_visible (SIT_WIDGET (box)))
    sit_widget_queue_resize (widget);

  if (was_selected && !sit_widget_in_destruction (widget))
    {
      g_signal_emit (box, signals[ROW_SELECTED], 0, NULL);
      g_signal_emit (box, signals[SELECTED_ROWS_CHANGED], 0);
    }
}

/**
 * sit_list_box_remove_all:
 * @box: a `SitListBox`
 *
 * Removes all rows from @box.
 *
 * This function does nothing if @box is backed by a model.
 *
 * Since: 4.12
 */
void
sit_list_box_remove_all (SitListBox *box)
{
  SitWidget *widget = SIT_WIDGET (box);
  SitWidget *child;

  g_return_if_fail (SIT_IS_LIST_BOX (box));

  if (box->bound_model)
    return;

  while ((child = sit_widget_get_first_child (widget)) != NULL)
    sit_list_box_remove (box, child);
}

static void
sit_list_box_compute_expand (SitWidget *widget,
                             gboolean  *hexpand_p,
                             gboolean  *vexpand_p)
{
  SitWidget *w;
  gboolean hexpand = FALSE;
  gboolean vexpand = FALSE;

  for (w = sit_widget_get_first_child (widget);
       w != NULL;
       w = sit_widget_get_next_sibling (w))
    {
      hexpand = hexpand || sit_widget_compute_expand (w, SIT_ORIENTATION_HORIZONTAL);
      vexpand = vexpand || sit_widget_compute_expand (w, SIT_ORIENTATION_VERTICAL);
    }

  *hexpand_p = hexpand;
  *vexpand_p = vexpand;
}

static SitSizeRequestMode
sit_list_box_get_request_mode (SitWidget *widget)
{
  SitListBox *box = SIT_LIST_BOX (widget);
  GSequenceIter *iter;
  SitListBoxRow *row;

  if (box->placeholder && sit_widget_get_child_visible (box->placeholder))
    return sit_widget_get_request_mode (box->placeholder);

  /* Return constant-size, unless any of the children do hfw (or wfh) */

  for (iter = g_sequence_get_begin_iter (box->children);
       !g_sequence_iter_is_end (iter);
       iter = g_sequence_iter_next (iter))
    {
      row = g_sequence_get (iter);
      if (!row_is_visible (row))
        continue;

      if (ROW_PRIV (row)->header != NULL &&
          sit_widget_get_request_mode (ROW_PRIV (row)->header) != SIT_SIZE_REQUEST_CONSTANT_SIZE)
        return SIT_SIZE_REQUEST_HEIGHT_FOR_WIDTH;
      if (sit_widget_get_request_mode (SIT_WIDGET (row)) != SIT_SIZE_REQUEST_CONSTANT_SIZE)
        return SIT_SIZE_REQUEST_HEIGHT_FOR_WIDTH;
    }

  return SIT_SIZE_REQUEST_CONSTANT_SIZE;
}

static void
sit_list_box_measure_height_for_width (SitListBox       *box,
                                       int               for_width,
                                       int              *minimum,
                                       int              *natural,
                                       SitRequestedSize *sizes)
{
  GSequenceIter *iter;
  SitListBoxRow *row;
  int i = 0;

  if (box->placeholder && sit_widget_get_child_visible (box->placeholder))
    {
      sit_widget_measure (box->placeholder, SIT_ORIENTATION_VERTICAL,
                          for_width, minimum, natural, NULL, NULL);
      return;
    }

  *minimum = 0;
  *natural = 0;

  for (iter = g_sequence_get_begin_iter (box->children);
       !g_sequence_iter_is_end (iter);
       iter = g_sequence_iter_next (iter))
    {
      int row_min = 0, row_nat = 0;

      row = g_sequence_get (iter);
      if (!row_is_visible (row))
        continue;

      if (ROW_PRIV (row)->header != NULL)
        {
          sit_widget_measure (ROW_PRIV (row)->header, SIT_ORIENTATION_VERTICAL,
                              for_width, &row_min, &row_nat, NULL, NULL);
          *minimum += row_min;
          *natural += row_nat;

          if (sizes)
            {
              sizes[i].minimum_size = row_min;
              sizes[i].natural_size = row_nat;
              i++;
            }
        }
      sit_widget_measure (SIT_WIDGET (row), SIT_ORIENTATION_VERTICAL,
                          for_width, &row_min, &row_nat, NULL, NULL);
      *minimum += row_min;
      *natural += row_nat;

      if (sizes)
        {
          sizes[i].minimum_size = row_min;
          sizes[i].natural_size = row_nat;
          i++;
        }
    }
}

static void
sit_list_box_measure_width_for_height (SitListBox *box,
                                       int         for_height,
                                       int        *minimum,
                                       int        *natural)
{
  GSequenceIter *iter;
  SitListBoxRow *row;
  int i = 0;
  SitRequestedSize *sizes = NULL;
  int min, max, min_height, nat_height;
  int n_vexpand_children = 0;
  int extra_height;

  if (box->placeholder && sit_widget_get_child_visible (box->placeholder))
    {
      sit_widget_measure (box->placeholder, SIT_ORIENTATION_HORIZONTAL,
                          for_height, minimum, natural, NULL, NULL);
      return;
    }

  *minimum = 0;
  *natural = 0;

  /* Measure width for natural height */
  for (iter = g_sequence_get_begin_iter (box->children);
       !g_sequence_iter_is_end (iter);
       iter = g_sequence_iter_next (iter))
    {
      int row_min, row_nat;

      row = g_sequence_get (iter);

      /* We *do* take visible but filtered rows into account here so that
       * the list width doesn't change during filtering
       */
      if (!sit_widget_get_visible (SIT_WIDGET (row)))
        continue;

      sit_widget_measure (SIT_WIDGET (row), SIT_ORIENTATION_HORIZONTAL,
                          -1, &row_min, &row_nat, NULL, NULL);

      *minimum = MAX (*minimum, row_min);
      *natural = MAX (*natural, row_nat);

      if (for_height >= 0 && sit_widget_compute_expand (SIT_WIDGET (row), SIT_ORIENTATION_VERTICAL))
        n_vexpand_children++;

      i++;

      if (ROW_PRIV (row)->header != NULL)
        {
          sit_widget_measure (ROW_PRIV (row)->header, SIT_ORIENTATION_HORIZONTAL,
                              -1, &row_min, &row_nat, NULL, NULL);
          *minimum = MAX (*minimum, row_min);
          *natural = MAX (*natural, row_nat);

          if (for_height >= 0 && sit_widget_compute_expand (ROW_PRIV (row)->header, SIT_ORIENTATION_VERTICAL))
            n_vexpand_children++;

          i++;
        }
    }

  if (for_height < 0)
    return;

  /* Binary search for the smallest width that lets us fit
   * into the suggested height.  */
  min = *minimum;
  max = G_MAXINT;

  while (min < max)
    {
      int test;

      /* We're most likely to be measured for a height that matches
       * our min or nat width, so start by checking around those
       * sizes.  */
      if (min == *minimum + 1 && max == *natural)
        test = max - 1;
      else if (max != G_MAXINT)
        test = (min + max) / 2;
      else if (min == *minimum)
        test = min;
      else if (min == *minimum + 1 && *natural >= min)
        test = *natural;
      else
        test = min * 2;

      sit_list_box_measure_height_for_width (box, test,
                                             &min_height, &nat_height,
                                             NULL);
      if (min_height > for_height)
        min = test + 1;
      else
        max = test;
    }

  *minimum = min;

  /* Now find the natural width */
  sizes = g_new (SitRequestedSize, i);
  sit_list_box_measure_height_for_width (box, -1,
                                         &min_height, &nat_height,
                                         sizes);
  extra_height = sit_distribute_natural_allocation (for_height - min_height,
                                                    i, sizes);
  *natural = 0;
  i = 0;

  for (iter = g_sequence_get_begin_iter (box->children);
       !g_sequence_iter_is_end (iter);
       iter = g_sequence_iter_next (iter))
    {
      int row_height, row_min, row_nat;

      row = g_sequence_get (iter);

      if (!sit_widget_get_visible (SIT_WIDGET (row)))
        continue;

      row_height = sizes[i].minimum_size;
      if (sit_widget_compute_expand (SIT_WIDGET (row), SIT_ORIENTATION_VERTICAL))
        row_height += extra_height / n_vexpand_children;

      sit_widget_measure (SIT_WIDGET (row), SIT_ORIENTATION_HORIZONTAL,
                          row_height, &row_min, &row_nat,
                          NULL, NULL);

      *natural = MAX (*natural, row_nat);
      i++;

      if (ROW_PRIV (row)->header != NULL)
        {
          row_height = sizes[i].minimum_size;
          if (sit_widget_compute_expand (ROW_PRIV (row)->header, SIT_ORIENTATION_VERTICAL))
            row_height += extra_height / n_vexpand_children;

          sit_widget_measure (ROW_PRIV (row)->header, SIT_ORIENTATION_HORIZONTAL,
                              row_height, &row_min, &row_nat,
                              NULL, NULL);

          *natural = MAX (*natural, row_nat);
          i++;
        }
    }

  g_free (sizes);
}

static void
sit_list_box_measure (SitWidget     *widget,
                      SitOrientation orientation,
                      int            for_size,
                      int           *minimum,
                      int           *natural,
                      int           *minimum_baseline,
                      int           *natural_baseline)
{
  SitListBox *box = SIT_LIST_BOX (widget);

  if (orientation == SIT_ORIENTATION_HORIZONTAL)
    sit_list_box_measure_width_for_height (box, for_size,
                                           minimum, natural);
  else
    sit_list_box_measure_height_for_width (box, for_size,
                                           minimum, natural, NULL);
}

static void
sit_list_box_size_allocate (SitWidget *widget,
                            int        width,
                            int        height,
                            int        baseline)
{
  SitListBox *box = SIT_LIST_BOX (widget);
  SitAllocation child_allocation;
  SitAllocation header_allocation;
  SitListBoxRow *row;
  GSequenceIter *iter;
  int child_min, child_nat;
  int total_min = 0, total_nat = 0;
  gboolean allocate_min = FALSE, allocate_nat = FALSE;
  SitRequestedSize *sizes = NULL;
  int i = 0;
  int n_vexpand_children = 0;
  int extra_height = height;


  child_allocation.x = 0;
  child_allocation.y = 0;
  child_allocation.width = width;
  child_allocation.height = 0;

  header_allocation.x = 0;
  header_allocation.y = 0;
  header_allocation.width = width;
  header_allocation.height = 0;

  if (box->placeholder && sit_widget_get_child_visible (box->placeholder))
    {
      sit_widget_measure (box->placeholder, SIT_ORIENTATION_VERTICAL,
                          width,
                          &child_min, NULL, NULL, NULL);
      header_allocation.height = height;
      header_allocation.y = child_allocation.y;
      sit_widget_size_allocate (box->placeholder, &header_allocation, -1);
      child_allocation.y += child_min;
    }

  for (iter = g_sequence_get_begin_iter (box->children);
       !g_sequence_iter_is_end (iter);
       iter = g_sequence_iter_next (iter))
    {
      row = g_sequence_get (iter);
      if (!row_is_visible (row))
        continue;

      if (ROW_PRIV (row)->header != NULL)
        {
          sit_widget_measure (ROW_PRIV (row)->header, SIT_ORIENTATION_VERTICAL,
                              width, &child_min, &child_nat, NULL, NULL);
          total_min += child_min;
          total_nat += child_nat;
          i++;

          if (sit_widget_compute_expand (ROW_PRIV (row)->header, SIT_ORIENTATION_VERTICAL))
            n_vexpand_children++;
        }

      sit_widget_measure (SIT_WIDGET (row), SIT_ORIENTATION_VERTICAL,
                          width, &child_min, &child_nat, NULL, NULL);
      total_min += child_min;
      total_nat += child_nat;
      i++;

      if (sit_widget_compute_expand (SIT_WIDGET (row), SIT_ORIENTATION_VERTICAL))
        n_vexpand_children++;
    }

  /* We're most likely to be allocated either our minimum or natural
   * height, even more so when we're placed inside a SitScrolledWindow &
   * SitViewport. Detect these cases and skip the logic for distributing
   * sizes.
   */
  if (height == total_min)
    {
      allocate_min = TRUE;
      extra_height = 0;
      goto do_allocate;
    }
  else if (height >= total_nat)
    {
      allocate_nat = TRUE;
      extra_height = height - total_nat;
      goto do_allocate;
    }

  extra_height = height - total_min;
  sizes = g_new (SitRequestedSize, i);
  i = 0;

  for (iter = g_sequence_get_begin_iter (box->children);
       !g_sequence_iter_is_end (iter);
       iter = g_sequence_iter_next (iter))
    {
      row = g_sequence_get (iter);
      if (!row_is_visible (row))
        continue;

      if (ROW_PRIV (row)->header != NULL)
        {
          sit_widget_measure (ROW_PRIV (row)->header,
                              SIT_ORIENTATION_VERTICAL, width,
                              &sizes[i].minimum_size,
                              &sizes[i].natural_size,
                              NULL, NULL);
          i++;
        }

      sit_widget_measure (SIT_WIDGET (row),
                          SIT_ORIENTATION_VERTICAL, width,
                          &sizes[i].minimum_size,
                          &sizes[i].natural_size,
                          NULL, NULL);
      i++;
    }

  extra_height = sit_distribute_natural_allocation (extra_height, i, sizes);

do_allocate:
  i = 0;
  for (iter = g_sequence_get_begin_iter (box->children);
       !g_sequence_iter_is_end (iter);
       iter = g_sequence_iter_next (iter))
    {
      row = g_sequence_get (iter);
      if (!row_is_visible (row))
        {
          ROW_PRIV (row)->y = child_allocation.y;
          ROW_PRIV (row)->height = 0;
          continue;
        }

      if (ROW_PRIV (row)->header != NULL)
        {
          if (allocate_min || allocate_nat)
            {
              sit_widget_measure (ROW_PRIV (row)->header,
                                  SIT_ORIENTATION_VERTICAL, width,
                                  &child_min, &child_nat,
                                  NULL, NULL);
              if (allocate_min)
                header_allocation.height = child_min;
              else
                header_allocation.height = child_nat;
            }
          else
            header_allocation.height = sizes[i].minimum_size;

          if (sit_widget_compute_expand (ROW_PRIV (row)->header, SIT_ORIENTATION_VERTICAL))
            header_allocation.height += extra_height / n_vexpand_children;
          header_allocation.y = child_allocation.y;
          sit_widget_size_allocate (ROW_PRIV (row)->header,
                                    &header_allocation,
                                    -1);
          child_allocation.y += header_allocation.height;
          i++;
        }

      if (allocate_min || allocate_nat)
        {
          sit_widget_measure (SIT_WIDGET (row),
                              SIT_ORIENTATION_VERTICAL, width,
                              &child_min, &child_nat,
                              NULL, NULL);
          if (allocate_min)
            child_allocation.height = child_min;
          else
            child_allocation.height = child_nat;
        }
      else
        child_allocation.height = sizes[i].minimum_size;

      if (sit_widget_compute_expand (SIT_WIDGET (row), SIT_ORIENTATION_VERTICAL))
        child_allocation.height += extra_height / n_vexpand_children;

      ROW_PRIV (row)->y = child_allocation.y;
      ROW_PRIV (row)->height = child_allocation.height;
      sit_widget_size_allocate (SIT_WIDGET (row), &child_allocation, -1);
      child_allocation.y += child_allocation.height;
      i++;
    }

  g_free (sizes);
}

/**
 * sit_list_box_prepend:
 * @box: a `SitListBox`
 * @child: the `SitWidget` to add
 *
 * Prepend a widget to the list.
 *
 * If a sort function is set, the widget will
 * actually be inserted at the calculated position.
 */
void
sit_list_box_prepend (SitListBox *box,
                      SitWidget  *child)
{
  sit_list_box_insert (box, child, 0);
}

/**
 * sit_list_box_append:
 * @box: a `SitListBox`
 * @child: the `SitWidget` to add
 *
 * Append a widget to the list.
 *
 * If a sort function is set, the widget will
 * actually be inserted at the calculated position.
 */
void
sit_list_box_append (SitListBox *box,
                     SitWidget  *child)
{
  sit_list_box_insert (box, child, -1);
}

/**
 * sit_list_box_insert:
 * @box: a `SitListBox`
 * @child: the `SitWidget` to add
 * @position: the position to insert @child in
 *
 * Insert the @child into the @box at @position.
 *
 * If a sort function is
 * set, the widget will actually be inserted at the calculated position.
 *
 * If @position is -1, or larger than the total number of items in the
 * @box, then the @child will be appended to the end.
 */
void
sit_list_box_insert (SitListBox *box,
                     SitWidget  *child,
                     int         position)
{
  SitListBoxRow *row;
  GSequenceIter *prev = NULL;
  GSequenceIter *iter = NULL;

  g_return_if_fail (SIT_IS_LIST_BOX (box));
  g_return_if_fail (SIT_IS_WIDGET (child));

  if (SIT_IS_LIST_BOX_ROW (child))
    row = SIT_LIST_BOX_ROW (child);
  else
    {
      row = SIT_LIST_BOX_ROW (sit_list_box_row_new ());
      sit_list_box_row_set_child (SIT_LIST_BOX_ROW (row), child);
    }

  if (box->sort_func != NULL)
    iter = g_sequence_insert_sorted (box->children, row,
                                     (GCompareDataFunc)do_sort, box);
  else if (position == 0)
    iter = g_sequence_prepend (box->children, row);
  else if (position == -1)
    iter = g_sequence_append (box->children, row);
  else
    {
      GSequenceIter *current_iter;

      current_iter = g_sequence_get_iter_at_pos (box->children, position);
      iter = g_sequence_insert_before (current_iter, row);
    }

  ROW_PRIV (row)->iter = iter;
  prev = g_sequence_iter_prev (iter);
  sit_widget_insert_after (SIT_WIDGET (row), SIT_WIDGET (box),
                           prev != iter ? g_sequence_get (prev) : NULL);

  sit_widget_set_child_visible (SIT_WIDGET (row), TRUE);
  ROW_PRIV (row)->visible = sit_widget_get_visible (SIT_WIDGET (row));
  if (ROW_PRIV (row)->visible)
    list_box_add_visible_rows (box, 1);
  sit_list_box_apply_filter (box, row);
  sit_list_box_update_row (box, row);
  if (sit_widget_get_visible (SIT_WIDGET (box)))
    {
      sit_list_box_update_header (box, ROW_PRIV (row)->iter);
      sit_list_box_update_header (box,
                                  sit_list_box_get_next_visible (box, ROW_PRIV (row)->iter));
    }
}

/**
 * sit_list_box_drag_unhighlight_row:
 * @box: a `SitListBox`
 *
 * If a row has previously been highlighted via sit_list_box_drag_highlight_row(),
 * it will have the highlight removed.
 */
void
sit_list_box_drag_unhighlight_row (SitListBox *box)
{
  g_return_if_fail (SIT_IS_LIST_BOX (box));

  if (box->drag_highlighted_row == NULL)
    return;

  sit_widget_unset_state_flags (SIT_WIDGET (box->drag_highlighted_row), SIT_STATE_FLAG_DROP_ACTIVE);
  g_clear_object (&box->drag_highlighted_row);
}

/**
 * sit_list_box_drag_highlight_row:
 * @box: a `SitListBox`
 * @row: a `SitListBoxRow`
 *
 * Add a drag highlight to a row.
 *
 * This is a helper function for implementing DnD onto a `SitListBox`.
 * The passed in @row will be highlighted by setting the
 * %SIT_STATE_FLAG_DROP_ACTIVE state and any previously highlighted
 * row will be unhighlighted.
 *
 * The row will also be unhighlighted when the widget gets
 * a drag leave event.
 */
void
sit_list_box_drag_highlight_row (SitListBox    *box,
                                 SitListBoxRow *row)
{
  g_return_if_fail (SIT_IS_LIST_BOX (box));
  g_return_if_fail (SIT_IS_LIST_BOX_ROW (row));

  if (box->drag_highlighted_row == row)
    return;

  sit_list_box_drag_unhighlight_row (box);
  sit_widget_set_state_flags (SIT_WIDGET (row), SIT_STATE_FLAG_DROP_ACTIVE, FALSE);
  box->drag_highlighted_row = g_object_ref (row);
}

static void
sit_list_box_activate_cursor_row (SitListBox *box)
{
  sit_list_box_select_and_activate (box, box->cursor_row);
}

static void
sit_list_box_toggle_cursor_row (SitListBox *box)
{
  if (box->cursor_row == NULL)
    return;

  if ((box->selection_mode == SIT_SELECTION_SINGLE ||
       box->selection_mode == SIT_SELECTION_MULTIPLE) &&
      ROW_PRIV (box->cursor_row)->selected)
    sit_list_box_unselect_row_internal (box, box->cursor_row);
  else
    sit_list_box_select_and_activate (box, box->cursor_row);
}

static void
sit_list_box_move_cursor (SitListBox      *box,
                          SitMovementStep  step,
                          int              count,
                          gboolean         extend,
                          gboolean         modify)
{
  SitListBoxRow *row;
  int page_size;
  GSequenceIter *iter;
  int start_y;
  int end_y;
  int height;

  row = NULL;
  switch ((guint) step)
    {
    case SIT_MOVEMENT_BUFFER_ENDS:
      if (count < 0)
        row = sit_list_box_get_first_focusable (box);
      else
        row = sit_list_box_get_last_focusable (box);
      break;
    case SIT_MOVEMENT_DISPLAY_LINES:
      if (box->cursor_row != NULL)
        {
          int i = count;

          iter = ROW_PRIV (box->cursor_row)->iter;

          while (i < 0  && iter != NULL)
            {
              iter = sit_list_box_get_previous_visible (box, iter);
              i = i + 1;
            }
          while (i > 0  && iter != NULL)
            {
              iter = sit_list_box_get_next_visible (box, iter);
              i = i - 1;
            }

          if (iter != NULL && !g_sequence_iter_is_end (iter))
            row = g_sequence_get (iter);
        }
      break;
    case SIT_MOVEMENT_PAGES:
      page_size = 100;
      if (box->adjustment != NULL)
        page_size = sit_adjustment_get_page_increment (box->adjustment);

      if (box->cursor_row != NULL)
        {
          start_y = ROW_PRIV (box->cursor_row)->y;
          height = sit_widget_get_height (SIT_WIDGET (box));
          end_y = CLAMP (start_y + page_size * count, 0, height - 1);
          row = sit_list_box_get_row_at_y (box, end_y);

          if (!row)
            {
              GSequenceIter *cursor_iter;
              GSequenceIter *next_iter;

              if (count > 0)
                {
                  cursor_iter = ROW_PRIV (box->cursor_row)->iter;
                  next_iter = sit_list_box_get_last_visible (box, cursor_iter);

                  if (next_iter)
                    {
                      row = g_sequence_get (next_iter);
                      end_y = ROW_PRIV (row)->y;
                    }
                }
              else
                {
                  row = sit_list_box_get_row_at_index (box, 0);
                  end_y = ROW_PRIV (row)->y;
                }
            }
          else if (row == box->cursor_row)
            {
              iter = ROW_PRIV (row)->iter;

              /* Move at least one row. This is important when the cursor_row's height is
               * greater than page_size */
              if (count < 0)
                iter = g_sequence_iter_prev (iter);
              else
                iter = g_sequence_iter_next (iter);

              if (!g_sequence_iter_is_begin (iter) && !g_sequence_iter_is_end (iter))
                {
                  row = g_sequence_get (iter);
                  end_y = ROW_PRIV (row)->y;
                }
            }

          if (end_y != start_y && box->adjustment != NULL)
            sit_adjustment_animate_to_value (box->adjustment, end_y);
        }
      break;
    default:
      return;
    }

  if (row == NULL || row == box->cursor_row)
    {
      SitDirectionType direction = count < 0 ? SIT_DIR_UP : SIT_DIR_DOWN;

      if (!sit_widget_keynav_failed (SIT_WIDGET (box), direction))
        {
          SitWidget *toplevel = SIT_WIDGET (sit_widget_get_root (SIT_WIDGET (box)));

          if (toplevel)
            sit_widget_child_focus (toplevel,
                                    direction == SIT_DIR_UP ?
                                    SIT_DIR_TAB_BACKWARD :
                                    SIT_DIR_TAB_FORWARD);

        }

      return;
    }

  sit_list_box_update_cursor (box, row, TRUE);
  if (!modify)
    sit_list_box_update_selection (box, row, FALSE, extend);
}


/**
 * sit_list_box_row_new:
 *
 * Creates a new `SitListBoxRow`.
 *
 * Returns: a new `SitListBoxRow`
 */
SitWidget *
sit_list_box_row_new (void)
{
  return g_object_new (SIT_TYPE_LIST_BOX_ROW, NULL);
}

/**
 * sit_list_box_row_set_child:
 * @row: a `SitListBoxRow`
 * @child: (nullable): the child widget
 *
 * Sets the child widget of @self.
 */
void
sit_list_box_row_set_child (SitListBoxRow *row,
                            SitWidget     *child)
{
  SitListBoxRowPrivate *priv = ROW_PRIV (row);

  g_return_if_fail (SIT_IS_LIST_BOX_ROW (row));
  g_return_if_fail (child == NULL || priv->child == child || sit_widget_get_parent (child) == NULL);

  if (priv->child == child)
    return;

  g_clear_pointer (&priv->child, sit_widget_unparent);

  priv->child = child;
  if (child)
    sit_widget_set_parent (child, SIT_WIDGET (row));

  g_object_notify_by_pspec (G_OBJECT (row), row_properties[ROW_PROP_CHILD]);
}

/**
 * sit_list_box_row_get_child:
 * @row: a `SitListBoxRow`
 *
 * Gets the child widget of @row.
 *
 * Returns: (nullable) (transfer none): the child widget of @row
 */
SitWidget *
sit_list_box_row_get_child (SitListBoxRow *row)
{
  return ROW_PRIV (row)->child;
}

static void
sit_list_box_row_set_focus (SitListBoxRow *row)
{
  SitListBox *box = sit_list_box_row_get_box (row);

  if (!box)
    return;

  sit_list_box_update_selection (box, row, FALSE, FALSE);
}

static gboolean
sit_list_box_row_focus (SitWidget        *widget,
                        SitDirectionType  direction)
{
  SitListBoxRow *row = SIT_LIST_BOX_ROW (widget);
  gboolean had_focus = FALSE;
  SitWidget *child = ROW_PRIV (row)->child;
  SitWidget *focus_child = sit_widget_get_focus_child (widget);

  g_object_get (widget, "has-focus", &had_focus, NULL);

  /* If a child has focus, always try to navigate within that first. */
  if (focus_child != NULL)
    {
      if (sit_widget_child_focus (focus_child, direction))
        return TRUE;
    }

  /* Otherwise, decide based on the direction. */
  if (direction == SIT_DIR_RIGHT || direction == SIT_DIR_TAB_FORWARD || direction == SIT_DIR_DOWN)
    {
      /* If a child was focused and focus couldn't be moved within that (see
       * above), let focus leave. */
      if (focus_child != NULL)
        return FALSE;

      /* If the row is not focused, try to focus it. */
      if (!had_focus && sit_widget_grab_focus (widget))
        {
          sit_list_box_row_set_focus (row);
          return TRUE;
        }

      /* Finally, try to move focus into the child. */
      if (child != NULL && sit_widget_child_focus (child, direction))
        return TRUE;

      return FALSE;
    }
  else if (direction == SIT_DIR_LEFT || direction == SIT_DIR_TAB_BACKWARD || direction == SIT_DIR_UP)
    {
      /* If the row itself is focused, let focus leave it. */
      if (had_focus)
        return FALSE;

      /* Otherwise, let focus enter the child widget, if possible. */
      if (child != NULL && sit_widget_child_focus (child, direction))
        return TRUE;

      /* If that didn't work, try to focus the row itself. */
      if (sit_widget_grab_focus (widget))
        {
          sit_list_box_row_set_focus (row);
          return TRUE;
        }

      return FALSE;
    }

  return FALSE;
}

static void
sit_list_box_row_activate (SitListBoxRow *row)
{
  SitListBox *box;

  box = sit_list_box_row_get_box (row);
  if (box)
    sit_list_box_select_and_activate (box, row);
}

static void
sit_list_box_row_show (SitWidget *widget)
{
  SitListBoxRow *row = SIT_LIST_BOX_ROW (widget);
  SitListBox *box;

  SIT_WIDGET_CLASS (sit_list_box_row_parent_class)->show (widget);

  box = sit_list_box_row_get_box (row);
  if (box)
    sit_list_box_row_visibility_changed (box, row);
}

static void
sit_list_box_row_hide (SitWidget *widget)
{
  SitListBoxRow *row = SIT_LIST_BOX_ROW (widget);
  SitListBox *box;

  SIT_WIDGET_CLASS (sit_list_box_row_parent_class)->hide (widget);

  box = sit_list_box_row_get_box (row);
  if (box)
    sit_list_box_row_visibility_changed (box, row);
}

static void
sit_list_box_row_root (SitWidget *widget)
{
  SitListBoxRow *row = SIT_LIST_BOX_ROW (widget);
  SitListBox *box;

  SIT_WIDGET_CLASS (sit_list_box_row_parent_class)->root (widget);

  box = sit_list_box_row_get_box (row);
  sit_list_box_update_row (box, row);
}

/**
 * sit_list_box_row_changed:
 * @row: a `SitListBoxRow`
 *
 * Marks @row as changed, causing any state that depends on this
 * to be updated.
 *
 * This affects sorting, filtering and headers.
 *
 * Note that calls to this method must be in sync with the data
 * used for the row functions. For instance, if the list is
 * mirroring some external data set, and *two* rows changed in the
 * external data set then when you call sit_list_box_row_changed()
 * on the first row the sort function must only read the new data
 * for the first of the two changed rows, otherwise the resorting
 * of the rows will be wrong.
 *
 * This generally means that if you don’t fully control the data
 * model you have to duplicate the data that affects the listbox
 * row functions into the row widgets themselves. Another alternative
 * is to call [method@Sit.ListBox.invalidate_sort] on any model change,
 * but that is more expensive.
 */
void
sit_list_box_row_changed (SitListBoxRow *row)
{
  SitListBox *box;

  g_return_if_fail (SIT_IS_LIST_BOX_ROW (row));

  box = sit_list_box_row_get_box (row);
  if (box)
    sit_list_box_got_row_changed (box, row);
}

/**
 * sit_list_box_row_get_header:
 * @row: a `SitListBoxRow`
 *
 * Returns the current header of the @row.
 *
 * This can be used
 * in a [callback@Sit.ListBoxUpdateHeaderFunc] to see if
 * there is a header set already, and if so to update
 * the state of it.
 *
 * Returns: (transfer none) (nullable): the current header
 */
SitWidget *
sit_list_box_row_get_header (SitListBoxRow *row)
{
  g_return_val_if_fail (SIT_IS_LIST_BOX_ROW (row), NULL);

  return ROW_PRIV (row)->header;
}

/**
 * sit_list_box_row_set_header:
 * @row: a `SitListBoxRow`
 * @header: (nullable): the header
 *
 * Sets the current header of the @row.
 *
 * This is only allowed to be called
 * from a [callback@Sit.ListBoxUpdateHeaderFunc].
 * It will replace any existing header in the row,
 * and be shown in front of the row in the listbox.
 */
void
sit_list_box_row_set_header (SitListBoxRow *row,
                             SitWidget     *header)
{
  SitListBoxRowPrivate *priv = ROW_PRIV (row);

  g_return_if_fail (SIT_IS_LIST_BOX_ROW (row));
  g_return_if_fail (header == NULL || SIT_IS_WIDGET (header));

  if (priv->header)
    g_object_unref (priv->header);

  priv->header = header;

  if (header)
    g_object_ref_sink (header);
}

/**
 * sit_list_box_row_get_index:
 * @row: a `SitListBoxRow`
 *
 * Gets the current index of the @row in its `SitListBox` container.
 *
 * Returns: the index of the @row, or -1 if the @row is not in a listbox
 */
int
sit_list_box_row_get_index (SitListBoxRow *row)
{
  SitListBoxRowPrivate *priv = ROW_PRIV (row);

  g_return_val_if_fail (SIT_IS_LIST_BOX_ROW (row), -1);

  if (priv->iter != NULL)
    return g_sequence_iter_get_position (priv->iter);

  return -1;
}

/**
 * sit_list_box_row_is_selected:
 * @row: a `SitListBoxRow`
 *
 * Returns whether the child is currently selected in its
 * `SitListBox` container.
 *
 * Returns: %TRUE if @row is selected
 */
gboolean
sit_list_box_row_is_selected (SitListBoxRow *row)
{
  g_return_val_if_fail (SIT_IS_LIST_BOX_ROW (row), FALSE);

  return ROW_PRIV (row)->selected;
}

/*< private >
 * sit_list_box_update_row:
 * @box: the list box
 * @row: the row
 *
 * Update the visual and accessible representation of a row.
 */
static void
sit_list_box_update_row (SitListBox    *box,
                         SitListBoxRow *row)
{
  gboolean can_select;

  if (box && box->selection_mode != SIT_SELECTION_NONE)
    can_select = TRUE;
  else
    can_select = FALSE;

  if (ROW_PRIV (row)->activatable ||
      (ROW_PRIV (row)->selectable && can_select))
    sit_widget_add_css_class (SIT_WIDGET (row), "activatable");
  else
    sit_widget_remove_css_class (SIT_WIDGET (row), "activatable");

  if (ROW_PRIV (row)->selectable && can_select)
    sit_accessible_update_state (SIT_ACCESSIBLE (row),
                                 SIT_ACCESSIBLE_STATE_SELECTED, ROW_PRIV (row)->selected,
                                 -1);
  else
    sit_accessible_reset_state (SIT_ACCESSIBLE (row),
                                SIT_ACCESSIBLE_STATE_SELECTED);
}

static void
sit_list_box_update_rows (SitListBox *box)
{
  GSequenceIter *iter;

  for (iter = g_sequence_get_begin_iter (box->children);
       !g_sequence_iter_is_end (iter);
       iter = g_sequence_iter_next (iter))
    {
      SitListBoxRow *row = g_sequence_get (iter);
      sit_list_box_update_row (box, row);
    }
}

/**
 * sit_list_box_row_set_activatable:
 * @row: a `SitListBoxRow`
 * @activatable: %TRUE to mark the row as activatable
 *
 * Set whether the row is activatable.
 */
void
sit_list_box_row_set_activatable (SitListBoxRow *row,
                                  gboolean       activatable)
{
  g_return_if_fail (SIT_IS_LIST_BOX_ROW (row));

  activatable = activatable != FALSE;

  if (ROW_PRIV (row)->activatable != activatable)
    {
      ROW_PRIV (row)->activatable = activatable;

      sit_list_box_update_row (sit_list_box_row_get_box (row), row);
      g_object_notify_by_pspec (G_OBJECT (row), row_properties[ROW_PROP_ACTIVATABLE]);
    }
}

/**
 * sit_list_box_row_get_activatable:
 * @row: a `SitListBoxRow`
 *
 * Gets whether the row is activatable.
 *
 * Returns: %TRUE if the row is activatable
 */
gboolean
sit_list_box_row_get_activatable (SitListBoxRow *row)
{
  g_return_val_if_fail (SIT_IS_LIST_BOX_ROW (row), TRUE);

  return ROW_PRIV (row)->activatable;
}

/**
 * sit_list_box_row_set_selectable:
 * @row: a `SitListBoxRow`
 * @selectable: %TRUE to mark the row as selectable
 *
 * Set whether the row can be selected.
 */
void
sit_list_box_row_set_selectable (SitListBoxRow *row,
                                 gboolean       selectable)
{
  g_return_if_fail (SIT_IS_LIST_BOX_ROW (row));

  selectable = selectable != FALSE;

  if (ROW_PRIV (row)->selectable != selectable)
    {
      if (!selectable)
        sit_list_box_row_set_selected (row, FALSE);

      ROW_PRIV (row)->selectable = selectable;

      sit_list_box_update_row (sit_list_box_row_get_box (row), row);

      g_object_notify_by_pspec (G_OBJECT (row), row_properties[ROW_PROP_SELECTABLE]);
    }
}

/**
 * sit_list_box_row_get_selectable:
 * @row: a `SitListBoxRow`
 *
 * Gets whether the row can be selected.
 *
 * Returns: %TRUE if the row is selectable
 */
gboolean
sit_list_box_row_get_selectable (SitListBoxRow *row)
{
  g_return_val_if_fail (SIT_IS_LIST_BOX_ROW (row), TRUE);

  return ROW_PRIV (row)->selectable;
}

static void
sit_list_box_row_set_action_name (SitActionable *actionable,
                                  const char    *action_name)
{
  SitListBoxRow *row = SIT_LIST_BOX_ROW (actionable);
  SitListBoxRowPrivate *priv = ROW_PRIV (row);

  if (!priv->action_helper)
    priv->action_helper = sit_action_helper_new (actionable);

  sit_action_helper_set_action_name (priv->action_helper, action_name);
}

static void
sit_list_box_row_set_action_target_value (SitActionable *actionable,
                                          GVariant      *action_target)
{
  SitListBoxRow *row = SIT_LIST_BOX_ROW (actionable);
  SitListBoxRowPrivate *priv = ROW_PRIV (row);

  if (!priv->action_helper)
    priv->action_helper = sit_action_helper_new (actionable);

  sit_action_helper_set_action_target_value (priv->action_helper, action_target);
}

static void
sit_list_box_row_get_property (GObject    *obj,
                               guint       property_id,
                               GValue     *value,
                               GParamSpec *pspec)
{
  SitListBoxRow *row = SIT_LIST_BOX_ROW (obj);

  switch (property_id)
    {
    case ROW_PROP_ACTIVATABLE:
      g_value_set_boolean (value, sit_list_box_row_get_activatable (row));
      break;
    case ROW_PROP_SELECTABLE:
      g_value_set_boolean (value, sit_list_box_row_get_selectable (row));
      break;
    case ROW_PROP_ACTION_NAME:
      g_value_set_string (value, sit_action_helper_get_action_name (ROW_PRIV (row)->action_helper));
      break;
    case ROW_PROP_ACTION_TARGET:
      g_value_set_variant (value, sit_action_helper_get_action_target_value (ROW_PRIV (row)->action_helper));
      break;
    case ROW_PROP_CHILD:
      g_value_set_object (value, sit_list_box_row_get_child (row));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (obj, property_id, pspec);
      break;
    }
}

static void
sit_list_box_row_set_property (GObject      *obj,
                               guint         property_id,
                               const GValue *value,
                               GParamSpec   *pspec)
{
  SitListBoxRow *row = SIT_LIST_BOX_ROW (obj);

  switch (property_id)
    {
    case ROW_PROP_ACTIVATABLE:
      sit_list_box_row_set_activatable (row, g_value_get_boolean (value));
      break;
    case ROW_PROP_SELECTABLE:
      sit_list_box_row_set_selectable (row, g_value_get_boolean (value));
      break;
    case ROW_PROP_ACTION_NAME:
      sit_list_box_row_set_action_name (SIT_ACTIONABLE (row), g_value_get_string (value));
      break;
    case ROW_PROP_ACTION_TARGET:
      sit_list_box_row_set_action_target_value (SIT_ACTIONABLE (row), g_value_get_variant (value));
      break;
    case ROW_PROP_CHILD:
      sit_list_box_row_set_child (row, g_value_get_object (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (obj, property_id, pspec);
      break;
    }
}

static const char *
sit_list_box_row_get_action_name (SitActionable *actionable)
{
  SitListBoxRow *row = SIT_LIST_BOX_ROW (actionable);

  return sit_action_helper_get_action_name (ROW_PRIV (row)->action_helper);
}

static GVariant *
sit_list_box_row_get_action_target_value (SitActionable *actionable)
{
  SitListBoxRow *row = SIT_LIST_BOX_ROW (actionable);

  return sit_action_helper_get_action_target_value (ROW_PRIV (row)->action_helper);
}

static void
sit_list_box_row_actionable_iface_init (SitActionableInterface *iface)
{
  iface->get_action_name = sit_list_box_row_get_action_name;
  iface->set_action_name = sit_list_box_row_set_action_name;
  iface->get_action_target_value = sit_list_box_row_get_action_target_value;
  iface->set_action_target_value = sit_list_box_row_set_action_target_value;
}

static void
sit_list_box_row_finalize (GObject *obj)
{
  g_clear_object (&ROW_PRIV (SIT_LIST_BOX_ROW (obj))->header);

  G_OBJECT_CLASS (sit_list_box_row_parent_class)->finalize (obj);
}

static void
sit_list_box_row_dispose (GObject *object)
{
  SitListBoxRow *row = SIT_LIST_BOX_ROW (object);
  SitListBoxRowPrivate *priv = ROW_PRIV (row);

  g_clear_object (&priv->action_helper);
  g_clear_pointer (&priv->child, sit_widget_unparent);

  G_OBJECT_CLASS (sit_list_box_row_parent_class)->dispose (object);
}

static gboolean
sit_list_box_row_grab_focus (SitWidget *widget)
{
  SitListBoxRow *row = SIT_LIST_BOX_ROW (widget);
  SitListBox *box = sit_list_box_row_get_box (row);

  g_return_val_if_fail (box != NULL, FALSE);

  if (sit_widget_grab_focus_self (widget))
    {
      if (box->cursor_row != row)
        sit_list_box_update_cursor (box, row, FALSE);

      return TRUE;
    }

  return FALSE;
}

static void
sit_list_box_row_class_init (SitListBoxRowClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->get_property = sit_list_box_row_get_property;
  object_class->set_property = sit_list_box_row_set_property;
  object_class->finalize = sit_list_box_row_finalize;
  object_class->dispose = sit_list_box_row_dispose;

  widget_class->root = sit_list_box_row_root;
  widget_class->show = sit_list_box_row_show;
  widget_class->hide = sit_list_box_row_hide;
  widget_class->focus = sit_list_box_row_focus;
  widget_class->grab_focus = sit_list_box_row_grab_focus;

  klass->activate = sit_list_box_row_activate;

  /**
   * SitListBoxRow::activate:
   *
   * This is a keybinding signal, which will cause this row to be activated.
   *
   * If you want to be notified when the user activates a row (by key or not),
   * use the [signal@Sit.ListBox::row-activated] signal on the row’s parent
   * `SitListBox`.
   */
  row_signals[ROW__ACTIVATE] =
    g_signal_new (I_("activate"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_FIRST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitListBoxRowClass, activate),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  sit_widget_class_set_activate_signal (widget_class, row_signals[ROW__ACTIVATE]);

  /**
   * SitListBoxRow:activatable:
   *
   * Determines whether the ::row-activated
   * signal will be emitted for this row.
   */
  row_properties[ROW_PROP_ACTIVATABLE] =
    g_param_spec_boolean ("activatable", NULL, NULL,
                          TRUE,
                          G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitListBoxRow:selectable:
   *
   * Determines whether this row can be selected.
   */
  row_properties[ROW_PROP_SELECTABLE] =
    g_param_spec_boolean ("selectable", NULL, NULL,
                          TRUE,
                          G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitListBoxRow:child:
   *
   * The child widget.
   */
  row_properties[ROW_PROP_CHILD] =
    g_param_spec_object ("child", NULL, NULL,
                         SIT_TYPE_WIDGET,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, LAST_ROW_PROPERTY, row_properties);

  g_object_class_override_property (object_class, ROW_PROP_ACTION_NAME, "action-name");
  g_object_class_override_property (object_class, ROW_PROP_ACTION_TARGET, "action-target");

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);
  sit_widget_class_set_css_name (widget_class, I_("row"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_LIST_ITEM);
}

static void
sit_list_box_row_init (SitListBoxRow *row)
{
  ROW_PRIV (row)->activatable = TRUE;
  ROW_PRIV (row)->selectable = TRUE;

  sit_widget_set_focusable (SIT_WIDGET (row), TRUE);
  sit_widget_add_css_class (SIT_WIDGET (row), "activatable");
}

static void
sit_list_box_buildable_add_child (SitBuildable *buildable,
                                  SitBuilder   *builder,
                                  GObject      *child,
                                  const char   *type)
{
  if (type && strcmp (type, "placeholder") == 0)
    sit_list_box_set_placeholder (SIT_LIST_BOX (buildable), SIT_WIDGET (child));
  else if (SIT_IS_WIDGET (child))
    sit_list_box_insert (SIT_LIST_BOX (buildable), SIT_WIDGET (child), -1);
  else
    parent_buildable_iface->add_child (buildable, builder, child, type);
}

static void
sit_list_box_buildable_interface_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);

  iface->add_child = sit_list_box_buildable_add_child;
}

static void
sit_list_box_bound_model_changed (GListModel *list,
                                  guint       position,
                                  guint       removed,
                                  guint       added,
                                  gpointer    user_data)
{
  SitListBox *box = user_data;
  guint i;

  while (removed--)
    {
      SitListBoxRow *row;

      row = sit_list_box_get_row_at_index (box, position);
      sit_list_box_remove (box, SIT_WIDGET (row));
    }

  for (i = 0; i < added; i++)
    {
      GObject *item;
      SitWidget *widget;

      item = g_list_model_get_item (list, position + i);
      widget = box->create_widget_func (item, box->create_widget_func_data);

      /* We allow the create_widget_func to either return a full
       * reference or a floating reference.  If we got the floating
       * reference, then turn it into a full reference now.  That means
       * that sit_list_box_insert() will take another full reference.
       * Finally, we'll release this full reference below, leaving only
       * the one held by the box.
       */
      if (g_object_is_floating (widget))
        g_object_ref_sink (widget);

      sit_list_box_insert (box, widget, position + i);

      g_object_unref (widget);
      g_object_unref (item);
    }
}

static void
sit_list_box_check_model_compat (SitListBox *box)
{
  if (box->bound_model &&
      (box->sort_func || box->filter_func))
    g_warning ("SitListBox with a model will ignore sort and filter functions");
}

/**
 * sit_list_box_bind_model:
 * @box: a `SitListBox`
 * @model: (nullable): the `GListModel` to be bound to @box
 * @create_widget_func: (nullable) (scope notified) (closure user_data) (destroy user_data_free_func): a function
 *   that creates widgets for items or %NULL in case you also passed %NULL as @model
 * @user_data: user data passed to @create_widget_func
 * @user_data_free_func: function for freeing @user_data
 *
 * Binds @model to @box.
 *
 * If @box was already bound to a model, that previous binding is
 * destroyed.
 *
 * The contents of @box are cleared and then filled with widgets that
 * represent items from @model. @box is updated whenever @model changes.
 * If @model is %NULL, @box is left empty.
 *
 * It is undefined to add or remove widgets directly (for example, with
 * [method@Sit.ListBox.insert]) while @box is bound to a model.
 *
 * Note that using a model is incompatible with the filtering and sorting
 * functionality in `SitListBox`. When using a model, filtering and sorting
 * should be implemented by the model.
 */
void
sit_list_box_bind_model (SitListBox                 *box,
                         GListModel                 *model,
                         SitListBoxCreateWidgetFunc  create_widget_func,
                         gpointer                    user_data,
                         GDestroyNotify              user_data_free_func)
{
  GSequenceIter *iter;

  g_return_if_fail (SIT_IS_LIST_BOX (box));
  g_return_if_fail (model == NULL || G_IS_LIST_MODEL (model));
  g_return_if_fail (model == NULL || create_widget_func != NULL);

  if (box->bound_model)
    {
      if (box->create_widget_func_data_destroy)
        box->create_widget_func_data_destroy (box->create_widget_func_data);

      g_signal_handlers_disconnect_by_func (box->bound_model, sit_list_box_bound_model_changed, box);
      g_clear_object (&box->bound_model);
    }

  iter = g_sequence_get_begin_iter (box->children);
  while (!g_sequence_iter_is_end (iter))
    {
      SitWidget *row = g_sequence_get (iter);
      iter = g_sequence_iter_next (iter);
      sit_list_box_remove (box, row);
    }


  if (model == NULL)
    return;

  box->bound_model = g_object_ref (model);
  box->create_widget_func = create_widget_func;
  box->create_widget_func_data = user_data;
  box->create_widget_func_data_destroy = user_data_free_func;

  sit_list_box_check_model_compat (box);

  g_signal_connect (box->bound_model, "items-changed", G_CALLBACK (sit_list_box_bound_model_changed), box);
  sit_list_box_bound_model_changed (model, 0, 0, g_list_model_get_n_items (model), box);
}

/**
 * sit_list_box_set_show_separators:
 * @box: a `SitListBox`
 * @show_separators: %TRUE to show separators
 *
 * Sets whether the list box should show separators
 * between rows.
 */
void
sit_list_box_set_show_separators (SitListBox *box,
                                  gboolean    show_separators)
{
  g_return_if_fail (SIT_IS_LIST_BOX (box));

  if (box->show_separators == show_separators)
    return;

  box->show_separators = show_separators;

  if (show_separators)
    sit_widget_add_css_class (SIT_WIDGET (box), "separators");
  else
    sit_widget_remove_css_class (SIT_WIDGET (box), "separators");

  g_object_notify_by_pspec (G_OBJECT (box), properties[PROP_SHOW_SEPARATORS]);
}

/**
 * sit_list_box_get_show_separators:
 * @box: a `SitListBox`
 *
 * Returns whether the list box should show separators
 * between rows.
 *
 * Returns: %TRUE if the list box shows separators
 */
gboolean
sit_list_box_get_show_separators (SitListBox *box)
{
  g_return_val_if_fail (SIT_IS_LIST_BOX (box), FALSE);

  return box->show_separators;
}

/**
 * sit_list_box_set_tab_behavior:
 * @box: a `SitListBox`
 * @behavior: the tab behavior
 * 
 * Sets the behavior of the <kbd>Tab</kbd> and <kbd>Shift</kbd>+<kbd>Tab</kbd> keys.
 *
 * Since: 4.18
 */
void
sit_list_box_set_tab_behavior (SitListBox         *box,
                               SitListTabBehavior  behavior)
{
  g_return_if_fail (SIT_IS_LIST_BOX (box));

  if (box->tab_behavior == behavior)
    return;

  box->tab_behavior = behavior;

  g_object_notify_by_pspec (G_OBJECT (box), properties[PROP_TAB_BEHAVIOR]);
}

/**
 * sit_list_box_get_tab_behavior:
 * @box: a `SitListBox`
 *
 * Returns the behavior of the <kbd>Tab</kbd> and <kbd>Shift</kbd>+<kbd>Tab</kbd> keys.
 *
 * Returns: the tab behavior
 * 
 * Since: 4.18
 */
SitListTabBehavior
sit_list_box_get_tab_behavior (SitListBox *box)
{
  g_return_val_if_fail (SIT_IS_LIST_BOX (box), SIT_LIST_TAB_ALL);

  return box->tab_behavior;
}
