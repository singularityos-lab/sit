/* GTK - The GIMP Toolkit
 *
 * Copyright (C) 2003 Sun Microsystems, Inc.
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
 *
 * Authors:
 *      Mark McLoughlin <mark@skynet.ie>
 */

/**
 * SitExpander:
 *
 * Allows the user to reveal or conceal a child widget.
 *
 * <picture>
 *   <source srcset="expander-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitExpander" src="expander.png">
 * </picture>
 *
 * This is similar to the triangles used in a `SitTreeView`.
 *
 * Normally you use an expander as you would use a frame; you create
 * the child widget and use [method@Sit.Expander.set_child] to add it
 * to the expander. When the expander is toggled, it will take care of
 * showing and hiding the child automatically.
 *
 * # Special Usage
 *
 * There are situations in which you may prefer to show and hide the
 * expanded widget yourself, such as when you want to actually create
 * the widget at expansion time. In this case, create a `SitExpander`
 * but do not add a child to it. The expander widget has an
 * [property@Sit.Expander:expanded] property which can be used to
 * monitor its expansion state. You should watch this property with
 * a signal connection as follows:
 *
 * ```c
 * static void
 * expander_callback (GObject    *object,
 *                    GParamSpec *param_spec,
 *                    gpointer    user_data)
 * {
 *   SitExpander *expander;
 *
 *   expander = SIT_EXPANDER (object);
 *
 *   if (sit_expander_get_expanded (expander))
 *     {
 *       // Show or create widgets
 *     }
 *   else
 *     {
 *       // Hide or destroy widgets
 *     }
 * }
 *
 * static void
 * create_expander (void)
 * {
 *   SitWidget *expander = sit_expander_new_with_mnemonic ("_More Options");
 *   g_signal_connect (expander, "notify::expanded",
 *                     G_CALLBACK (expander_callback), NULL);
 *
 *   // ...
 * }
 * ```
 *
 * # SitExpander as SitBuildable
 *
 * An example of a UI definition fragment with SitExpander:
 *
 * ```xml
 * <object class="SitExpander">
 *   <property name="label-widget">
 *     <object class="SitLabel" id="expander-label"/>
 *   </property>
 *   <property name="child">
 *     <object class="SitEntry" id="expander-content"/>
 *   </property>
 * </object>
 * ```
 *
 * # CSS nodes
 *
 * ```
 * expander-widget
 * ╰── box
 *     ├── title
 *     │   ├── expander
 *     │   ╰── <label widget>
 *     ╰── <child>
 * ```
 *
 * `SitExpander` has a main node `expander-widget`, and subnode `box` containing
 * the title and child widget. The box subnode `title` contains node `expander`,
 * i.e. the expand/collapse arrow; then the label widget if any. The arrow of an
 * expander that is showing its child gets the `:checked` pseudoclass set on it.
 *
 * # Accessibility
 *
 * `SitExpander` uses the [enum@Sit.AccessibleRole.button] role.
 */

#include "config.h"

#include "sitexpander.h"

#include "sitbox.h"
#include "sitbuildable.h"
#include "sitdropcontrollermotion.h"
#include "sitbuiltiniconprivate.h"
#include "sitgestureclick.h"
#include "sitgesturesingle.h"
#include "sitlabel.h"
#include "sitmarshalers.h"
#include "sitmain.h"
#include "sitprivate.h"
#include "sitwidgetprivate.h"
#include "sitbuilderprivate.h"

#include <string.h>

#define TIMEOUT_EXPAND 500

enum
{
  PROP_0,
  PROP_EXPANDED,
  PROP_LABEL,
  PROP_USE_UNDERLINE,
  PROP_USE_MARKUP,
  PROP_LABEL_WIDGET,
  PROP_RESIZE_TOPLEVEL,
  PROP_CHILD
};

typedef struct _SitExpanderClass   SitExpanderClass;

struct _SitExpander
{
  SitWidget parent_instance;

  SitWidget        *label_widget;

  SitWidget        *box;
  SitWidget        *title_widget;
  SitWidget        *arrow_widget;
  SitWidget        *child;

  guint             expand_timer;

  guint             expanded        : 1;
  guint             use_underline   : 1;
  guint             use_markup      : 1;
  guint             resize_toplevel : 1;
};

struct _SitExpanderClass
{
  SitWidgetClass parent_class;

  void (* activate) (SitExpander *expander);
};

static void sit_expander_dispose      (GObject          *object);
static void sit_expander_set_property (GObject          *object,
                                       guint             prop_id,
                                       const GValue     *value,
                                       GParamSpec       *pspec);
static void sit_expander_get_property (GObject          *object,
                                       guint             prop_id,
                                       GValue           *value,
                                       GParamSpec       *pspec);

static void     sit_expander_size_allocate  (SitWidget        *widget,
                                             int               width,
                                             int               height,
                                             int               baseline);
static gboolean sit_expander_focus          (SitWidget        *widget,
                                             SitDirectionType  direction);

static void sit_expander_activate (SitExpander *expander);


/* SitBuildable */
static void sit_expander_buildable_init           (SitBuildableIface *iface);
static void sit_expander_buildable_add_child      (SitBuildable *buildable,
                                                   SitBuilder   *builder,
                                                   GObject      *child,
                                                   const char   *type);


/* SitWidget      */
static void sit_expander_measure (SitWidget      *widget,
                                  SitOrientation  orientation,
                                  int             for_size,
                                  int            *minimum,
                                  int            *natural,
                                  int            *minimum_baseline,
                                  int            *natural_baseline);

/* Gestures */
static void     gesture_click_released_cb (SitGestureClick *gesture,
                                           int              n_press,
                                           double           x,
                                           double           y,
                                           SitExpander     *expander);

G_DEFINE_TYPE_WITH_CODE (SitExpander, sit_expander, SIT_TYPE_WIDGET,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
                                                sit_expander_buildable_init))

static gboolean
expand_timeout (gpointer data)
{
  SitExpander *expander = SIT_EXPANDER (data);

  expander->expand_timer = 0;
  sit_expander_set_expanded (expander, TRUE);

  return FALSE;
}

static void
sit_expander_drag_enter (SitDropControllerMotion *motion,
                         double                   x,
                         double                   y,
                         SitExpander             *expander)
{
  if (!expander->expanded && !expander->expand_timer)
    {
      expander->expand_timer = g_timeout_add (TIMEOUT_EXPAND, (GSourceFunc) expand_timeout, expander);
      gdk_source_set_static_name_by_id (expander->expand_timer, "[gtk] expand_timeout");
    }
}

static void
sit_expander_drag_leave (SitDropControllerMotion *motion,
                         SitExpander             *expander)
{
  if (expander->expand_timer)
    {
      g_source_remove (expander->expand_timer);
      expander->expand_timer = 0;
    }
}

static SitSizeRequestMode
sit_expander_get_request_mode (SitWidget *widget)
{
  SitExpander *expander = SIT_EXPANDER (widget);

  if (expander->child)
    return sit_widget_get_request_mode (expander->child);
  else
    return SIT_SIZE_REQUEST_CONSTANT_SIZE;
}

static void
sit_expander_compute_expand (SitWidget *widget,
                             gboolean  *hexpand,
                             gboolean  *vexpand)
{
  SitExpander *expander = SIT_EXPANDER (widget);

  if (expander->child)
    {
      *hexpand = sit_widget_compute_expand (expander->child, SIT_ORIENTATION_HORIZONTAL);
      *vexpand = sit_widget_compute_expand (expander->child, SIT_ORIENTATION_VERTICAL);
    }
  else
    {
      *hexpand = FALSE;
      *vexpand = FALSE;
    }
}

static void
sit_expander_class_init (SitExpanderClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);
  guint activate_signal;

  gobject_class->dispose = sit_expander_dispose;
  gobject_class->set_property = sit_expander_set_property;
  gobject_class->get_property = sit_expander_get_property;

  widget_class->size_allocate = sit_expander_size_allocate;
  widget_class->focus = sit_expander_focus;
  widget_class->grab_focus = sit_widget_grab_focus_self;
  widget_class->measure = sit_expander_measure;
  widget_class->compute_expand = sit_expander_compute_expand;
  widget_class->get_request_mode = sit_expander_get_request_mode;

  klass->activate = sit_expander_activate;

  /**
   * SitExpander:expanded:
   *
   * Whether the expander has been opened to reveal the child.
   */
  g_object_class_install_property (gobject_class,
                                   PROP_EXPANDED,
                                   g_param_spec_boolean ("expanded", NULL, NULL,
                                                         FALSE,
                                                         SIT_PARAM_READWRITE|G_PARAM_CONSTRUCT|G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitExpander:label:
   *
   * The text of the expanders label.
   */
  g_object_class_install_property (gobject_class,
                                   PROP_LABEL,
                                   g_param_spec_string ("label", NULL, NULL,
                                                        NULL,
                                                        SIT_PARAM_READWRITE|G_PARAM_CONSTRUCT));

  /**
   * SitExpander:use-underline:
   *
   * Whether an underline in the text indicates a mnemonic.
   */
  g_object_class_install_property (gobject_class,
                                   PROP_USE_UNDERLINE,
                                   g_param_spec_boolean ("use-underline", NULL, NULL,
                                                         FALSE,
                                                         SIT_PARAM_READWRITE|G_PARAM_CONSTRUCT|G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitExpander:use-markup:
   *
   * Whether the text in the label is Pango markup.
   */
  g_object_class_install_property (gobject_class,
                                   PROP_USE_MARKUP,
                                   g_param_spec_boolean ("use-markup", NULL, NULL,
                                                         FALSE,
                                                         SIT_PARAM_READWRITE|G_PARAM_CONSTRUCT|G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitExpander:label-widget:
   *
   * A widget to display instead of the usual expander label.
   */
  g_object_class_install_property (gobject_class,
                                   PROP_LABEL_WIDGET,
                                   g_param_spec_object ("label-widget", NULL, NULL,
                                                        SIT_TYPE_WIDGET,
                                                        SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitExpander:resize-toplevel:
   *
   * When this property is %TRUE, the expander will resize the toplevel
   * widget containing the expander upon expanding and collapsing.
   */
  g_object_class_install_property (gobject_class,
                                   PROP_RESIZE_TOPLEVEL,
                                   g_param_spec_boolean ("resize-toplevel", NULL, NULL,
                                                         FALSE,
                                                         SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitExpander:child:
   *
   * The child widget.
   */
  g_object_class_install_property (gobject_class,
                                   PROP_CHILD,
                                   g_param_spec_object ("child", NULL, NULL,
                                                        SIT_TYPE_WIDGET,
                                                        SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitExpander::activate:
   * @expander: the `SitExpander` that emitted the signal
   *
   * Activates the `SitExpander`.
   */
  activate_signal =
    g_signal_new (I_("activate"),
                  G_TYPE_FROM_CLASS (gobject_class),
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitExpanderClass, activate),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  sit_widget_class_set_activate_signal (widget_class, activate_signal);
  sit_widget_class_set_css_name (widget_class, I_("expander-widget"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_BUTTON);
}

static void
sit_expander_init (SitExpander *expander)
{
  SitGesture *gesture;
  SitEventController *controller;

  expander->label_widget = NULL;
  expander->child = NULL;

  expander->expanded = FALSE;
  expander->use_underline = FALSE;
  expander->use_markup = FALSE;
  expander->expand_timer = 0;
  expander->resize_toplevel = 0;

  sit_widget_set_focusable (SIT_WIDGET (expander), TRUE);

  expander->box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_widget_set_parent (expander->box, SIT_WIDGET (expander));

  expander->title_widget = g_object_new (SIT_TYPE_BOX,
                                         "css-name", "title",
                                         NULL);
  sit_box_append (SIT_BOX (expander->box), expander->title_widget);

  expander->arrow_widget = sit_builtin_icon_new ("expander");
  sit_widget_add_css_class (expander->arrow_widget, "horizontal");
  sit_box_append (SIT_BOX (expander->title_widget), expander->arrow_widget);

  controller = sit_drop_controller_motion_new ();
  g_signal_connect (controller, "enter", G_CALLBACK (sit_expander_drag_enter), expander);
  g_signal_connect (controller, "leave", G_CALLBACK (sit_expander_drag_leave), expander);
  sit_widget_add_controller (SIT_WIDGET (expander), controller);

  gesture = sit_gesture_click_new ();
  sit_gesture_single_set_button (SIT_GESTURE_SINGLE (gesture),
                                 GDK_BUTTON_PRIMARY);
  sit_gesture_single_set_touch_only (SIT_GESTURE_SINGLE (gesture),
                                     FALSE);
  g_signal_connect (gesture, "released",
                    G_CALLBACK (gesture_click_released_cb), expander);
  sit_event_controller_set_propagation_phase (SIT_EVENT_CONTROLLER (gesture),
                                              SIT_PHASE_BUBBLE);
  sit_widget_add_controller (SIT_WIDGET (expander->title_widget), SIT_EVENT_CONTROLLER (gesture));

  sit_accessible_update_state (SIT_ACCESSIBLE (expander),
                               SIT_ACCESSIBLE_STATE_EXPANDED, FALSE,
                               -1);
}

static SitBuildableIface *parent_buildable_iface;

static void
sit_expander_buildable_add_child (SitBuildable  *buildable,
                                  SitBuilder    *builder,
                                  GObject       *child,
                                  const char    *type)
{
  if (g_strcmp0 (type, "label") == 0)
    {
      sit_buildable_child_deprecation_warning (buildable, builder, "label", "label-widget");
      sit_expander_set_label_widget (SIT_EXPANDER (buildable), SIT_WIDGET (child));
    }
  else if (SIT_IS_WIDGET (child))
    {
      sit_buildable_child_deprecation_warning (buildable, builder, NULL, "child");
      sit_expander_set_child (SIT_EXPANDER (buildable), SIT_WIDGET (child));
    }
  else
    {
      parent_buildable_iface->add_child (buildable, builder, child, type);
    }
}

static void
sit_expander_buildable_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);

  iface->add_child = sit_expander_buildable_add_child;
}

static void
sit_expander_set_property (GObject      *object,
                           guint         prop_id,
                           const GValue *value,
                           GParamSpec   *pspec)
{
  SitExpander *expander = SIT_EXPANDER (object);

  switch (prop_id)
    {
    case PROP_EXPANDED:
      sit_expander_set_expanded (expander, g_value_get_boolean (value));
      break;
    case PROP_LABEL:
      sit_expander_set_label (expander, g_value_get_string (value));
      break;
    case PROP_USE_UNDERLINE:
      sit_expander_set_use_underline (expander, g_value_get_boolean (value));
      break;
    case PROP_USE_MARKUP:
      sit_expander_set_use_markup (expander, g_value_get_boolean (value));
      break;
    case PROP_LABEL_WIDGET:
      sit_expander_set_label_widget (expander, g_value_get_object (value));
      break;
    case PROP_RESIZE_TOPLEVEL:
      sit_expander_set_resize_toplevel (expander, g_value_get_boolean (value));
      break;
    case PROP_CHILD:
      sit_expander_set_child (expander, g_value_get_object (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_expander_get_property (GObject    *object,
                           guint       prop_id,
                           GValue     *value,
                           GParamSpec *pspec)
{
  SitExpander *expander = SIT_EXPANDER (object);

  switch (prop_id)
    {
    case PROP_EXPANDED:
      g_value_set_boolean (value, expander->expanded);
      break;
    case PROP_LABEL:
      g_value_set_string (value, sit_expander_get_label (expander));
      break;
    case PROP_USE_UNDERLINE:
      g_value_set_boolean (value, expander->use_underline);
      break;
    case PROP_USE_MARKUP:
      g_value_set_boolean (value, expander->use_markup);
      break;
    case PROP_LABEL_WIDGET:
      g_value_set_object (value,
                          expander->label_widget ?
                          G_OBJECT (expander->label_widget) : NULL);
      break;
    case PROP_RESIZE_TOPLEVEL:
      g_value_set_boolean (value, sit_expander_get_resize_toplevel (expander));
      break;
    case PROP_CHILD:
      g_value_set_object (value, sit_expander_get_child (expander));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_expander_dispose (GObject *object)
{
  SitExpander *expander = SIT_EXPANDER (object);

  if (expander->expand_timer)
    {
      g_source_remove (expander->expand_timer);
      expander->expand_timer = 0;
    }

  /* If the expander is not expanded, we own the child */
  if (!expander->expanded)
    g_clear_object (&expander->child);

  if (expander->box)
    {
      sit_widget_unparent (expander->box);
      expander->box = NULL;
      expander->child = NULL;
      expander->label_widget = NULL;
      expander->arrow_widget = NULL;
    }

  G_OBJECT_CLASS (sit_expander_parent_class)->dispose (object);
}

static void
sit_expander_size_allocate (SitWidget *widget,
                            int        width,
                            int        height,
                            int        baseline)
{
  SitExpander *expander = SIT_EXPANDER (widget);

  sit_widget_size_allocate (expander->box,
                            &(SitAllocation) {
                              0, 0,
                              width, height
                            }, baseline);
}

static void
gesture_click_released_cb (SitGestureClick *gesture,
                           int              n_press,
                           double           x,
                           double           y,
                           SitExpander     *expander)
{
  sit_widget_activate (SIT_WIDGET (expander));
}

typedef enum
{
  FOCUS_NONE,
  FOCUS_WIDGET,
  FOCUS_LABEL,
  FOCUS_CHILD
} FocusSite;

static gboolean
focus_current_site (SitExpander      *expander,
                    SitDirectionType  direction)
{
  SitWidget *current_focus;

  current_focus = sit_widget_get_focus_child (SIT_WIDGET (expander));

  if (!current_focus)
    return FALSE;

  return sit_widget_child_focus (current_focus, direction);
}

static gboolean
focus_in_site (SitExpander      *expander,
               FocusSite         site,
               SitDirectionType  direction)
{
  switch (site)
    {
    case FOCUS_WIDGET:
      sit_widget_grab_focus (SIT_WIDGET (expander));
      return TRUE;
    case FOCUS_LABEL:
      if (expander->label_widget)
        return sit_widget_child_focus (expander->label_widget, direction);
      else
        return FALSE;
    case FOCUS_CHILD:
      {
        SitWidget *child = expander->child;

        if (child && sit_widget_get_child_visible (child))
          return sit_widget_child_focus (child, direction);
        else
          return FALSE;
      }
    case FOCUS_NONE:
    default:
      break;
    }

  g_assert_not_reached ();
  return FALSE;
}

static FocusSite
get_next_site (SitExpander      *expander,
               FocusSite         site,
               SitDirectionType  direction)
{
  gboolean ltr;

  ltr = sit_widget_get_direction (SIT_WIDGET (expander)) != SIT_TEXT_DIR_RTL;

  switch (site)
    {
    case FOCUS_NONE:
      switch (direction)
        {
        case SIT_DIR_TAB_BACKWARD:
        case SIT_DIR_LEFT:
        case SIT_DIR_UP:
          return FOCUS_CHILD;
        case SIT_DIR_TAB_FORWARD:
        case SIT_DIR_DOWN:
        case SIT_DIR_RIGHT:
        default:
          return FOCUS_WIDGET;
        }
      break;
    case FOCUS_WIDGET:
      switch (direction)
        {
        case SIT_DIR_TAB_BACKWARD:
        case SIT_DIR_UP:
          return FOCUS_NONE;
        case SIT_DIR_LEFT:
          return ltr ? FOCUS_NONE : FOCUS_LABEL;
        case SIT_DIR_TAB_FORWARD:
        case SIT_DIR_DOWN:
        default:
          return FOCUS_LABEL;
        case SIT_DIR_RIGHT:
          return ltr ? FOCUS_LABEL : FOCUS_NONE;
        }
      break;
    case FOCUS_LABEL:
      switch (direction)
        {
        case SIT_DIR_TAB_BACKWARD:
        case SIT_DIR_UP:
          return FOCUS_WIDGET;
        case SIT_DIR_LEFT:
          return ltr ? FOCUS_WIDGET : FOCUS_CHILD;
        case SIT_DIR_TAB_FORWARD:
        case SIT_DIR_DOWN:
        default:
          return FOCUS_CHILD;
        case SIT_DIR_RIGHT:
          return ltr ? FOCUS_CHILD : FOCUS_WIDGET;
        }
      break;
    case FOCUS_CHILD:
      switch (direction)
        {
        case SIT_DIR_TAB_BACKWARD:
        case SIT_DIR_LEFT:
        case SIT_DIR_UP:
          return FOCUS_LABEL;
        case SIT_DIR_TAB_FORWARD:
        case SIT_DIR_DOWN:
        case SIT_DIR_RIGHT:
        default:
          return FOCUS_NONE;
        }
      break;
    default:
      g_assert_not_reached ();
      break;
    }
  
  return FOCUS_NONE;
}

static void
sit_expander_resize_toplevel (SitExpander *expander)
{
  SitWidget *child = expander->child;

  if (child && expander->resize_toplevel &&
      sit_widget_get_realized (SIT_WIDGET (expander)))
    {
      SitWidget *toplevel = SIT_WIDGET (sit_widget_get_root (SIT_WIDGET (expander)));

      if (SIT_IS_WINDOW (toplevel) &&
          sit_widget_get_realized (toplevel))
        sit_widget_queue_resize (SIT_WIDGET (expander));
    }
}

static gboolean
sit_expander_focus (SitWidget        *widget,
                    SitDirectionType  direction)
{
  SitExpander *expander = SIT_EXPANDER (widget);

  if (!focus_current_site (expander, direction))
    {
      SitWidget *old_focus_child;
      gboolean widget_is_focus;
      FocusSite site = FOCUS_NONE;

      widget_is_focus = sit_widget_is_focus (widget);
      old_focus_child = sit_widget_get_focus_child (SIT_WIDGET (widget));

      if (old_focus_child && old_focus_child == expander->label_widget)
        site = FOCUS_LABEL;
      else if (old_focus_child)
        site = FOCUS_CHILD;
      else if (widget_is_focus)
        site = FOCUS_WIDGET;

      while ((site = get_next_site (expander, site, direction)) != FOCUS_NONE)
        {
          if (focus_in_site (expander, site, direction))
            return TRUE;
        }

      return FALSE;
    }

  return TRUE;
}

static void
sit_expander_activate (SitExpander *expander)
{
  sit_expander_set_expanded (expander, !expander->expanded);
}

static void
sit_expander_measure (SitWidget      *widget,
                      SitOrientation  orientation,
                      int             for_size,
                      int            *minimum,
                      int            *natural,
                      int            *minimum_baseline,
                      int            *natural_baseline)
{
  SitExpander *expander = SIT_EXPANDER (widget);

  sit_widget_measure (expander->box,
                       orientation,
                       for_size,
                       minimum, natural,
                       minimum_baseline, natural_baseline);
}

/**
 * sit_expander_new:
 * @label: (nullable): the text of the label
 *
 * Creates a new expander using @label as the text of the label.
 *
 * Returns: a new `SitExpander` widget.
 */
SitWidget *
sit_expander_new (const char *label)
{
  return g_object_new (SIT_TYPE_EXPANDER, "label", label, NULL);
}

/**
 * sit_expander_new_with_mnemonic:
 * @label: (nullable): the text of the label with an underscore
 *   in front of the mnemonic character
 *
 * Creates a new expander using @label as the text of the label.
 *
 * If characters in @label are preceded by an underscore, they are
 * underlined. If you need a literal underscore character in a label,
 * use “__” (two underscores). The first underlined character represents
 * a keyboard accelerator called a mnemonic.
 *
 * Pressing Alt and that key activates the button.
 *
 * Returns: a new `SitExpander` widget.
 */
SitWidget *
sit_expander_new_with_mnemonic (const char *label)
{
  return g_object_new (SIT_TYPE_EXPANDER,
                       "label", label,
                       "use-underline", TRUE,
                       NULL);
}

/**
 * sit_expander_set_expanded:
 * @expander: a `SitExpander`
 * @expanded: whether the child widget is revealed
 *
 * Sets the state of the expander.
 *
 * Set to %TRUE, if you want the child widget to be revealed,
 * and %FALSE if you want the child widget to be hidden.
 */
void
sit_expander_set_expanded (SitExpander *expander,
                           gboolean     expanded)
{
  SitWidget *child;

  g_return_if_fail (SIT_IS_EXPANDER (expander));

  expanded = expanded != FALSE;

  if (expander->expanded == expanded)
    return;

  expander->expanded = expanded;

  if (expander->expanded)
    sit_widget_set_state_flags (expander->arrow_widget, SIT_STATE_FLAG_CHECKED, FALSE);
  else
    sit_widget_unset_state_flags (expander->arrow_widget, SIT_STATE_FLAG_CHECKED);

  child = expander->child;

  if (child)
    {
      /* Transfer the ownership of the child to the box when
       * expanded is set, and then back to us when it is unset
       */
      if (expander->expanded)
        {
          sit_box_append (SIT_BOX (expander->box), child);
          g_object_unref (expander->child);
          sit_accessible_update_relation (SIT_ACCESSIBLE (expander),
                                          SIT_ACCESSIBLE_RELATION_CONTROLS, expander->child, NULL,
                                          -1);
        }
      else
        {
          sit_accessible_reset_relation (SIT_ACCESSIBLE (expander),
                                         SIT_ACCESSIBLE_RELATION_CONTROLS);
          g_object_ref (expander->child);
          sit_box_remove (SIT_BOX (expander->box), child);
        }
      sit_expander_resize_toplevel (expander);
    }

  sit_accessible_update_state (SIT_ACCESSIBLE (expander),
                               SIT_ACCESSIBLE_STATE_EXPANDED, expanded,
                               -1);

  g_object_notify (G_OBJECT (expander), "expanded");
}

/**
 * sit_expander_get_expanded:
 * @expander:a `SitExpander`
 *
 * Queries a `SitExpander` and returns its current state.
 *
 * Returns %TRUE if the child widget is revealed.
 *
 * Returns: the current state of the expander
 */
gboolean
sit_expander_get_expanded (SitExpander *expander)
{
  g_return_val_if_fail (SIT_IS_EXPANDER (expander), FALSE);

  return expander->expanded;
}

/**
 * sit_expander_set_label:
 * @expander: a `SitExpander`
 * @label: (nullable): a string
 *
 * Sets the text of the label of the expander to @label.
 *
 * This will also clear any previously set labels.
 */
void
sit_expander_set_label (SitExpander *expander,
                        const char *label)
{
  g_return_if_fail (SIT_IS_EXPANDER (expander));

  if (!label)
    {
      sit_expander_set_label_widget (expander, NULL);
    }
  else
    {
      SitWidget *child;

      child = sit_label_new (label);
      sit_label_set_use_underline (SIT_LABEL (child), expander->use_underline);
      sit_label_set_use_markup (SIT_LABEL (child), expander->use_markup);

      sit_expander_set_label_widget (expander, child);
    }

  g_object_notify (G_OBJECT (expander), "label");
}

/**
 * sit_expander_get_label:
 * @expander: a `SitExpander`
 *
 * Fetches the text from a label widget.
 *
 * This is including any embedded underlines indicating mnemonics and
 * Pango markup, as set by [method@Sit.Expander.set_label]. If the label
 * text has not been set the return value will be %NULL. This will be the
 * case if you create an empty button with sit_button_new() to use as a
 * container.
 *
 * Returns: (nullable): The text of the label widget. This string is owned
 *   by the widget and must not be modified or freed.
 */
const char *
sit_expander_get_label (SitExpander *expander)
{
  g_return_val_if_fail (SIT_IS_EXPANDER (expander), NULL);

  if (SIT_IS_LABEL (expander->label_widget))
    return sit_label_get_label (SIT_LABEL (expander->label_widget));
  else
    return NULL;
}

/**
 * sit_expander_set_use_underline:
 * @expander: a `SitExpander`
 * @use_underline: %TRUE if underlines in the text indicate mnemonics
 *
 * If true, an underline in the text indicates a mnemonic.
 */
void
sit_expander_set_use_underline (SitExpander *expander,
                                gboolean     use_underline)
{
  g_return_if_fail (SIT_IS_EXPANDER (expander));

  use_underline = use_underline != FALSE;

  if (expander->use_underline != use_underline)
    {
      expander->use_underline = use_underline;

      if (SIT_IS_LABEL (expander->label_widget))
        sit_label_set_use_underline (SIT_LABEL (expander->label_widget), use_underline);

      g_object_notify (G_OBJECT (expander), "use-underline");
    }
}

/**
 * sit_expander_get_use_underline:
 * @expander: a `SitExpander`
 *
 * Returns whether an underline in the text indicates a mnemonic.
 *
 * Returns: %TRUE if an embedded underline in the expander
 *   label indicates the mnemonic accelerator keys
 */
gboolean
sit_expander_get_use_underline (SitExpander *expander)
{
  g_return_val_if_fail (SIT_IS_EXPANDER (expander), FALSE);

  return expander->use_underline;
}

/**
 * sit_expander_set_use_markup:
 * @expander: a `SitExpander`
 * @use_markup: %TRUE if the label’s text should be parsed for markup
 *
 * Sets whether the text of the label contains Pango markup.
 */
void
sit_expander_set_use_markup (SitExpander *expander,
                             gboolean     use_markup)
{
  g_return_if_fail (SIT_IS_EXPANDER (expander));

  use_markup = use_markup != FALSE;

  if (expander->use_markup != use_markup)
    {
      expander->use_markup = use_markup;

      if (SIT_IS_LABEL (expander->label_widget))
        sit_label_set_use_markup (SIT_LABEL (expander->label_widget), use_markup);

      g_object_notify (G_OBJECT (expander), "use-markup");
    }
}

/**
 * sit_expander_get_use_markup:
 * @expander: a `SitExpander`
 *
 * Returns whether the label’s text is interpreted as Pango markup.
 *
 * Returns: %TRUE if the label’s text will be parsed for markup
 */
gboolean
sit_expander_get_use_markup (SitExpander *expander)
{
  g_return_val_if_fail (SIT_IS_EXPANDER (expander), FALSE);

  return expander->use_markup;
}

/**
 * sit_expander_set_label_widget:
 * @expander: a `SitExpander`
 * @label_widget: (nullable): the new label widget
 *
 * Set the label widget for the expander.
 *
 * This is the widget that will appear embedded alongside
 * the expander arrow.
 */
void
sit_expander_set_label_widget (SitExpander *expander,
                               SitWidget   *label_widget)
{
  SitWidget *widget;

  g_return_if_fail (SIT_IS_EXPANDER (expander));
  g_return_if_fail (label_widget == NULL || expander->label_widget == label_widget || sit_widget_get_parent (label_widget) == NULL);

  if (expander->label_widget == label_widget)
    return;

  if (expander->label_widget)
    sit_box_remove (SIT_BOX (expander->title_widget), expander->label_widget);

  expander->label_widget = label_widget;
  widget = SIT_WIDGET (expander);

  if (label_widget)
    {
      expander->label_widget = label_widget;

      sit_box_append (SIT_BOX (expander->title_widget), label_widget);
    }

  if (sit_widget_get_visible (widget))
    sit_widget_queue_resize (widget);

  g_object_freeze_notify (G_OBJECT (expander));
  g_object_notify (G_OBJECT (expander), "label-widget");
  g_object_notify (G_OBJECT (expander), "label");
  g_object_thaw_notify (G_OBJECT (expander));
}

/**
 * sit_expander_get_label_widget:
 * @expander: a `SitExpander`
 *
 * Retrieves the label widget for the frame.
 *
 * Returns: (nullable) (transfer none): the label widget
 */
SitWidget *
sit_expander_get_label_widget (SitExpander *expander)
{
  g_return_val_if_fail (SIT_IS_EXPANDER (expander), NULL);

  return expander->label_widget;
}

/**
 * sit_expander_set_resize_toplevel:
 * @expander: a `SitExpander`
 * @resize_toplevel: whether to resize the toplevel
 *
 * Sets whether the expander will resize the toplevel widget
 * containing the expander upon resizing and collapsing.
 */
void
sit_expander_set_resize_toplevel (SitExpander *expander,
                                  gboolean     resize_toplevel)
{
  g_return_if_fail (SIT_IS_EXPANDER (expander));

  if (expander->resize_toplevel != resize_toplevel)
    {
      expander->resize_toplevel = resize_toplevel ? TRUE : FALSE;
      g_object_notify (G_OBJECT (expander), "resize-toplevel");
    }
}

/**
 * sit_expander_get_resize_toplevel:
 * @expander: a `SitExpander`
 *
 * Returns whether the expander will resize the toplevel widget
 * containing the expander upon resizing and collapsing.
 *
 * Returns: the “resize toplevel” setting.
 */
gboolean
sit_expander_get_resize_toplevel (SitExpander *expander)
{
  g_return_val_if_fail (SIT_IS_EXPANDER (expander), FALSE);

  return expander->resize_toplevel;
}

/**
 * sit_expander_set_child:
 * @expander: a `SitExpander`
 * @child: (nullable): the child widget
 *
 * Sets the child widget of @expander.
 */
void
sit_expander_set_child (SitExpander *expander,
                        SitWidget   *child)
{
  g_return_if_fail (SIT_IS_EXPANDER (expander));
  g_return_if_fail (child == NULL || expander->child == child || sit_widget_get_parent (child) == NULL);

  if (expander->child == child)
    return;

  if (expander->child)
    {
      if (!expander->expanded)
        g_object_unref (expander->child);
      else
        sit_box_remove (SIT_BOX (expander->box), expander->child);
    }

  expander->child = child;

  if (expander->child)
    {
      /* We only add the child to the box if the expander is
       * expanded; otherwise we just claim ownership of the
       * child by sinking its floating reference, or acquiring
       * an additional reference to it. The reference will be
       * dropped once the expander is expanded
       */
      if (expander->expanded)
        {
          sit_box_append (SIT_BOX (expander->box), expander->child);
          sit_accessible_update_relation (SIT_ACCESSIBLE (expander),
                                          SIT_ACCESSIBLE_RELATION_CONTROLS, expander->child, NULL,
                                          -1);
        }
      else
        {
          sit_accessible_reset_relation (SIT_ACCESSIBLE (expander),
                                         SIT_ACCESSIBLE_RELATION_CONTROLS);
          g_object_ref_sink (expander->child);
        }
    }
  else
    {
      sit_accessible_reset_relation (SIT_ACCESSIBLE (expander),
                                     SIT_ACCESSIBLE_RELATION_CONTROLS);
    }

  g_object_notify (G_OBJECT (expander), "child");
}

/**
 * sit_expander_get_child:
 * @expander: a `SitExpander`
 *
 * Gets the child widget of @expander.
 *
 * Returns: (nullable) (transfer none): the child widget of @expander
 */
SitWidget *
sit_expander_get_child (SitExpander *expander)
{
  g_return_val_if_fail (SIT_IS_EXPANDER (expander), NULL);

  return expander->child;
}

