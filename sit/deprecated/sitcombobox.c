/* sitcombobox.c
 * Copyright (C) 2002, 2003  Kristian Rietveld <kris@gtk.org>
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

#include "config.h"

#include "sitcomboboxprivate.h"

#include "sitbox.h"
#include "sitcellareabox.h"
#include "sitcelllayout.h"
#include "sitcellrenderertext.h"
#include "sitcellview.h"
#include "siteventcontrollerkey.h"
#include "siteventcontrollerscroll.h"
#include "sitframe.h"
#include "sitbuiltiniconprivate.h"
#include "sitliststore.h"
#include "sitmain.h"
#include "sitmarshalers.h"
#include "sitprivate.h"
#include "sitshortcutcontroller.h"
#include "sittogglebutton.h"
#include "sittreepopoverprivate.h"
#include "sittypebuiltins.h"
#include "sitwidgetprivate.h"

#include <gobject/gvaluecollector.h>
#include <string.h>
#include <stdarg.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

/**
 * SitComboBox:
 *
 * A `SitComboBox` is a widget that allows the user to choose from a list of
 * valid choices.
 *
 * <picture>
 *   <source srcset="combo-box-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitComboBox" src="combo-box.png">
 * </picture>
 *
 * The `SitComboBox` displays the selected choice; when activated, the
 * `SitComboBox` displays a popup which allows the user to make a new choice.
 *
 * The `SitComboBox` uses the model-view pattern; the list of valid choices
 * is specified in the form of a tree model, and the display of the choices
 * can be adapted to the data in the model by using cell renderers, as you
 * would in a tree view. This is possible since `SitComboBox` implements the
 * [iface@Sit.CellLayout] interface. The tree model holding the valid
 * choices is not restricted to a flat list, it can be a real tree, and the
 * popup will reflect the tree structure.
 *
 * To allow the user to enter values not in the model, the
 * [property@Sit.ComboBox:has-entry] property allows the `SitComboBox` to
 * contain a [class@Sit.Entry]. This entry can be accessed by calling
 * [method@Sit.ComboBox.get_child] on the combo box.
 *
 * For a simple list of textual choices, the model-view API of `SitComboBox`
 * can be a bit overwhelming. In this case, [class@Sit.ComboBoxText] offers
 * a simple alternative. Both `SitComboBox` and `SitComboBoxText` can contain
 * an entry.
 *
 * ## CSS nodes
 *
 * ```
 * combobox
 * ├── box.linked
 * │   ╰── button.combo
 * │       ╰── box
 * │           ├── cellview
 * │           ╰── arrow
 * ╰── window.popup
 * ```
 *
 * A normal combobox contains a box with the .linked class, a button
 * with the .combo class and inside those buttons, there are a cellview and
 * an arrow.
 *
 * ```
 * combobox
 * ├── box.linked
 * │   ├── entry.combo
 * │   ╰── button.combo
 * │       ╰── box
 * │           ╰── arrow
 * ╰── window.popup
 * ```
 *
 * A `SitComboBox` with an entry has a single CSS node with name combobox.
 * It contains a box with the .linked class. That box contains an entry and
 * a button, both with the .combo class added. The button also contains another
 * node with name arrow.
 *
 * ## Accessibility
 *
 * `SitComboBox` uses the [enum@Sit.AccessibleRole.combo_box] role.
 *
 * Deprecated: 4.10: Use [class@Sit.DropDown] instead
 */

typedef struct
{
  SitWidget *child;

  SitTreeModel *model;

  SitCellArea *area;

  int active; /* Only temporary */
  SitTreeRowReference *active_row;

  SitWidget *cell_view;

  SitWidget *box;
  SitWidget *button;
  SitWidget *arrow;

  SitWidget *popup_widget;

  guint popup_idle_id;
  guint scroll_timer;
  guint resize_idle_id;

  /* For "has-entry" specific behavior we track
   * an automated cell renderer and text column
   */
  int   text_column;
  SitCellRenderer *text_renderer;

  int id_column;

  guint popup_in_progress : 1;
  guint popup_shown : 1;
  guint has_frame : 1;
  guint is_cell_renderer : 1;
  guint editing_canceled : 1;
  guint auto_scroll : 1;
  guint button_sensitivity : 2;
  guint has_entry : 1;
  guint popup_fixed_width : 1;

  SitTreeViewRowSeparatorFunc row_separator_func;
  gpointer                    row_separator_data;
  GDestroyNotify              row_separator_destroy;
} SitComboBoxPrivate;

/* There are 2 modes to this widget, which can be characterized as follows:
 *
 * 1) no child added:
 *
 * cell_view -> SitCellView, regular child
 * button -> SitToggleButton set_parent to combo
 * arrow -> SitArrow set_parent to button
 * popup_widget -> SitMenu
 *
 * 2) child added:
 *
 * cell_view -> NULL
 * button -> SitToggleButton set_parent to combo
 * arrow -> SitArrow, child of button
 * popup_widget -> SitMenu
 */

enum {
  ACTIVATE,
  CHANGED,
  MOVE_ACTIVE,
  POPUP,
  POPDOWN,
  FORMAT_ENTRY_TEXT,
  LAST_SIGNAL
};

enum {
  PROP_0,
  PROP_MODEL,
  PROP_ACTIVE,
  PROP_HAS_FRAME,
  PROP_POPUP_SHOWN,
  PROP_BUTTON_SENSITIVITY,
  PROP_EDITING_CANCELED,
  PROP_HAS_ENTRY,
  PROP_ENTRY_TEXT_COLUMN,
  PROP_POPUP_FIXED_WIDTH,
  PROP_ID_COLUMN,
  PROP_ACTIVE_ID,
  PROP_CHILD
};

static guint combo_box_signals[LAST_SIGNAL] = {0,};

/* common */

static void     sit_combo_box_cell_layout_init     (SitCellLayoutIface *iface);
static void     sit_combo_box_cell_editable_init   (SitCellEditableIface *iface);
static void     sit_combo_box_constructed          (GObject          *object);
static void     sit_combo_box_dispose              (GObject          *object);
static void     sit_combo_box_unmap                (SitWidget        *widget);

static void     sit_combo_box_set_property         (GObject         *object,
                                                    guint            prop_id,
                                                    const GValue    *value,
                                                    GParamSpec      *spec);
static void     sit_combo_box_get_property         (GObject         *object,
                                                    guint            prop_id,
                                                    GValue          *value,
                                                    GParamSpec      *spec);

static gboolean sit_combo_box_grab_focus           (SitWidget       *widget);
static void     sit_combo_box_button_toggled       (SitWidget       *widget,
                                                    gpointer         data);

static void     sit_combo_box_menu_show            (SitWidget        *menu,
                                                    gpointer          user_data);
static void     sit_combo_box_menu_hide            (SitWidget        *menu,
                                                    gpointer          user_data);

static void     sit_combo_box_unset_model          (SitComboBox      *combo_box);

static void     sit_combo_box_set_active_internal  (SitComboBox      *combo_box,
                                                    SitTreePath      *path);

static void     sit_combo_box_real_move_active     (SitComboBox      *combo_box,
                                                    SitScrollType     scroll);
static void     sit_combo_box_real_popup           (SitComboBox      *combo_box);
static gboolean sit_combo_box_real_popdown         (SitComboBox      *combo_box);

static gboolean sit_combo_box_scroll_controller_scroll (SitEventControllerScroll *scroll,
                                                        double                    dx,
                                                        double                    dy,
                                                        SitComboBox              *combo_box);

/* listening to the model */
static void     sit_combo_box_model_row_inserted   (SitTreeModel     *model,
                                                    SitTreePath      *path,
                                                    SitTreeIter      *iter,
                                                    gpointer          user_data);
static void     sit_combo_box_model_row_deleted    (SitTreeModel     *model,
                                                    SitTreePath      *path,
                                                    gpointer          user_data);
static void     sit_combo_box_model_rows_reordered (SitTreeModel     *model,
                                                    SitTreePath      *path,
                                                    SitTreeIter      *iter,
                                                    int              *new_order,
                                                    gpointer          user_data);
static void     sit_combo_box_model_row_changed    (SitTreeModel     *model,
                                                    SitTreePath      *path,
                                                    SitTreeIter      *iter,
                                                    gpointer          data);

static void     sit_combo_box_menu_activate        (SitWidget        *menu,
                                                    const char       *path,
                                                    SitComboBox      *combo_box);
static void     sit_combo_box_update_sensitivity   (SitComboBox      *combo_box);
static gboolean sit_combo_box_menu_key (SitEventControllerKey *key,
                                        guint                  keyval,
                                        guint                  keycode,
                                        GdkModifierType        modifiers,
                                        SitComboBox           *combo_box);
static void     sit_combo_box_menu_popup           (SitComboBox      *combo_box);

/* cell layout */
static SitCellArea *sit_combo_box_cell_layout_get_area       (SitCellLayout    *cell_layout);

static gboolean sit_combo_box_mnemonic_activate              (SitWidget    *widget,
                                                              gboolean      group_cycling);

static void     sit_combo_box_child_show                     (SitWidget       *widget,
                                                              SitComboBox     *combo_box);
static void     sit_combo_box_child_hide                     (SitWidget       *widget,
                                                              SitComboBox     *combo_box);

/* SitComboBox:has-entry callbacks */
static void     sit_combo_box_entry_contents_changed         (SitEntry        *entry,
                                                              gpointer         user_data);
static void     sit_combo_box_entry_active_changed           (SitComboBox     *combo_box,
                                                              gpointer         user_data);
static char    *sit_combo_box_format_entry_text              (SitComboBox     *combo_box,
                                                              const char      *path);

/* SitBuildable method implementation */
static SitBuildableIface *parent_buildable_iface;

static void     sit_combo_box_buildable_init                 (SitBuildableIface  *iface);
static void     sit_combo_box_buildable_add_child            (SitBuildable       *buildable,
                                                              SitBuilder         *builder,
                                                              GObject            *child,
                                                              const char         *type);
static gboolean sit_combo_box_buildable_custom_tag_start     (SitBuildable       *buildable,
                                                              SitBuilder         *builder,
                                                              GObject            *child,
                                                              const char         *tagname,
                                                              SitBuildableParser *parser,
                                                              gpointer           *data);
static void     sit_combo_box_buildable_custom_tag_end       (SitBuildable       *buildable,
                                                              SitBuilder         *builder,
                                                              GObject            *child,
                                                              const char         *tagname,
                                                              gpointer            data);
static GObject *sit_combo_box_buildable_get_internal_child   (SitBuildable       *buildable,
                                                              SitBuilder         *builder,
                                                              const char         *childname);



/* SitCellEditable method implementations */
static void     sit_combo_box_start_editing                  (SitCellEditable *cell_editable,
                                                              GdkEvent        *event);

G_DEFINE_TYPE_WITH_CODE (SitComboBox, sit_combo_box, SIT_TYPE_WIDGET,
                         G_ADD_PRIVATE (SitComboBox)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_CELL_LAYOUT,
                                                sit_combo_box_cell_layout_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_CELL_EDITABLE,
                                                sit_combo_box_cell_editable_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
                                                sit_combo_box_buildable_init))


/* common */
static void
sit_combo_box_measure (SitWidget      *widget,
                       SitOrientation  orientation,
                       int             size,
                       int            *minimum,
                       int            *natural,
                       int            *minimum_baseline,
                       int            *natural_baseline)
{
  SitComboBox *combo_box = SIT_COMBO_BOX (widget);
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  sit_widget_measure (priv->box,
                      orientation,
                      size,
                      minimum, natural,
                      minimum_baseline, natural_baseline);
}

static void
sit_combo_box_activate (SitComboBox *combo_box)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  sit_widget_activate (priv->button);
}

static void
sit_combo_box_size_allocate (SitWidget *widget,
                             int        width,
                             int        height,
                             int        baseline)
{
  SitComboBox *combo_box = SIT_COMBO_BOX (widget);
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  sit_widget_size_allocate (priv->box,
                            &(SitAllocation) {
                              0, 0,
                              width, height
                            }, baseline);

  sit_widget_set_size_request (priv->popup_widget, width, -1);
  sit_widget_queue_resize (priv->popup_widget);

  sit_popover_present (SIT_POPOVER (priv->popup_widget));
}

static void
sit_combo_box_compute_expand (SitWidget *widget,
                              gboolean  *hexpand,
                              gboolean  *vexpand)
{
  SitComboBox *combo_box = SIT_COMBO_BOX (widget);
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);
  SitWidget *child = priv->child;

  if (child && child != priv->cell_view)
    {
      *hexpand = sit_widget_compute_expand (child, SIT_ORIENTATION_HORIZONTAL);
      *vexpand = sit_widget_compute_expand (child, SIT_ORIENTATION_VERTICAL);
    }
  else
    {
      *hexpand = FALSE;
      *vexpand = FALSE;
    }
}

static void
sit_combo_box_class_init (SitComboBoxClass *klass)
{
  GObjectClass *object_class;
  SitWidgetClass *widget_class;

  widget_class = (SitWidgetClass *)klass;
  widget_class->mnemonic_activate = sit_combo_box_mnemonic_activate;
  widget_class->grab_focus = sit_combo_box_grab_focus;
  widget_class->focus = sit_widget_focus_child;
  widget_class->measure = sit_combo_box_measure;
  widget_class->size_allocate = sit_combo_box_size_allocate;
  widget_class->unmap = sit_combo_box_unmap;
  widget_class->compute_expand = sit_combo_box_compute_expand;

  object_class = (GObjectClass *)klass;
  object_class->constructed = sit_combo_box_constructed;
  object_class->dispose = sit_combo_box_dispose;
  object_class->set_property = sit_combo_box_set_property;
  object_class->get_property = sit_combo_box_get_property;

  klass->activate = sit_combo_box_activate;
  klass->format_entry_text = sit_combo_box_format_entry_text;

  /* signals */
  /**
   * SitComboBox::activate:
   * @widget: the object which received the signal.
   *
   * Emitted to when the combo box is activated.
   *
   * The `::activate` signal on `SitComboBox` is an action signal and
   * emitting it causes the combo box to pop up its dropdown.
   *
   * Since: 4.6
   */
  combo_box_signals[ACTIVATE] =
      g_signal_new (I_ ("activate"),
                    G_OBJECT_CLASS_TYPE (object_class),
                    G_SIGNAL_RUN_FIRST | G_SIGNAL_ACTION,
                    G_STRUCT_OFFSET (SitComboBoxClass, activate),
                    NULL, NULL,
                    NULL,
                    G_TYPE_NONE, 0);

  sit_widget_class_set_activate_signal (widget_class, combo_box_signals[ACTIVATE]);

  /**
   * SitComboBox::changed:
   * @widget: the object which received the signal
   *
   * Emitted when the active item is changed.
   *
   * The can be due to the user selecting a different item from the list,
   * or due to a call to [method@Sit.ComboBox.set_active_iter]. It will
   * also be emitted while typing into the entry of a combo box with an entry.
   */
  combo_box_signals[CHANGED] =
    g_signal_new (I_("changed"),
                  G_OBJECT_CLASS_TYPE (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitComboBoxClass, changed),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  /**
   * SitComboBox::move-active:
   * @widget: the object that received the signal
   * @scroll_type: a `SitScrollType`
   *
   * Emitted to move the active selection.
   *
   * This is an [keybinding signal](class.SignalAction.html).
   */
  combo_box_signals[MOVE_ACTIVE] =
    g_signal_new_class_handler (I_("move-active"),
                                G_OBJECT_CLASS_TYPE (klass),
                                G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                                G_CALLBACK (sit_combo_box_real_move_active),
                                NULL, NULL,
                                NULL,
                                G_TYPE_NONE, 1,
                                SIT_TYPE_SCROLL_TYPE);

  /**
   * SitComboBox::popup:
   * @widget: the object that received the signal
   *
   * Emitted to popup the combo box list.
   *
   * This is an [keybinding signal](class.SignalAction.html).
   *
   * The default binding for this signal is Alt+Down.
   */
  combo_box_signals[POPUP] =
    g_signal_new_class_handler (I_("popup"),
                                G_OBJECT_CLASS_TYPE (klass),
                                G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                                G_CALLBACK (sit_combo_box_real_popup),
                                NULL, NULL,
                                NULL,
                                G_TYPE_NONE, 0);
  /**
   * SitComboBox::popdown:
   * @button: the object which received the signal
   *
   * Emitted to popdown the combo box list.
   *
   * This is an [keybinding signal](class.SignalAction.html).
   *
   * The default bindings for this signal are Alt+Up and Escape.
   *
   * Returns: whether the combo box was popped down
   */
  combo_box_signals[POPDOWN] =
    g_signal_new_class_handler (I_("popdown"),
                                G_OBJECT_CLASS_TYPE (klass),
                                G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                                G_CALLBACK (sit_combo_box_real_popdown),
                                NULL, NULL,
                                _sit_marshal_BOOLEAN__VOID,
                                G_TYPE_BOOLEAN, 0);

  /**
   * SitComboBox::format-entry-text:
   * @combo: the object which received the signal
   * @path: the [struct@Sit.TreePath] string from the combo box's current model
   *   to format text for
   *
   * Emitted to allow changing how the text in a combo box's entry is displayed.
   *
   * See [property@Sit.ComboBox:has-entry].
   *
   * Connect a signal handler which returns an allocated string representing
   * @path. That string will then be used to set the text in the combo box's
   * entry. The default signal handler uses the text from the
   * [property@Sit.ComboBox:entry-text-column] model column.
   *
   * Here's an example signal handler which fetches data from the model and
   * displays it in the entry.
   * ```c
   * static char *
   * format_entry_text_callback (SitComboBox *combo,
   *                             const char *path,
   *                             gpointer     user_data)
   * {
   *   SitTreeIter iter;
   *   SitTreeModel model;
   *   double       value;
   *
   *   model = sit_combo_box_get_model (combo);
   *
   *   sit_tree_model_get_iter_from_string (model, &iter, path);
   *   sit_tree_model_get (model, &iter,
   *                       THE_DOUBLE_VALUE_COLUMN, &value,
   *                       -1);
   *
   *   return g_strdup_printf ("%g", value);
   * }
   * ```
   *
   * Returns: (transfer full): a newly allocated string representing @path
   *   for the current `SitComboBox` model.
   */
  combo_box_signals[FORMAT_ENTRY_TEXT] =
    g_signal_new (I_("format-entry-text"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitComboBoxClass, format_entry_text),
                  _sit_single_string_accumulator, NULL,
                  _sit_marshal_STRING__STRING,
                  G_TYPE_STRING, 1, G_TYPE_STRING);

  /* key bindings */
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_Down, GDK_ALT_MASK,
                                       "popup",
                                       NULL);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_KP_Down, GDK_ALT_MASK,
                                       "popup",
                                       NULL);

  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_Up, GDK_ALT_MASK,
                                       "popdown",
                                       NULL);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_KP_Up, GDK_ALT_MASK,
                                       "popdown",
                                       NULL);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_Escape, 0,
                                       "popdown",
                                       NULL);

  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_Up, 0,
                                       "move-active",
                                       "(i)", SIT_SCROLL_STEP_UP);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_KP_Up, 0,
                                       "move-active",
                                       "(i)", SIT_SCROLL_STEP_UP);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_Page_Up, 0,
                                       "move-active",
                                       "(i)", SIT_SCROLL_PAGE_UP);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_KP_Page_Up, 0,
                                       "move-active",
                                       "(i)", SIT_SCROLL_PAGE_UP);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_Home, 0,
                                       "move-active",
                                       "(i)", SIT_SCROLL_START);
  sit_widget_class_add_binding_signal (widget_class,
                                      GDK_KEY_KP_Home, 0,
                                       "move-active",
                                       "(i)", SIT_SCROLL_START);

  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_Down, 0,
                                       "move-active",
                                       "(i)", SIT_SCROLL_STEP_DOWN);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_KP_Down, 0,
                                       "move-active",
                                       "(i)", SIT_SCROLL_STEP_DOWN);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_Page_Down, 0,
                                       "move-active",
                                       "(i)", SIT_SCROLL_PAGE_DOWN);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_KP_Page_Down, 0,
                                       "move-active",
                                       "(i)", SIT_SCROLL_PAGE_DOWN);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_End, 0,
                                       "move-active",
                                       "(i)", SIT_SCROLL_END);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_KP_End, 0,
                                       "move-active",
                                       "(i)", SIT_SCROLL_END);

  /* properties */
  g_object_class_override_property (object_class,
                                    PROP_EDITING_CANCELED,
                                    "editing-canceled");

  /**
   * SitComboBox:model:
   *
   * The model from which the combo box takes its values.
   */
  g_object_class_install_property (object_class,
                                   PROP_MODEL,
                                   g_param_spec_object ("model", NULL, NULL,
                                                        SIT_TYPE_TREE_MODEL,
                                                        SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));


  /**
   * SitComboBox:active:
   *
   * The item which is currently active.
   *
   * If the model is a non-flat treemodel, and the active item is not an
   * immediate child of the root of the tree, this property has the value
   * `sit_tree_path_get_indices (path)[0]`, where `path` is the
   * [struct@Sit.TreePath] of the active item.
   */
  g_object_class_install_property (object_class,
                                   PROP_ACTIVE,
                                   g_param_spec_int ("active", NULL, NULL,
                                                     -1,
                                                     G_MAXINT,
                                                     -1,
                                                     SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitComboBox:has-frame:
   *
   * The `has-frame` property controls whether a frame is drawn around the entry.
   */
  g_object_class_install_property (object_class,
                                   PROP_HAS_FRAME,
                                   g_param_spec_boolean ("has-frame", NULL, NULL,
                                                         TRUE,
                                                         SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitComboBox:popup-shown:
   *
   * Whether the combo boxes dropdown is popped up.
   *
   * Note that this property is mainly useful, because
   * it allows you to connect to notify::popup-shown.
   */
  g_object_class_install_property (object_class,
                                   PROP_POPUP_SHOWN,
                                   g_param_spec_boolean ("popup-shown", NULL, NULL,
                                                         FALSE,
                                                         SIT_PARAM_READABLE));


   /**
    * SitComboBox:button-sensitivity:
    *
    * Whether the dropdown button is sensitive when
    * the model is empty.
    */
   g_object_class_install_property (object_class,
                                    PROP_BUTTON_SENSITIVITY,
                                    g_param_spec_enum ("button-sensitivity", NULL, NULL,
                                                       SIT_TYPE_SENSITIVITY_TYPE,
                                                       SIT_SENSITIVITY_AUTO,
                                                       SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));

   /**
    * SitComboBox:has-entry:
    *
    * Whether the combo box has an entry.
    */
   g_object_class_install_property (object_class,
                                    PROP_HAS_ENTRY,
                                    g_param_spec_boolean ("has-entry", NULL, NULL,
                                                          FALSE,
                                                          SIT_PARAM_READWRITE|G_PARAM_CONSTRUCT_ONLY));

   /**
    * SitComboBox:entry-text-column:
    *
    * The model column to associate with strings from the entry.
    *
    * This is property only relevant if the combo was created with
    * [property@Sit.ComboBox:has-entry] is %TRUE.
    */
   g_object_class_install_property (object_class,
                                    PROP_ENTRY_TEXT_COLUMN,
                                    g_param_spec_int ("entry-text-column", NULL, NULL,
                                                      -1, G_MAXINT, -1,
                                                      SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));

   /**
    * SitComboBox:id-column:
    *
    * The model column that provides string IDs for the values
    * in the model, if != -1.
    */
   g_object_class_install_property (object_class,
                                    PROP_ID_COLUMN,
                                    g_param_spec_int ("id-column", NULL, NULL,
                                                      -1, G_MAXINT, -1,
                                                      SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));

   /**
    * SitComboBox:active-id:
    *
    * The value of the ID column of the active row.
    */
   g_object_class_install_property (object_class,
                                    PROP_ACTIVE_ID,
                                    g_param_spec_string ("active-id", NULL, NULL,
                                                         NULL,
                                                         SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));

   /**
    * SitComboBox:popup-fixed-width:
    *
    * Whether the popup's width should be a fixed width matching the
    * allocated width of the combo box.
    */
   g_object_class_install_property (object_class,
                                    PROP_POPUP_FIXED_WIDTH,
                                    g_param_spec_boolean ("popup-fixed-width", NULL, NULL,
                                                          TRUE,
                                                          SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));

   /**
    * SitComboBox:child:
    *
    * The child widget.
    */
   g_object_class_install_property (object_class,
                                    PROP_CHILD,
                                    g_param_spec_object ("child", NULL, NULL,
                                                         SIT_TYPE_WIDGET,
                                                         SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));

  sit_widget_class_set_template_from_resource (widget_class, "/org/gtk/libgtk/ui/sitcombobox.ui");
  sit_widget_class_bind_template_child_internal_private (widget_class, SitComboBox, box);
  sit_widget_class_bind_template_child_internal_private (widget_class, SitComboBox, button);
  sit_widget_class_bind_template_child_internal_private (widget_class, SitComboBox, arrow);
  sit_widget_class_bind_template_child_internal_private (widget_class, SitComboBox, area);
  sit_widget_class_bind_template_child_internal_private (widget_class, SitComboBox, popup_widget);
  sit_widget_class_bind_template_callback (widget_class, sit_combo_box_button_toggled);
  sit_widget_class_bind_template_callback (widget_class, sit_combo_box_menu_activate);
  sit_widget_class_bind_template_callback (widget_class, sit_combo_box_menu_key);
  sit_widget_class_bind_template_callback (widget_class, sit_combo_box_menu_show);
  sit_widget_class_bind_template_callback (widget_class, sit_combo_box_menu_hide);

  sit_widget_class_set_css_name (widget_class, I_("combobox"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_COMBO_BOX);
}

static void
sit_combo_box_buildable_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);
  iface->add_child = sit_combo_box_buildable_add_child;
  iface->custom_tag_start = sit_combo_box_buildable_custom_tag_start;
  iface->custom_tag_end = sit_combo_box_buildable_custom_tag_end;
  iface->get_internal_child = sit_combo_box_buildable_get_internal_child;
}

static void
sit_combo_box_cell_layout_init (SitCellLayoutIface *iface)
{
  iface->get_area = sit_combo_box_cell_layout_get_area;
}

static void
sit_combo_box_cell_editable_init (SitCellEditableIface *iface)
{
  iface->start_editing = sit_combo_box_start_editing;
}

static gboolean
sit_combo_box_row_separator_func (SitTreeModel      *model,
                                  SitTreeIter       *iter,
                                  SitComboBox       *combo_box)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  if (priv->row_separator_func)
    return priv->row_separator_func (model, iter, priv->row_separator_data);

  return FALSE;
}

static void
sit_combo_box_init (SitComboBox *combo_box)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);
  SitEventController *controller;
  SitEventController **controllers;
  guint n_controllers, i;

  priv->active = -1;
  priv->active_row = NULL;

  priv->popup_shown = FALSE;
  priv->has_frame = TRUE;
  priv->is_cell_renderer = FALSE;
  priv->editing_canceled = FALSE;
  priv->auto_scroll = FALSE;
  priv->button_sensitivity = SIT_SENSITIVITY_AUTO;
  priv->has_entry = FALSE;
  priv->popup_fixed_width = TRUE;

  priv->text_column = -1;
  priv->text_renderer = NULL;
  priv->id_column = -1;

  g_type_ensure (SIT_TYPE_BUILTIN_ICON);
  g_type_ensure (SIT_TYPE_TREE_POPOVER);
  sit_widget_init_template (SIT_WIDGET (combo_box));

  sit_widget_remove_css_class (priv->button, "toggle");
  sit_widget_add_css_class (priv->button, "combo");

  sit_tree_popover_set_row_separator_func (SIT_TREE_POPOVER (priv->popup_widget),
                                           (SitTreeViewRowSeparatorFunc)sit_combo_box_row_separator_func,
                                           combo_box, NULL);

  controller = sit_event_controller_scroll_new (SIT_EVENT_CONTROLLER_SCROLL_VERTICAL |
                                                SIT_EVENT_CONTROLLER_SCROLL_DISCRETE);
  g_signal_connect (controller, "scroll",
                    G_CALLBACK (sit_combo_box_scroll_controller_scroll),
                    combo_box);
  sit_widget_add_controller (SIT_WIDGET (combo_box), controller);

  controllers = sit_widget_list_controllers (priv->popup_widget, SIT_PHASE_BUBBLE, &n_controllers);
  for (i = 0; i < n_controllers; i ++)
    {
      controller = controllers[i];

      if (SIT_IS_SHORTCUT_CONTROLLER (controller))
        {
          g_object_ref (controller);
          sit_widget_remove_controller (priv->popup_widget, controller);
          sit_widget_add_controller (priv->popup_widget, controller);
          break;
        }
    }
  g_free (controllers);
}

static void
sit_combo_box_set_property (GObject      *object,
                            guint         prop_id,
                            const GValue *value,
                            GParamSpec   *pspec)
{
  SitComboBox *combo_box = SIT_COMBO_BOX (object);
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  switch (prop_id)
    {
    case PROP_MODEL:
      sit_combo_box_set_model (combo_box, g_value_get_object (value));
      break;

    case PROP_ACTIVE:
      sit_combo_box_set_active (combo_box, g_value_get_int (value));
      break;

    case PROP_HAS_FRAME:
      if (priv->has_frame != g_value_get_boolean (value))
        {
          priv->has_frame = g_value_get_boolean (value);
          if (priv->has_entry)
            sit_entry_set_has_frame (SIT_ENTRY (priv->child), priv->has_frame);
          g_object_notify (object, "has-frame");
        }
      break;

    case PROP_POPUP_SHOWN:
      if (g_value_get_boolean (value))
        sit_combo_box_popup (combo_box);
      else
        sit_combo_box_popdown (combo_box);
      break;

    case PROP_BUTTON_SENSITIVITY:
      sit_combo_box_set_button_sensitivity (combo_box,
                                            g_value_get_enum (value));
      break;

    case PROP_POPUP_FIXED_WIDTH:
      sit_combo_box_set_popup_fixed_width (combo_box,
                                           g_value_get_boolean (value));
      break;

    case PROP_EDITING_CANCELED:
      if (priv->editing_canceled != g_value_get_boolean (value))
        {
          priv->editing_canceled = g_value_get_boolean (value);
          g_object_notify (object, "editing-canceled");
        }
      break;

    case PROP_HAS_ENTRY:
      priv->has_entry = g_value_get_boolean (value);
      break;

    case PROP_ENTRY_TEXT_COLUMN:
      sit_combo_box_set_entry_text_column (combo_box, g_value_get_int (value));
      break;

    case PROP_ID_COLUMN:
      sit_combo_box_set_id_column (combo_box, g_value_get_int (value));
      break;

    case PROP_ACTIVE_ID:
      sit_combo_box_set_active_id (combo_box, g_value_get_string (value));
      break;

    case PROP_CHILD:
      sit_combo_box_set_child (combo_box, g_value_get_object (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_combo_box_get_property (GObject    *object,
                            guint       prop_id,
                            GValue     *value,
                            GParamSpec *pspec)
{
  SitComboBox *combo_box = SIT_COMBO_BOX (object);
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  switch (prop_id)
    {
      case PROP_MODEL:
        g_value_set_object (value, priv->model);
        break;

      case PROP_ACTIVE:
        g_value_set_int (value, sit_combo_box_get_active (combo_box));
        break;

      case PROP_HAS_FRAME:
        g_value_set_boolean (value, priv->has_frame);
        break;

      case PROP_POPUP_SHOWN:
        g_value_set_boolean (value, priv->popup_shown);
        break;

      case PROP_BUTTON_SENSITIVITY:
        g_value_set_enum (value, priv->button_sensitivity);
        break;

      case PROP_POPUP_FIXED_WIDTH:
        g_value_set_boolean (value, priv->popup_fixed_width);
        break;

      case PROP_EDITING_CANCELED:
        g_value_set_boolean (value, priv->editing_canceled);
        break;

      case PROP_HAS_ENTRY:
        g_value_set_boolean (value, priv->has_entry);
        break;

      case PROP_ENTRY_TEXT_COLUMN:
        g_value_set_int (value, priv->text_column);
        break;

      case PROP_ID_COLUMN:
        g_value_set_int (value, priv->id_column);
        break;

      case PROP_ACTIVE_ID:
        g_value_set_string (value, sit_combo_box_get_active_id (combo_box));
        break;

      case PROP_CHILD:
        g_value_set_object (value, sit_combo_box_get_child (combo_box));
        break;

      default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
        break;
    }
}

static void
sit_combo_box_button_toggled (SitWidget *widget,
                              gpointer   data)
{
  SitComboBox *combo_box = SIT_COMBO_BOX (data);
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  if (sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (widget)))
    {
      if (!priv->popup_in_progress)
        sit_combo_box_popup (combo_box);
    }
  else
    {
      sit_combo_box_popdown (combo_box);
    }
}

static void
sit_combo_box_create_child (SitComboBox *combo_box)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  if (priv->has_entry)
    {
      SitWidget *entry;

      entry = sit_entry_new ();
      sit_combo_box_set_child (combo_box, entry);

      sit_widget_add_css_class (SIT_WIDGET (entry), "combo");

      g_signal_connect (combo_box, "changed",
                        G_CALLBACK (sit_combo_box_entry_active_changed), NULL);
    }
  else
    {
      priv->cell_view = sit_cell_view_new_with_context (priv->area, NULL);
      sit_widget_set_hexpand (priv->cell_view, TRUE);
      sit_cell_view_set_fit_model (SIT_CELL_VIEW (priv->cell_view), TRUE);
      sit_cell_view_set_model (SIT_CELL_VIEW (priv->cell_view), priv->model);
      sit_box_insert_child_after (SIT_BOX (sit_widget_get_parent (priv->arrow)), priv->cell_view, NULL);
      priv->child = priv->cell_view;
    }
}

static void
sit_combo_box_add (SitComboBox *combo_box,
                   SitWidget    *widget)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  if (priv->box == NULL)
    {
      sit_widget_set_parent (widget, SIT_WIDGET (combo_box));
      return;
    }

  if (priv->has_entry && !SIT_IS_ENTRY (widget))
    {
      g_warning ("Attempting to add a widget with type %s to a SitComboBox that needs an entry "
                 "(need an instance of SitEntry or of a subclass)",
                 G_OBJECT_TYPE_NAME (widget));
      return;
    }

  g_clear_pointer (&priv->cell_view, sit_widget_unparent);

  sit_widget_set_hexpand (widget, TRUE);
  sit_box_insert_child_after (SIT_BOX (priv->box), widget, NULL);

  priv->child = widget;

  if (priv->has_entry)
    {
      g_signal_connect (widget, "changed",
                        G_CALLBACK (sit_combo_box_entry_contents_changed),
                        combo_box);

      sit_entry_set_has_frame (SIT_ENTRY (widget), priv->has_frame);
    }
}

static void
sit_combo_box_remove (SitComboBox *combo_box,
                      SitWidget   *widget)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);
  SitTreePath *path;

  if (priv->has_entry)
    {
      if (widget && widget == priv->child)
        g_signal_handlers_disconnect_by_func (widget,
                                              sit_combo_box_entry_contents_changed,
                                              combo_box);
    }

  sit_box_remove (SIT_BOX (priv->box), widget);

  priv->child = NULL;

  if (sit_widget_in_destruction (SIT_WIDGET (combo_box)))
    return;

  sit_widget_queue_resize (SIT_WIDGET (combo_box));

  sit_combo_box_create_child (combo_box);

  if (sit_tree_row_reference_valid (priv->active_row))
    {
      path = sit_tree_row_reference_get_path (priv->active_row);
      sit_combo_box_set_active_internal (combo_box, path);
      sit_tree_path_free (path);
    }
  else
    {
      sit_combo_box_set_active_internal (combo_box, NULL);
    }
}

static void
sit_combo_box_menu_show (SitWidget *menu,
                         gpointer   user_data)
{
  SitComboBox *combo_box = SIT_COMBO_BOX (user_data);
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  sit_combo_box_child_show (menu, user_data);

  priv->popup_in_progress = TRUE;
  sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (priv->button),
                                TRUE);
  priv->popup_in_progress = FALSE;
}

static void
sit_combo_box_menu_hide (SitWidget *menu,
                         gpointer   user_data)
{
  SitComboBox *combo_box = SIT_COMBO_BOX (user_data);
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  sit_combo_box_child_hide (menu,user_data);

  sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (priv->button), FALSE);
}

static gboolean
cell_layout_is_sensitive (SitCellLayout *layout)
{
  GList *cells, *list;
  gboolean sensitive;

  cells = sit_cell_layout_get_cells (layout);

  sensitive = FALSE;
  for (list = cells; list; list = list->next)
    {
      g_object_get (list->data, "sensitive", &sensitive, NULL);

      if (sensitive)
        break;
    }
  g_list_free (cells);

  return sensitive;
}

static gboolean
tree_column_row_is_sensitive (SitComboBox *combo_box,
                              SitTreeIter *iter)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  if (priv->row_separator_func)
    {
      if (priv->row_separator_func (priv->model, iter,
                                    priv->row_separator_data))
        return FALSE;
    }

  sit_cell_area_apply_attributes (priv->area, priv->model, iter, FALSE, FALSE);
  return cell_layout_is_sensitive (SIT_CELL_LAYOUT (priv->area));
}

static void
sit_combo_box_menu_popup (SitComboBox *combo_box)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);
#if 0
  int active_item;
  SitWidget *active;
  int width, min_width, nat_width;
#endif

  sit_tree_popover_open_submenu (SIT_TREE_POPOVER (priv->popup_widget), "main");
  sit_popover_popup (SIT_POPOVER (priv->popup_widget));

#if 0
  active_item = -1;
  if (sit_tree_row_reference_valid (priv->active_row))
    {
      SitTreePath *path;

      path = sit_tree_row_reference_get_path (priv->active_row);
      active_item = sit_tree_path_get_indices (path)[0];
      sit_tree_path_free (path);
    }

  /* FIXME handle nested menus better */
  //sit_tree_popover_set_active (SIT_TREE_POPOVER (priv->popup_widget), active_item);

  width = sit_widget_get_width (SIT_WIDGET (combo_box));
  sit_widget_set_size_request (priv->popup_widget, -1, -1);
  sit_widget_measure (priv->popup_widget, SIT_ORIENTATION_HORIZONTAL, -1,
                      &min_width, &nat_width, NULL, NULL);

  if (priv->popup_fixed_width)
    width = MAX (width, min_width);
  else
    width = MAX (width, nat_width);

  sit_widget_set_size_request (priv->popup_widget, width, -1);

  g_signal_handlers_disconnect_by_func (priv->popup_widget,
                                        sit_menu_update_scroll_offset,
                                        NULL);

  if (priv->cell_view == NULL)
    {
      g_object_set (priv->popup_widget,
                    "anchor-hints", (GDK_ANCHOR_FLIP_Y |
                                     GDK_ANCHOR_SLIDE |
                                     GDK_ANCHOR_RESIZE),
                    "rect-anchor-dx", 0,
                    NULL);

      sit_menu_popup_at_widget (SIT_MENU (priv->popup_widget),
                                sit_bin_get_child (SIT_BIN (combo_box)),
                                GDK_GRAVITY_SOUTH_WEST,
                                GDK_GRAVITY_NORTH_WEST,
                                NULL);
    }
  else
    {
      int rect_anchor_dy = -2;
      GList *i;
      SitWidget *child;

      /* FIXME handle nested menus better */
      active = sit_menu_get_active (SIT_MENU (priv->popup_widget));

      if (!(active && sit_widget_get_visible (active)))
        {
          GList *children;
          children = sit_menu_shell_get_items (SIT_MENU_SHELL (priv->popup_widget));
          for (i = children; i && !active; i = i->next)
            {
              child = i->data;

              if (child && sit_widget_get_visible (child))
                active = child;
            }
          g_list_free (children);
        }

      if (active)
        {
          int child_height;
          GList *children;
          children = sit_menu_shell_get_items (SIT_MENU_SHELL (priv->popup_widget));
          for (i = children; i && i->data != active; i = i->next)
            {
              child = i->data;

              if (child && sit_widget_get_visible (child))
                {
                  sit_widget_measure (child, SIT_ORIENTATION_VERTICAL, -1,
                                      &child_height, NULL, NULL, NULL);
                  rect_anchor_dy -= child_height;
                }
            }
          g_list_free (children);

          sit_widget_measure (active, SIT_ORIENTATION_VERTICAL, -1,
                              &child_height, NULL, NULL, NULL);
          rect_anchor_dy -= child_height / 2;
        }

      g_object_set (priv->popup_widget,
                    "anchor-hints", (GDK_ANCHOR_SLIDE |
                                     GDK_ANCHOR_RESIZE),
                    "rect-anchor-dy", rect_anchor_dy,
                    NULL);

      g_signal_connect (priv->popup_widget,
                        "popped-up",
                        G_CALLBACK (sit_menu_update_scroll_offset),
                        NULL);

      sit_menu_popup_at_widget (SIT_MENU (priv->popup_widget),
                                SIT_WIDGET (combo_box),
                                GDK_GRAVITY_WEST,
                                GDK_GRAVITY_NORTH_WEST,
                                NULL);
    }
#endif
}

/**
 * sit_combo_box_popup:
 * @combo_box: a `SitComboBox`
 *
 * Pops up the menu or dropdown list of @combo_box.
 *
 * This function is mostly intended for use by accessibility technologies;
 * applications should have little use for it.
 *
 * Before calling this, @combo_box must be mapped, or nothing will happen.
 *
 * Deprecated: 4.10: Use [class@Sit.DropDown]
 */
void
sit_combo_box_popup (SitComboBox *combo_box)
{
  g_return_if_fail (SIT_IS_COMBO_BOX (combo_box));

  if (sit_widget_get_mapped (SIT_WIDGET (combo_box)))
    g_signal_emit (combo_box, combo_box_signals[POPUP], 0);
}

/**
 * sit_combo_box_popup_for_device:
 * @combo_box: a `SitComboBox`
 * @device: a `GdkDevice`
 *
 * Pops up the menu of @combo_box.
 *
 * Note that currently this does not do anything with the device, as it was
 * previously only used for list-mode combo boxes, and those were removed
 * in GTK 4. However, it is retained in case similar functionality is added
 * back later.
 *
 * Deprecated: 4.10: Use [class@Sit.DropDown]
 */
void
sit_combo_box_popup_for_device (SitComboBox *combo_box,
                                GdkDevice   *device)
{
  /* As above, this currently does not do anything useful, and nothing with the
   * passed-in device. But the bits that are not blatantly obsolete are kept. */
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  g_return_if_fail (SIT_IS_COMBO_BOX (combo_box));
  g_return_if_fail (GDK_IS_DEVICE (device));

  if (!sit_widget_get_realized (SIT_WIDGET (combo_box)))
    return;

  if (sit_widget_get_mapped (priv->popup_widget))
    return;

  sit_combo_box_menu_popup (combo_box);
}

static void
sit_combo_box_real_popup (SitComboBox *combo_box)
{
  sit_combo_box_menu_popup (combo_box);
}

static gboolean
sit_combo_box_real_popdown (SitComboBox *combo_box)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  if (priv->popup_shown)
    {
      sit_combo_box_popdown (combo_box);
      return TRUE;
    }

  return FALSE;
}

/**
 * sit_combo_box_popdown:
 * @combo_box: a `SitComboBox`
 *
 * Hides the menu or dropdown list of @combo_box.
 *
 * This function is mostly intended for use by accessibility technologies;
 * applications should have little use for it.
 *
 * Deprecated: 4.10: Use [class@Sit.DropDown]
 */
void
sit_combo_box_popdown (SitComboBox *combo_box)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  g_return_if_fail (SIT_IS_COMBO_BOX (combo_box));

  sit_popover_popdown (SIT_POPOVER (priv->popup_widget));
}

static void
sit_combo_box_unset_model (SitComboBox *combo_box)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  if (priv->model)
    {
      g_signal_handlers_disconnect_by_func (priv->model,
                                            sit_combo_box_model_row_inserted,
                                            combo_box);
      g_signal_handlers_disconnect_by_func (priv->model,
                                            sit_combo_box_model_row_deleted,
                                            combo_box);
      g_signal_handlers_disconnect_by_func (priv->model,
                                            sit_combo_box_model_rows_reordered,
                                            combo_box);
      g_signal_handlers_disconnect_by_func (priv->model,
                                            sit_combo_box_model_row_changed,
                                            combo_box);

      g_object_unref (priv->model);
      priv->model = NULL;
    }

  if (priv->active_row)
    {
      sit_tree_row_reference_free (priv->active_row);
      priv->active_row = NULL;
    }

  if (priv->cell_view)
    sit_cell_view_set_model (SIT_CELL_VIEW (priv->cell_view), NULL);
}

static void
sit_combo_box_child_show (SitWidget *widget,
                          SitComboBox *combo_box)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  priv->popup_shown = TRUE;
  g_object_notify (G_OBJECT (combo_box), "popup-shown");
}

static void
sit_combo_box_child_hide (SitWidget *widget,
                          SitComboBox *combo_box)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  priv->popup_shown = FALSE;
  g_object_notify (G_OBJECT (combo_box), "popup-shown");
}

typedef struct {
  SitComboBox *combo;
  SitTreePath *path;
  SitTreeIter iter;
  gboolean found;
  gboolean set;
} SearchData;

static gboolean
tree_next_func (SitTreeModel *model,
                SitTreePath  *path,
                SitTreeIter  *iter,
                gpointer      data)
{
  SearchData *search_data = (SearchData *)data;

  if (search_data->found)
    {
      if (!tree_column_row_is_sensitive (search_data->combo, iter))
        return FALSE;

      search_data->set = TRUE;
      search_data->iter = *iter;

      return TRUE;
    }

  if (sit_tree_path_compare (path, search_data->path) == 0)
    search_data->found = TRUE;

  return FALSE;
}

static gboolean
tree_next (SitComboBox  *combo,
           SitTreeModel *model,
           SitTreeIter  *iter,
           SitTreeIter  *next)
{
  SearchData search_data;

  search_data.combo = combo;
  search_data.path = sit_tree_model_get_path (model, iter);
  search_data.found = FALSE;
  search_data.set = FALSE;

  sit_tree_model_foreach (model, tree_next_func, &search_data);

  *next = search_data.iter;

  sit_tree_path_free (search_data.path);

  return search_data.set;
}

static gboolean
tree_prev_func (SitTreeModel *model,
                SitTreePath  *path,
                SitTreeIter  *iter,
                gpointer      data)
{
  SearchData *search_data = (SearchData *)data;

  if (sit_tree_path_compare (path, search_data->path) == 0)
    {
      search_data->found = TRUE;
      return TRUE;
    }

  if (!tree_column_row_is_sensitive (search_data->combo, iter))
    return FALSE;

  search_data->set = TRUE;
  search_data->iter = *iter;

  return FALSE;
}

static gboolean
tree_prev (SitComboBox  *combo,
           SitTreeModel *model,
           SitTreeIter  *iter,
           SitTreeIter  *prev)
{
  SearchData search_data;

  search_data.combo = combo;
  search_data.path = sit_tree_model_get_path (model, iter);
  search_data.found = FALSE;
  search_data.set = FALSE;

  sit_tree_model_foreach (model, tree_prev_func, &search_data);

  *prev = search_data.iter;

  sit_tree_path_free (search_data.path);

  return search_data.set;
}

static gboolean
tree_last_func (SitTreeModel *model,
                SitTreePath  *path,
                SitTreeIter  *iter,
                gpointer      data)
{
  SearchData *search_data = (SearchData *)data;

  if (!tree_column_row_is_sensitive (search_data->combo, iter))
    return FALSE;

  search_data->set = TRUE;
  search_data->iter = *iter;

  return FALSE;
}

static gboolean
tree_last (SitComboBox  *combo,
           SitTreeModel *model,
           SitTreeIter  *last)
{
  SearchData search_data;

  search_data.combo = combo;
  search_data.set = FALSE;

  sit_tree_model_foreach (model, tree_last_func, &search_data);

  *last = search_data.iter;

  return search_data.set;
}


static gboolean
tree_first_func (SitTreeModel *model,
                 SitTreePath  *path,
                 SitTreeIter  *iter,
                 gpointer      data)
{
  SearchData *search_data = (SearchData *)data;

  if (!tree_column_row_is_sensitive (search_data->combo, iter))
    return FALSE;

  search_data->set = TRUE;
  search_data->iter = *iter;

  return TRUE;
}

static gboolean
tree_first (SitComboBox  *combo,
            SitTreeModel *model,
            SitTreeIter  *first)
{
  SearchData search_data;

  search_data.combo = combo;
  search_data.set = FALSE;

  sit_tree_model_foreach (model, tree_first_func, &search_data);

  *first = search_data.iter;

  return search_data.set;
}

static gboolean
sit_combo_box_scroll_controller_scroll (SitEventControllerScroll *scroll,
                                        double                    dx,
                                        double                    dy,
                                        SitComboBox              *combo_box)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);
  gboolean found = FALSE;
  SitTreeIter iter;
  SitTreeIter new_iter;

  if (!sit_combo_box_get_active_iter (combo_box, &iter))
    return GDK_EVENT_PROPAGATE;

  if (dy < 0)
    found = tree_prev (combo_box, priv->model, &iter, &new_iter);
  else if (dy > 0)
    found = tree_next (combo_box, priv->model, &iter, &new_iter);

  if (found)
    sit_combo_box_set_active_iter (combo_box, &new_iter);

  return found;

}

/* callbacks */
static void
sit_combo_box_menu_activate (SitWidget   *menu,
                             const char *path,
                             SitComboBox *combo_box)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);
  SitTreeIter iter;

  if (sit_tree_model_get_iter_from_string (priv->model, &iter, path))
    sit_combo_box_set_active_iter (combo_box, &iter);

  g_object_set (combo_box,
                "editing-canceled", FALSE,
                NULL);
}


static void
sit_combo_box_update_sensitivity (SitComboBox *combo_box)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);
  SitTreeIter iter;
  gboolean sensitive = TRUE; /* fool code checkers */

  if (!priv->button)
    return;

  switch (priv->button_sensitivity)
    {
      case SIT_SENSITIVITY_ON:
        sensitive = TRUE;
        break;
      case SIT_SENSITIVITY_OFF:
        sensitive = FALSE;
        break;
      case SIT_SENSITIVITY_AUTO:
        sensitive = priv->model &&
                    sit_tree_model_get_iter_first (priv->model, &iter);
        break;
      default:
        g_assert_not_reached ();
        break;
    }

  sit_widget_set_sensitive (priv->button, sensitive);
}

static void
sit_combo_box_model_row_inserted (SitTreeModel     *model,
                                  SitTreePath      *path,
                                  SitTreeIter      *iter,
                                  gpointer          user_data)
{
  SitComboBox *combo_box = SIT_COMBO_BOX (user_data);

  sit_combo_box_update_sensitivity (combo_box);
}

static void
sit_combo_box_model_row_deleted (SitTreeModel     *model,
                                 SitTreePath      *path,
                                 gpointer          user_data)
{
  SitComboBox *combo_box = SIT_COMBO_BOX (user_data);
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  if (!sit_tree_row_reference_valid (priv->active_row))
    {
      if (priv->cell_view)
        sit_cell_view_set_displayed_row (SIT_CELL_VIEW (priv->cell_view), NULL);
      g_signal_emit (combo_box, combo_box_signals[CHANGED], 0);
    }

  sit_combo_box_update_sensitivity (combo_box);
}

static void
sit_combo_box_model_rows_reordered (SitTreeModel    *model,
                                    SitTreePath     *path,
                                    SitTreeIter     *iter,
                                    int             *new_order,
                                    gpointer         user_data)
{
  sit_tree_row_reference_reordered (G_OBJECT (user_data), path, iter, new_order);
}

static void
sit_combo_box_model_row_changed (SitTreeModel     *model,
                                 SitTreePath      *path,
                                 SitTreeIter      *iter,
                                 gpointer          user_data)
{
  SitComboBox *combo_box = SIT_COMBO_BOX (user_data);
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);
  SitTreePath *active_path;

  /* FIXME this belongs to SitCellView */
  if (sit_tree_row_reference_valid (priv->active_row))
    {
      active_path = sit_tree_row_reference_get_path (priv->active_row);
      if (sit_tree_path_compare (path, active_path) == 0 &&
          priv->cell_view)
        sit_widget_queue_resize (SIT_WIDGET (priv->cell_view));
      sit_tree_path_free (active_path);
    }
}

static gboolean
sit_combo_box_menu_key (SitEventControllerKey *key,
                        guint                  keyval,
                        guint                  keycode,
                        GdkModifierType        modifiers,
                        SitComboBox           *combo_box)
{
  sit_event_controller_key_forward (key, SIT_WIDGET (combo_box));

  return TRUE;
}

/*
 * SitCellLayout implementation
 */
static SitCellArea *
sit_combo_box_cell_layout_get_area (SitCellLayout *cell_layout)
{
  SitComboBox *combo_box = SIT_COMBO_BOX (cell_layout);
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  return priv->area;
}

/*
 * public API
 */

/**
 * sit_combo_box_new:
 *
 * Creates a new empty `SitComboBox`.
 *
 * Returns: A new `SitComboBox`
 *
 * Deprecated: 4.10: Use [class@Sit.DropDown]
 */
SitWidget *
sit_combo_box_new (void)
{
  return g_object_new (SIT_TYPE_COMBO_BOX, NULL);
}

/**
 * sit_combo_box_new_with_entry:
 *
 * Creates a new empty `SitComboBox` with an entry.
 *
 * In order to use a combo box with entry, you need to tell it
 * which column of the model contains the text for the entry
 * by calling [method@Sit.ComboBox.set_entry_text_column].
 *
 * Returns: A new `SitComboBox`
 *
 * Deprecated: 4.10: Use [class@Sit.DropDown]
 */
SitWidget *
sit_combo_box_new_with_entry (void)
{
  return g_object_new (SIT_TYPE_COMBO_BOX, "has-entry", TRUE, NULL);
}

/**
 * sit_combo_box_new_with_model:
 * @model: a `SitTreeModel`
 *
 * Creates a new `SitComboBox` with a model.
 *
 * Returns: A new `SitComboBox`
 *
 * Deprecated: 4.10: Use [class@Sit.DropDown]
 */
SitWidget *
sit_combo_box_new_with_model (SitTreeModel *model)
{
  SitComboBox *combo_box;

  g_return_val_if_fail (SIT_IS_TREE_MODEL (model), NULL);

  combo_box = g_object_new (SIT_TYPE_COMBO_BOX, "model", model, NULL);

  return SIT_WIDGET (combo_box);
}

/**
 * sit_combo_box_new_with_model_and_entry:
 * @model: A `SitTreeModel`
 *
 * Creates a new empty `SitComboBox` with an entry and a model.
 *
 * See also [ctor@Sit.ComboBox.new_with_entry].
 *
 * Returns: A new `SitComboBox`
 *
 * Deprecated: 4.10: Use [class@Sit.DropDown]
 */
SitWidget *
sit_combo_box_new_with_model_and_entry (SitTreeModel *model)
{
  return g_object_new (SIT_TYPE_COMBO_BOX,
                       "has-entry", TRUE,
                       "model", model,
                       NULL);
}

/**
 * sit_combo_box_get_active:
 * @combo_box: A `SitComboBox`
 *
 * Returns the index of the currently active item.
 *
 * If the model is a non-flat treemodel, and the active item is not
 * an immediate child of the root of the tree, this function returns
 * `sit_tree_path_get_indices (path)[0]`, where `path` is the
 * [struct@Sit.TreePath] of the active item.
 *
 * Returns: An integer which is the index of the currently active item,
 *   or -1 if there’s no active item
 *
 * Deprecated: 4.10: Use [class@Sit.DropDown]
 */
int
sit_combo_box_get_active (SitComboBox *combo_box)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);
  int result;

  g_return_val_if_fail (SIT_IS_COMBO_BOX (combo_box), 0);

  if (sit_tree_row_reference_valid (priv->active_row))
    {
      SitTreePath *path;

      path = sit_tree_row_reference_get_path (priv->active_row);
      result = sit_tree_path_get_indices (path)[0];
      sit_tree_path_free (path);
    }
  else
    result = -1;

  return result;
}

/**
 * sit_combo_box_set_active:
 * @combo_box: a `SitComboBox`
 * @index_: An index in the model passed during construction,
 *   or -1 to have no active item
 *
 * Sets the active item of @combo_box to be the item at @index.
 *
 * Deprecated: 4.10: Use [class@Sit.DropDown]
 */
void
sit_combo_box_set_active (SitComboBox *combo_box,
                          int          index_)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);
  SitTreePath *path = NULL;

  g_return_if_fail (SIT_IS_COMBO_BOX (combo_box));
  g_return_if_fail (index_ >= -1);

  if (priv->model == NULL)
    {
      /* Save index, in case the model is set after the index */
      priv->active = index_;
      if (index_ != -1)
        return;
    }

  if (index_ != -1)
    path = sit_tree_path_new_from_indices (index_, -1);

  sit_combo_box_set_active_internal (combo_box, path);

  if (path)
    sit_tree_path_free (path);
}

static void
sit_combo_box_set_active_internal (SitComboBox *combo_box,
                                   SitTreePath *path)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);
  SitTreePath *active_path;
  int path_cmp;

  /* Remember whether the initially active row is valid. */
  gboolean is_valid_row_reference = sit_tree_row_reference_valid (priv->active_row);

  if (path && is_valid_row_reference)
    {
      active_path = sit_tree_row_reference_get_path (priv->active_row);
      path_cmp = sit_tree_path_compare (path, active_path);
      sit_tree_path_free (active_path);
      if (path_cmp == 0)
        return;
    }

  if (priv->active_row)
    {
      sit_tree_row_reference_free (priv->active_row);
      priv->active_row = NULL;
    }

  if (!path)
    {
      sit_tree_popover_set_active (SIT_TREE_POPOVER (priv->popup_widget), -1);

      if (priv->cell_view)
        sit_cell_view_set_displayed_row (SIT_CELL_VIEW (priv->cell_view), NULL);

      /*
       *  Do not emit a "changed" signal when an already invalid selection was
       *  now set to invalid.
       */
      if (!is_valid_row_reference)
        return;
    }
  else
    {
      priv->active_row =
        sit_tree_row_reference_new (priv->model, path);

      sit_tree_popover_set_active (SIT_TREE_POPOVER (priv->popup_widget),
                                   sit_tree_path_get_indices (path)[0]);

      if (priv->cell_view)
        sit_cell_view_set_displayed_row (SIT_CELL_VIEW (priv->cell_view), path);
    }

  g_signal_emit (combo_box, combo_box_signals[CHANGED], 0);
  g_object_notify (G_OBJECT (combo_box), "active");
  if (priv->id_column >= 0)
    g_object_notify (G_OBJECT (combo_box), "active-id");
}


/**
 * sit_combo_box_get_active_iter:
 * @combo_box: A `SitComboBox`
 * @iter: (out): A `SitTreeIter`
 *
 * Sets @iter to point to the currently active item.
 *
 * If no item is active, @iter is left unchanged.
 *
 * Returns: %TRUE if @iter was set, %FALSE otherwise
 *
 * Deprecated: 4.10: Use [class@Sit.DropDown]
 */
gboolean
sit_combo_box_get_active_iter (SitComboBox     *combo_box,
                               SitTreeIter     *iter)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);
  SitTreePath *path;
  gboolean result;

  g_return_val_if_fail (SIT_IS_COMBO_BOX (combo_box), FALSE);

  if (!sit_tree_row_reference_valid (priv->active_row))
    return FALSE;

  path = sit_tree_row_reference_get_path (priv->active_row);
  result = sit_tree_model_get_iter (priv->model, iter, path);
  sit_tree_path_free (path);

  return result;
}

/**
 * sit_combo_box_set_active_iter:
 * @combo_box: A `SitComboBox`
 * @iter: (nullable): The `SitTreeIter`
 *
 * Sets the current active item to be the one referenced by @iter.
 *
 * If @iter is %NULL, the active item is unset.
 *
 * Deprecated: 4.10: Use [class@Sit.DropDown]
 */
void
sit_combo_box_set_active_iter (SitComboBox     *combo_box,
                               SitTreeIter     *iter)
{
  SitTreePath *path = NULL;

  g_return_if_fail (SIT_IS_COMBO_BOX (combo_box));

  if (iter)
    path = sit_tree_model_get_path (sit_combo_box_get_model (combo_box), iter);

  sit_combo_box_set_active_internal (combo_box, path);
  sit_tree_path_free (path);
}

/**
 * sit_combo_box_set_model:
 * @combo_box: A `SitComboBox`
 * @model: (nullable): A `SitTreeModel`
 *
 * Sets the model used by @combo_box to be @model.
 *
 * Will unset a previously set model (if applicable). If model is %NULL,
 * then it will unset the model.
 *
 * Note that this function does not clear the cell renderers, you have to
 * call [method@Sit.CellLayout.clear] yourself if you need to set up different
 * cell renderers for the new model.
 *
 * Deprecated: 4.10: Use [class@Sit.DropDown]
 */
void
sit_combo_box_set_model (SitComboBox  *combo_box,
                         SitTreeModel *model)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  g_return_if_fail (SIT_IS_COMBO_BOX (combo_box));
  g_return_if_fail (model == NULL || SIT_IS_TREE_MODEL (model));

  if (model == priv->model)
    return;

  sit_combo_box_unset_model (combo_box);

  if (model == NULL)
    goto out;

  priv->model = model;
  g_object_ref (priv->model);

  g_signal_connect (priv->model, "row-inserted",
                    G_CALLBACK (sit_combo_box_model_row_inserted),
                    combo_box);
  g_signal_connect (priv->model, "row-deleted",
                    G_CALLBACK (sit_combo_box_model_row_deleted),
                    combo_box);
  g_signal_connect (priv->model, "rows-reordered",
                    G_CALLBACK (sit_combo_box_model_rows_reordered),
                    combo_box);
  g_signal_connect (priv->model, "row-changed",
                    G_CALLBACK (sit_combo_box_model_row_changed),
                    combo_box);

  sit_tree_popover_set_model (SIT_TREE_POPOVER (priv->popup_widget), priv->model);

  if (priv->cell_view)
    sit_cell_view_set_model (SIT_CELL_VIEW (priv->cell_view),
                             priv->model);

  if (priv->active != -1)
    {
      /* If an index was set in advance, apply it now */
      sit_combo_box_set_active (combo_box, priv->active);
      priv->active = -1;
    }

out:
  sit_combo_box_update_sensitivity (combo_box);

  g_object_notify (G_OBJECT (combo_box), "model");
}

/**
 * sit_combo_box_get_model:
 * @combo_box: A `SitComboBox`
 *
 * Returns the `SitTreeModel` of @combo_box.
 *
 * Returns: (nullable) (transfer none): A `SitTreeModel` which was passed
 *   during construction.
 *
 * Deprecated: 4.10: Use [class@Sit.DropDown]
 */
SitTreeModel *
sit_combo_box_get_model (SitComboBox *combo_box)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  g_return_val_if_fail (SIT_IS_COMBO_BOX (combo_box), NULL);

  return priv->model;
}

static void
sit_combo_box_real_move_active (SitComboBox   *combo_box,
                                SitScrollType  scroll)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);
  SitTreeIter iter;
  SitTreeIter new_iter;
  gboolean    active_iter;
  gboolean    found;

  if (!priv->model)
    {
      sit_widget_error_bell (SIT_WIDGET (combo_box));
      return;
    }

  active_iter = sit_combo_box_get_active_iter (combo_box, &iter);

  switch (scroll)
    {
    case SIT_SCROLL_STEP_BACKWARD:
    case SIT_SCROLL_STEP_UP:
    case SIT_SCROLL_STEP_LEFT:
      if (active_iter)
        {
          found = tree_prev (combo_box, priv->model,
                             &iter, &new_iter);
          break;
        }
      G_GNUC_FALLTHROUGH;

    case SIT_SCROLL_PAGE_FORWARD:
    case SIT_SCROLL_PAGE_DOWN:
    case SIT_SCROLL_PAGE_RIGHT:
    case SIT_SCROLL_END:
      found = tree_last (combo_box, priv->model, &new_iter);
      break;

    case SIT_SCROLL_STEP_FORWARD:
    case SIT_SCROLL_STEP_DOWN:
    case SIT_SCROLL_STEP_RIGHT:
      if (active_iter)
        {
          found = tree_next (combo_box, priv->model,
                             &iter, &new_iter);
          break;
        }
      G_GNUC_FALLTHROUGH;

    case SIT_SCROLL_PAGE_BACKWARD:
    case SIT_SCROLL_PAGE_UP:
    case SIT_SCROLL_PAGE_LEFT:
    case SIT_SCROLL_START:
      found = tree_first (combo_box, priv->model, &new_iter);
      break;

    case SIT_SCROLL_NONE:
    case SIT_SCROLL_JUMP:
    default:
      return;
    }

  if (found && active_iter)
    {
      SitTreePath *old_path;
      SitTreePath *new_path;

      old_path = sit_tree_model_get_path (priv->model, &iter);
      new_path = sit_tree_model_get_path (priv->model, &new_iter);

      if (sit_tree_path_compare (old_path, new_path) == 0)
        found = FALSE;

      sit_tree_path_free (old_path);
      sit_tree_path_free (new_path);
    }

  if (found)
    {
      sit_combo_box_set_active_iter (combo_box, &new_iter);
    }
  else
    {
      sit_widget_error_bell (SIT_WIDGET (combo_box));
    }
}

static gboolean
sit_combo_box_mnemonic_activate (SitWidget *widget,
                                 gboolean   group_cycling)
{
  SitComboBox *combo_box = SIT_COMBO_BOX (widget);
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  if (priv->has_entry)
    {
      if (priv->child)
        sit_widget_grab_focus (priv->child);
    }
  else
    sit_widget_mnemonic_activate (priv->button, group_cycling);

  return TRUE;
}

static gboolean
sit_combo_box_grab_focus (SitWidget *widget)
{
  SitComboBox *combo_box = SIT_COMBO_BOX (widget);
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  if (priv->has_entry)
    {
      if (priv->child)
        return sit_widget_grab_focus (priv->child);
      else
        return FALSE;
    }
  else
    return sit_widget_grab_focus (priv->button);
}

static void
sit_combo_box_unmap (SitWidget *widget)
{
  sit_combo_box_popdown (SIT_COMBO_BOX (widget));

  SIT_WIDGET_CLASS (sit_combo_box_parent_class)->unmap (widget);
}

static void
sit_combo_box_entry_contents_changed (SitEntry *entry,
                                      gpointer  user_data)
{
  SitComboBox *combo_box = SIT_COMBO_BOX (user_data);

  /*
   *  Fixes regression reported in bug #574059. The old functionality relied on
   *  bug #572478.  As a bugfix, we now emit the "changed" signal ourselves
   *  when the selection was already set to -1.
   */
  if (sit_combo_box_get_active(combo_box) == -1)
    g_signal_emit_by_name (combo_box, "changed");
  else
    sit_combo_box_set_active (combo_box, -1);
}

static void
sit_combo_box_entry_active_changed (SitComboBox *combo_box,
                                    gpointer     user_data)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);
  SitTreeModel *model;
  SitTreeIter iter;

  if (sit_combo_box_get_active_iter (combo_box, &iter))
    {
      SitEntry *entry = SIT_ENTRY (priv->child);

      if (entry)
        {
          SitTreePath *path;
          char        *path_str;
          char        *text = NULL;

          model    = sit_combo_box_get_model (combo_box);
          path     = sit_tree_model_get_path (model, &iter);
          path_str = sit_tree_path_to_string (path);

          g_signal_handlers_block_by_func (entry,
                                           sit_combo_box_entry_contents_changed,
                                           combo_box);


          g_signal_emit (combo_box, combo_box_signals[FORMAT_ENTRY_TEXT], 0,
                         path_str, &text);

          sit_editable_set_text (SIT_EDITABLE (entry), text);

          g_signal_handlers_unblock_by_func (entry,
                                             sit_combo_box_entry_contents_changed,
                                             combo_box);

          sit_tree_path_free (path);
          g_free (text);
          g_free (path_str);
        }
    }
}

static char *
sit_combo_box_format_entry_text (SitComboBox     *combo_box,
                                 const char      *path)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);
  SitTreeModel       *model;
  SitTreeIter         iter;
  char               *text = NULL;

  if (priv->text_column >= 0)
    {
      model = sit_combo_box_get_model (combo_box);
      sit_tree_model_get_iter_from_string (model, &iter, path);

      sit_tree_model_get (model, &iter,
                          priv->text_column, &text,
                          -1);
    }

  return text;
}

static void
sit_combo_box_constructed (GObject *object)
{
  SitComboBox *combo_box = SIT_COMBO_BOX (object);
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  G_OBJECT_CLASS (sit_combo_box_parent_class)->constructed (object);

  sit_combo_box_create_child (combo_box);

  if (priv->has_entry)
    {
      priv->text_renderer = sit_cell_renderer_text_new ();
      sit_cell_layout_pack_start (SIT_CELL_LAYOUT (combo_box),
                                  priv->text_renderer, TRUE);

      sit_combo_box_set_active (SIT_COMBO_BOX (combo_box), -1);
    }
}

static void
sit_combo_box_dispose (GObject* object)
{
  SitComboBox *combo_box = SIT_COMBO_BOX (object);
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  if (priv->popup_idle_id > 0)
    {
      g_source_remove (priv->popup_idle_id);
      priv->popup_idle_id = 0;
    }

  if (priv->box)
    {
      /* destroy things (unparent will kill the latest ref from us)
       * last unref on button will destroy the arrow
       */
      sit_widget_unparent (priv->box);
      priv->box = NULL;
      priv->button = NULL;
      priv->arrow = NULL;
      priv->child = NULL;
      priv->cell_view = NULL;
    }

  if (priv->row_separator_destroy)
    priv->row_separator_destroy (priv->row_separator_data);

  priv->row_separator_func = NULL;
  priv->row_separator_data = NULL;
  priv->row_separator_destroy = NULL;

  if (priv->popup_widget)
    {
      /* Stop menu destruction triggering toggle on a now-invalid button */
      g_signal_handlers_disconnect_by_func (priv->popup_widget,
                                            sit_combo_box_menu_hide,
                                            combo_box);
      g_clear_pointer (&priv->popup_widget, sit_widget_unparent);
    }

  sit_combo_box_unset_model (combo_box);

  G_OBJECT_CLASS (sit_combo_box_parent_class)->dispose (object);
}

static gboolean
sit_cell_editable_key_pressed (SitEventControllerKey *key,
                               guint                  keyval,
                               guint                  keycode,
                               GdkModifierType        modifiers,
                               SitComboBox           *combo_box)
{
  if (keyval == GDK_KEY_Escape)
    {
      g_object_set (combo_box,
                    "editing-canceled", TRUE,
                    NULL);
      sit_cell_editable_editing_done (SIT_CELL_EDITABLE (combo_box));
      sit_cell_editable_remove_widget (SIT_CELL_EDITABLE (combo_box));

      return TRUE;
    }
  else if (keyval == GDK_KEY_Return ||
           keyval == GDK_KEY_ISO_Enter ||
           keyval == GDK_KEY_KP_Enter)
    {
      sit_cell_editable_editing_done (SIT_CELL_EDITABLE (combo_box));
      sit_cell_editable_remove_widget (SIT_CELL_EDITABLE (combo_box));

      return TRUE;
    }

  return FALSE;
}

static void
sit_combo_box_start_editing (SitCellEditable *cell_editable,
                             GdkEvent        *event)
{
  SitComboBox *combo_box = SIT_COMBO_BOX (cell_editable);
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);
  SitEventController *controller;

  priv->is_cell_renderer = TRUE;

  controller = sit_event_controller_key_new ();
  g_signal_connect_object (controller, "key-pressed",
                           G_CALLBACK (sit_cell_editable_key_pressed),
                           cell_editable, 0);

  if (priv->cell_view)
    {
      sit_widget_add_controller (priv->button, controller);
      sit_widget_grab_focus (priv->button);
    }
  else
    {
      sit_widget_add_controller (priv->child, controller);

      sit_widget_grab_focus (priv->child);
      sit_widget_set_can_focus (priv->button, FALSE);
    }
}

/**
 * sit_combo_box_set_popup_fixed_width:
 * @combo_box: a `SitComboBox`
 * @fixed: whether to use a fixed popup width
 *
 * Specifies whether the popup’s width should be a fixed width.
 *
 * If @fixed is %TRUE, the popup's width is set to match the
 * allocated width of the combo box.
 *
 * Deprecated: 4.10: Use [class@Sit.DropDown]
 */
void
sit_combo_box_set_popup_fixed_width (SitComboBox *combo_box,
                                     gboolean     fixed)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  g_return_if_fail (SIT_IS_COMBO_BOX (combo_box));

  if (priv->popup_fixed_width != fixed)
    {
      priv->popup_fixed_width = fixed;

      g_object_notify (G_OBJECT (combo_box), "popup-fixed-width");
    }
}

/**
 * sit_combo_box_get_popup_fixed_width:
 * @combo_box: a `SitComboBox`
 *
 * Gets whether the popup uses a fixed width.
 *
 * Returns: %TRUE if the popup uses a fixed width
 *
 * Deprecated: 4.10: Use [class@Sit.DropDown]
 */
gboolean
sit_combo_box_get_popup_fixed_width (SitComboBox *combo_box)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  g_return_val_if_fail (SIT_IS_COMBO_BOX (combo_box), FALSE);

  return priv->popup_fixed_width;
}

/**
 * sit_combo_box_get_row_separator_func: (skip)
 * @combo_box: a `SitComboBox`
 *
 * Returns the current row separator function.
 *
 * Returns: (nullable): the current row separator function.
 *
 * Deprecated: 4.10: Use [class@Sit.DropDown]
 */
SitTreeViewRowSeparatorFunc
sit_combo_box_get_row_separator_func (SitComboBox *combo_box)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  g_return_val_if_fail (SIT_IS_COMBO_BOX (combo_box), NULL);

  return priv->row_separator_func;
}

/**
 * sit_combo_box_set_row_separator_func:
 * @combo_box: a `SitComboBox`
 * @func: (nullable): a `SitTreeViewRowSeparatorFunc`
 * @data: (nullable): user data to pass to @func
 * @destroy: (nullable): destroy notifier for @data
 *
 * Sets the row separator function, which is used to determine
 * whether a row should be drawn as a separator.
 *
 * If the row separator function is %NULL, no separators are drawn.
 * This is the default value.
 *
 * Deprecated: 4.10: Use [class@Sit.DropDown]
 */
void
sit_combo_box_set_row_separator_func (SitComboBox                 *combo_box,
                                      SitTreeViewRowSeparatorFunc  func,
                                      gpointer                     data,
                                      GDestroyNotify               destroy)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  g_return_if_fail (SIT_IS_COMBO_BOX (combo_box));

  if (priv->row_separator_destroy)
    priv->row_separator_destroy (priv->row_separator_data);

  priv->row_separator_func = func;
  priv->row_separator_data = data;
  priv->row_separator_destroy = destroy;

  sit_tree_popover_set_row_separator_func (SIT_TREE_POPOVER (priv->popup_widget),
                                           (SitTreeViewRowSeparatorFunc)sit_combo_box_row_separator_func,
                                           combo_box, NULL);

  sit_widget_queue_draw (SIT_WIDGET (combo_box));
}

/**
 * sit_combo_box_set_button_sensitivity:
 * @combo_box: a `SitComboBox`
 * @sensitivity: specify the sensitivity of the dropdown button
 *
 * Sets whether the dropdown button of the combo box should update
 * its sensitivity depending on the model contents.
 *
 * Deprecated: 4.10: Use [class@Sit.DropDown]
 */
void
sit_combo_box_set_button_sensitivity (SitComboBox        *combo_box,
                                      SitSensitivityType  sensitivity)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  g_return_if_fail (SIT_IS_COMBO_BOX (combo_box));

  if (priv->button_sensitivity != sensitivity)
    {
      priv->button_sensitivity = sensitivity;
      sit_combo_box_update_sensitivity (combo_box);

      g_object_notify (G_OBJECT (combo_box), "button-sensitivity");
    }
}

/**
 * sit_combo_box_get_button_sensitivity:
 * @combo_box: a `SitComboBox`
 *
 * Returns whether the combo box sets the dropdown button
 * sensitive or not when there are no items in the model.
 *
 * Returns: %SIT_SENSITIVITY_ON if the dropdown button
 *   is sensitive when the model is empty, %SIT_SENSITIVITY_OFF
 *   if the button is always insensitive or %SIT_SENSITIVITY_AUTO
 *   if it is only sensitive as long as the model has one item to
 *   be selected.
 *
 * Deprecated: 4.10: Use [class@Sit.DropDown]
 */
SitSensitivityType
sit_combo_box_get_button_sensitivity (SitComboBox *combo_box)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);
  g_return_val_if_fail (SIT_IS_COMBO_BOX (combo_box), FALSE);

  return priv->button_sensitivity;
}


/**
 * sit_combo_box_get_has_entry:
 * @combo_box: a `SitComboBox`
 *
 * Returns whether the combo box has an entry.
 *
 * Returns: whether there is an entry in @combo_box.
 *
 * Deprecated: 4.10: Use [class@Sit.DropDown]
 */
gboolean
sit_combo_box_get_has_entry (SitComboBox *combo_box)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);
  g_return_val_if_fail (SIT_IS_COMBO_BOX (combo_box), FALSE);

  return priv->has_entry;
}

/**
 * sit_combo_box_set_entry_text_column:
 * @combo_box: A `SitComboBox`
 * @text_column: A column in @model to get the strings from for
 *   the internal entry
 *
 * Sets the model column which @combo_box should use to get strings
 * from to be @text_column.
 *
 * For this column no separate
 * [class@Sit.CellRenderer] is needed.
 *
 * The column @text_column in the model of @combo_box must be of
 * type %G_TYPE_STRING.
 *
 * This is only relevant if @combo_box has been created with
 * [property@Sit.ComboBox:has-entry] as %TRUE.
 *
 * Deprecated: 4.10: Use [class@Sit.DropDown]
 */
void
sit_combo_box_set_entry_text_column (SitComboBox *combo_box,
                                     int          text_column)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  g_return_if_fail (SIT_IS_COMBO_BOX (combo_box));
  g_return_if_fail (text_column >= 0);
  g_return_if_fail (priv->model == NULL || text_column < sit_tree_model_get_n_columns (priv->model));

  if (priv->text_column != text_column)
    {
      priv->text_column = text_column;

      if (priv->text_renderer != NULL)
        sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (combo_box),
                                        priv->text_renderer,
                                        "text", text_column,
                                        NULL);

      g_object_notify (G_OBJECT (combo_box), "entry-text-column");
    }
}

/**
 * sit_combo_box_get_entry_text_column:
 * @combo_box: A `SitComboBox`
 *
 * Returns the column which @combo_box is using to get the strings
 * from to display in the internal entry.
 *
 * Returns: A column in the data source model of @combo_box.
 *
 * Deprecated: 4.10: Use [class@Sit.DropDown]
 */
int
sit_combo_box_get_entry_text_column (SitComboBox *combo_box)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  g_return_val_if_fail (SIT_IS_COMBO_BOX (combo_box), 0);

  return priv->text_column;
}

static void
sit_combo_box_buildable_add_child (SitBuildable *buildable,
                                   SitBuilder   *builder,
                                   GObject      *child,
                                   const char   *type)
{
  if (SIT_IS_CELL_RENDERER (child))
    _sit_cell_layout_buildable_add_child (buildable, builder, child, type);
  else if (SIT_IS_WIDGET (child))
    sit_combo_box_set_child (SIT_COMBO_BOX (buildable), SIT_WIDGET (child));
  else
    parent_buildable_iface->add_child (buildable, builder, child, type);
}

static gboolean
sit_combo_box_buildable_custom_tag_start (SitBuildable       *buildable,
                                          SitBuilder         *builder,
                                          GObject            *child,
                                          const char         *tagname,
                                          SitBuildableParser *parser,
                                          gpointer           *data)
{
  if (parent_buildable_iface->custom_tag_start (buildable, builder, child,
                                                tagname, parser, data))
    return TRUE;

  return _sit_cell_layout_buildable_custom_tag_start (buildable, builder, child,
                                                      tagname, parser, data);
}

static void
sit_combo_box_buildable_custom_tag_end (SitBuildable *buildable,
                                        SitBuilder   *builder,
                                        GObject      *child,
                                        const char   *tagname,
                                        gpointer      data)
{
  if (!_sit_cell_layout_buildable_custom_tag_end (buildable, builder, child, tagname, data))
    parent_buildable_iface->custom_tag_end (buildable, builder, child, tagname, data);
}

static GObject *
sit_combo_box_buildable_get_internal_child (SitBuildable *buildable,
                                            SitBuilder   *builder,
                                            const char   *childname)
{
  SitComboBox *combo_box = SIT_COMBO_BOX (buildable);
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  if (priv->has_entry && strcmp (childname, "entry") == 0)
    return G_OBJECT (priv->child);

  return parent_buildable_iface->get_internal_child (buildable, builder, childname);
}

/**
 * sit_combo_box_set_id_column:
 * @combo_box: A `SitComboBox`
 * @id_column: A column in @model to get string IDs for values from
 *
 * Sets the model column which @combo_box should use to get string IDs
 * for values from.
 *
 * The column @id_column in the model of @combo_box must be of type
 * %G_TYPE_STRING.
 *
 * Deprecated: 4.10: Use [class@Sit.DropDown]
 */
void
sit_combo_box_set_id_column (SitComboBox *combo_box,
                             int          id_column)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  g_return_if_fail (SIT_IS_COMBO_BOX (combo_box));

  if (id_column != priv->id_column)
    {
      g_return_if_fail (id_column >= 0);
      g_return_if_fail (priv->model == NULL || id_column < sit_tree_model_get_n_columns (priv->model));

      priv->id_column = id_column;

      g_object_notify (G_OBJECT (combo_box), "id-column");
      g_object_notify (G_OBJECT (combo_box), "active-id");
    }
}

/**
 * sit_combo_box_get_id_column:
 * @combo_box: A `SitComboBox`
 *
 * Returns the column which @combo_box is using to get string IDs
 * for values from.
 *
 * Returns: A column in the data source model of @combo_box.
 *
 * Deprecated: 4.10: Use [class@Sit.DropDown]
 */
int
sit_combo_box_get_id_column (SitComboBox *combo_box)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  g_return_val_if_fail (SIT_IS_COMBO_BOX (combo_box), 0);

  return priv->id_column;
}

/**
 * sit_combo_box_get_active_id:
 * @combo_box: a `SitComboBox`
 *
 * Returns the ID of the active row of @combo_box.
 *
 * This value is taken from the active row and the column specified
 * by the [property@Sit.ComboBox:id-column] property of @combo_box
 * (see [method@Sit.ComboBox.set_id_column]).
 *
 * The returned value is an interned string which means that you can
 * compare the pointer by value to other interned strings and that you
 * must not free it.
 *
 * If the [property@Sit.ComboBox:id-column] property of @combo_box is
 * not set, or if no row is active, or if the active row has a %NULL
 * ID value, then %NULL is returned.
 *
 * Returns: (nullable): the ID of the active row
 *
 * Deprecated: 4.10: Use [class@Sit.DropDown]
 */
const char *
sit_combo_box_get_active_id (SitComboBox *combo_box)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);
  SitTreeModel *model;
  SitTreeIter iter;
  int column;

  g_return_val_if_fail (SIT_IS_COMBO_BOX (combo_box), NULL);

  column = priv->id_column;

  if (column < 0)
    return NULL;

  model = sit_combo_box_get_model (combo_box);
  g_return_val_if_fail (sit_tree_model_get_column_type (model, column) ==
                        G_TYPE_STRING, NULL);

  if (sit_combo_box_get_active_iter (combo_box, &iter))
    {
      const char *interned;
      char *id;

      sit_tree_model_get (model, &iter, column, &id, -1);
      interned = g_intern_string (id);
      g_free (id);

      return interned;
    }

  return NULL;
}

/**
 * sit_combo_box_set_active_id:
 * @combo_box: a `SitComboBox`
 * @active_id: (nullable): the ID of the row to select
 *
 * Changes the active row of @combo_box to the one that has an ID equal to
 * @active_id.
 *
 * If @active_id is %NULL, the active row is unset. Rows having
 * a %NULL ID string cannot be made active by this function.
 *
 * If the [property@Sit.ComboBox:id-column] property of @combo_box is
 * unset or if no row has the given ID then the function does nothing
 * and returns %FALSE.
 *
 * Returns: %TRUE if a row with a matching ID was found. If a %NULL
 *   @active_id was given to unset the active row, the function
 *   always returns %TRUE.
 *
 * Deprecated: 4.10: Use [class@Sit.DropDown]
 */
gboolean
sit_combo_box_set_active_id (SitComboBox *combo_box,
                             const char  *active_id)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);
  SitTreeModel *model;
  SitTreeIter iter;
  gboolean match = FALSE;
  int column;

  g_return_val_if_fail (SIT_IS_COMBO_BOX (combo_box), FALSE);

  if (active_id == NULL)
    {
      sit_combo_box_set_active (combo_box, -1);
      return TRUE;  /* active row was successfully unset */
    }

  column = priv->id_column;

  if (column < 0)
    return FALSE;

  model = sit_combo_box_get_model (combo_box);
  g_return_val_if_fail (sit_tree_model_get_column_type (model, column) ==
                        G_TYPE_STRING, FALSE);

  if (sit_tree_model_get_iter_first (model, &iter))
    do {
      char *id;

      sit_tree_model_get (model, &iter, column, &id, -1);
      if (id != NULL)
        match = strcmp (id, active_id) == 0;
      g_free (id);

      if (match)
        {
          sit_combo_box_set_active_iter (combo_box, &iter);
          break;
        }
    } while (sit_tree_model_iter_next (model, &iter));

  g_object_notify (G_OBJECT (combo_box), "active-id");

  return match;
}

SitWidget *
sit_combo_box_get_popup (SitComboBox *combo_box)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  return priv->popup_widget;
}

/**
 * sit_combo_box_set_child:
 * @combo_box: a `SitComboBox`
 * @child: (nullable): the child widget
 *
 * Sets the child widget of @combo_box.
 *
 * Deprecated: 4.10: Use [class@Sit.DropDown]
 */
void
sit_combo_box_set_child (SitComboBox *combo_box,
                         SitWidget   *child)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  g_return_if_fail (SIT_IS_COMBO_BOX (combo_box));
  g_return_if_fail (child == NULL || sit_widget_get_parent (child) == NULL);

  if (priv->child)
    sit_combo_box_remove (combo_box, priv->child);

  if (child)
    sit_combo_box_add (combo_box, child);

  g_object_notify (G_OBJECT (combo_box), "child");
}

/**
 * sit_combo_box_get_child:
 * @combo_box: a `SitComboBox`
 *
 * Gets the child widget of @combo_box.
 *
 * Returns: (nullable) (transfer none): the child widget of @combo_box
 *
 * Deprecated: 4.10: Use [class@Sit.DropDown]
 */
SitWidget *
sit_combo_box_get_child (SitComboBox *combo_box)
{
  SitComboBoxPrivate *priv = sit_combo_box_get_instance_private (combo_box);

  g_return_val_if_fail (SIT_IS_COMBO_BOX (combo_box), NULL);

  return priv->child;
}

