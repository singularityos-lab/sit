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

#include "config.h"

#include "sitscrolledwindow.h"

#include "sitadjustment.h"
#include "sitadjustmentprivate.h"
#include "sitbuildable.h"
#include "sitbuilderprivate.h"
#include "sitdragsourceprivate.h"
#include "siteventcontrollermotion.h"
#include "siteventcontrollerscroll.h"
#include "siteventcontrollerprivate.h"
#include "sitgesturedrag.h"
#include "sitgesturelongpress.h"
#include "sitgesturepan.h"
#include "sitgesturesingle.h"
#include "sitgestureswipe.h"
#include "sitgestureprivate.h"
#include "sitkineticscrollingprivate.h"
#include "sitmain.h"
#include "sitmarshalers.h"
#include "sitprivate.h"
#include "sitprogresstrackerprivate.h"
#include "sitscrollable.h"
#include "sitscrollbar.h"
#include "sitsettingsprivate.h"
#include "sit/render/sitrendersnapshot.h"
#include "sitrenderbackgroundprivate.h"
#include "sitrenderborderprivate.h"
#include "sittypebuiltins.h"
#include "sitviewport.h"
#include "sitwidgetprivate.h"

#include <math.h>

/**
 * SitScrolledWindow:
 *
 * Makes its child scrollable.
 *
 * <picture>
 *   <source srcset="scrolledwindow-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitScrolledWindow" src="scrolledwindow.png">
 * </picture>
 *
 * It does so using either internally added scrollbars or externally
 * associated adjustments, and optionally draws a frame around the child.
 *
 * Widgets with native scrolling support, i.e. those whose classes implement
 * the [iface@Sit.Scrollable] interface, are added directly. For other types
 * of widget, the class [class@Sit.Viewport] acts as an adaptor, giving
 * scrollability to other widgets. [method@Sit.ScrolledWindow.set_child]
 * intelligently accounts for whether or not the added child is a `SitScrollable`.
 * If it isn’t, then it wraps the child in a `SitViewport`. Therefore, you can
 * just add any child widget and not worry about the details.
 *
 * If [method@Sit.ScrolledWindow.set_child] has added a `SitViewport` for you,
 * it will be automatically removed when you unset the child.
 * Unless [property@Sit.ScrolledWindow:hscrollbar-policy] and
 * [property@Sit.ScrolledWindow:vscrollbar-policy] are %SIT_POLICY_NEVER or
 * %SIT_POLICY_EXTERNAL, `SitScrolledWindow` adds internal `SitScrollbar` widgets
 * around its child. The scroll position of the child, and if applicable the
 * scrollbars, is controlled by the [property@Sit.ScrolledWindow:hadjustment]
 * and [property@Sit.ScrolledWindow:vadjustment] that are associated with the
 * `SitScrolledWindow`. See the docs on [class@Sit.Scrollbar] for the details,
 * but note that the “step_increment” and “page_increment” fields are only
 * effective if the policy causes scrollbars to be present.
 *
 * If a `SitScrolledWindow` doesn’t behave quite as you would like, or
 * doesn’t have exactly the right layout, it’s very possible to set up
 * your own scrolling with `SitScrollbar` and for example a `SitGrid`.
 *
 * # Touch support
 *
 * `SitScrolledWindow` has built-in support for touch devices. When a
 * touchscreen is used, swiping will move the scrolled window, and will
 * expose 'kinetic' behavior. This can be turned off with the
 * [property@Sit.ScrolledWindow:kinetic-scrolling] property if it is undesired.
 *
 * `SitScrolledWindow` also displays visual 'overshoot' indication when
 * the content is pulled beyond the end, and this situation can be
 * captured with the [signal@Sit.ScrolledWindow::edge-overshot] signal.
 *
 * If no mouse device is present, the scrollbars will overlaid as
 * narrow, auto-hiding indicators over the content. If traditional
 * scrollbars are desired although no mouse is present, this behaviour
 * can be turned off with the [property@Sit.ScrolledWindow:overlay-scrolling]
 * property.
 *
 * # Shortcuts and Gestures
 *
 * The following signals have default keybindings:
 *
 * - [signal@Sit.ScrolledWindow::scroll-child]
 *
 * # CSS nodes
 *
 * `SitScrolledWindow` has a main CSS node with name scrolledwindow.
 * It gets a .frame style class added when [property@Sit.ScrolledWindow:has-frame]
 * is %TRUE.
 *
 * It uses subnodes with names overshoot and undershoot to draw the overflow
 * and underflow indications. These nodes get the .left, .right, .top or .bottom
 * style class added depending on where the indication is drawn.
 *
 * `SitScrolledWindow` also sets the positional style classes (.left, .right,
 * .top, .bottom) and style classes related to overlay scrolling
 * (.overlay-indicator, .dragging, .hovering) on its scrollbars.
 *
 * If both scrollbars are visible, the area where they meet is drawn
 * with a subnode named junction.
 *
 * # Accessibility
 *
 * Until SIT 4.10, `SitScrolledWindow` used the [enum@Sit.AccessibleRole.group] role.
 *
 * Starting from SIT 4.12, `SitScrolledWindow` uses the [enum@Sit.AccessibleRole.generic]
 * role.
 */

/* scrolled window policy and size requisition handling:
 *
 * sit size requisition works as follows:
 *   a widget upon size-request reports the width and height that it finds
 *   to be best suited to display its contents, including children.
 *   the width and/or height reported from a widget upon size requisition
 *   may be overridden by the user by specifying a width and/or height
 *   other than 0 through sit_widget_set_size_request().
 *
 * a scrolled window needs (for implementing all three policy types) to
 * request its width and height based on two different rationales.
 * 1)   the user wants the scrolled window to just fit into the space
 *      that it gets allocated for a specific dimension.
 * 1.1) this does not apply if the user specified a concrete value
 *      value for that specific dimension by either specifying usize for the
 *      scrolled window or for its child.
 * 2)   the user wants the scrolled window to take as much space up as
 *      is desired by the child for a specific dimension (i.e. POLICY_NEVER).
 *
 * also, kinda obvious:
 * 3)   a user would certainly not have chosen a scrolled window as a container
 *      for the child, if the resulting allocation takes up more space than the
 *      child would have allocated without the scrolled window.
 *
 * conclusions:
 * A) from 1) follows: the scrolled window shouldn’t request more space for a
 *    specific dimension than is required at minimum.
 * B) from 1.1) follows: the requisition may be overridden by usize of the scrolled
 *    window (done automatically) or by usize of the child (needs to be checked).
 * C) from 2) follows: for POLICY_NEVER, the scrolled window simply reports the
 *    child’s dimension.
 * D) from 3) follows: the scrolled window child’s minimum width and minimum height
 *    under A) at least correspond to the space taken up by its scrollbars.
 */

/* Kinetic scrolling */
#define MAX_OVERSHOOT_DISTANCE 100
#define DECELERATION_FRICTION 4
#define OVERSHOOT_FRICTION 20
#define VELOCITY_ACCUMULATION_FLOOR 0.33
#define VELOCITY_ACCUMULATION_CEIL 1.0
#define VELOCITY_ACCUMULATION_MAX 6.0

/* Animated scrolling */
#define ANIMATION_DURATION 200

/* Overlay scrollbars */
#define INDICATOR_FADE_OUT_DELAY 2000
#define INDICATOR_FADE_OUT_DURATION 1000
#define INDICATOR_FADE_OUT_TIME 500
#define INDICATOR_CLOSE_DISTANCE 5
#define INDICATOR_FAR_DISTANCE 10

/* Scrolled off indication */
#define UNDERSHOOT_SIZE 40

#define MAGIC_SCROLL_FACTOR 2.5

typedef struct _SitScrolledWindowClass         SitScrolledWindowClass;

struct _SitScrolledWindow
{
  SitWidget parent_instance;
};

struct _SitScrolledWindowClass
{
  SitWidgetClass parent_class;

  /* Unfortunately, SitScrollType is deficient in that there is
   * no horizontal/vertical variants for SIT_SCROLL_START/END,
   * so we have to add an additional boolean flag.
   */
  gboolean (*scroll_child) (SitScrolledWindow *scrolled_window,
                            SitScrollType      scroll,
                            gboolean           horizontal);

  void (* move_focus_out) (SitScrolledWindow *scrolled_window,
                           SitDirectionType   direction);
};

typedef struct
{
  SitWidget *scrollbar;
  gboolean   over; /* either mouse over, or while dragging */
  gint64     last_scroll_time;
  guint      conceil_timer;

  double     current_pos;
  double     source_pos;
  double     target_pos;
  SitProgressTracker tracker;
  guint      tick_id;
  guint      over_timeout_id;
} Indicator;

typedef struct
{
  SitWidget *child;

  SitWidget     *hscrollbar;
  SitWidget     *vscrollbar;

  SitCssNode    *overshoot_node[4];
  SitCssNode    *undershoot_node[4];
  SitCssNode    *junction_node;

  Indicator hindicator;
  Indicator vindicator;

  SitCornerType  window_placement;
  guint    has_frame                : 1;
  guint    hscrollbar_policy        : 2;
  guint    vscrollbar_policy        : 2;
  guint    hscrollbar_visible       : 1;
  guint    vscrollbar_visible       : 1;
  guint    focus_out                : 1; /* used by ::move-focus-out implementation */
  guint    overlay_scrolling        : 1;
  guint    use_indicators           : 1;
  guint    auto_added_viewport      : 1;
  guint    propagate_natural_width  : 1;
  guint    propagate_natural_height : 1;
  guint    smooth_scroll            : 1;
  guint    scrolling                : 1;

  int      min_content_width;
  int      min_content_height;
  int      max_content_width;
  int      max_content_height;

  guint scroll_events_overshoot_id;

  /* Kinetic scrolling */
  SitGesture *long_press_gesture;
  SitGesture *swipe_gesture;
  SitKineticScrolling *hscrolling;
  SitKineticScrolling *vscrolling;
  gint64 last_deceleration_time;

  /* These two gestures are mutually exclusive */
  SitGesture *drag_gesture;
  SitGesture *pan_gesture;

  double drag_start_x;
  double drag_start_y;
  double prev_x;
  double prev_y;

  guint                  kinetic_scrolling         : 1;

  guint                  deceleration_id;
  SitModifierType        scrolling_modifiers;

  double                 x_velocity;
  double                 y_velocity;

  double                 unclamped_hadj_value;
  double                 unclamped_vadj_value;
} SitScrolledWindowPrivate;

enum {
  PROP_0,
  PROP_HADJUSTMENT,
  PROP_VADJUSTMENT,
  PROP_HSCROLLBAR_POLICY,
  PROP_VSCROLLBAR_POLICY,
  PROP_WINDOW_PLACEMENT,
  PROP_HAS_FRAME,
  PROP_MIN_CONTENT_WIDTH,
  PROP_MIN_CONTENT_HEIGHT,
  PROP_KINETIC_SCROLLING,
  PROP_OVERLAY_SCROLLING,
  PROP_MAX_CONTENT_WIDTH,
  PROP_MAX_CONTENT_HEIGHT,
  PROP_PROPAGATE_NATURAL_WIDTH,
  PROP_PROPAGATE_NATURAL_HEIGHT,
  PROP_CHILD,
  NUM_PROPERTIES
};

/* Signals */
enum
{
  SCROLL_CHILD,
  MOVE_FOCUS_OUT,
  EDGE_OVERSHOT,
  EDGE_REACHED,
  LAST_SIGNAL
};

static void     sit_scrolled_window_set_property       (GObject           *object,
                                                        guint              prop_id,
                                                        const GValue      *value,
                                                        GParamSpec        *pspec);
static void     sit_scrolled_window_get_property       (GObject           *object,
                                                        guint              prop_id,
                                                        GValue            *value,
                                                        GParamSpec        *pspec);
static void     sit_scrolled_window_dispose            (GObject           *object);

static void     sit_scrolled_window_snapshot           (SitWidget         *widget,
                                                        SitSnapshot       *snapshot);
static void     sit_scrolled_window_size_allocate      (SitWidget         *widget,
                                                        int                width,
                                                        int                height,
                                                        int                baseline);
static gboolean sit_scrolled_window_focus              (SitWidget         *widget,
                                                        SitDirectionType   direction);
static gboolean sit_scrolled_window_scroll_child       (SitScrolledWindow *scrolled_window,
                                                        SitScrollType      scroll,
                                                        gboolean           horizontal);
static void     sit_scrolled_window_move_focus_out     (SitScrolledWindow *scrolled_window,
                                                        SitDirectionType   direction_type);

static void     sit_scrolled_window_relative_allocation(SitScrolledWindow *scrolled_window,
                                                        SitAllocation     *allocation);
static void     sit_scrolled_window_inner_allocation   (SitScrolledWindow *scrolled_window,
                                                        SitAllocation     *rect);
static void     sit_scrolled_window_allocate_scrollbar (SitScrolledWindow *scrolled_window,
                                                        SitWidget         *scrollbar,
                                                        SitAllocation     *allocation);
static void     sit_scrolled_window_allocate_child     (SitScrolledWindow   *swindow,
                                                        int                  width,
                                                        int                  height);
static void     sit_scrolled_window_adjustment_changed (SitAdjustment     *adjustment,
                                                        gpointer           data);
static void     sit_scrolled_window_adjustment_value_changed (SitAdjustment     *adjustment,
                                                              gpointer           data);
static gboolean sit_widget_should_animate              (SitWidget           *widget);
static void     sit_scrolled_window_measure (SitWidget      *widget,
                                             SitOrientation  orientation,
                                             int             for_size,
                                             int            *minimum_size,
                                             int            *natural_size,
                                             int            *minimum_baseline,
                                             int            *natural_baseline);
static void  sit_scrolled_window_map                   (SitWidget           *widget);
static void  sit_scrolled_window_unmap                 (SitWidget           *widget);
static void  sit_scrolled_window_realize               (SitWidget           *widget);
static void  sit_scrolled_window_unrealize             (SitWidget           *widget);
static void _sit_scrolled_window_set_adjustment_value  (SitScrolledWindow *scrolled_window,
                                                        SitAdjustment     *adjustment,
                                                        double             value);

static void sit_scrolled_window_cancel_deceleration (SitScrolledWindow *scrolled_window);

static gboolean _sit_scrolled_window_get_overshoot (SitScrolledWindow *scrolled_window,
                                                    int               *overshoot_x,
                                                    int               *overshoot_y);

static void     sit_scrolled_window_start_deceleration (SitScrolledWindow *scrolled_window);

static void     sit_scrolled_window_update_use_indicators (SitScrolledWindow *scrolled_window);
static void     remove_indicator     (SitScrolledWindow *sw,
                                      Indicator         *indicator);
static gboolean maybe_hide_indicator (gpointer data);

static void     indicator_start_fade (Indicator *indicator,
                                      double     pos);
static void     indicator_set_over   (Indicator *indicator,
                                      gboolean   over);

static gboolean scrolled_window_scroll (SitScrolledWindow        *scrolled_window,
                                        double                    delta_x,
                                        double                    delta_y,
                                        SitEventControllerScroll *scroll);

static guint signals[LAST_SIGNAL] = {0};
static GParamSpec *properties[NUM_PROPERTIES];

static void sit_scrolled_window_buildable_init (SitBuildableIface *iface);

G_DEFINE_TYPE_WITH_CODE (SitScrolledWindow, sit_scrolled_window, SIT_TYPE_WIDGET,
                         G_ADD_PRIVATE (SitScrolledWindow)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
                                                sit_scrolled_window_buildable_init))

static SitBuildableIface *parent_buildable_iface;

static void
sit_scrolled_window_buildable_add_child (SitBuildable *buildable,
                                         SitBuilder   *builder,
                                         GObject      *child,
                                         const char   *type)
{
  if (SIT_IS_WIDGET (child))
    {
      sit_buildable_child_deprecation_warning (buildable, builder, NULL, "child");
      sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (buildable), SIT_WIDGET (child));
    }
  else
    {
      parent_buildable_iface->add_child (buildable, builder, child, type);
    }
}

static void
sit_scrolled_window_buildable_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);

  iface->add_child = sit_scrolled_window_buildable_add_child;
}

static void
add_scroll_binding (SitWidgetClass *widget_class,
                    guint           keyval,
                    SitModifierType mask,
                    SitScrollType   scroll,
                    gboolean        horizontal)
{
  guint keypad_keyval = keyval - SIT_KEY_Left + SIT_KEY_KP_Left;

  sit_widget_class_add_binding_signal (widget_class,
                                       keyval, mask,
                                       "scroll-child",
                                       "(ib)", scroll, horizontal);
  sit_widget_class_add_binding_signal (widget_class,
                                       keypad_keyval, mask,
                                       "scroll-child",
                                       "(ib)", scroll, horizontal);
}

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
motion_controller_leave (SitEventController   *controller,
                         SitScrolledWindow    *scrolled_window)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  if (priv->use_indicators)
    {
      indicator_set_over (&priv->hindicator, FALSE);
      indicator_set_over (&priv->vindicator, FALSE);
    }
}

static void
update_scrollbar_positions (SitScrolledWindow *scrolled_window)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);
  gboolean is_rtl;

  if (priv->hscrollbar != NULL)
    {
      if (priv->window_placement == SIT_CORNER_TOP_LEFT ||
          priv->window_placement == SIT_CORNER_TOP_RIGHT)
        {
          sit_widget_add_css_class (priv->hscrollbar, "bottom");
          sit_widget_remove_css_class (priv->hscrollbar, "top");
        }
      else
        {
          sit_widget_add_css_class (priv->hscrollbar, "top");
          sit_widget_remove_css_class (priv->hscrollbar, "bottom");
        }
    }

  if (priv->vscrollbar != NULL)
    {
      is_rtl = _sit_widget_get_direction (SIT_WIDGET (scrolled_window)) == SIT_TEXT_DIR_RTL;
      if ((is_rtl &&
          (priv->window_placement == SIT_CORNER_TOP_RIGHT ||
           priv->window_placement == SIT_CORNER_BOTTOM_RIGHT)) ||
         (!is_rtl &&
          (priv->window_placement == SIT_CORNER_TOP_LEFT ||
           priv->window_placement == SIT_CORNER_BOTTOM_LEFT)))
        {
          sit_widget_add_css_class (priv->vscrollbar, "right");
          sit_widget_remove_css_class (priv->vscrollbar, "left");
        }
      else
        {
          sit_widget_add_css_class (priv->vscrollbar, "left");
          sit_widget_remove_css_class (priv->vscrollbar, "right");
        }
    }
}

static void
sit_scrolled_window_direction_changed (SitWidget        *widget,
                                       SitTextDirection  previous_dir)
{
  SitScrolledWindow *scrolled_window = SIT_SCROLLED_WINDOW (widget);

  update_scrollbar_positions (scrolled_window);

  SIT_WIDGET_CLASS (sit_scrolled_window_parent_class)->direction_changed (widget, previous_dir);
}

static void
sit_scrolled_window_compute_expand (SitWidget *widget,
                                    gboolean  *hexpand,
                                    gboolean  *vexpand)
{
  SitScrolledWindow *scrolled_window = SIT_SCROLLED_WINDOW (widget);
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  if (priv->child)
    {
      *hexpand = sit_widget_compute_expand (priv->child, SIT_ORIENTATION_HORIZONTAL);
      *vexpand = sit_widget_compute_expand (priv->child, SIT_ORIENTATION_VERTICAL);
    }
  else
    {
      *hexpand = FALSE;
      *vexpand = FALSE;
    }
}

static SitSizeRequestMode
sit_scrolled_window_get_request_mode (SitWidget *widget)
{
  SitScrolledWindow *scrolled_window = SIT_SCROLLED_WINDOW (widget);
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  if (!priv->child || !sit_widget_get_visible (priv->child))
    return SIT_SIZE_REQUEST_CONSTANT_SIZE;

  /* In many cases, we can actually get away with reporting constant-size,
   * so try to do that unless our reported size actually depends on the
   * child's size *and* the for_size we pass to the child depends on the
   * for_size passed to us.
   */
  if ((priv->hscrollbar_policy == SIT_POLICY_NEVER &&
       priv->vscrollbar_policy == SIT_POLICY_NEVER) ||
      (priv->hscrollbar_policy == SIT_POLICY_NEVER &&
       priv->propagate_natural_height) ||
      (priv->vscrollbar_policy == SIT_POLICY_NEVER &&
       priv->propagate_natural_width))
    return sit_widget_get_request_mode (priv->child);

  return SIT_SIZE_REQUEST_CONSTANT_SIZE;
}

static void
sit_scrolled_window_class_init (SitScrolledWindowClass *class)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);

  gobject_class->set_property = sit_scrolled_window_set_property;
  gobject_class->get_property = sit_scrolled_window_get_property;
  gobject_class->dispose = sit_scrolled_window_dispose;

  widget_class->snapshot = sit_scrolled_window_snapshot;
  widget_class->size_allocate = sit_scrolled_window_size_allocate;
  widget_class->measure = sit_scrolled_window_measure;
  widget_class->focus = sit_scrolled_window_focus;
  widget_class->map = sit_scrolled_window_map;
  widget_class->unmap = sit_scrolled_window_unmap;
  widget_class->realize = sit_scrolled_window_realize;
  widget_class->unrealize = sit_scrolled_window_unrealize;
  widget_class->direction_changed = sit_scrolled_window_direction_changed;
  widget_class->compute_expand = sit_scrolled_window_compute_expand;
  widget_class->get_request_mode = sit_scrolled_window_get_request_mode;

  class->scroll_child = sit_scrolled_window_scroll_child;
  class->move_focus_out = sit_scrolled_window_move_focus_out;

  /**
   * SitScrolledWindow:hadjustment:
   *
   * The `SitAdjustment` for the horizontal position.
   */
  properties[PROP_HADJUSTMENT] =
      g_param_spec_object ("hadjustment", NULL, NULL,
                           SIT_TYPE_ADJUSTMENT,
                           SIT_PARAM_READWRITE|G_PARAM_CONSTRUCT|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitScrolledWindow:vadjustment:
   *
   * The `SitAdjustment` for the vertical position.
   */
  properties[PROP_VADJUSTMENT] =
      g_param_spec_object ("vadjustment", NULL, NULL,
                           SIT_TYPE_ADJUSTMENT,
                           SIT_PARAM_READWRITE|G_PARAM_CONSTRUCT|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitScrolledWindow:hscrollbar-policy:
   *
   * When the horizontal scrollbar is displayed.
   *
   * Use [method@Sit.ScrolledWindow.set_policy] to set
   * this property.
   */
  properties[PROP_HSCROLLBAR_POLICY] =
      g_param_spec_enum ("hscrollbar-policy", NULL, NULL,
                         SIT_TYPE_POLICY_TYPE,
                         SIT_POLICY_AUTOMATIC,
                         SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitScrolledWindow:vscrollbar-policy:
   *
   * When the vertical scrollbar is displayed.
   *
   * Use [method@Sit.ScrolledWindow.set_policy] to set
   * this property.
   */
  properties[PROP_VSCROLLBAR_POLICY] =
      g_param_spec_enum ("vscrollbar-policy", NULL, NULL,
                        SIT_TYPE_POLICY_TYPE,
                        SIT_POLICY_AUTOMATIC,
                        SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitScrolledWindow:window-placement: (getter get_placement) (setter set_placement)
   *
   * Where the contents are located with respect to the scrollbars.
   */
  properties[PROP_WINDOW_PLACEMENT] =
      g_param_spec_enum ("window-placement", NULL, NULL,
                        SIT_TYPE_CORNER_TYPE,
                        SIT_CORNER_TOP_LEFT,
                        SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitScrolledWindow:has-frame:
   *
   * Whether to draw a frame around the contents.
   */
  properties[PROP_HAS_FRAME] =
      g_param_spec_boolean ("has-frame", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitScrolledWindow:min-content-width:
   *
   * The minimum content width of @scrolled_window.
   */
  properties[PROP_MIN_CONTENT_WIDTH] =
      g_param_spec_int ("min-content-width", NULL, NULL,
                        -1, G_MAXINT, -1,
                        SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitScrolledWindow:min-content-height:
   *
   * The minimum content height of @scrolled_window.
   */
  properties[PROP_MIN_CONTENT_HEIGHT] =
      g_param_spec_int ("min-content-height", NULL, NULL,
                        -1, G_MAXINT, -1,
                        SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitScrolledWindow:kinetic-scrolling:
   *
   * Whether kinetic scrolling is enabled or not.
   *
   * Kinetic scrolling only applies to devices with source %SIT_SOURCE_TOUCHSCREEN.
   */
  properties[PROP_KINETIC_SCROLLING] =
      g_param_spec_boolean ("kinetic-scrolling", NULL, NULL,
                            TRUE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitScrolledWindow:overlay-scrolling:
   *
   * Whether overlay scrolling is enabled or not.
   *
   * If it is, the scrollbars are only added as traditional widgets
   * when a mouse is present. Otherwise, they are overlaid on top of
   * the content, as narrow indicators.
   *
   * Note that overlay scrolling can also be globally disabled, with
   * the [property@Sit.Settings:sit-overlay-scrolling] setting.
   */
  properties[PROP_OVERLAY_SCROLLING] =
      g_param_spec_boolean ("overlay-scrolling", NULL, NULL,
                            TRUE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitScrolledWindow:max-content-width:
   *
   * The maximum content width of @scrolled_window.
   */
  properties[PROP_MAX_CONTENT_WIDTH] =
      g_param_spec_int ("max-content-width", NULL, NULL,
                        -1, G_MAXINT, -1,
                        SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitScrolledWindow:max-content-height:
   *
   * The maximum content height of @scrolled_window.
   */
  properties[PROP_MAX_CONTENT_HEIGHT] =
      g_param_spec_int ("max-content-height", NULL, NULL,
                        -1, G_MAXINT, -1,
                        SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitScrolledWindow:propagate-natural-width:
   *
   * Whether the natural width of the child should be calculated and propagated
   * through the scrolled window’s requested natural width.
   *
   * This is useful in cases where an attempt should be made to allocate exactly
   * enough space for the natural size of the child.
   */
  properties[PROP_PROPAGATE_NATURAL_WIDTH] =
      g_param_spec_boolean ("propagate-natural-width", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitScrolledWindow:propagate-natural-height:
   *
   * Whether the natural height of the child should be calculated and propagated
   * through the scrolled window’s requested natural height.
   *
   * This is useful in cases where an attempt should be made to allocate exactly
   * enough space for the natural size of the child.
   */
  properties[PROP_PROPAGATE_NATURAL_HEIGHT] =
      g_param_spec_boolean ("propagate-natural-height", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitScrolledWindow:child:
   *
   * The child widget.
   *
   * When setting this property, if the child widget does not implement
   * [iface@Sit.Scrollable], the scrolled window will add the child to
   * a [class@Sit.Viewport] and then set the viewport as the child.
   */
  properties[PROP_CHILD] =
      g_param_spec_object ("child", NULL, NULL,
                           SIT_TYPE_WIDGET,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (gobject_class, NUM_PROPERTIES, properties);

  /**
   * SitScrolledWindow::scroll-child:
   * @scrolled_window: a `SitScrolledWindow`
   * @scroll: a `SitScrollType` describing how much to scroll
   * @horizontal: whether the keybinding scrolls the child
   *   horizontally or not
   *
   * Emitted when a keybinding that scrolls is pressed.
   *
   * This is a [keybinding signal](class.SignalAction.html).
   *
   * The horizontal or vertical adjustment is updated which triggers a
   * signal that the scrolled window’s child may listen to and scroll itself.
   *
   * Returns: whether the scroll happened
   */
  signals[SCROLL_CHILD] =
    g_signal_new (I_("scroll-child"),
                  G_TYPE_FROM_CLASS (gobject_class),
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitScrolledWindowClass, scroll_child),
                  NULL, NULL,
                  _sit_marshal_BOOLEAN__ENUM_BOOLEAN,
                  G_TYPE_BOOLEAN, 2,
                  SIT_TYPE_SCROLL_TYPE,
                  G_TYPE_BOOLEAN);
  g_signal_set_va_marshaller (signals[SCROLL_CHILD],
                              G_TYPE_FROM_CLASS (gobject_class),
                              _sit_marshal_BOOLEAN__ENUM_BOOLEANv);

  /**
   * SitScrolledWindow::move-focus-out:
   * @scrolled_window: a `SitScrolledWindow`
   * @direction_type: either %SIT_DIR_TAB_FORWARD or
   *   %SIT_DIR_TAB_BACKWARD
   *
   * Emitted when focus is moved away from the scrolled window by a
   * keybinding.
   *
   * This is a [keybinding signal](class.SignalAction.html).
   *
   * The default bindings for this signal are
   * <kbd>Ctrl</kbd>+<kbd>Tab</kbd> to move forward and
   * <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>Tab</kbd>` to move backward.
   */
  signals[MOVE_FOCUS_OUT] =
    g_signal_new (I_("move-focus-out"),
                  G_TYPE_FROM_CLASS (gobject_class),
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitScrolledWindowClass, move_focus_out),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 1,
                  SIT_TYPE_DIRECTION_TYPE);

  /**
   * SitScrolledWindow::edge-overshot:
   * @scrolled_window: a `SitScrolledWindow`
   * @pos: edge side that was hit
   *
   * Emitted whenever user initiated scrolling makes the scrolled
   * window firmly surpass the limits defined by the adjustment
   * in that orientation.
   *
   * A similar behavior without edge resistance is provided by the
   * [signal@Sit.ScrolledWindow::edge-reached] signal.
   *
   * Note: The @pos argument is LTR/RTL aware, so callers should be
   * aware too if intending to provide behavior on horizontal edges.
   */
  signals[EDGE_OVERSHOT] =
    g_signal_new (I_("edge-overshot"),
                  G_TYPE_FROM_CLASS (gobject_class),
                  G_SIGNAL_RUN_LAST, 0,
                  NULL, NULL, NULL,
                  G_TYPE_NONE, 1, SIT_TYPE_POSITION_TYPE);

  /**
   * SitScrolledWindow::edge-reached:
   * @scrolled_window: a `SitScrolledWindow`
   * @pos: edge side that was reached
   *
   * Emitted whenever user-initiated scrolling makes the scrolled
   * window exactly reach the lower or upper limits defined by the
   * adjustment in that orientation.
   *
   * A similar behavior with edge resistance is provided by the
   * [signal@Sit.ScrolledWindow::edge-overshot] signal.
   *
   * Note: The @pos argument is LTR/RTL aware, so callers should be
   * aware too if intending to provide behavior on horizontal edges.
   */
  signals[EDGE_REACHED] =
    g_signal_new (I_("edge-reached"),
                  G_TYPE_FROM_CLASS (gobject_class),
                  G_SIGNAL_RUN_LAST, 0,
                  NULL, NULL, NULL,
                  G_TYPE_NONE, 1, SIT_TYPE_POSITION_TYPE);

  add_scroll_binding (widget_class, SIT_KEY_Left,  SIT_CONTROL_MASK, SIT_SCROLL_STEP_BACKWARD, TRUE);
  add_scroll_binding (widget_class, SIT_KEY_Right, SIT_CONTROL_MASK, SIT_SCROLL_STEP_FORWARD,  TRUE);
  add_scroll_binding (widget_class, SIT_KEY_Up,    SIT_CONTROL_MASK, SIT_SCROLL_STEP_BACKWARD, FALSE);
  add_scroll_binding (widget_class, SIT_KEY_Down,  SIT_CONTROL_MASK, SIT_SCROLL_STEP_FORWARD,  FALSE);

  add_scroll_binding (widget_class, SIT_KEY_Page_Up,   SIT_CONTROL_MASK, SIT_SCROLL_PAGE_BACKWARD, TRUE);
  add_scroll_binding (widget_class, SIT_KEY_Page_Down, SIT_CONTROL_MASK, SIT_SCROLL_PAGE_FORWARD,  TRUE);
  add_scroll_binding (widget_class, SIT_KEY_Page_Up,   0,                SIT_SCROLL_PAGE_BACKWARD, FALSE);
  add_scroll_binding (widget_class, SIT_KEY_Page_Down, 0,                SIT_SCROLL_PAGE_FORWARD,  FALSE);

  add_scroll_binding (widget_class, SIT_KEY_Home, SIT_CONTROL_MASK, SIT_SCROLL_START, TRUE);
  add_scroll_binding (widget_class, SIT_KEY_End,  SIT_CONTROL_MASK, SIT_SCROLL_END,   TRUE);
  add_scroll_binding (widget_class, SIT_KEY_Home, 0,                SIT_SCROLL_START, FALSE);
  add_scroll_binding (widget_class, SIT_KEY_End,  0,                SIT_SCROLL_END,   FALSE);

  add_tab_bindings (widget_class, SIT_CONTROL_MASK, SIT_DIR_TAB_FORWARD);
  add_tab_bindings (widget_class, SIT_CONTROL_MASK | SIT_SHIFT_MASK, SIT_DIR_TAB_BACKWARD);

  sit_widget_class_set_css_name (widget_class, I_("scrolledwindow"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_GENERIC);
}

static gboolean
may_hscroll (SitScrolledWindow *scrolled_window)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  return priv->hscrollbar_visible || priv->hscrollbar_policy == SIT_POLICY_EXTERNAL;
}

static gboolean
may_vscroll (SitScrolledWindow *scrolled_window)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  return priv->vscrollbar_visible || priv->vscrollbar_policy == SIT_POLICY_EXTERNAL;
}

static inline gboolean
policy_may_be_visible (SitPolicyType policy)
{
  return policy == SIT_POLICY_ALWAYS || policy == SIT_POLICY_AUTOMATIC;
}

static void
scrolled_window_drag_begin_cb (SitScrolledWindow *scrolled_window,
                               double             start_x,
                               double             start_y,
                               SitGesture        *gesture)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);
  SitEventSequence *sequence;
  SitWidget *event_widget;

  priv->drag_start_x = priv->unclamped_hadj_value;
  priv->drag_start_y = priv->unclamped_vadj_value;
  sit_scrolled_window_cancel_deceleration (scrolled_window);
  sequence = sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (gesture));
  event_widget = sit_gesture_get_last_target (gesture, sequence);

  if (event_widget == priv->vscrollbar || event_widget == priv->hscrollbar ||
      (!may_hscroll (scrolled_window) && !may_vscroll (scrolled_window)))
    sit_gesture_set_state (gesture, SIT_EVENT_SEQUENCE_DENIED);
}

static void
sit_scrolled_window_invalidate_overshoot (SitScrolledWindow *scrolled_window)
{
  SitAllocation child_allocation;
  int overshoot_x, overshoot_y;

  if (!_sit_scrolled_window_get_overshoot (scrolled_window, &overshoot_x, &overshoot_y))
    return;

  sit_scrolled_window_relative_allocation (scrolled_window,
                                           &child_allocation);
  if (overshoot_x != 0)
    sit_widget_queue_draw (SIT_WIDGET (scrolled_window));

  if (overshoot_y != 0)
    sit_widget_queue_draw (SIT_WIDGET (scrolled_window));
}

static void
scrolled_window_drag_update_cb (SitScrolledWindow *scrolled_window,
                                double             offset_x,
                                double             offset_y,
                                SitGesture        *gesture)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);
  SitEventSequence *sequence;
  SitAdjustment *hadjustment;
  SitAdjustment *vadjustment;
  double dx, dy;

  sequence = sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (gesture));

  if (sit_gesture_get_sequence_state (gesture, sequence) != SIT_EVENT_SEQUENCE_CLAIMED &&
      !sit_drag_check_threshold_double (SIT_WIDGET (scrolled_window),
                                        0, 0, offset_x, offset_y))
    return;

  sit_scrolled_window_invalidate_overshoot (scrolled_window);
  sit_gesture_set_state (gesture, SIT_EVENT_SEQUENCE_CLAIMED);

  hadjustment = sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->hscrollbar));
  if (hadjustment && may_hscroll (scrolled_window))
    {
      dx = priv->drag_start_x - offset_x;
      _sit_scrolled_window_set_adjustment_value (scrolled_window,
                                                 hadjustment, dx);
    }

  vadjustment = sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->vscrollbar));
  if (vadjustment && may_vscroll (scrolled_window))
    {
      dy = priv->drag_start_y - offset_y;
      _sit_scrolled_window_set_adjustment_value (scrolled_window,
                                                 vadjustment, dy);
    }

  sit_scrolled_window_invalidate_overshoot (scrolled_window);
}

static void
sit_scrolled_window_decelerate (SitScrolledWindow *scrolled_window,
                                double             x_velocity,
                                double             y_velocity)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);
  gboolean overshoot;

  overshoot = _sit_scrolled_window_get_overshoot (scrolled_window, NULL, NULL);
  priv->x_velocity = x_velocity;
  priv->y_velocity = y_velocity;

  /* Zero out vector components for which we don't scroll */
  if (!may_hscroll (scrolled_window))
    priv->x_velocity = 0;
  if (!may_vscroll (scrolled_window))
    priv->y_velocity = 0;

  if (priv->x_velocity != 0 || priv->y_velocity != 0 || overshoot)
    {
      if (priv->deceleration_id == 0)
        sit_scrolled_window_start_deceleration (scrolled_window);
      priv->x_velocity = priv->y_velocity = 0;
    }
  else
    {
      g_clear_pointer (&priv->hscrolling, sit_kinetic_scrolling_free);
      g_clear_pointer (&priv->vscrolling, sit_kinetic_scrolling_free);
    }
}

static void
scrolled_window_swipe_cb (SitScrolledWindow *scrolled_window,
                          double             x_velocity,
                          double             y_velocity)
{
  sit_scrolled_window_decelerate (scrolled_window, -x_velocity, -y_velocity);
}

static void
scrolled_window_long_press_cb (SitScrolledWindow *scrolled_window,
                               double             x,
                               double             y,
                               SitGesture        *gesture)
{
  sit_gesture_set_state (gesture, SIT_EVENT_SEQUENCE_DENIED);
}

static void
scrolled_window_long_press_cancelled_cb (SitScrolledWindow *scrolled_window,
                                         SitGesture        *gesture)
{
  SitEventSequence *sequence;
  SitEvent *event;
  SitEventType event_type;

  sequence = sit_gesture_get_last_updated_sequence (gesture);
  event = sit_gesture_get_last_event (gesture, sequence);
  event_type = sit_event_get_event_type (event);

  if (event_type == SIT_TOUCH_BEGIN ||
      event_type == SIT_BUTTON_PRESS)
    sit_gesture_set_state (gesture, SIT_EVENT_SEQUENCE_DENIED);
}

static void
sit_scrolled_window_check_attach_pan_gesture (SitScrolledWindow *sw)
{
  SitPropagationPhase phase = SIT_PHASE_NONE;
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (sw);

  if (priv->kinetic_scrolling &&
      ((may_hscroll (sw) && !may_vscroll (sw)) ||
       (!may_hscroll (sw) && may_vscroll (sw))))
    {
      SitOrientation orientation;

      if (may_hscroll (sw))
        orientation = SIT_ORIENTATION_HORIZONTAL;
      else
        orientation = SIT_ORIENTATION_VERTICAL;

      sit_gesture_pan_set_orientation (SIT_GESTURE_PAN (priv->pan_gesture),
                                       orientation);
      phase = SIT_PHASE_CAPTURE;
    }

  sit_event_controller_set_propagation_phase (SIT_EVENT_CONTROLLER (priv->pan_gesture), phase);
}

static void
indicator_set_over (Indicator *indicator,
                    gboolean   over)
{
  g_clear_handle_id (&indicator->over_timeout_id, g_source_remove);

  if (indicator->over == over)
    return;

  indicator->over = over;

  if (indicator->over)
    sit_widget_add_css_class (indicator->scrollbar, "hovering");
  else
    sit_widget_remove_css_class (indicator->scrollbar, "hovering");

  sit_widget_queue_resize (indicator->scrollbar);
}

static gboolean
coords_close_to_indicator (SitScrolledWindow *sw,
                           Indicator         *indicator,
                           double             x,
                           double             y)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (sw);
  graphene_rect_t indicator_bounds;
  int distance;

  if (!sit_widget_compute_bounds (indicator->scrollbar, SIT_WIDGET (sw), &indicator_bounds))
    return FALSE;

  if (indicator->over)
    distance = INDICATOR_FAR_DISTANCE;
  else
    distance = INDICATOR_CLOSE_DISTANCE;

  graphene_rect_inset (&indicator_bounds, - distance, - distance);

  if (indicator == &priv->hindicator)
    {
      if (y >= indicator_bounds.origin.y &&
          y < indicator_bounds.origin.y + indicator_bounds.size.height)
         return TRUE;
    }
  else if (indicator == &priv->vindicator)
    {
      if (x >= indicator_bounds.origin.x &&
          x < indicator_bounds.origin.x + indicator_bounds.size.width)
        return TRUE;
    }

  return FALSE;
}

static gboolean
enable_over_timeout_cb (gpointer user_data)
{
  Indicator *indicator = user_data;

  indicator_set_over (indicator, TRUE);
  return G_SOURCE_REMOVE;
}

static gboolean
check_update_scrollbar_proximity (SitScrolledWindow *sw,
                                  Indicator         *indicator,
                                  SitWidget         *target,
                                  double             x,
                                  double             y)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (sw);
  gboolean indicator_close, on_scrollbar, on_other_scrollbar;

  indicator_close = coords_close_to_indicator (sw, indicator, x, y);
  on_scrollbar = (target == indicator->scrollbar ||
                  sit_widget_is_ancestor (target, indicator->scrollbar));
  on_other_scrollbar = (!on_scrollbar &&
                        (target == priv->hindicator.scrollbar ||
                         target == priv->vindicator.scrollbar ||
                         sit_widget_is_ancestor (target, priv->hindicator.scrollbar) ||
                         sit_widget_is_ancestor (target, priv->vindicator.scrollbar)));


  g_clear_handle_id (&indicator->over_timeout_id, g_source_remove);

  if (on_scrollbar)
    indicator_set_over (indicator, TRUE);
  else if (indicator_close && !on_other_scrollbar)
    {
      indicator->over_timeout_id = g_timeout_add (30, enable_over_timeout_cb, indicator);
      sit_source_set_static_name_by_id (indicator->over_timeout_id, "[sit] enable_over_timeout_cb");
    }
  else
    indicator_set_over (indicator, FALSE);

  return indicator_close;
}

static double
get_wheel_detent_scroll_step (SitScrolledWindow *sw,
                              SitOrientation     orientation)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (sw);
  SitScrollbar *scrollbar;
  SitAdjustment *adj;
  double page_size;
  double scroll_step;

  if (orientation == SIT_ORIENTATION_HORIZONTAL)
    scrollbar = SIT_SCROLLBAR (priv->hscrollbar);
  else
    scrollbar = SIT_SCROLLBAR (priv->vscrollbar);

  if (!scrollbar)
    return 0;

  adj = sit_scrollbar_get_adjustment (scrollbar);
  page_size = sit_adjustment_get_page_size (adj);
  scroll_step = pow (page_size, 2.0 / 3.0);

  return scroll_step;
}

static gboolean
captured_scroll_cb (SitEventControllerScroll *scroll,
                    double                    delta_x,
                    double                    delta_y,
                    SitScrolledWindow        *scrolled_window)
{
  SitScrolledWindowPrivate *priv =
    sit_scrolled_window_get_instance_private (scrolled_window);
  int overshoot_x, overshoot_y;

  sit_scrolled_window_cancel_deceleration (scrolled_window);

  if (!may_hscroll (scrolled_window) &&
      !may_vscroll (scrolled_window))
    priv->scrolling = FALSE;

  if (priv->scrolling &&
      priv->scrolling_modifiers !=
      sit_event_controller_get_current_event_state (SIT_EVENT_CONTROLLER (scroll)))
    priv->scrolling = FALSE;

  if (!priv->scrolling)
    return SIT_EVENT_PROPAGATE;

  scrolled_window_scroll (scrolled_window, delta_x, delta_y, scroll);

  _sit_scrolled_window_get_overshoot (scrolled_window, &overshoot_x, &overshoot_y);

  if (ABS (overshoot_x) == MAX_OVERSHOOT_DISTANCE ||
      ABS (overshoot_y) == MAX_OVERSHOOT_DISTANCE)
    {
      priv->scrolling = FALSE;
      return SIT_EVENT_PROPAGATE;
    }

  return SIT_EVENT_STOP;
}

static void
captured_motion (SitEventController *controller,
                 double              x,
                 double              y,
                 SitScrolledWindow  *sw)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (sw);
  SitDevice *source_device;
  SitInputSource input_source;
  SitModifierType state;
  SitEvent *event;
  SitWidget *target;

  if (priv->prev_x != x || priv->prev_y != y)
    {
      sit_scrolled_window_decelerate (sw, 0, 0);
      priv->prev_x = x;
      priv->prev_y = y;
    }

  if (!priv->use_indicators)
    return;

  if (!priv->child)
    return;

  target = sit_event_controller_get_target (controller);
  state = sit_event_controller_get_current_event_state (controller);
  event = sit_event_controller_get_current_event (controller);

  source_device = sit_event_get_device (event);
  input_source = sit_device_get_source (source_device);

  if (priv->hscrollbar_visible)
    indicator_start_fade (&priv->hindicator, 1.0);
  if (priv->vscrollbar_visible)
    indicator_start_fade (&priv->vindicator, 1.0);

  if ((target == priv->child ||
       sit_widget_is_ancestor (target, priv->child)) &&
      (state & (SIT_BUTTON1_MASK | SIT_BUTTON2_MASK | SIT_BUTTON3_MASK)) != 0)
    {
      indicator_set_over (&priv->hindicator, FALSE);
      indicator_set_over (&priv->vindicator, FALSE);
    }
  else if (input_source == SIT_SOURCE_PEN ||
           input_source == SIT_SOURCE_TRACKPOINT)
    {
      indicator_set_over (&priv->hindicator, TRUE);
      indicator_set_over (&priv->vindicator, TRUE);
    }
  else
    {
      if (!check_update_scrollbar_proximity (sw, &priv->vindicator, target, x, y))
        check_update_scrollbar_proximity (sw, &priv->hindicator, target, x, y);
      else
        indicator_set_over (&priv->hindicator, FALSE);
    }
}

static gboolean
start_scroll_deceleration_cb (gpointer user_data)
{
  SitScrolledWindow *scrolled_window = user_data;
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  priv->scroll_events_overshoot_id = 0;

  if (!priv->deceleration_id)
    sit_scrolled_window_start_deceleration (scrolled_window);

  return FALSE;
}

static void
scroll_controller_scroll_begin (SitEventControllerScroll *scroll,
                                SitScrolledWindow        *scrolled_window)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  priv->smooth_scroll = TRUE;
}

static void
stop_kinetic_scrolling_cb (SitEventControllerScroll *scroll,
                           SitScrolledWindow        *scrolled_window)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  if (priv->hscrolling)
    sit_kinetic_scrolling_stop (priv->hscrolling);

  if (priv->vscrolling)
    sit_kinetic_scrolling_stop (priv->vscrolling);
}

static gboolean
scrolled_window_scroll (SitScrolledWindow        *scrolled_window,
                        double                    delta_x,
                        double                    delta_y,
                        SitEventControllerScroll *scroll)
{
  SitScrolledWindowPrivate *priv =
    sit_scrolled_window_get_instance_private (scrolled_window);
  gboolean shifted;
  SitModifierType state;
  gboolean changed = FALSE;

  state = sit_event_controller_get_current_event_state (SIT_EVENT_CONTROLLER (scroll));
  shifted = (state & SIT_SHIFT_MASK) != 0;

  sit_scrolled_window_invalidate_overshoot (scrolled_window);

  if (shifted)
    {
      double delta;

      delta = delta_x;
      delta_x = delta_y;
      delta_y = delta;
    }

  if (delta_x != 0.0 &&
      may_hscroll (scrolled_window))
    {
      SitAdjustment *adj;
      double new_value;
      SitScrollUnit scroll_unit;

      adj = sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->hscrollbar));
      scroll_unit = sit_event_controller_scroll_get_unit (scroll);

      if (scroll_unit == SIT_SCROLL_UNIT_WHEEL)
        {
          delta_x *= get_wheel_detent_scroll_step (scrolled_window,
                                                   SIT_ORIENTATION_HORIZONTAL);
        }
      else if (scroll_unit == SIT_SCROLL_UNIT_SURFACE)
        delta_x *= MAGIC_SCROLL_FACTOR;

      new_value = priv->unclamped_hadj_value + delta_x;
      _sit_scrolled_window_set_adjustment_value (scrolled_window, adj,
                                                 new_value);
      changed |= TRUE;
    }

  if (delta_y != 0.0 &&
      may_vscroll (scrolled_window))
    {
      SitAdjustment *adj;
      double new_value;
      SitScrollUnit scroll_unit;

      adj = sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->vscrollbar));
      scroll_unit = sit_event_controller_scroll_get_unit (scroll);

      if (scroll_unit == SIT_SCROLL_UNIT_WHEEL)
        {
          delta_y *= get_wheel_detent_scroll_step (scrolled_window,
                                                   SIT_ORIENTATION_VERTICAL);
        }
      else if (scroll_unit == SIT_SCROLL_UNIT_SURFACE)
        delta_y *= MAGIC_SCROLL_FACTOR;

      new_value = priv->unclamped_vadj_value + delta_y;
      _sit_scrolled_window_set_adjustment_value (scrolled_window, adj,
                                                 new_value);
      changed |= TRUE;
    }

  g_clear_handle_id (&priv->scroll_events_overshoot_id, g_source_remove);

  if (!priv->smooth_scroll &&
      _sit_scrolled_window_get_overshoot (scrolled_window, NULL, NULL))
    {
      priv->scroll_events_overshoot_id =
        g_timeout_add (50, start_scroll_deceleration_cb, scrolled_window);
      sit_source_set_static_name_by_id (priv->scroll_events_overshoot_id,
                                      "[sit] start_scroll_deceleration_cb");
    }

  return changed;
}

static gboolean
scroll_controller_scroll (SitEventControllerScroll *scroll,
                          double                    delta_x,
                          double                    delta_y,
                          SitScrolledWindow        *scrolled_window)
{
  SitScrolledWindowPrivate *priv =
    sit_scrolled_window_get_instance_private (scrolled_window);
  gboolean scrolled_in_non_scrollable_dir = FALSE;

  if (!may_hscroll (scrolled_window) &&
      !may_vscroll (scrolled_window))
    return SIT_EVENT_PROPAGATE;

  if (!priv->scrolling)
    {
      if (scrolled_window_scroll (scrolled_window, delta_x, delta_y, scroll))
        {
          if (priv->smooth_scroll)
            {
              priv->scrolling = TRUE;
              priv->scrolling_modifiers =
                sit_event_controller_get_current_event_state (SIT_EVENT_CONTROLLER (scroll));
            }
        }
      else
        {
          scrolled_in_non_scrollable_dir =
            ((delta_x != 0 && !may_hscroll (scrolled_window)) ||
             (delta_y != 0 && !may_vscroll (scrolled_window)));
          if (scrolled_in_non_scrollable_dir)
            sit_scrolled_window_decelerate (scrolled_window, 0, 0);
        }
    }

  return (scrolled_in_non_scrollable_dir ||
          _sit_scrolled_window_get_overshoot (scrolled_window, NULL, NULL)) ?
    SIT_EVENT_PROPAGATE : SIT_EVENT_STOP;
}

static void
scroll_controller_scroll_end (SitEventControllerScroll *scroll,
                              SitScrolledWindow        *scrolled_window)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  priv->smooth_scroll = FALSE;
  priv->scrolling = FALSE;
}

static void
scroll_controller_decelerate (SitEventControllerScroll *scroll,
                              double                    initial_vel_x,
                              double                    initial_vel_y,
                              SitScrolledWindow        *scrolled_window)
{
  SitScrolledWindowPrivate *priv =
    sit_scrolled_window_get_instance_private (scrolled_window);
  SitScrollUnit scroll_unit;
  gboolean shifted;
  SitModifierType state;

  if (!priv->scrolling)
    return;

  scroll_unit = sit_event_controller_scroll_get_unit (scroll);
  state = sit_event_controller_get_current_event_state (SIT_EVENT_CONTROLLER (scroll));

  shifted = (state & SIT_SHIFT_MASK) != 0;

  if (shifted)
    {
      double tmp;

      tmp = initial_vel_x;
      initial_vel_x = initial_vel_y;
      initial_vel_y = tmp;
    }

  if (scroll_unit == SIT_SCROLL_UNIT_WHEEL)
    {
      initial_vel_x *= get_wheel_detent_scroll_step (scrolled_window,
                                                     SIT_ORIENTATION_HORIZONTAL);

      initial_vel_y *= get_wheel_detent_scroll_step (scrolled_window,
                                                     SIT_ORIENTATION_VERTICAL);
    }
  else
    {
      initial_vel_x *= MAGIC_SCROLL_FACTOR;
      initial_vel_y *= MAGIC_SCROLL_FACTOR;
    }

  sit_scrolled_window_decelerate (scrolled_window,
                                  initial_vel_x,
                                  initial_vel_y);
}

static void
sit_scrolled_window_update_scrollbar_visibility_flags (SitScrolledWindow *scrolled_window,
                                                       SitWidget         *scrollbar)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);
  SitAdjustment *adjustment;

  if (scrollbar == NULL)
    return;

  adjustment = sit_scrollbar_get_adjustment (SIT_SCROLLBAR (scrollbar));

  if (scrollbar == priv->hscrollbar)
    {
      if (priv->hscrollbar_policy == SIT_POLICY_AUTOMATIC)
        {
          priv->hscrollbar_visible = (sit_adjustment_get_upper (adjustment) - sit_adjustment_get_lower (adjustment) >
                                      sit_adjustment_get_page_size (adjustment));
        }
    }
  else if (scrollbar == priv->vscrollbar)
    {
      if (priv->vscrollbar_policy == SIT_POLICY_AUTOMATIC)
        {
          priv->vscrollbar_visible = (sit_adjustment_get_upper (adjustment) - sit_adjustment_get_lower (adjustment) >
                                      sit_adjustment_get_page_size (adjustment));
        }
    }
}

static void
sit_scrolled_window_size_allocate (SitWidget *widget,
                                   int        width,
                                   int        height,
                                   int        baseline)
{
  SitScrolledWindow *scrolled_window = SIT_SCROLLED_WINDOW (widget);
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);
  SitAllocation child_allocation;
  int sb_width;
  int sb_height;

  /* Get possible scrollbar dimensions */
  sit_widget_measure (priv->vscrollbar, SIT_ORIENTATION_HORIZONTAL, -1,
                      &sb_width, NULL, NULL, NULL);
  sit_widget_measure (priv->hscrollbar, SIT_ORIENTATION_VERTICAL, -1,
                      &sb_height, NULL, NULL, NULL);

  if (priv->hscrollbar_policy == SIT_POLICY_ALWAYS)
    priv->hscrollbar_visible = TRUE;
  else if (priv->hscrollbar_policy == SIT_POLICY_NEVER ||
           priv->hscrollbar_policy == SIT_POLICY_EXTERNAL)
    priv->hscrollbar_visible = FALSE;

  if (priv->vscrollbar_policy == SIT_POLICY_ALWAYS)
    priv->vscrollbar_visible = TRUE;
  else if (priv->vscrollbar_policy == SIT_POLICY_NEVER ||
           priv->vscrollbar_policy == SIT_POLICY_EXTERNAL)
    priv->vscrollbar_visible = FALSE;

  if (priv->child && sit_widget_get_visible (priv->child))
    {
      int child_scroll_width;
      int child_scroll_height;
      gboolean previous_hvis;
      gboolean previous_vvis;
      guint count = 0;
      SitScrollable *scrollable_child = SIT_SCROLLABLE (priv->child);
      SitScrollablePolicy hscroll_policy = sit_scrollable_get_hscroll_policy (scrollable_child);
      SitScrollablePolicy vscroll_policy = sit_scrollable_get_vscroll_policy (scrollable_child);

      /* Determine scrollbar visibility first via hfw apis */
      if (sit_widget_get_request_mode (priv->child) == SIT_SIZE_REQUEST_HEIGHT_FOR_WIDTH)
        {
          if (hscroll_policy == SIT_SCROLL_MINIMUM)
            sit_widget_measure (priv->child, SIT_ORIENTATION_HORIZONTAL, -1,
                                &child_scroll_width, NULL, NULL, NULL);
          else
            sit_widget_measure (priv->child, SIT_ORIENTATION_HORIZONTAL, -1,
                                NULL, &child_scroll_width, NULL, NULL);

          if (priv->vscrollbar_policy == SIT_POLICY_AUTOMATIC)
            {
              /* First try without a vertical scrollbar if the content will fit the height
               * given the extra width of the scrollbar */
              if (vscroll_policy == SIT_SCROLL_MINIMUM)
                sit_widget_measure (priv->child, SIT_ORIENTATION_VERTICAL,
                                    MAX (width, child_scroll_width),
                                    &child_scroll_height, NULL, NULL, NULL);
              else
                sit_widget_measure (priv->child, SIT_ORIENTATION_VERTICAL,
                                    MAX (width, child_scroll_width),
                                    NULL, &child_scroll_height, NULL, NULL);

              if (priv->hscrollbar_policy == SIT_POLICY_AUTOMATIC)
                {
                  /* Does the content height fit the allocation height ? */
                  priv->vscrollbar_visible = child_scroll_height > height;

                  /* Does the content width fit the allocation with minus a possible scrollbar ? */
                  priv->hscrollbar_visible = child_scroll_width > width -
                    (priv->vscrollbar_visible && !priv->use_indicators ? sb_width : 0);

                  /* Now that we've guessed the hscrollbar, does the content height fit
                   * the possible new allocation height ?
                   */
                  priv->vscrollbar_visible = child_scroll_height > height -
                    (priv->hscrollbar_visible && !priv->use_indicators ? sb_height : 0);

                  /* Now that we've guessed the vscrollbar, does the content width fit
                   * the possible new allocation width ?
                   */
                  priv->hscrollbar_visible = child_scroll_width > width -
                    (priv->vscrollbar_visible && !priv->use_indicators ? sb_width : 0);
                }
              else /* priv->hscrollbar_policy != SIT_POLICY_AUTOMATIC */
                {
                  priv->hscrollbar_visible = policy_may_be_visible (priv->hscrollbar_policy);
                  priv->vscrollbar_visible = child_scroll_height > height -
                    (priv->hscrollbar_visible && !priv->use_indicators ? sb_height : 0);
                }
            }
          else /* priv->vscrollbar_policy != SIT_POLICY_AUTOMATIC */
            {
              priv->vscrollbar_visible = policy_may_be_visible (priv->vscrollbar_policy);

              if (priv->hscrollbar_policy == SIT_POLICY_AUTOMATIC)
                priv->hscrollbar_visible = child_scroll_width > width -
                  (priv->vscrollbar_visible && !priv->use_indicators ? 0 : sb_width);
              else
                priv->hscrollbar_visible = policy_may_be_visible (priv->hscrollbar_policy);
            }
        }
      else /* SIT_SIZE_REQUEST_WIDTH_FOR_HEIGHT */
        {
          if (vscroll_policy == SIT_SCROLL_MINIMUM)
            sit_widget_measure (priv->child, SIT_ORIENTATION_VERTICAL, -1,
                                &child_scroll_height, NULL, NULL, NULL);
          else
            sit_widget_measure (priv->child, SIT_ORIENTATION_VERTICAL, -1,
                                NULL, &child_scroll_height, NULL, NULL);

          if (priv->hscrollbar_policy == SIT_POLICY_AUTOMATIC)
            {
              /* First try without a horizontal scrollbar if the content will fit the width
               * given the extra height of the scrollbar */
              if (hscroll_policy == SIT_SCROLL_MINIMUM)
                sit_widget_measure (priv->child, SIT_ORIENTATION_HORIZONTAL,
                                    MAX (height, child_scroll_height),
                                    &child_scroll_width, NULL, NULL, NULL);
              else
                sit_widget_measure (priv->child, SIT_ORIENTATION_HORIZONTAL,
                                    MAX (height, child_scroll_height),
                                    NULL, &child_scroll_width, NULL, NULL);

              if (priv->vscrollbar_policy == SIT_POLICY_AUTOMATIC)
                {
                  /* Does the content width fit the allocation width ? */
                  priv->hscrollbar_visible = child_scroll_width > width;

                  /* Does the content height fit the allocation with minus a possible scrollbar ? */
                  priv->vscrollbar_visible = child_scroll_height > height -
                    (priv->hscrollbar_visible && !priv->use_indicators ? sb_height : 0);

                  /* Now that we've guessed the vscrollbar, does the content width fit
                   * the possible new allocation width ?
                   */
                  priv->hscrollbar_visible = child_scroll_width > width -
                    (priv->vscrollbar_visible && !priv->use_indicators ? sb_width : 0);

                  /* Now that we've guessed the hscrollbar, does the content height fit
                   * the possible new allocation height ?
                   */
                  priv->vscrollbar_visible = child_scroll_height > height -
                    (priv->hscrollbar_visible && !priv->use_indicators ? sb_height : 0);
                }
              else /* priv->vscrollbar_policy != SIT_POLICY_AUTOMATIC */
                {
                  priv->vscrollbar_visible = policy_may_be_visible (priv->vscrollbar_policy);
                  priv->hscrollbar_visible = child_scroll_width > width -
                    (priv->vscrollbar_visible && !priv->use_indicators ? sb_width : 0);
                }
            }
          else /* priv->hscrollbar_policy != SIT_POLICY_AUTOMATIC */
            {
              priv->hscrollbar_visible = policy_may_be_visible (priv->hscrollbar_policy);

              if (priv->vscrollbar_policy == SIT_POLICY_AUTOMATIC)
                priv->vscrollbar_visible = child_scroll_height > height -
                  (priv->hscrollbar_visible && !priv->use_indicators ? sb_height : 0);
              else
                priv->vscrollbar_visible = policy_may_be_visible (priv->vscrollbar_policy);
            }
        }

      /* Now after guessing scrollbar visibility; fall back on the allocation loop which
       * observes the adjustments to detect scrollbar visibility and also avoids
       * infinite recursion
       */
      do
        {
          previous_hvis = priv->hscrollbar_visible;
          previous_vvis = priv->vscrollbar_visible;

          sit_scrolled_window_allocate_child (scrolled_window, width, height);

          /* Explicitly force scrollbar visibility checks.
           *
           * Since we make a guess above, the child might not decide to update the adjustments
           * if they logically did not change since the last configuration
           *
           * These will update priv->hscrollbar_visible and priv->vscrollbar_visible.
           */
          sit_scrolled_window_update_scrollbar_visibility_flags (scrolled_window,
                                                                 priv->hscrollbar);

          sit_scrolled_window_update_scrollbar_visibility_flags (scrolled_window,
                                                                 priv->vscrollbar);

          /* If, after the first iteration, the hscrollbar and the
           * vscrollbar flip visibility... or if one of the scrollbars flip
           * on each iteration indefinitely/infinitely, then we just need both
           * at this size.
           */
          if ((count &&
               previous_hvis != priv->hscrollbar_visible &&
               previous_vvis != priv->vscrollbar_visible) || count > 3)
            {
              priv->hscrollbar_visible = TRUE;
              priv->vscrollbar_visible = TRUE;

              sit_scrolled_window_allocate_child (scrolled_window, width, height);

              break;
            }

          count++;
        }
      while (previous_hvis != priv->hscrollbar_visible ||
             previous_vvis != priv->vscrollbar_visible);
    }
  else
    {
      priv->hscrollbar_visible = priv->hscrollbar_policy == SIT_POLICY_ALWAYS;
      priv->vscrollbar_visible = priv->vscrollbar_policy == SIT_POLICY_ALWAYS;
    }

  sit_widget_set_child_visible (priv->hscrollbar, priv->hscrollbar_visible);
  if (priv->hscrollbar_visible)
    {
      sit_scrolled_window_allocate_scrollbar (scrolled_window,
                                              priv->hscrollbar,
                                              &child_allocation);
      sit_widget_size_allocate (priv->hscrollbar, &child_allocation, -1);
    }

  sit_widget_set_child_visible (priv->vscrollbar, priv->vscrollbar_visible);
  if (priv->vscrollbar_visible)
    {
      sit_scrolled_window_allocate_scrollbar (scrolled_window,
                                              priv->vscrollbar,
                                              &child_allocation);
      sit_widget_size_allocate (priv->vscrollbar, &child_allocation, -1);
    }

  sit_scrolled_window_check_attach_pan_gesture (scrolled_window);
}

static void
sit_scrolled_window_measure (SitWidget      *widget,
                             SitOrientation  orientation,
                             int             for_size,
                             int            *minimum_size,
                             int            *natural_size,
                             int            *minimum_baseline,
                             int            *natural_baseline)
{
  SitScrolledWindow *scrolled_window = SIT_SCROLLED_WINDOW (widget);
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);
  int minimum_req = 0, natural_req = 0;
  SitBorder sborder = { 0 };
  gboolean need_child_size = FALSE;

  if (priv->child)
    sit_scrollable_get_border (SIT_SCROLLABLE (priv->child), &sborder);

  /*
   * First collect the child requisition, if we want to.
   */
  if (orientation == SIT_ORIENTATION_VERTICAL)
    need_child_size = priv->propagate_natural_height || priv->vscrollbar_policy == SIT_POLICY_NEVER;
  else
    need_child_size = priv->propagate_natural_width || priv->hscrollbar_policy == SIT_POLICY_NEVER;

  if (priv->child && sit_widget_get_visible (priv->child) && need_child_size)
    {
      int min_child_size, nat_child_size;
      int child_for_size = -1;

      /* We can pass on the requested size if we have a scrollbar policy that prevents scrolling in that direction */
      if (for_size != -1 &&
          ((orientation == SIT_ORIENTATION_VERTICAL && priv->hscrollbar_policy == SIT_POLICY_NEVER)
           || (orientation == SIT_ORIENTATION_HORIZONTAL && priv->vscrollbar_policy == SIT_POLICY_NEVER)))
        {
          child_for_size = for_size;

          /* If the other scrollbar is always visible and not an overlay scrollbar we must subtract it from the measure */
          if (orientation == SIT_ORIENTATION_VERTICAL && !priv->use_indicators && priv->vscrollbar_policy == SIT_POLICY_ALWAYS)
            {
              int min_scrollbar_width;

              sit_widget_measure (priv->vscrollbar, SIT_ORIENTATION_HORIZONTAL, -1,
                                  &min_scrollbar_width, NULL,
                                  NULL, NULL);

              child_for_size = MAX (0, child_for_size - min_scrollbar_width);
            }
          if (orientation == SIT_ORIENTATION_HORIZONTAL && !priv->use_indicators && priv->hscrollbar_policy == SIT_POLICY_ALWAYS)
            {
              int min_scrollbar_height;

              sit_widget_measure (priv->hscrollbar, SIT_ORIENTATION_VERTICAL, -1,
                              &min_scrollbar_height, NULL,
                              NULL, NULL);

              child_for_size = MAX (0, child_for_size - min_scrollbar_height);
            }
        }

      sit_widget_measure (priv->child, orientation, child_for_size,
                          &min_child_size, &nat_child_size,
                          NULL, NULL);

      if (orientation == SIT_ORIENTATION_HORIZONTAL)
        {
          if (priv->propagate_natural_width)
            natural_req += nat_child_size;

          if (priv->hscrollbar_policy == SIT_POLICY_NEVER)
            {
              minimum_req += min_child_size;
            }
          else
            {
              int min = priv->min_content_width >= 0 ? priv->min_content_width : 0;
              int max = priv->max_content_width >= 0 ? priv->max_content_width : G_MAXINT;

              minimum_req = CLAMP (minimum_req, min, max);
              natural_req = CLAMP (natural_req, min, max);
            }
        }
      else /* SIT_ORIENTATION_VERTICAL */
        {
          if (priv->propagate_natural_height)
            natural_req += nat_child_size;

          if (priv->vscrollbar_policy == SIT_POLICY_NEVER)
            {
              minimum_req += min_child_size;
            }
          else
            {
              int min = priv->min_content_height >= 0 ? priv->min_content_height : 0;
              int max = priv->max_content_height >= 0 ? priv->max_content_height : G_MAXINT;

              minimum_req = CLAMP (minimum_req, min, max);
              natural_req = CLAMP (natural_req, min, max);
            }
        }
    }
  else
    {
      if (orientation == SIT_ORIENTATION_HORIZONTAL)
        minimum_req = MAX (0, priv->min_content_width);
      else
        minimum_req = MAX (0, priv->min_content_height);
    }

  /* Ensure we make requests with natural size >= minimum size */
  natural_req = MAX (minimum_req, natural_req);

  /*
   * Now add to the requisition any additional space for surrounding scrollbars
   * and the special scrollable border.
   */
  if (orientation == SIT_ORIENTATION_HORIZONTAL && policy_may_be_visible (priv->hscrollbar_policy))
    {
      int min_scrollbar_width, nat_scrollbar_width;

      sit_widget_measure (priv->hscrollbar, SIT_ORIENTATION_HORIZONTAL, -1,
                          &min_scrollbar_width, &nat_scrollbar_width,
                          NULL, NULL);
      minimum_req = MAX (minimum_req, min_scrollbar_width + sborder.left + sborder.right);
      natural_req = MAX (natural_req, nat_scrollbar_width + sborder.left + sborder.right);
    }
  else if (orientation == SIT_ORIENTATION_VERTICAL && policy_may_be_visible (priv->vscrollbar_policy))
    {
      int min_scrollbar_height, nat_scrollbar_height;

      sit_widget_measure (priv->vscrollbar, SIT_ORIENTATION_VERTICAL, -1,
                          &min_scrollbar_height, &nat_scrollbar_height,
                          NULL, NULL);
      minimum_req = MAX (minimum_req, min_scrollbar_height + sborder.top + sborder.bottom);
      natural_req = MAX (natural_req, nat_scrollbar_height + sborder.top + sborder.bottom);
    }

  if (!priv->use_indicators)
    {
      if (orientation == SIT_ORIENTATION_VERTICAL && priv->hscrollbar_policy == SIT_POLICY_ALWAYS)
        {
          int min_scrollbar_height, nat_scrollbar_height;

          sit_widget_measure (priv->hscrollbar, SIT_ORIENTATION_VERTICAL, -1,
                              &min_scrollbar_height, &nat_scrollbar_height,
                              NULL, NULL);

          minimum_req += min_scrollbar_height;
          natural_req += nat_scrollbar_height;
        }
      else if (orientation == SIT_ORIENTATION_HORIZONTAL && priv->vscrollbar_policy == SIT_POLICY_ALWAYS)
        {
          int min_scrollbar_width, nat_scrollbar_width;

          sit_widget_measure (priv->vscrollbar, SIT_ORIENTATION_HORIZONTAL, -1,
                              &min_scrollbar_width, &nat_scrollbar_width,
                              NULL, NULL);
          minimum_req += min_scrollbar_width;
          natural_req += nat_scrollbar_width;
        }
    }

  *minimum_size = minimum_req;
  *natural_size = natural_req;
}

static void
sit_scrolled_window_snapshot_scrollbars_junction (SitScrolledWindow *scrolled_window,
                                                  SitSnapshot       *snapshot)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);
  graphene_rect_t hscr_bounds, vscr_bounds;
  SitCssStyle *style;
  SitCssBoxes boxes;

  if (!sit_widget_compute_bounds (SIT_WIDGET (priv->hscrollbar), SIT_WIDGET (scrolled_window), &hscr_bounds))
    return;

  if (!sit_widget_compute_bounds (SIT_WIDGET (priv->vscrollbar), SIT_WIDGET (scrolled_window), &vscr_bounds))
    return;

  style = sit_css_node_get_style (priv->junction_node);

  sit_css_boxes_init_border_box (&boxes, style,
                                 vscr_bounds.origin.x, hscr_bounds.origin.y,
                                 vscr_bounds.size.width, hscr_bounds.size.height);

  sit_css_style_snapshot_background (&boxes, snapshot);
  sit_css_style_snapshot_border (&boxes, snapshot);
}

static void
sit_scrolled_window_snapshot_overshoot (SitScrolledWindow *scrolled_window,
                                        SitSnapshot       *snapshot)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);
  int overshoot_x, overshoot_y;
  SitCssStyle *style;
  SitRectangle rect;
  SitCssBoxes boxes;

  if (!_sit_scrolled_window_get_overshoot (scrolled_window, &overshoot_x, &overshoot_y))
    return;

  sit_scrolled_window_inner_allocation (scrolled_window, &rect);

  overshoot_x = CLAMP (overshoot_x, - MAX_OVERSHOOT_DISTANCE, MAX_OVERSHOOT_DISTANCE);
  overshoot_y = CLAMP (overshoot_y, - MAX_OVERSHOOT_DISTANCE, MAX_OVERSHOOT_DISTANCE);

  if (overshoot_x > 0)
    {
      style = sit_css_node_get_style (priv->overshoot_node[SIT_POS_RIGHT]);
      sit_css_boxes_init_border_box (&boxes, style,
                                     rect.x + rect.width - overshoot_x, rect.y, overshoot_x, rect.height);
      sit_css_style_snapshot_background (&boxes, snapshot);
      sit_css_style_snapshot_border (&boxes, snapshot);
    }
  else if (overshoot_x < 0)
    {
      style = sit_css_node_get_style (priv->overshoot_node[SIT_POS_LEFT]);
      sit_css_boxes_init_border_box (&boxes, style,
                                     rect.x, rect.y, -overshoot_x, rect.height);
      sit_css_style_snapshot_background (&boxes, snapshot);
      sit_css_style_snapshot_border (&boxes, snapshot);
    }

  if (overshoot_y > 0)
    {
      style = sit_css_node_get_style (priv->overshoot_node[SIT_POS_BOTTOM]);
      sit_css_boxes_init_border_box (&boxes, style,
                                     rect.x, rect.y + rect.height - overshoot_y, rect.width, overshoot_y);
      sit_css_style_snapshot_background (&boxes, snapshot);
      sit_css_style_snapshot_border (&boxes, snapshot);
    }
  else if (overshoot_y < 0)
    {
      style = sit_css_node_get_style (priv->overshoot_node[SIT_POS_TOP]);
      sit_css_boxes_init_border_box (&boxes, style,
                                     rect.x, rect.y, rect.width, -overshoot_y);
      sit_css_style_snapshot_background (&boxes, snapshot);
      sit_css_style_snapshot_border (&boxes, snapshot);
    }
}

static void
sit_scrolled_window_snapshot_undershoot (SitScrolledWindow *scrolled_window,
                                         SitSnapshot       *snapshot)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);
  SitCssStyle *style;
  SitRectangle rect;
  SitAdjustment *adj;
  SitCssBoxes boxes;

  sit_scrolled_window_inner_allocation (scrolled_window, &rect);

  adj = sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->hscrollbar));
  if (sit_adjustment_get_value (adj) < sit_adjustment_get_upper (adj) - sit_adjustment_get_page_size (adj))
    {
      style = sit_css_node_get_style (priv->undershoot_node[SIT_POS_RIGHT]);
      sit_css_boxes_init_border_box (&boxes, style,
                                     rect.x + rect.width - UNDERSHOOT_SIZE, rect.y, UNDERSHOOT_SIZE, rect.height);
      sit_css_style_snapshot_background (&boxes, snapshot);
      sit_css_style_snapshot_border (&boxes, snapshot);
    }
  if (sit_adjustment_get_value (adj) > sit_adjustment_get_lower (adj))
    {
      style = sit_css_node_get_style (priv->undershoot_node[SIT_POS_LEFT]);
      sit_css_boxes_init_border_box (&boxes, style,
                                     rect.x, rect.y, UNDERSHOOT_SIZE, rect.height);
      sit_css_style_snapshot_background (&boxes, snapshot);
      sit_css_style_snapshot_border (&boxes, snapshot);
    }

  adj = sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->vscrollbar));
  if (sit_adjustment_get_value (adj) < sit_adjustment_get_upper (adj) - sit_adjustment_get_page_size (adj))
    {
      style = sit_css_node_get_style (priv->undershoot_node[SIT_POS_BOTTOM]);
      sit_css_boxes_init_border_box (&boxes, style,
                                     rect.x, rect.y + rect.height - UNDERSHOOT_SIZE, rect.width, UNDERSHOOT_SIZE);
      sit_css_style_snapshot_background (&boxes, snapshot);
      sit_css_style_snapshot_border (&boxes, snapshot);
    }
  if (sit_adjustment_get_value (adj) > sit_adjustment_get_lower (adj))
    {
      style = sit_css_node_get_style (priv->undershoot_node[SIT_POS_TOP]);
      sit_css_boxes_init_border_box (&boxes, style,
                                     rect.x, rect.y, rect.width, UNDERSHOOT_SIZE);
      sit_css_style_snapshot_background (&boxes, snapshot);
      sit_css_style_snapshot_border (&boxes, snapshot);
    }
}

static void
sit_scrolled_window_init (SitScrolledWindow *scrolled_window)
{
  SitWidget *widget = SIT_WIDGET (scrolled_window);
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);
  SitEventController *controller;
  SitCssNode *widget_node;
  GQuark classes[4] = {
    g_quark_from_static_string ("left"),
    g_quark_from_static_string ("right"),
    g_quark_from_static_string ("top"),
    g_quark_from_static_string ("bottom"),
  };
  int i;

  sit_widget_set_focusable (widget, TRUE);

  /* Instantiated by sit_scrolled_window_set_[hv]adjustment
   * which are both construct properties
   */
  priv->hscrollbar = NULL;
  priv->vscrollbar = NULL;
  priv->hscrollbar_policy = SIT_POLICY_AUTOMATIC;
  priv->vscrollbar_policy = SIT_POLICY_AUTOMATIC;
  priv->hscrollbar_visible = FALSE;
  priv->vscrollbar_visible = FALSE;
  priv->focus_out = FALSE;
  priv->auto_added_viewport = FALSE;
  priv->window_placement = SIT_CORNER_TOP_LEFT;
  priv->min_content_width = -1;
  priv->min_content_height = -1;
  priv->max_content_width = -1;
  priv->max_content_height = -1;

  priv->overlay_scrolling = TRUE;

  priv->drag_gesture = sit_gesture_drag_new ();
  sit_gesture_single_set_touch_only (SIT_GESTURE_SINGLE (priv->drag_gesture), TRUE);
  g_signal_connect_swapped (priv->drag_gesture, "drag-begin",
                            G_CALLBACK (scrolled_window_drag_begin_cb),
                            scrolled_window);
  g_signal_connect_swapped (priv->drag_gesture, "drag-update",
                            G_CALLBACK (scrolled_window_drag_update_cb),
                            scrolled_window);
  sit_widget_add_controller (widget, SIT_EVENT_CONTROLLER (priv->drag_gesture));

  priv->pan_gesture = sit_gesture_pan_new (SIT_ORIENTATION_VERTICAL);
  sit_gesture_single_set_touch_only (SIT_GESTURE_SINGLE (priv->pan_gesture), TRUE);
  sit_widget_add_controller (widget, SIT_EVENT_CONTROLLER (priv->pan_gesture));
  sit_gesture_group (priv->pan_gesture, priv->drag_gesture);

  priv->swipe_gesture = sit_gesture_swipe_new ();
  sit_gesture_single_set_touch_only (SIT_GESTURE_SINGLE (priv->swipe_gesture), TRUE);
  g_signal_connect_swapped (priv->swipe_gesture, "swipe",
                            G_CALLBACK (scrolled_window_swipe_cb),
                            scrolled_window);
  sit_widget_add_controller (widget, SIT_EVENT_CONTROLLER (priv->swipe_gesture));
  sit_gesture_group (priv->swipe_gesture, priv->drag_gesture);

  priv->long_press_gesture = sit_gesture_long_press_new ();
  sit_gesture_single_set_touch_only (SIT_GESTURE_SINGLE (priv->long_press_gesture), TRUE);
  g_signal_connect_swapped (priv->long_press_gesture, "pressed",
                            G_CALLBACK (scrolled_window_long_press_cb),
                            scrolled_window);
  g_signal_connect_swapped (priv->long_press_gesture, "cancelled",
                            G_CALLBACK (scrolled_window_long_press_cancelled_cb),
                            scrolled_window);
  sit_widget_add_controller (widget, SIT_EVENT_CONTROLLER (priv->long_press_gesture));
  sit_gesture_group (priv->long_press_gesture, priv->drag_gesture);

  sit_scrolled_window_set_kinetic_scrolling (scrolled_window, TRUE);

  controller = sit_event_controller_motion_new ();
  sit_event_controller_set_propagation_phase (controller, SIT_PHASE_CAPTURE);
  g_signal_connect (controller, "motion",
                    G_CALLBACK (captured_motion), scrolled_window);
  sit_widget_add_controller (widget, controller);

  widget_node = sit_widget_get_css_node (widget);
  for (i = 0; i < 4; i++)
    {
      priv->overshoot_node[i] = sit_css_node_new ();
      sit_css_node_set_name (priv->overshoot_node[i], g_quark_from_static_string ("overshoot"));
      sit_css_node_add_class (priv->overshoot_node[i], classes[i]);
      sit_css_node_set_parent (priv->overshoot_node[i], widget_node);
      sit_css_node_set_state (priv->overshoot_node[i], sit_css_node_get_state (widget_node));
      g_object_unref (priv->overshoot_node[i]);

      priv->undershoot_node[i] = sit_css_node_new ();
      sit_css_node_set_name (priv->undershoot_node[i], g_quark_from_static_string ("undershoot"));
      sit_css_node_add_class (priv->undershoot_node[i], classes[i]);
      sit_css_node_set_parent (priv->undershoot_node[i], widget_node);
      sit_css_node_set_state (priv->undershoot_node[i], sit_css_node_get_state (widget_node));
      g_object_unref (priv->undershoot_node[i]);
    }

  sit_scrolled_window_update_use_indicators (scrolled_window);

  priv->junction_node = sit_css_node_new ();
  sit_css_node_set_name (priv->junction_node, g_quark_from_static_string ("junction"));
  sit_css_node_set_parent (priv->junction_node, widget_node);
  sit_css_node_set_state (priv->junction_node, sit_css_node_get_state (widget_node));
  g_object_unref (priv->junction_node);

  controller = sit_event_controller_scroll_new (SIT_EVENT_CONTROLLER_SCROLL_BOTH_AXES |
                                                SIT_EVENT_CONTROLLER_SCROLL_KINETIC);
  g_signal_connect (controller, "scroll-begin",
                    G_CALLBACK (scroll_controller_scroll_begin), scrolled_window);
  g_signal_connect (controller, "scroll",
                    G_CALLBACK (scroll_controller_scroll), scrolled_window);
  g_signal_connect (controller, "scroll-end",
                    G_CALLBACK (scroll_controller_scroll_end), scrolled_window);
  sit_widget_add_controller (widget, controller);

  controller = sit_event_controller_scroll_new (SIT_EVENT_CONTROLLER_SCROLL_BOTH_AXES |
                                                SIT_EVENT_CONTROLLER_SCROLL_KINETIC);
  sit_event_controller_set_propagation_phase (controller, SIT_PHASE_CAPTURE);
  g_signal_connect (controller, "scroll-begin",
                    G_CALLBACK (stop_kinetic_scrolling_cb), scrolled_window);
  g_signal_connect (controller, "scroll",
                    G_CALLBACK (captured_scroll_cb), scrolled_window);
  g_signal_connect (controller, "decelerate",
                    G_CALLBACK (scroll_controller_decelerate), scrolled_window);
  sit_widget_add_controller (widget, controller);

  controller = sit_event_controller_motion_new ();
  g_signal_connect (controller, "leave",
                    G_CALLBACK (motion_controller_leave), scrolled_window);
  sit_widget_add_controller (widget, controller);
}

/**
 * sit_scrolled_window_new:
 *
 * Creates a new scrolled window.
 *
 * Returns: a new scrolled window
 */
SitWidget *
sit_scrolled_window_new (void)
{
  return g_object_new (SIT_TYPE_SCROLLED_WINDOW, NULL);
}

/**
 * sit_scrolled_window_set_hadjustment:
 * @scrolled_window: a `SitScrolledWindow`
 * @hadjustment: (nullable): the `SitAdjustment` to use, or %NULL to create a new one
 *
 * Sets the `SitAdjustment` for the horizontal scrollbar.
 */
void
sit_scrolled_window_set_hadjustment (SitScrolledWindow *scrolled_window,
                                     SitAdjustment     *hadjustment)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  g_return_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window));

  if (hadjustment)
    g_return_if_fail (SIT_IS_ADJUSTMENT (hadjustment));
  else
    hadjustment = (SitAdjustment*) g_object_new (SIT_TYPE_ADJUSTMENT, NULL);

  if (!priv->hscrollbar)
    {
      priv->hscrollbar = sit_scrollbar_new (SIT_ORIENTATION_HORIZONTAL, hadjustment);

      sit_widget_insert_before (priv->hscrollbar, SIT_WIDGET (scrolled_window), priv->vscrollbar);
      update_scrollbar_positions (scrolled_window);
    }
  else
    {
      SitAdjustment *old_adjustment;

      old_adjustment = sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->hscrollbar));
      if (old_adjustment == hadjustment)
        return;

      g_signal_handlers_disconnect_by_func (old_adjustment,
                                            sit_scrolled_window_adjustment_changed,
                                            scrolled_window);
      g_signal_handlers_disconnect_by_func (old_adjustment,
                                            sit_scrolled_window_adjustment_value_changed,
                                            scrolled_window);

      sit_adjustment_enable_animation (old_adjustment, NULL, 0);
      sit_scrollbar_set_adjustment (SIT_SCROLLBAR (priv->hscrollbar), hadjustment);
    }

  hadjustment = sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->hscrollbar));

  g_signal_connect (hadjustment,
                    "changed",
                    G_CALLBACK (sit_scrolled_window_adjustment_changed),
                    scrolled_window);
  g_signal_connect (hadjustment,
                    "value-changed",
                    G_CALLBACK (sit_scrolled_window_adjustment_value_changed),
                    scrolled_window);

  sit_scrolled_window_adjustment_changed (hadjustment, scrolled_window);
  sit_scrolled_window_adjustment_value_changed (hadjustment, scrolled_window);

  if (priv->child)
    sit_scrollable_set_hadjustment (SIT_SCROLLABLE (priv->child), hadjustment);

  if (sit_widget_should_animate (SIT_WIDGET (scrolled_window)))
    sit_adjustment_enable_animation (hadjustment, sit_widget_get_frame_clock (SIT_WIDGET (scrolled_window)), ANIMATION_DURATION);

  g_object_notify_by_pspec (G_OBJECT (scrolled_window), properties[PROP_HADJUSTMENT]);
}

/**
 * sit_scrolled_window_set_vadjustment:
 * @scrolled_window: a `SitScrolledWindow`
 * @vadjustment: (nullable): the `SitAdjustment` to use, or %NULL to create a new one
 *
 * Sets the `SitAdjustment` for the vertical scrollbar.
 */
void
sit_scrolled_window_set_vadjustment (SitScrolledWindow *scrolled_window,
                                     SitAdjustment     *vadjustment)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  g_return_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window));

  if (vadjustment)
    g_return_if_fail (SIT_IS_ADJUSTMENT (vadjustment));
  else
    vadjustment = (SitAdjustment*) g_object_new (SIT_TYPE_ADJUSTMENT, NULL);

  if (!priv->vscrollbar)
    {
      priv->vscrollbar = sit_scrollbar_new (SIT_ORIENTATION_VERTICAL, vadjustment);

      sit_widget_insert_after (priv->vscrollbar, SIT_WIDGET (scrolled_window), priv->hscrollbar);
      update_scrollbar_positions (scrolled_window);
    }
  else
    {
      SitAdjustment *old_adjustment;

      old_adjustment = sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->vscrollbar));
      if (old_adjustment == vadjustment)
        return;

      g_signal_handlers_disconnect_by_func (old_adjustment,
                                            sit_scrolled_window_adjustment_changed,
                                            scrolled_window);
      g_signal_handlers_disconnect_by_func (old_adjustment,
                                            sit_scrolled_window_adjustment_value_changed,
                                            scrolled_window);

      sit_adjustment_enable_animation (old_adjustment, NULL, 0);
      sit_scrollbar_set_adjustment (SIT_SCROLLBAR (priv->vscrollbar), vadjustment);
    }

  vadjustment = sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->vscrollbar));

  g_signal_connect (vadjustment,
                    "changed",
                    G_CALLBACK (sit_scrolled_window_adjustment_changed),
                    scrolled_window);
  g_signal_connect (vadjustment,
                    "value-changed",
                    G_CALLBACK (sit_scrolled_window_adjustment_value_changed),
                    scrolled_window);

  sit_scrolled_window_adjustment_changed (vadjustment, scrolled_window);
  sit_scrolled_window_adjustment_value_changed (vadjustment, scrolled_window);

  if (priv->child)
    sit_scrollable_set_vadjustment (SIT_SCROLLABLE (priv->child), vadjustment);

  if (sit_widget_should_animate (SIT_WIDGET (scrolled_window)))
    sit_adjustment_enable_animation (vadjustment, sit_widget_get_frame_clock (SIT_WIDGET (scrolled_window)), ANIMATION_DURATION);

  g_object_notify_by_pspec (G_OBJECT (scrolled_window), properties[PROP_VADJUSTMENT]);
}

/**
 * sit_scrolled_window_get_hadjustment:
 * @scrolled_window: a `SitScrolledWindow`
 *
 * Returns the horizontal scrollbar’s adjustment.
 *
 * This is the adjustment used to connect the horizontal scrollbar
 * to the child widget’s horizontal scroll functionality.
 *
 * Returns: (transfer none): the horizontal `SitAdjustment`
 */
SitAdjustment*
sit_scrolled_window_get_hadjustment (SitScrolledWindow *scrolled_window)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  g_return_val_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window), NULL);

  return sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->hscrollbar));
}

/**
 * sit_scrolled_window_get_vadjustment:
 * @scrolled_window: a `SitScrolledWindow`
 *
 * Returns the vertical scrollbar’s adjustment.
 *
 * This is the adjustment used to connect the vertical
 * scrollbar to the child widget’s vertical scroll functionality.
 *
 * Returns: (transfer none): the vertical `SitAdjustment`
 */
SitAdjustment*
sit_scrolled_window_get_vadjustment (SitScrolledWindow *scrolled_window)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  g_return_val_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window), NULL);

  return sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->vscrollbar));
}

/**
 * sit_scrolled_window_get_hscrollbar:
 * @scrolled_window: a `SitScrolledWindow`
 *
 * Returns the horizontal scrollbar of @scrolled_window.
 *
 * Returns: (transfer none): the horizontal scrollbar of the scrolled window.
 */
SitWidget*
sit_scrolled_window_get_hscrollbar (SitScrolledWindow *scrolled_window)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  g_return_val_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window), NULL);

  return priv->hscrollbar;
}

/**
 * sit_scrolled_window_get_vscrollbar:
 * @scrolled_window: a `SitScrolledWindow`
 *
 * Returns the vertical scrollbar of @scrolled_window.
 *
 * Returns: (transfer none): the vertical scrollbar of the scrolled window.
 */
SitWidget*
sit_scrolled_window_get_vscrollbar (SitScrolledWindow *scrolled_window)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  g_return_val_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window), NULL);

  return priv->vscrollbar;
}

/**
 * sit_scrolled_window_set_policy:
 * @scrolled_window: a `SitScrolledWindow`
 * @hscrollbar_policy: policy for horizontal bar
 * @vscrollbar_policy: policy for vertical bar
 *
 * Sets the scrollbar policy for the horizontal and vertical scrollbars.
 *
 * The policy determines when the scrollbar should appear; it is a value
 * from the [enum@Sit.PolicyType] enumeration. If %SIT_POLICY_ALWAYS, the
 * scrollbar is always present; if %SIT_POLICY_NEVER, the scrollbar is
 * never present; if %SIT_POLICY_AUTOMATIC, the scrollbar is present only
 * if needed (that is, if the slider part of the bar would be smaller
 * than the trough — the display is larger than the page size).
 */
void
sit_scrolled_window_set_policy (SitScrolledWindow *scrolled_window,
                                SitPolicyType      hscrollbar_policy,
                                SitPolicyType      vscrollbar_policy)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);
  GObject *object = G_OBJECT (scrolled_window);

  g_return_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window));

  if ((priv->hscrollbar_policy != hscrollbar_policy) ||
      (priv->vscrollbar_policy != vscrollbar_policy))
    {
      priv->hscrollbar_policy = hscrollbar_policy;
      priv->vscrollbar_policy = vscrollbar_policy;

      sit_widget_queue_resize (SIT_WIDGET (scrolled_window));

      g_object_notify_by_pspec (object, properties[PROP_HSCROLLBAR_POLICY]);
      g_object_notify_by_pspec (object, properties[PROP_VSCROLLBAR_POLICY]);
    }
}

/**
 * sit_scrolled_window_get_policy:
 * @scrolled_window: a `SitScrolledWindow`
 * @hscrollbar_policy: (out) (optional): location to store the policy
 *   for the horizontal scrollbar
 * @vscrollbar_policy: (out) (optional): location to store the policy
 *   for the vertical scrollbar
 *
 * Retrieves the current policy values for the horizontal and vertical
 * scrollbars.
 *
 * See [method@Sit.ScrolledWindow.set_policy].
 */
void
sit_scrolled_window_get_policy (SitScrolledWindow *scrolled_window,
                                SitPolicyType     *hscrollbar_policy,
                                SitPolicyType     *vscrollbar_policy)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  g_return_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window));

  if (hscrollbar_policy)
    *hscrollbar_policy = priv->hscrollbar_policy;
  if (vscrollbar_policy)
    *vscrollbar_policy = priv->vscrollbar_policy;
}

/**
 * sit_scrolled_window_set_placement: (set-property window-placement)
 * @scrolled_window: a `SitScrolledWindow`
 * @window_placement: position of the child window
 *
 * Sets the placement of the contents with respect to the scrollbars
 * for the scrolled window.
 *
 * The default is %SIT_CORNER_TOP_LEFT, meaning the child is
 * in the top left, with the scrollbars underneath and to the right.
 * Other values in [enum@Sit.CornerType] are %SIT_CORNER_TOP_RIGHT,
 * %SIT_CORNER_BOTTOM_LEFT, and %SIT_CORNER_BOTTOM_RIGHT.
 *
 * See also [method@Sit.ScrolledWindow.get_placement] and
 * [method@Sit.ScrolledWindow.unset_placement].
 */
void
sit_scrolled_window_set_placement (SitScrolledWindow *scrolled_window,
                                   SitCornerType      window_placement)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  g_return_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window));

  if (priv->window_placement != window_placement)
    {
      priv->window_placement = window_placement;
      update_scrollbar_positions (scrolled_window);

      sit_widget_queue_resize (SIT_WIDGET (scrolled_window));

      g_object_notify_by_pspec (G_OBJECT (scrolled_window), properties[PROP_WINDOW_PLACEMENT]);
    }
}

/**
 * sit_scrolled_window_get_placement: (get-property window-placement)
 * @scrolled_window: a `SitScrolledWindow`
 *
 * Gets the placement of the contents with respect to the scrollbars.
 *
 * Returns: the current placement value.
 */
SitCornerType
sit_scrolled_window_get_placement (SitScrolledWindow *scrolled_window)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  g_return_val_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window), SIT_CORNER_TOP_LEFT);

  return priv->window_placement;
}

/**
 * sit_scrolled_window_unset_placement:
 * @scrolled_window: a `SitScrolledWindow`
 *
 * Unsets the placement of the contents with respect to the scrollbars.
 *
 * If no window placement is set for a scrolled window,
 * it defaults to %SIT_CORNER_TOP_LEFT.
 */
void
sit_scrolled_window_unset_placement (SitScrolledWindow *scrolled_window)
{
  g_return_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window));

  sit_scrolled_window_set_placement (scrolled_window, SIT_CORNER_TOP_LEFT);
}

/**
 * sit_scrolled_window_set_has_frame:
 * @scrolled_window: a `SitScrolledWindow`
 * @has_frame: whether to draw a frame around scrolled window contents
 *
 * Changes the frame drawn around the contents of @scrolled_window.
 */
void
sit_scrolled_window_set_has_frame (SitScrolledWindow *scrolled_window,
                                   gboolean           has_frame)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  g_return_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window));

  if (priv->has_frame == !!has_frame)
    return;

  priv->has_frame = has_frame;

  if (has_frame)
    sit_widget_add_css_class (SIT_WIDGET (scrolled_window), "frame");
  else
    sit_widget_remove_css_class (SIT_WIDGET (scrolled_window), "frame");

  g_object_notify_by_pspec (G_OBJECT (scrolled_window), properties[PROP_HAS_FRAME]);
}

/**
 * sit_scrolled_window_get_has_frame:
 * @scrolled_window: a `SitScrolledWindow`
 *
 * Gets whether the scrolled window draws a frame.
 *
 * Returns: %TRUE if the @scrolled_window has a frame
 */
gboolean
sit_scrolled_window_get_has_frame (SitScrolledWindow *scrolled_window)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  g_return_val_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window), FALSE);

  return priv->has_frame;
}

/**
 * sit_scrolled_window_set_kinetic_scrolling:
 * @scrolled_window: a `SitScrolledWindow`
 * @kinetic_scrolling: %TRUE to enable kinetic scrolling
 *
 * Turns kinetic scrolling on or off.
 *
 * Kinetic scrolling only applies to devices with source
 * %SIT_SOURCE_TOUCHSCREEN.
 **/
void
sit_scrolled_window_set_kinetic_scrolling (SitScrolledWindow *scrolled_window,
                                           gboolean           kinetic_scrolling)
{
  SitPropagationPhase phase = SIT_PHASE_NONE;
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  g_return_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window));

  if (priv->kinetic_scrolling == kinetic_scrolling)
    return;

  priv->kinetic_scrolling = kinetic_scrolling;
  sit_scrolled_window_check_attach_pan_gesture (scrolled_window);

  if (priv->kinetic_scrolling)
    phase = SIT_PHASE_CAPTURE;
  else
    sit_scrolled_window_cancel_deceleration (scrolled_window);

  sit_event_controller_set_propagation_phase (SIT_EVENT_CONTROLLER (priv->drag_gesture), phase);
  sit_event_controller_set_propagation_phase (SIT_EVENT_CONTROLLER (priv->swipe_gesture), phase);
  sit_event_controller_set_propagation_phase (SIT_EVENT_CONTROLLER (priv->long_press_gesture), phase);
  sit_event_controller_set_propagation_phase (SIT_EVENT_CONTROLLER (priv->pan_gesture), phase);

  g_object_notify_by_pspec (G_OBJECT (scrolled_window), properties[PROP_KINETIC_SCROLLING]);
}

/**
 * sit_scrolled_window_get_kinetic_scrolling:
 * @scrolled_window: a `SitScrolledWindow`
 *
 * Returns the specified kinetic scrolling behavior.
 *
 * Returns: the scrolling behavior flags.
 */
gboolean
sit_scrolled_window_get_kinetic_scrolling (SitScrolledWindow *scrolled_window)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  g_return_val_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window), FALSE);

  return priv->kinetic_scrolling;
}

static void
sit_scrolled_window_dispose (GObject *object)
{
  SitScrolledWindow *self = SIT_SCROLLED_WINDOW (object);
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (self);

  g_clear_pointer (&priv->child, sit_widget_unparent);

  remove_indicator (self, &priv->hindicator);
  remove_indicator (self, &priv->vindicator);

  if (priv->hscrollbar)
    {
      SitAdjustment *hadjustment = sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->hscrollbar));

      g_signal_handlers_disconnect_by_data (hadjustment, self);
      g_signal_handlers_disconnect_by_data (hadjustment, &priv->hindicator);

      sit_widget_unparent (priv->hscrollbar);
      priv->hscrollbar = NULL;
    }

  if (priv->vscrollbar)
    {
      SitAdjustment *vadjustment = sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->vscrollbar));

      g_signal_handlers_disconnect_by_data (vadjustment, self);
      g_signal_handlers_disconnect_by_data (vadjustment, &priv->vindicator);

      sit_widget_unparent (priv->vscrollbar);
      priv->vscrollbar = NULL;
    }

  if (priv->deceleration_id)
    {
      sit_widget_remove_tick_callback (SIT_WIDGET (self), priv->deceleration_id);
      priv->deceleration_id = 0;
    }

  g_clear_pointer (&priv->hscrolling, sit_kinetic_scrolling_free);
  g_clear_pointer (&priv->vscrolling, sit_kinetic_scrolling_free);
  g_clear_handle_id (&priv->scroll_events_overshoot_id, g_source_remove);

  G_OBJECT_CLASS (sit_scrolled_window_parent_class)->dispose (object);
}

static void
sit_scrolled_window_set_property (GObject      *object,
                                  guint         prop_id,
                                  const GValue *value,
                                  GParamSpec   *pspec)
{
  SitScrolledWindow *scrolled_window = SIT_SCROLLED_WINDOW (object);
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  switch (prop_id)
    {
    case PROP_HADJUSTMENT:
      sit_scrolled_window_set_hadjustment (scrolled_window,
                                           g_value_get_object (value));
      break;
    case PROP_VADJUSTMENT:
      sit_scrolled_window_set_vadjustment (scrolled_window,
                                           g_value_get_object (value));
      break;
    case PROP_HSCROLLBAR_POLICY:
      sit_scrolled_window_set_policy (scrolled_window,
                                      g_value_get_enum (value),
                                      priv->vscrollbar_policy);
      break;
    case PROP_VSCROLLBAR_POLICY:
      sit_scrolled_window_set_policy (scrolled_window,
                                      priv->hscrollbar_policy,
                                      g_value_get_enum (value));
      break;
    case PROP_WINDOW_PLACEMENT:
      sit_scrolled_window_set_placement (scrolled_window,
                                         g_value_get_enum (value));
      break;
    case PROP_HAS_FRAME:
      sit_scrolled_window_set_has_frame (scrolled_window,
                                         g_value_get_boolean (value));
      break;
    case PROP_MIN_CONTENT_WIDTH:
      sit_scrolled_window_set_min_content_width (scrolled_window,
                                                 g_value_get_int (value));
      break;
    case PROP_MIN_CONTENT_HEIGHT:
      sit_scrolled_window_set_min_content_height (scrolled_window,
                                                  g_value_get_int (value));
      break;
    case PROP_KINETIC_SCROLLING:
      sit_scrolled_window_set_kinetic_scrolling (scrolled_window,
                                                 g_value_get_boolean (value));
      break;
    case PROP_OVERLAY_SCROLLING:
      sit_scrolled_window_set_overlay_scrolling (scrolled_window,
                                                 g_value_get_boolean (value));
      break;
    case PROP_MAX_CONTENT_WIDTH:
      sit_scrolled_window_set_max_content_width (scrolled_window,
                                                 g_value_get_int (value));
      break;
    case PROP_MAX_CONTENT_HEIGHT:
      sit_scrolled_window_set_max_content_height (scrolled_window,
                                                  g_value_get_int (value));
      break;
    case PROP_PROPAGATE_NATURAL_WIDTH:
      sit_scrolled_window_set_propagate_natural_width (scrolled_window,
                                                       g_value_get_boolean (value));
      break;
    case PROP_PROPAGATE_NATURAL_HEIGHT:
      sit_scrolled_window_set_propagate_natural_height (scrolled_window,
                                                       g_value_get_boolean (value));
      break;
    case PROP_CHILD:
      sit_scrolled_window_set_child (scrolled_window, g_value_get_object (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_scrolled_window_get_property (GObject    *object,
                                  guint       prop_id,
                                  GValue     *value,
                                  GParamSpec *pspec)
{
  SitScrolledWindow *scrolled_window = SIT_SCROLLED_WINDOW (object);
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  switch (prop_id)
    {
    case PROP_HADJUSTMENT:
      g_value_set_object (value,
                          G_OBJECT (sit_scrolled_window_get_hadjustment (scrolled_window)));
      break;
    case PROP_VADJUSTMENT:
      g_value_set_object (value,
                          G_OBJECT (sit_scrolled_window_get_vadjustment (scrolled_window)));
      break;
    case PROP_WINDOW_PLACEMENT:
      g_value_set_enum (value, priv->window_placement);
      break;
    case PROP_HAS_FRAME:
      g_value_set_boolean (value, priv->has_frame);
      break;
    case PROP_HSCROLLBAR_POLICY:
      g_value_set_enum (value, priv->hscrollbar_policy);
      break;
    case PROP_VSCROLLBAR_POLICY:
      g_value_set_enum (value, priv->vscrollbar_policy);
      break;
    case PROP_MIN_CONTENT_WIDTH:
      g_value_set_int (value, priv->min_content_width);
      break;
    case PROP_MIN_CONTENT_HEIGHT:
      g_value_set_int (value, priv->min_content_height);
      break;
    case PROP_KINETIC_SCROLLING:
      g_value_set_boolean (value, priv->kinetic_scrolling);
      break;
    case PROP_OVERLAY_SCROLLING:
      g_value_set_boolean (value, priv->overlay_scrolling);
      break;
    case PROP_MAX_CONTENT_WIDTH:
      g_value_set_int (value, priv->max_content_width);
      break;
    case PROP_MAX_CONTENT_HEIGHT:
      g_value_set_int (value, priv->max_content_height);
      break;
    case PROP_PROPAGATE_NATURAL_WIDTH:
      g_value_set_boolean (value, priv->propagate_natural_width);
      break;
    case PROP_PROPAGATE_NATURAL_HEIGHT:
      g_value_set_boolean (value, priv->propagate_natural_height);
      break;
    case PROP_CHILD:
      g_value_set_object (value, sit_scrolled_window_get_child (scrolled_window));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_scrolled_window_inner_allocation (SitScrolledWindow *scrolled_window,
                                      SitAllocation     *rect)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);
  SitBorder border = { 0 };

  sit_scrolled_window_relative_allocation (scrolled_window, rect);
  rect->x = 0;
  rect->y = 0;
  if (priv->child && sit_scrollable_get_border (SIT_SCROLLABLE (priv->child), &border))
    {
      rect->x += border.left;
      rect->y += border.top;
      rect->width -= border.left + border.right;
      rect->height -= border.top + border.bottom;
    }
}

static void
sit_scrolled_window_snapshot (SitWidget   *widget,
                              SitSnapshot *snapshot)
{
  SitScrolledWindow *scrolled_window = SIT_SCROLLED_WINDOW (widget);
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  if (priv->hscrollbar_visible &&
      priv->vscrollbar_visible &&
      !priv->use_indicators)
    sit_scrolled_window_snapshot_scrollbars_junction (scrolled_window, snapshot);

  SIT_WIDGET_CLASS (sit_scrolled_window_parent_class)->snapshot (widget, snapshot);

  sit_scrolled_window_snapshot_undershoot (scrolled_window, snapshot);
  sit_scrolled_window_snapshot_overshoot (scrolled_window, snapshot);
}

static gboolean
sit_scrolled_window_scroll_child (SitScrolledWindow *scrolled_window,
                                  SitScrollType      scroll,
                                  gboolean           horizontal)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);
  SitAdjustment *adjustment = NULL;

  switch (scroll)
    {
    case SIT_SCROLL_STEP_UP:
      scroll = SIT_SCROLL_STEP_BACKWARD;
      horizontal = FALSE;
      break;
    case SIT_SCROLL_STEP_DOWN:
      scroll = SIT_SCROLL_STEP_FORWARD;
      horizontal = FALSE;
      break;
    case SIT_SCROLL_STEP_LEFT:
      scroll = SIT_SCROLL_STEP_BACKWARD;
      horizontal = TRUE;
      break;
    case SIT_SCROLL_STEP_RIGHT:
      scroll = SIT_SCROLL_STEP_FORWARD;
      horizontal = TRUE;
      break;
    case SIT_SCROLL_PAGE_UP:
      scroll = SIT_SCROLL_PAGE_BACKWARD;
      horizontal = FALSE;
      break;
    case SIT_SCROLL_PAGE_DOWN:
      scroll = SIT_SCROLL_PAGE_FORWARD;
      horizontal = FALSE;
      break;
    case SIT_SCROLL_PAGE_LEFT:
      scroll = SIT_SCROLL_STEP_BACKWARD;
      horizontal = TRUE;
      break;
    case SIT_SCROLL_PAGE_RIGHT:
      scroll = SIT_SCROLL_STEP_FORWARD;
      horizontal = TRUE;
      break;
    case SIT_SCROLL_STEP_BACKWARD:
    case SIT_SCROLL_STEP_FORWARD:
    case SIT_SCROLL_PAGE_BACKWARD:
    case SIT_SCROLL_PAGE_FORWARD:
    case SIT_SCROLL_START:
    case SIT_SCROLL_END:
      break;
    case SIT_SCROLL_NONE:
    case SIT_SCROLL_JUMP:
    default:
      g_warning ("Invalid scroll type %u for SitScrolledWindow::scroll-child", scroll);
      return FALSE;
    }

  if (horizontal)
    {
      if (may_hscroll (scrolled_window))
        adjustment = sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->hscrollbar));
      else
        return FALSE;
    }
  else
    {
      if (may_vscroll (scrolled_window))
        adjustment = sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->vscrollbar));
      else
        return FALSE;
    }

  if (adjustment)
    {
      double value = sit_adjustment_get_value (adjustment);

      switch (scroll)
        {
        case SIT_SCROLL_STEP_FORWARD:
          value += sit_adjustment_get_step_increment (adjustment);
          break;
        case SIT_SCROLL_STEP_BACKWARD:
          value -= sit_adjustment_get_step_increment (adjustment);
          break;
        case SIT_SCROLL_PAGE_FORWARD:
          value += sit_adjustment_get_page_increment (adjustment);
          break;
        case SIT_SCROLL_PAGE_BACKWARD:
          value -= sit_adjustment_get_page_increment (adjustment);
          break;
        case SIT_SCROLL_START:
          value = sit_adjustment_get_lower (adjustment);
          break;
        case SIT_SCROLL_END:
          value = sit_adjustment_get_upper (adjustment);
          break;
        case SIT_SCROLL_STEP_UP:
        case SIT_SCROLL_STEP_DOWN:
        case SIT_SCROLL_STEP_LEFT:
        case SIT_SCROLL_STEP_RIGHT:
        case SIT_SCROLL_PAGE_UP:
        case SIT_SCROLL_PAGE_DOWN:
        case SIT_SCROLL_PAGE_LEFT:
        case SIT_SCROLL_PAGE_RIGHT:
        case SIT_SCROLL_NONE:
        case SIT_SCROLL_JUMP:
        default:
          g_assert_not_reached ();
          break;
        }

      sit_adjustment_animate_to_value (adjustment, value);

      return TRUE;
    }

  return FALSE;
}

static void
sit_scrolled_window_move_focus_out (SitScrolledWindow *scrolled_window,
                                    SitDirectionType   direction_type)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);
  SitWidget *toplevel;

  /* Focus out of the scrolled window entirely. We do this by setting
   * a flag, then propagating the focus motion to the notebook.
   */
  toplevel = SIT_WIDGET (sit_widget_get_root (SIT_WIDGET (scrolled_window)));
  if (!SIT_IS_ROOT (toplevel))
    return;

  g_object_ref (scrolled_window);

  priv->focus_out = TRUE;
  g_signal_emit_by_name (toplevel, "move-focus", direction_type);
  priv->focus_out = FALSE;

  g_object_unref (scrolled_window);
}

static void
sit_scrolled_window_relative_allocation (SitScrolledWindow *scrolled_window,
                                         SitAllocation     *allocation)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);
  int sb_width;
  int sb_height;
  int width, height;

  g_return_if_fail (scrolled_window != NULL);
  g_return_if_fail (allocation != NULL);

  /* Get possible scrollbar dimensions */
  sit_widget_measure (priv->vscrollbar, SIT_ORIENTATION_HORIZONTAL, -1,
                      &sb_width, NULL, NULL, NULL);
  sit_widget_measure (priv->hscrollbar, SIT_ORIENTATION_VERTICAL, -1,
                      &sb_height, NULL, NULL, NULL);

  width = sit_widget_get_width (SIT_WIDGET (scrolled_window));
  height = sit_widget_get_height (SIT_WIDGET (scrolled_window));

  allocation->x = 0;
  allocation->y = 0;
  allocation->width = width;
  allocation->height = height;

  /* Subtract some things from our available allocation size */
  if (priv->vscrollbar_visible && !priv->use_indicators)
    {
      gboolean is_rtl;

      is_rtl = _sit_widget_get_direction (SIT_WIDGET (scrolled_window)) == SIT_TEXT_DIR_RTL;

      if ((!is_rtl &&
           (priv->window_placement == SIT_CORNER_TOP_RIGHT ||
            priv->window_placement == SIT_CORNER_BOTTOM_RIGHT)) ||
          (is_rtl &&
           (priv->window_placement == SIT_CORNER_TOP_LEFT ||
            priv->window_placement == SIT_CORNER_BOTTOM_LEFT)))
        allocation->x += sb_width;

      allocation->width = MAX (1, width - sb_width);
    }

  if (priv->hscrollbar_visible && !priv->use_indicators)
    {

      if (priv->window_placement == SIT_CORNER_BOTTOM_LEFT ||
          priv->window_placement == SIT_CORNER_BOTTOM_RIGHT)
        allocation->y += (sb_height);

      allocation->height = MAX (1, height - sb_height);
    }
}

static gboolean
_sit_scrolled_window_get_overshoot (SitScrolledWindow *scrolled_window,
                                    int               *overshoot_x,
                                    int               *overshoot_y)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);
  SitAdjustment *vadjustment, *hadjustment;
  double lower, upper, x, y;

  /* Vertical overshoot */
  vadjustment = sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->vscrollbar));
  lower = sit_adjustment_get_lower (vadjustment);
  upper = sit_adjustment_get_upper (vadjustment) -
    sit_adjustment_get_page_size (vadjustment);

  if (priv->unclamped_vadj_value < lower)
    y = priv->unclamped_vadj_value - lower;
  else if (priv->unclamped_vadj_value > upper)
    y = priv->unclamped_vadj_value - upper;
  else
    y = 0;

  /* Horizontal overshoot */
  hadjustment = sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->hscrollbar));
  lower = sit_adjustment_get_lower (hadjustment);
  upper = sit_adjustment_get_upper (hadjustment) -
    sit_adjustment_get_page_size (hadjustment);

  if (priv->unclamped_hadj_value < lower)
    x = priv->unclamped_hadj_value - lower;
  else if (priv->unclamped_hadj_value > upper)
    x = priv->unclamped_hadj_value - upper;
  else
    x = 0;

  if (overshoot_x)
    *overshoot_x = x;

  if (overshoot_y)
    *overshoot_y = y;

  return (x != 0 || y != 0);
}

static void
sit_scrolled_window_allocate_child (SitScrolledWindow   *swindow,
                                    int                  width,
                                    int                  height)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (swindow);
  SitWidget *widget = SIT_WIDGET (swindow);
  SitAllocation child_allocation;
  int sb_width;
  int sb_height;

  child_allocation = (SitAllocation) {0, 0, width, height};

  /* Get possible scrollbar dimensions */
  sit_widget_measure (priv->vscrollbar, SIT_ORIENTATION_HORIZONTAL, -1,
                      &sb_width, NULL, NULL, NULL);
  sit_widget_measure (priv->hscrollbar, SIT_ORIENTATION_VERTICAL, -1,
                      &sb_height, NULL, NULL, NULL);

  /* Subtract some things from our available allocation size */
  if (priv->vscrollbar_visible && !priv->use_indicators)
    {
      gboolean is_rtl;

      is_rtl = _sit_widget_get_direction (widget) == SIT_TEXT_DIR_RTL;

      if ((!is_rtl &&
           (priv->window_placement == SIT_CORNER_TOP_RIGHT ||
            priv->window_placement == SIT_CORNER_BOTTOM_RIGHT)) ||
          (is_rtl &&
           (priv->window_placement == SIT_CORNER_TOP_LEFT ||
            priv->window_placement == SIT_CORNER_BOTTOM_LEFT)))
        child_allocation.x += sb_width;

      child_allocation.width = MAX (1, child_allocation.width - sb_width);
    }

  if (priv->hscrollbar_visible && !priv->use_indicators)
    {

      if (priv->window_placement == SIT_CORNER_BOTTOM_LEFT ||
          priv->window_placement == SIT_CORNER_BOTTOM_RIGHT)
        child_allocation.y += (sb_height);

      child_allocation.height = MAX (1, child_allocation.height - sb_height);
    }

  sit_widget_size_allocate (priv->child, &child_allocation, -1);
}

static void
sit_scrolled_window_allocate_scrollbar (SitScrolledWindow *scrolled_window,
                                        SitWidget         *scrollbar,
                                        SitAllocation     *allocation)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);
  SitAllocation child_allocation, content_allocation;
  SitWidget *widget = SIT_WIDGET (scrolled_window);
  int sb_height, sb_width;
  gboolean is_top, is_start, ltr, is_left;

  sit_scrolled_window_inner_allocation (scrolled_window, &content_allocation);
  sit_widget_measure (priv->vscrollbar, SIT_ORIENTATION_HORIZONTAL, -1,
                      &sb_width, NULL, NULL, NULL);
  sit_widget_measure (priv->hscrollbar, SIT_ORIENTATION_VERTICAL, -1,
                      &sb_height, NULL, NULL, NULL);

  is_top = priv->window_placement == SIT_CORNER_TOP_LEFT ||
           priv->window_placement == SIT_CORNER_TOP_RIGHT;
  is_start = priv->window_placement == SIT_CORNER_TOP_LEFT ||
             priv->window_placement == SIT_CORNER_BOTTOM_LEFT;
  ltr = _sit_widget_get_direction (widget) != SIT_TEXT_DIR_RTL;
  is_left = ltr != is_start;

  if (scrollbar == priv->hscrollbar)
    {
      child_allocation.x = content_allocation.x;

      if (is_left &&
          priv->vscrollbar_visible &&
          !priv->use_indicators)
        {
          child_allocation.x += sb_height;
        }

      child_allocation.y = content_allocation.y;

      if (is_top)
        {
          child_allocation.y += content_allocation.height;

          if (priv->use_indicators)
            child_allocation.y -= sb_height;
        }

      child_allocation.width = content_allocation.width;
      child_allocation.height = sb_height;
    }
  else
    {
      g_assert (scrollbar == priv->vscrollbar);

      child_allocation.x = content_allocation.x;

      if (!is_left)
        {
          child_allocation.x += content_allocation.width;

          if (priv->use_indicators)
            child_allocation.x -= sb_width;
        }

      child_allocation.y = content_allocation.y;

      if (!is_top &&
          priv->hscrollbar_visible &&
          !priv->use_indicators)
        {
          child_allocation.y += sb_width;
        }

      child_allocation.width = sb_width;
      child_allocation.height = content_allocation.height;
    }

  *allocation = child_allocation;
}

static void
_sit_scrolled_window_set_adjustment_value (SitScrolledWindow *scrolled_window,
                                           SitAdjustment     *adjustment,
                                           double             value)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);
  double lower, upper, *prev_value;
  SitPositionType edge_pos;
  gboolean vertical;

  lower = sit_adjustment_get_lower (adjustment) - MAX_OVERSHOOT_DISTANCE;
  upper = sit_adjustment_get_upper (adjustment) -
    sit_adjustment_get_page_size (adjustment) + MAX_OVERSHOOT_DISTANCE;

  if (adjustment == sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->hscrollbar)))
    vertical = FALSE;
  else if (adjustment == sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->vscrollbar)))
    vertical = TRUE;
  else
    return;

  if (vertical)
    prev_value = &priv->unclamped_vadj_value;
  else
    prev_value = &priv->unclamped_hadj_value;

  value = CLAMP (value, lower, upper);

  if (*prev_value == value)
    return;

  *prev_value = value;
  sit_adjustment_set_value (adjustment, value);

  if (value == lower)
    edge_pos = vertical ? SIT_POS_TOP : SIT_POS_LEFT;
  else if (value == upper)
    edge_pos = vertical ? SIT_POS_BOTTOM : SIT_POS_RIGHT;
  else
    return;

  /* Invert horizontal edge position on RTL */
  if (!vertical &&
      _sit_widget_get_direction (SIT_WIDGET (scrolled_window)) == SIT_TEXT_DIR_RTL)
    edge_pos = (edge_pos == SIT_POS_LEFT) ? SIT_POS_RIGHT : SIT_POS_LEFT;

  g_signal_emit (scrolled_window, signals[EDGE_OVERSHOT], 0, edge_pos);
}

static gboolean
scrolled_window_deceleration_cb (SitWidget         *widget,
                                 SitFrameClock     *frame_clock,
                                 gpointer           user_data)
{
  SitScrolledWindow *scrolled_window = user_data;
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);
  SitAdjustment *hadjustment, *vadjustment;
  gint64 current_time;
  double position;
  gboolean retval = G_SOURCE_REMOVE;

  current_time = sit_frame_clock_get_frame_time (frame_clock);
  priv->last_deceleration_time = current_time;

  hadjustment = sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->hscrollbar));
  vadjustment = sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->vscrollbar));

  sit_scrolled_window_invalidate_overshoot (scrolled_window);

  if (priv->hscrolling &&
      sit_kinetic_scrolling_tick (priv->hscrolling, current_time, &position, NULL))
    {
      priv->unclamped_hadj_value = position;
      sit_adjustment_set_value (hadjustment, position);
      retval = G_SOURCE_CONTINUE;
    }

  if (priv->vscrolling &&
      sit_kinetic_scrolling_tick (priv->vscrolling, current_time, &position, NULL))
    {
      priv->unclamped_vadj_value = position;
      sit_adjustment_set_value (vadjustment, position);
      retval = G_SOURCE_CONTINUE;
    }

  if (retval == G_SOURCE_REMOVE)
    sit_scrolled_window_cancel_deceleration (scrolled_window);
  else
    sit_scrolled_window_invalidate_overshoot (scrolled_window);

  return retval;
}

static void
sit_scrolled_window_cancel_deceleration (SitScrolledWindow *scrolled_window)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  if (priv->deceleration_id)
    {
      sit_widget_remove_tick_callback (SIT_WIDGET (scrolled_window),
                                       priv->deceleration_id);
      priv->deceleration_id = 0;
    }
}

static void
kinetic_scroll_stop_notify (SitScrolledWindow *scrolled_window)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);
  priv->deceleration_id = 0;
}

static void
sit_scrolled_window_accumulate_velocity (SitKineticScrolling **scrolling,
                                         gint64                current_time,
                                         double               *velocity)
{
    if (!*scrolling)
      return;

    double last_velocity;
    sit_kinetic_scrolling_tick (*scrolling, current_time, NULL, &last_velocity);
    if (((*velocity >= 0) == (last_velocity >= 0)) &&
        (fabs (*velocity) >= fabs (last_velocity) * VELOCITY_ACCUMULATION_FLOOR))
      {
        double min_velocity = last_velocity * VELOCITY_ACCUMULATION_FLOOR;
        double max_velocity = last_velocity * VELOCITY_ACCUMULATION_CEIL;
        double accumulation_multiplier = (*velocity - min_velocity) / (max_velocity - min_velocity);
        *velocity += last_velocity * fmin (accumulation_multiplier, VELOCITY_ACCUMULATION_MAX);
      }
    g_clear_pointer (scrolling, sit_kinetic_scrolling_free);
}

static void
sit_scrolled_window_start_deceleration (SitScrolledWindow *scrolled_window)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);
  SitFrameClock *frame_clock;
  gint64 current_time;
  int overshoot_x, overshoot_y;

  g_return_if_fail (priv->deceleration_id == 0);

  frame_clock = sit_widget_get_frame_clock (SIT_WIDGET (scrolled_window));

  current_time = sit_frame_clock_get_frame_time (frame_clock);
  priv->last_deceleration_time = current_time;

  _sit_scrolled_window_get_overshoot (scrolled_window, &overshoot_x, &overshoot_y);

  if (may_hscroll (scrolled_window))
    {
      double lower,upper;
      SitAdjustment *hadjustment;

      sit_scrolled_window_accumulate_velocity (&priv->hscrolling, current_time, &priv->x_velocity);
      g_clear_pointer (&priv->hscrolling, sit_kinetic_scrolling_free);

      if (priv->x_velocity != 0 || overshoot_x != 0)
        {
          hadjustment = sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->hscrollbar));
          lower = sit_adjustment_get_lower (hadjustment);
          upper = sit_adjustment_get_upper (hadjustment);
          upper -= sit_adjustment_get_page_size (hadjustment);
          priv->hscrolling =
            sit_kinetic_scrolling_new (current_time,
                                       lower,
                                       upper,
                                       MAX_OVERSHOOT_DISTANCE,
                                       DECELERATION_FRICTION,
                                       OVERSHOOT_FRICTION,
                                       priv->unclamped_hadj_value,
                                       priv->x_velocity);
        }
    }
  else
    g_clear_pointer (&priv->hscrolling, sit_kinetic_scrolling_free);

  if (may_vscroll (scrolled_window))
    {
      double lower,upper;
      SitAdjustment *vadjustment;

      sit_scrolled_window_accumulate_velocity (&priv->vscrolling, current_time, &priv->y_velocity);
      g_clear_pointer (&priv->vscrolling, sit_kinetic_scrolling_free);

      if (priv->y_velocity != 0 || overshoot_y != 0)
        {
          vadjustment = sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->vscrollbar));
          lower = sit_adjustment_get_lower(vadjustment);
          upper = sit_adjustment_get_upper(vadjustment);
          upper -= sit_adjustment_get_page_size(vadjustment);
          priv->vscrolling =
            sit_kinetic_scrolling_new (current_time,
                                       lower,
                                       upper,
                                       MAX_OVERSHOOT_DISTANCE,
                                       DECELERATION_FRICTION,
                                       OVERSHOOT_FRICTION,
                                       priv->unclamped_vadj_value,
                                       priv->y_velocity);
        }
    }
  else
    g_clear_pointer (&priv->vscrolling, sit_kinetic_scrolling_free);

  priv->deceleration_id = sit_widget_add_tick_callback (SIT_WIDGET (scrolled_window),
                                                        scrolled_window_deceleration_cb, scrolled_window,
                                                        (GDestroyNotify) kinetic_scroll_stop_notify);
}

static gboolean
sit_scrolled_window_focus (SitWidget        *widget,
                           SitDirectionType  direction)
{
  SitScrolledWindow *scrolled_window = SIT_SCROLLED_WINDOW (widget);
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);
  gboolean had_focus_child;

  had_focus_child = sit_widget_get_focus_child (widget) != NULL;

  if (priv->focus_out)
    {
      priv->focus_out = FALSE; /* Clear this to catch the wrap-around case */
      return FALSE;
    }

  if (sit_widget_is_focus (widget))
    return FALSE;

  /* We only put the scrolled window itself in the focus chain if it
   * isn't possible to focus any children.
   */
  if (priv->child)
    {
      if (sit_widget_child_focus (priv->child, direction))
        return TRUE;
    }

  if (!had_focus_child && sit_widget_get_can_focus (widget))
    {
      sit_widget_grab_focus (widget);
      return TRUE;
    }
  else
    return FALSE;
}

static void
sit_scrolled_window_adjustment_changed (SitAdjustment *adjustment,
                                        gpointer       data)
{
  SitScrolledWindow *scrolled_window = data;
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  if (adjustment == sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->hscrollbar)))
    {
      if (priv->hscrollbar_policy == SIT_POLICY_AUTOMATIC)
        {
          gboolean visible;

          visible = priv->hscrollbar_visible;
          sit_scrolled_window_update_scrollbar_visibility_flags (scrolled_window, priv->hscrollbar);

          if (priv->hscrollbar_visible != visible)
            sit_widget_queue_resize (SIT_WIDGET (scrolled_window));

          if (priv->hscrolling)
            {
              SitKineticScrollingChange change;
              double lower = sit_adjustment_get_lower (adjustment);
              double upper = sit_adjustment_get_upper (adjustment);
              upper -= sit_adjustment_get_page_size (adjustment);

              change = sit_kinetic_scrolling_update_size (priv->hscrolling, lower, upper);

              if ((change & SIT_KINETIC_SCROLLING_CHANGE_IN_OVERSHOOT) &&
                  (change & (SIT_KINETIC_SCROLLING_CHANGE_UPPER | SIT_KINETIC_SCROLLING_CHANGE_LOWER)))
                {
                  g_clear_pointer (&priv->hscrolling, sit_kinetic_scrolling_free);
                  priv->unclamped_hadj_value = sit_adjustment_get_value (adjustment);
                  sit_scrolled_window_invalidate_overshoot (scrolled_window);
                }
            }
        }
    }
  else if (adjustment == sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->vscrollbar)))
    {
      if (priv->vscrollbar_policy == SIT_POLICY_AUTOMATIC)
        {
          gboolean visible;

          visible = priv->vscrollbar_visible;
          sit_scrolled_window_update_scrollbar_visibility_flags (scrolled_window, priv->vscrollbar);

          if (priv->vscrollbar_visible != visible)
            sit_widget_queue_resize (SIT_WIDGET (scrolled_window));

          if (priv->vscrolling)
            {
              SitKineticScrollingChange change;
              double lower = sit_adjustment_get_lower (adjustment);
              double upper = sit_adjustment_get_upper (adjustment);
              upper -= sit_adjustment_get_page_size (adjustment);

              change = sit_kinetic_scrolling_update_size (priv->vscrolling, lower, upper);

              if ((change & SIT_KINETIC_SCROLLING_CHANGE_IN_OVERSHOOT) &&
                  (change & (SIT_KINETIC_SCROLLING_CHANGE_UPPER | SIT_KINETIC_SCROLLING_CHANGE_LOWER)))
                {
                  g_clear_pointer (&priv->vscrolling, sit_kinetic_scrolling_free);
                  priv->unclamped_vadj_value = sit_adjustment_get_value (adjustment);
                  sit_scrolled_window_invalidate_overshoot (scrolled_window);
                }
            }
        }
    }

  if (!priv->hscrolling && !priv->vscrolling)
    sit_scrolled_window_cancel_deceleration (scrolled_window);
}

static void
maybe_emit_edge_reached (SitScrolledWindow *scrolled_window,
                         SitAdjustment *adjustment)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);
  double value, lower, upper, page_size;
  SitPositionType edge_pos;
  gboolean vertical;

  if (adjustment == sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->hscrollbar)))
    vertical = FALSE;
  else if (adjustment == sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->vscrollbar)))
    vertical = TRUE;
  else
    return;

  value = sit_adjustment_get_value (adjustment);
  lower = sit_adjustment_get_lower (adjustment);
  upper = sit_adjustment_get_upper (adjustment);
  page_size = sit_adjustment_get_page_size (adjustment);

  if (value == lower)
    edge_pos = vertical ? SIT_POS_TOP: SIT_POS_LEFT;
  else if (value == upper - page_size)
    edge_pos = vertical ? SIT_POS_BOTTOM : SIT_POS_RIGHT;
  else
    return;

  if (!vertical &&
      _sit_widget_get_direction (SIT_WIDGET (scrolled_window)) == SIT_TEXT_DIR_RTL)
    edge_pos = (edge_pos == SIT_POS_LEFT) ? SIT_POS_RIGHT : SIT_POS_LEFT;

  g_signal_emit (scrolled_window, signals[EDGE_REACHED], 0, edge_pos);
}

static void
sit_scrolled_window_adjustment_value_changed (SitAdjustment *adjustment,
                                              gpointer       user_data)
{
  SitScrolledWindow *scrolled_window = user_data;
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  maybe_emit_edge_reached (scrolled_window, adjustment);

  /* Allow overshooting for kinetic scrolling operations */
  if (priv->deceleration_id)
    return;

  /* Ensure SitAdjustment and unclamped values are in sync */
  if (adjustment == sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->hscrollbar)))
    priv->unclamped_hadj_value = sit_adjustment_get_value (adjustment);
  else if (adjustment == sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->vscrollbar)))
    priv->unclamped_vadj_value = sit_adjustment_get_value (adjustment);
}

static gboolean
sit_widget_should_animate (SitWidget *widget)
{
  if (!sit_widget_get_mapped (widget))
    return FALSE;

  return sit_settings_get_enable_animations (sit_widget_get_settings (widget));
}

static void
sit_scrolled_window_update_animating (SitScrolledWindow *sw)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (sw);
  SitAdjustment *adjustment;
  SitFrameClock *clock = NULL;
  guint duration = 0;

  if (sit_widget_should_animate (SIT_WIDGET (sw)))
    {
      clock = sit_widget_get_frame_clock (SIT_WIDGET (sw)),
      duration = ANIMATION_DURATION;
    }

  adjustment = sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->hscrollbar));
  sit_adjustment_enable_animation (adjustment, clock, duration);

  adjustment = sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->vscrollbar));
  sit_adjustment_enable_animation (adjustment, clock, duration);
}

static void
sit_scrolled_window_map (SitWidget *widget)
{
  SitScrolledWindow *scrolled_window = SIT_SCROLLED_WINDOW (widget);

  SIT_WIDGET_CLASS (sit_scrolled_window_parent_class)->map (widget);

  sit_scrolled_window_update_animating (scrolled_window);
  sit_scrolled_window_update_use_indicators (scrolled_window);
}

static void
indicator_reset (Indicator *indicator)
{
  g_clear_handle_id (&indicator->conceil_timer, g_source_remove);
  g_clear_handle_id (&indicator->over_timeout_id, g_source_remove);

  if (indicator->scrollbar && indicator->tick_id)
    {
      sit_widget_remove_tick_callback (indicator->scrollbar,
                                       indicator->tick_id);
      indicator->tick_id = 0;
    }

  indicator->over = FALSE;
  sit_progress_tracker_finish (&indicator->tracker);
  indicator->current_pos = indicator->source_pos = indicator->target_pos = 0;
  indicator->last_scroll_time = 0;
}

static void
sit_scrolled_window_unmap (SitWidget *widget)
{
  SitScrolledWindow *scrolled_window = SIT_SCROLLED_WINDOW (widget);
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  SIT_WIDGET_CLASS (sit_scrolled_window_parent_class)->unmap (widget);

  sit_scrolled_window_update_animating (scrolled_window);

  indicator_reset (&priv->hindicator);
  indicator_reset (&priv->vindicator);
}

static void
indicator_set_fade (Indicator *indicator,
                    double     pos)
{
  gboolean visible, changed;

  changed = indicator->current_pos != pos;
  indicator->current_pos = pos;

  visible = indicator->current_pos != 0.0 || indicator->target_pos != 0.0;

  if (visible && indicator->conceil_timer == 0)
    {
      indicator->conceil_timer = g_timeout_add (INDICATOR_FADE_OUT_TIME, maybe_hide_indicator, indicator);
      sit_source_set_static_name_by_id (indicator->conceil_timer, "[sit] maybe_hide_indicator");
    }
  if (!visible && indicator->conceil_timer != 0)
    {
      g_source_remove (indicator->conceil_timer);
      indicator->conceil_timer = 0;
    }

  if (changed)
    {
      sit_widget_set_opacity (indicator->scrollbar, indicator->current_pos);
    }
}

static gboolean
indicator_fade_cb (SitWidget     *widget,
                   SitFrameClock *frame_clock,
                   gpointer       user_data)
{
  Indicator *indicator = user_data;
  double t;

  sit_progress_tracker_advance_frame (&indicator->tracker,
                                      sit_frame_clock_get_frame_time (frame_clock));
  t = sit_progress_tracker_get_ease_out_cubic (&indicator->tracker, FALSE);

  indicator_set_fade (indicator,
                      indicator->source_pos + (t * (indicator->target_pos - indicator->source_pos)));

  if (sit_progress_tracker_get_state (&indicator->tracker) == SIT_PROGRESS_STATE_AFTER)
    {
      indicator->tick_id = 0;
      return FALSE;
    }

  return TRUE;
}

static void
indicator_start_fade (Indicator *indicator,
                      double     target)
{
  if (indicator->target_pos == target)
    return;

  indicator->target_pos = target;

  if (target != 0.0)
    indicator->last_scroll_time = g_get_monotonic_time ();

  if (sit_widget_should_animate (indicator->scrollbar))
    {
      indicator->source_pos = indicator->current_pos;
      sit_progress_tracker_start (&indicator->tracker, INDICATOR_FADE_OUT_DURATION * 1000, 0, 1.0);
      if (indicator->tick_id == 0)
        indicator->tick_id = sit_widget_add_tick_callback (indicator->scrollbar, indicator_fade_cb, indicator, NULL);
    }
  else
    indicator_set_fade (indicator, target);
}

static gboolean
maybe_hide_indicator (gpointer data)
{
  Indicator *indicator = data;

  if (g_get_monotonic_time () - indicator->last_scroll_time >= INDICATOR_FADE_OUT_DELAY * 1000 &&
      !indicator->over)
    indicator_start_fade (indicator, 0.0);

  return G_SOURCE_CONTINUE;
}

static void
indicator_value_changed (SitAdjustment *adjustment,
                         Indicator     *indicator)
{
  indicator->last_scroll_time = g_get_monotonic_time ();
  indicator_start_fade (indicator, 1.0);
}

static void
setup_indicator (SitScrolledWindow *scrolled_window,
                 Indicator         *indicator,
                 SitWidget         *scrollbar)
{
  SitAdjustment *adjustment;

  if (scrollbar == NULL)
    return;

  adjustment = sit_scrollbar_get_adjustment (SIT_SCROLLBAR (scrollbar));

  indicator->scrollbar = scrollbar;

  sit_widget_add_css_class (scrollbar, "overlay-indicator");
  g_signal_connect (adjustment, "value-changed",
                    G_CALLBACK (indicator_value_changed), indicator);

  sit_widget_set_opacity (scrollbar, 0.0);
  indicator->current_pos = 0.0;
}

static void
remove_indicator (SitScrolledWindow *scrolled_window,
                  Indicator         *indicator)
{
  SitWidget *scrollbar;
  SitAdjustment *adjustment;

  if (indicator->scrollbar == NULL)
    return;

  scrollbar = indicator->scrollbar;
  indicator->scrollbar = NULL;

  sit_widget_remove_css_class (scrollbar, "overlay-indicator");

  adjustment = sit_scrollbar_get_adjustment (SIT_SCROLLBAR (scrollbar));
  g_signal_handlers_disconnect_by_data (adjustment, indicator);

  if (indicator->conceil_timer)
    {
      g_source_remove (indicator->conceil_timer);
      indicator->conceil_timer = 0;
    }

  if (indicator->over_timeout_id)
    {
      g_source_remove (indicator->over_timeout_id);
      indicator->over_timeout_id = 0;
    }

  if (indicator->tick_id)
    {
      sit_widget_remove_tick_callback (scrollbar, indicator->tick_id);
      indicator->tick_id = 0;
    }

  sit_widget_set_opacity (scrollbar, 1.0);
  indicator->current_pos = 1.0;
}

static void
sit_scrolled_window_sync_use_indicators (SitScrolledWindow *scrolled_window)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  if (priv->use_indicators)
    {
      setup_indicator (scrolled_window, &priv->hindicator, priv->hscrollbar);
      setup_indicator (scrolled_window, &priv->vindicator, priv->vscrollbar);
    }
  else
    {
      remove_indicator (scrolled_window, &priv->hindicator);
      remove_indicator (scrolled_window, &priv->vindicator);
    }
}

static void
sit_scrolled_window_update_use_indicators (SitScrolledWindow *scrolled_window)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);
  gboolean use_indicators;
  SitSettings *settings = sit_widget_get_settings (SIT_WIDGET (scrolled_window));
  gboolean overlay_scrolling;

  g_object_get (settings, "sit-overlay-scrolling", &overlay_scrolling, NULL);

  use_indicators = overlay_scrolling && priv->overlay_scrolling;

  if (priv->use_indicators != use_indicators)
    {
      priv->use_indicators = use_indicators;

      if (sit_widget_get_realized (SIT_WIDGET (scrolled_window)))
        sit_scrolled_window_sync_use_indicators (scrolled_window);

      sit_widget_queue_resize (SIT_WIDGET (scrolled_window));
    }
}

static void
sit_scrolled_window_realize (SitWidget *widget)
{
  SitScrolledWindow *scrolled_window = SIT_SCROLLED_WINDOW (widget);
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);
  SitSettings *settings;

  priv->hindicator.scrollbar = priv->hscrollbar;
  priv->vindicator.scrollbar = priv->vscrollbar;

  sit_scrolled_window_sync_use_indicators (scrolled_window);

  settings = sit_widget_get_settings (widget);
  g_signal_connect_swapped (settings, "notify::sit-overlay-scrolling",
                            G_CALLBACK (sit_scrolled_window_update_use_indicators), widget);

  SIT_WIDGET_CLASS (sit_scrolled_window_parent_class)->realize (widget);
}

static void
sit_scrolled_window_unrealize (SitWidget *widget)
{
  SitSettings *settings;

  settings = sit_widget_get_settings (widget);

  g_signal_handlers_disconnect_by_func (settings, sit_scrolled_window_update_use_indicators, widget);

  SIT_WIDGET_CLASS (sit_scrolled_window_parent_class)->unrealize (widget);
}

/**
 * sit_scrolled_window_get_min_content_width:
 * @scrolled_window: a `SitScrolledWindow`
 *
 * Gets the minimum content width of @scrolled_window.
 *
 * Returns: the minimum content width
 */
int
sit_scrolled_window_get_min_content_width (SitScrolledWindow *scrolled_window)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  g_return_val_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window), 0);

  return priv->min_content_width;
}

/**
 * sit_scrolled_window_set_min_content_width:
 * @scrolled_window: a `SitScrolledWindow`
 * @width: the minimal content width
 *
 * Sets the minimum width that @scrolled_window should keep visible.
 *
 * Note that this can and (usually will) be smaller than the minimum
 * size of the content.
 *
 * It is a programming error to set the minimum content width to a
 * value greater than [property@Sit.ScrolledWindow:max-content-width].
 */
void
sit_scrolled_window_set_min_content_width (SitScrolledWindow *scrolled_window,
                                           int                width)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  g_return_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window));

  g_return_if_fail (width == -1 || priv->max_content_width == -1 || width <= priv->max_content_width);

  if (priv->min_content_width != width)
    {
      priv->min_content_width = width;

      sit_widget_queue_resize (SIT_WIDGET (scrolled_window));

      g_object_notify_by_pspec (G_OBJECT (scrolled_window), properties[PROP_MIN_CONTENT_WIDTH]);
    }
}

/**
 * sit_scrolled_window_get_min_content_height:
 * @scrolled_window: a `SitScrolledWindow`
 *
 * Gets the minimal content height of @scrolled_window.
 *
 * Returns: the minimal content height
 */
int
sit_scrolled_window_get_min_content_height (SitScrolledWindow *scrolled_window)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  g_return_val_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window), 0);

  return priv->min_content_height;
}

/**
 * sit_scrolled_window_set_min_content_height:
 * @scrolled_window: a `SitScrolledWindow`
 * @height: the minimal content height
 *
 * Sets the minimum height that @scrolled_window should keep visible.
 *
 * Note that this can and (usually will) be smaller than the minimum
 * size of the content.
 *
 * It is a programming error to set the minimum content height to a
 * value greater than [property@Sit.ScrolledWindow:max-content-height].
 */
void
sit_scrolled_window_set_min_content_height (SitScrolledWindow *scrolled_window,
                                            int                height)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  g_return_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window));

  g_return_if_fail (height == -1 || priv->max_content_height == -1 || height <= priv->max_content_height);

  if (priv->min_content_height != height)
    {
      priv->min_content_height = height;

      sit_widget_queue_resize (SIT_WIDGET (scrolled_window));

      g_object_notify_by_pspec (G_OBJECT (scrolled_window), properties[PROP_MIN_CONTENT_HEIGHT]);
    }
}

/**
 * sit_scrolled_window_set_overlay_scrolling:
 * @scrolled_window: a `SitScrolledWindow`
 * @overlay_scrolling: whether to enable overlay scrolling
 *
 * Enables or disables overlay scrolling for this scrolled window.
 */
void
sit_scrolled_window_set_overlay_scrolling (SitScrolledWindow *scrolled_window,
                                           gboolean           overlay_scrolling)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  g_return_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window));

  if (priv->overlay_scrolling != overlay_scrolling)
    {
      priv->overlay_scrolling = overlay_scrolling;

      sit_scrolled_window_update_use_indicators (scrolled_window);

      g_object_notify_by_pspec (G_OBJECT (scrolled_window), properties[PROP_OVERLAY_SCROLLING]);
    }
}

/**
 * sit_scrolled_window_get_overlay_scrolling:
 * @scrolled_window: a `SitScrolledWindow`
 *
 * Returns whether overlay scrolling is enabled for this scrolled window.
 *
 * Returns: %TRUE if overlay scrolling is enabled
 */
gboolean
sit_scrolled_window_get_overlay_scrolling (SitScrolledWindow *scrolled_window)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  g_return_val_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window), TRUE);

  return priv->overlay_scrolling;
}

/**
 * sit_scrolled_window_set_max_content_width:
 * @scrolled_window: a `SitScrolledWindow`
 * @width: the maximum content width
 *
 * Sets the maximum width that @scrolled_window should keep visible.
 *
 * The @scrolled_window will grow up to this width before it starts
 * scrolling the content.
 *
 * It is a programming error to set the maximum content width to a
 * value smaller than [property@Sit.ScrolledWindow:min-content-width].
 */
void
sit_scrolled_window_set_max_content_width (SitScrolledWindow *scrolled_window,
                                           int                width)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  g_return_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window));

  g_return_if_fail (width == -1 || priv->min_content_width == -1 || width >= priv->min_content_width);

  if (width != priv->max_content_width)
    {
      priv->max_content_width = width;
      g_object_notify_by_pspec (G_OBJECT (scrolled_window), properties [PROP_MAX_CONTENT_WIDTH]);
      sit_widget_queue_resize (SIT_WIDGET (scrolled_window));
    }
}

/**
 * sit_scrolled_window_get_max_content_width:
 * @scrolled_window: a `SitScrolledWindow`
 *
 * Returns the maximum content width set.
 *
 * Returns: the maximum content width, or -1
 */
int
sit_scrolled_window_get_max_content_width (SitScrolledWindow *scrolled_window)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  g_return_val_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window), -1);

  return priv->max_content_width;
}

/**
 * sit_scrolled_window_set_max_content_height:
 * @scrolled_window: a `SitScrolledWindow`
 * @height: the maximum content height
 *
 * Sets the maximum height that @scrolled_window should keep visible.
 *
 * The @scrolled_window will grow up to this height before it starts
 * scrolling the content.
 *
 * It is a programming error to set the maximum content height to a value
 * smaller than [property@Sit.ScrolledWindow:min-content-height].
 */
void
sit_scrolled_window_set_max_content_height (SitScrolledWindow *scrolled_window,
                                            int                height)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  g_return_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window));

  g_return_if_fail (height == -1 || priv->min_content_height == -1 || height >= priv->min_content_height);

  if (height != priv->max_content_height)
    {
      priv->max_content_height = height;
      g_object_notify_by_pspec (G_OBJECT (scrolled_window), properties [PROP_MAX_CONTENT_HEIGHT]);
      sit_widget_queue_resize (SIT_WIDGET (scrolled_window));
    }
}

/**
 * sit_scrolled_window_get_max_content_height:
 * @scrolled_window: a `SitScrolledWindow`
 *
 * Returns the maximum content height set.
 *
 * Returns: the maximum content height, or -1
 */
int
sit_scrolled_window_get_max_content_height (SitScrolledWindow *scrolled_window)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  g_return_val_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window), -1);

  return priv->max_content_height;
}

/**
 * sit_scrolled_window_set_propagate_natural_width:
 * @scrolled_window: a `SitScrolledWindow`
 * @propagate: whether to propagate natural width
 *
 * Sets whether the natural width of the child should be calculated
 * and propagated through the scrolled window’s requested natural width.
 */
void
sit_scrolled_window_set_propagate_natural_width (SitScrolledWindow *scrolled_window,
                                                 gboolean           propagate)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  g_return_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window));

  propagate = !!propagate;

  if (priv->propagate_natural_width != propagate)
    {
      priv->propagate_natural_width = propagate;
      g_object_notify_by_pspec (G_OBJECT (scrolled_window), properties [PROP_PROPAGATE_NATURAL_WIDTH]);
      sit_widget_queue_resize (SIT_WIDGET (scrolled_window));
    }
}

/**
 * sit_scrolled_window_get_propagate_natural_width:
 * @scrolled_window: a `SitScrolledWindow`
 *
 * Reports whether the natural width of the child will be calculated
 * and propagated through the scrolled window’s requested natural width.
 *
 * Returns: whether natural width propagation is enabled.
 */
gboolean
sit_scrolled_window_get_propagate_natural_width (SitScrolledWindow *scrolled_window)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  g_return_val_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window), -1);

  return priv->propagate_natural_width;
}

/**
 * sit_scrolled_window_set_propagate_natural_height:
 * @scrolled_window: a `SitScrolledWindow`
 * @propagate: whether to propagate natural height
 *
 * Sets whether the natural height of the child should be calculated
 * and propagated through the scrolled window’s requested natural height.
 */
void
sit_scrolled_window_set_propagate_natural_height (SitScrolledWindow *scrolled_window,
                                                  gboolean           propagate)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  g_return_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window));

  propagate = !!propagate;

  if (priv->propagate_natural_height != propagate)
    {
      priv->propagate_natural_height = propagate;
      g_object_notify_by_pspec (G_OBJECT (scrolled_window), properties [PROP_PROPAGATE_NATURAL_HEIGHT]);
      sit_widget_queue_resize (SIT_WIDGET (scrolled_window));
    }
}

/**
 * sit_scrolled_window_get_propagate_natural_height:
 * @scrolled_window: a `SitScrolledWindow`
 *
 * Reports whether the natural height of the child will be calculated
 * and propagated through the scrolled window’s requested natural height.
 *
 * Returns: whether natural height propagation is enabled.
 */
gboolean
sit_scrolled_window_get_propagate_natural_height (SitScrolledWindow *scrolled_window)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  g_return_val_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window), -1);

  return priv->propagate_natural_height;
}

/**
 * sit_scrolled_window_set_child:
 * @scrolled_window: a `SitScrolledWindow`
 * @child: (nullable): the child widget
 *
 * Sets the child widget of @scrolled_window.
 *
 * If @child does not implement the [iface@Sit.Scrollable] interface,
 * the scrolled window will add @child to a [class@Sit.Viewport] instance
 * and then add the viewport as its child widget.
 */
void
sit_scrolled_window_set_child (SitScrolledWindow *scrolled_window,
                               SitWidget         *child)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);
  SitWidget *scrollable_child;

  g_return_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window));
  g_return_if_fail (child == NULL ||
                    priv->child == child ||
                    (priv->auto_added_viewport && sit_viewport_get_child (SIT_VIEWPORT (priv->child)) == child) ||
                    sit_widget_get_parent (child) == NULL);

  if (priv->child == child ||
      (priv->auto_added_viewport && sit_viewport_get_child (SIT_VIEWPORT (priv->child)) == child))
    return;

  if (priv->child)
    {
      if (priv->auto_added_viewport)
        sit_viewport_set_child (SIT_VIEWPORT (priv->child), NULL);

      g_object_set (priv->child,
                    "hadjustment", NULL,
                    "vadjustment", NULL,
                    NULL);

      g_clear_pointer (&priv->child, sit_widget_unparent);
      priv->auto_added_viewport = FALSE;
    }

  if (child)
    {
      SitAdjustment *hadj, *vadj;

      /* sit_scrolled_window_set_[hv]adjustment have the side-effect
       * of creating the scrollbars
       */
      if (!priv->hscrollbar)
        sit_scrolled_window_set_hadjustment (scrolled_window, NULL);

      if (!priv->vscrollbar)
        sit_scrolled_window_set_vadjustment (scrolled_window, NULL);

      hadj = sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->hscrollbar));
      vadj = sit_scrollbar_get_adjustment (SIT_SCROLLBAR (priv->vscrollbar));

      if (SIT_IS_SCROLLABLE (child))
        {
          scrollable_child = child;
          priv->auto_added_viewport = FALSE;
        }
      else
        {
          scrollable_child = sit_viewport_new (hadj, vadj);
          sit_viewport_set_child (SIT_VIEWPORT (scrollable_child), child);
          priv->auto_added_viewport = TRUE;
        }

      priv->child = scrollable_child;
      sit_widget_insert_after (scrollable_child, SIT_WIDGET (scrolled_window), NULL);

      g_object_set (scrollable_child,
                    "hadjustment", hadj,
                    "vadjustment", vadj,
                    NULL);
    }

  if (priv->child)
    {
      sit_accessible_update_relation (SIT_ACCESSIBLE (priv->hscrollbar),
                                      SIT_ACCESSIBLE_RELATION_CONTROLS, priv->child, NULL,
                                      -1);
      sit_accessible_update_relation (SIT_ACCESSIBLE (priv->vscrollbar),
                                      SIT_ACCESSIBLE_RELATION_CONTROLS, priv->child, NULL,
                                      -1);
    }
  else
    {
      sit_accessible_reset_relation (SIT_ACCESSIBLE (priv->hscrollbar),
                                     SIT_ACCESSIBLE_RELATION_CONTROLS);
      sit_accessible_reset_relation (SIT_ACCESSIBLE (priv->vscrollbar),
                                     SIT_ACCESSIBLE_RELATION_CONTROLS);
    }

  g_object_notify_by_pspec (G_OBJECT (scrolled_window), properties[PROP_CHILD]);
}

/**
 * sit_scrolled_window_get_child:
 * @scrolled_window: a `SitScrolledWindow`
 *
 * Gets the child widget of @scrolled_window.
 *
 * If the scrolled window automatically added a [class@Sit.Viewport], this
 * function will return the viewport widget, and you can retrieve its child
 * using [method@Sit.Viewport.get_child].
 *
 * Returns: (nullable) (transfer none): the child widget of @scrolled_window
 */
SitWidget *
sit_scrolled_window_get_child (SitScrolledWindow *scrolled_window)
{
  SitScrolledWindowPrivate *priv = sit_scrolled_window_get_instance_private (scrolled_window);

  g_return_val_if_fail (SIT_IS_SCROLLED_WINDOW (scrolled_window), NULL);

  return priv->child;
}
