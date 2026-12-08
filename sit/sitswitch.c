/* GTK - The GIMP Toolkit
 *
 * Copyright (C) 2010  Intel Corporation
 * Copyright (C) 2010  RedHat, Inc.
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
 *
 * Author:
 *      Emmanuele Bassi <ebassi@linux.intel.com>
 *      Matthias Clasen <mclasen@redhat.com>
 *
 * Based on similar code from Mx.
 */

/**
 * SitSwitch:
 *
 * Shows a "light switch" that has two states: on or off.
 *
 * <picture>
 *   <source srcset="switch-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitSwitch" src="switch.png">
 * </picture>
 *
 * The user can control which state should be active by clicking the
 * empty area, or by dragging the slider.
 *
 * `SitSwitch` can also express situations where the underlying state changes
 * with a delay. In this case, the slider position indicates the user's recent
 * change (represented by the [property@Sit.Switch:active] property), while the
 * trough color indicates the present underlying state (represented by the
 * [property@Sit.Switch:state] property).
 *
 * <picture>
 *   <source srcset="switch-state-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="SitSwitch with delayed state change" src="switch-state.png">
 * </picture>
 *
 * See [signal@Sit.Switch::state-set] for details.
 *
 * # Shortcuts and Gestures
 *
 * `SitSwitch` supports pan and drag gestures to move the slider.
 *
 * # CSS nodes
 *
 * ```
 * switch
 * ├── image
 * ├── image
 * ╰── slider
 * ```
 *
 * `SitSwitch` has four css nodes, the main node with the name switch and
 * subnodes for the slider and the on and off images. Neither of them is
 * using any style classes.
 *
 * # Accessibility
 *
 * `SitSwitch` uses the [enum@Sit.AccessibleRole.switch] role.
 */

#include "config.h"

#include "sitswitch.h"

#include "sitactionable.h"
#include "sitactionhelperprivate.h"
#include "sitgestureclick.h"
#include "sitgesturepan.h"
#include "sitgesturesingle.h"
#include "sitgizmoprivate.h"
#include "sitimage.h"
#include "sitcustomlayout.h"
#include "sitmarshalers.h"
#include "sitprivate.h"
#include "sitprogresstrackerprivate.h"
#include "sitsettingsprivate.h"
#include "sitwidgetprivate.h"

typedef struct _SitSwitchClass   SitSwitchClass;

struct _SitSwitch
{
  SitWidget parent_instance;

  SitActionHelper *action_helper;

  SitGesture *pan_gesture;
  SitGesture *click_gesture;

  double handle_pos;
  guint tick_id;

  guint state                 : 1;
  guint is_active             : 1;

  SitProgressTracker tracker;

  SitWidget *on_image;
  SitWidget *off_image;
  SitWidget *slider;
};

struct _SitSwitchClass
{
  SitWidgetClass parent_class;

  void (* activate) (SitSwitch *self);

  gboolean (* state_set) (SitSwitch *self,
                          gboolean   state);
};

enum
{
  PROP_0,
  PROP_ACTIVE,
  PROP_STATE,
  LAST_PROP,
  PROP_ACTION_NAME,
  PROP_ACTION_TARGET
};

enum
{
  ACTIVATE,
  STATE_SET,
  LAST_SIGNAL
};

static guint signals[LAST_SIGNAL] = { 0 };

static GParamSpec *switch_props[LAST_PROP] = { NULL, };

static void sit_switch_actionable_iface_init (SitActionableInterface *iface);

G_DEFINE_TYPE_WITH_CODE (SitSwitch, sit_switch, SIT_TYPE_WIDGET,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_ACTIONABLE,
                                                sit_switch_actionable_iface_init))

static gboolean
is_right_side (SitWidget *widget,
               gboolean   active)
{
  if (_sit_widget_get_direction (widget) == SIT_TEXT_DIR_LTR)
    return active;
  else
    return !active;
}

static void
sit_switch_end_toggle_animation (SitSwitch *self)
{
  if (self->tick_id != 0)
    {
      sit_widget_remove_tick_callback (SIT_WIDGET (self), self->tick_id);
      self->tick_id = 0;
    }
}

static gboolean
sit_switch_on_frame_clock_update (SitWidget     *widget,
                                  SitFrameClock *clock,
                                  gpointer       user_data)
{
  SitSwitch *self = SIT_SWITCH (widget);
  double progress;

  sit_progress_tracker_advance_frame (&self->tracker,
                                      sit_frame_clock_get_frame_time (clock));

  if (sit_progress_tracker_get_state (&self->tracker) != SIT_PROGRESS_STATE_AFTER)
    {
      progress = sit_progress_tracker_get_ease_out_cubic (&self->tracker, FALSE);
      if (is_right_side (widget, self->is_active))
        self->handle_pos = 1.0 - progress;
      else
        self->handle_pos = progress;
    }
  else
    {
      sit_switch_set_active (self, !self->is_active);
    }

  sit_widget_queue_allocate (SIT_WIDGET (self));

  return G_SOURCE_CONTINUE;
}

#define ANIMATION_DURATION 100

static void
sit_switch_begin_toggle_animation (SitSwitch *self)
{
  if (sit_settings_get_enable_animations (sit_widget_get_settings (SIT_WIDGET (self))))
    {
      sit_progress_tracker_start (&self->tracker, 1000 * ANIMATION_DURATION, 0, 1.0);
      if (self->tick_id == 0)
        self->tick_id = sit_widget_add_tick_callback (SIT_WIDGET (self),
                                                      sit_switch_on_frame_clock_update,
                                                      NULL, NULL);
    }
  else
    {
      sit_switch_set_active (self, !self->is_active);
    }
}

static void
sit_switch_click_gesture_pressed (SitGestureClick *gesture,
                                  int              n_press,
                                  double           x,
                                  double           y,
                                  SitSwitch       *self)
{
  graphene_rect_t switch_bounds;

  if (!sit_widget_compute_bounds (SIT_WIDGET (self), SIT_WIDGET (self), &switch_bounds))
    return;

  /* If the press didn't happen in the draggable handle,
   * cancel the pan gesture right away
   */
  if ((self->is_active && x <= switch_bounds.size.width / 2.0) ||
      (!self->is_active && x > switch_bounds.size.width / 2.0))
    sit_gesture_set_state (self->pan_gesture, SIT_EVENT_SEQUENCE_DENIED);
}

static void
sit_switch_click_gesture_released (SitGestureClick *gesture,
                                   int              n_press,
                                   double           x,
                                   double           y,
                                   SitSwitch       *self)
{
  SitEventSequence *sequence;

  sequence = sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (gesture));

  if (sit_widget_contains (SIT_WIDGET (self), x, y) &&
      sit_gesture_handles_sequence (SIT_GESTURE (gesture), sequence))
    {
      sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_CLAIMED);
      sit_switch_begin_toggle_animation (self);
    }
}

static void
sit_switch_pan_gesture_pan (SitGesturePan   *gesture,
                            SitPanDirection  direction,
                            double           offset,
                            SitSwitch       *self)
{
  SitWidget *widget = SIT_WIDGET (self);
  int width;

  width = sit_widget_get_width (widget);

  if (direction == SIT_PAN_DIRECTION_LEFT)
    offset = -offset;

  sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_CLAIMED);

  if (is_right_side (widget, self->is_active))
    offset += width / 2;

  offset /= width / 2;
  /* constrain the handle within the trough width */
  self->handle_pos = CLAMP (offset, 0, 1.0);

  /* we need to redraw the handle */
  sit_widget_queue_allocate (widget);
}

static void
sit_switch_pan_gesture_drag_end (SitGestureDrag *gesture,
                                 double          x,
                                 double          y,
                                 SitSwitch      *self)
{
  SitWidget *widget = SIT_WIDGET (self);
  SitEventSequence *sequence;
  gboolean active;

  sequence = sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (gesture));

  if (sit_gesture_get_sequence_state (SIT_GESTURE (gesture), sequence) == SIT_EVENT_SEQUENCE_CLAIMED)
    {
      /* if half the handle passed the middle of the switch, then we
       * consider it to be on
       */
      if (_sit_widget_get_direction (widget) == SIT_TEXT_DIR_LTR)
        active = self->handle_pos >= 0.5;
      else
        active = self->handle_pos <= 0.5;
    }
  else if (!sit_gesture_handles_sequence (self->click_gesture, sequence))
    active = self->is_active;
  else
    return;

  self->handle_pos = is_right_side (widget, active) ? 1.0 : 0.0;
  sit_switch_set_active (self, active);
  sit_widget_queue_allocate (widget);
}

static void
sit_switch_activate (SitSwitch *self)
{
  sit_switch_begin_toggle_animation (self);
}

static void
sit_switch_measure (SitWidget      *widget,
                    SitOrientation  orientation,
                    int             for_size,
                    int            *minimum,
                    int            *natural,
                    int            *minimum_baseline,
                    int            *natural_baseline)
{
  SitSwitch *self = SIT_SWITCH (widget);
  int slider_minimum, slider_natural;
  int on_nat, off_nat;
  int on_baseline, off_baseline;

  sit_widget_measure (self->slider, orientation, -1,
                      &slider_minimum, &slider_natural,
                      NULL, NULL);

  sit_widget_measure (self->on_image, orientation, for_size, NULL, &on_nat, NULL, &on_baseline);
  sit_widget_measure (self->off_image, orientation, for_size, NULL, &off_nat, NULL, &off_baseline);

  if (orientation == SIT_ORIENTATION_HORIZONTAL)
    {
      int text_width = MAX (on_nat, off_nat);
      *minimum = 2 * MAX (slider_minimum, text_width);
      *natural = 2 * MAX (slider_natural, text_width);
    }
  else
    {
      int text_height = MAX (on_nat, off_nat);

      *minimum = MAX (slider_minimum, text_height);
      *natural = MAX (slider_natural, text_height);

      *minimum_baseline = MAX (on_baseline, off_baseline) + MAX ((slider_minimum - text_height) / 2, 0);
      *natural_baseline = MAX (on_baseline, off_baseline) + MAX ((slider_natural - text_height) / 2, 0);
    }
}

static void
sit_switch_allocate (SitWidget *widget,
                     int        width,
                     int        height,
                     int        baseline)
{
  SitSwitch *self = SIT_SWITCH (widget);
  SitAllocation child_alloc;
  int min;

  sit_widget_size_allocate (self->slider,
                            &(SitAllocation) {
                              round (self->handle_pos * (width / 2)), 0,
                              width / 2, height
                            }, -1);

  /* Center ON icon in left half */
  sit_widget_measure (self->on_image, SIT_ORIENTATION_HORIZONTAL, -1, &min, NULL, NULL, NULL);
  child_alloc.x = ((width / 2) - min) / 2;
  if (is_right_side (widget, FALSE))
    child_alloc.x += width / 2;
  child_alloc.width = min;
  sit_widget_measure (self->on_image, SIT_ORIENTATION_VERTICAL, min, &min, NULL, NULL, NULL);
  child_alloc.y = (height - min) / 2;
  child_alloc.height = min;
  sit_widget_size_allocate (self->on_image, &child_alloc, -1);

  /* Center OFF icon in right half */
  sit_widget_measure (self->off_image, SIT_ORIENTATION_HORIZONTAL, -1, &min, NULL, NULL, NULL);
  child_alloc.x = ((width / 2) - min) / 2;
  if (is_right_side (widget, TRUE))
    child_alloc.x += width / 2;
  child_alloc.width = min;
  sit_widget_measure (self->off_image, SIT_ORIENTATION_VERTICAL, min, &min, NULL, NULL, NULL);
  child_alloc.y = (height - min) / 2;
  child_alloc.height = min;
  sit_widget_size_allocate (self->off_image, &child_alloc, -1);
}

static void
sit_switch_direction_changed (SitWidget       *widget,
                              SitTextDirection previous_dir)
{
  SitSwitch *self = SIT_SWITCH (widget);

  self->handle_pos = 1.0 - self->handle_pos;
  sit_widget_queue_allocate (widget);

  SIT_WIDGET_CLASS (sit_switch_parent_class)->direction_changed (widget, previous_dir);
}

static void
sit_switch_set_action_name (SitActionable *actionable,
                            const char    *action_name)
{
  SitSwitch *self = SIT_SWITCH (actionable);

  if (!self->action_helper)
    self->action_helper = sit_action_helper_new (actionable);

  sit_action_helper_set_action_name (self->action_helper, action_name);
}

static void
sit_switch_set_action_target_value (SitActionable *actionable,
                                    GVariant      *action_target)
{
  SitSwitch *self = SIT_SWITCH (actionable);

  if (!self->action_helper)
    self->action_helper = sit_action_helper_new (actionable);

  sit_action_helper_set_action_target_value (self->action_helper, action_target);
}

static const char *
sit_switch_get_action_name (SitActionable *actionable)
{
  SitSwitch *self = SIT_SWITCH (actionable);

  return sit_action_helper_get_action_name (self->action_helper);
}

static GVariant *
sit_switch_get_action_target_value (SitActionable *actionable)
{
  SitSwitch *self = SIT_SWITCH (actionable);

  return sit_action_helper_get_action_target_value (self->action_helper);
}

static void
sit_switch_actionable_iface_init (SitActionableInterface *iface)
{
  iface->get_action_name = sit_switch_get_action_name;
  iface->set_action_name = sit_switch_set_action_name;
  iface->get_action_target_value = sit_switch_get_action_target_value;
  iface->set_action_target_value = sit_switch_set_action_target_value;
}

static void
sit_switch_set_property (GObject      *gobject,
                         guint         prop_id,
                         const GValue *value,
                         GParamSpec   *pspec)
{
  SitSwitch *self = SIT_SWITCH (gobject);

  switch (prop_id)
    {
    case PROP_ACTIVE:
      sit_switch_set_active (self, g_value_get_boolean (value));
      break;

    case PROP_STATE:
      sit_switch_set_state (self, g_value_get_boolean (value));
      break;

    case PROP_ACTION_NAME:
      sit_switch_set_action_name (SIT_ACTIONABLE (self), g_value_get_string (value));
      break;

    case PROP_ACTION_TARGET:
      sit_switch_set_action_target_value (SIT_ACTIONABLE (self), g_value_get_variant (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (gobject, prop_id, pspec);
    }
}

static void
sit_switch_get_property (GObject    *gobject,
                         guint       prop_id,
                         GValue     *value,
                         GParamSpec *pspec)
{
  SitSwitch *self = SIT_SWITCH (gobject);

  switch (prop_id)
    {
    case PROP_ACTIVE:
      g_value_set_boolean (value, self->is_active);
      break;

    case PROP_STATE:
      g_value_set_boolean (value, self->state);
      break;

    case PROP_ACTION_NAME:
      g_value_set_string (value, sit_action_helper_get_action_name (self->action_helper));
      break;

    case PROP_ACTION_TARGET:
      g_value_set_variant (value, sit_action_helper_get_action_target_value (self->action_helper));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (gobject, prop_id, pspec);
    }
}

static void
sit_switch_dispose (GObject *object)
{
  SitSwitch *self = SIT_SWITCH (object);

  g_clear_object (&self->action_helper);

  G_OBJECT_CLASS (sit_switch_parent_class)->dispose (object);
}

static void
sit_switch_finalize (GObject *object)
{
  SitSwitch *self = SIT_SWITCH (object);

  sit_switch_end_toggle_animation (self);

  sit_widget_unparent (self->on_image);
  sit_widget_unparent (self->off_image);
  sit_widget_unparent (self->slider);

  G_OBJECT_CLASS (sit_switch_parent_class)->finalize (object);
}

static gboolean
state_set (SitSwitch *self,
           gboolean   state)
{
  if (self->action_helper)
    sit_action_helper_activate (self->action_helper);

  sit_switch_set_state (self, state);

  return TRUE;
}

static gboolean
translate_switch_shapes_to_opacity (GBinding     *binding,
                                    const GValue *from_value,
                                    GValue       *to_value,
                                    gpointer      user_data)
{
  gboolean visible = g_value_get_boolean (from_value);
  g_value_set_double (to_value, visible ? 1.0 : 0.0);

  return TRUE;
}

static void
sit_switch_class_init (SitSwitchClass *klass)
{
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  /**
   * SitSwitch:active:
   *
   * Whether the `SitSwitch` widget is in its on or off state.
   */
  switch_props[PROP_ACTIVE] =
    g_param_spec_boolean ("active", NULL, NULL,
                          FALSE,
                          SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitSwitch:state:
   *
   * The backend state that is controlled by the switch.
   *
   * Applications should usually set the [property@Sit.Switch:active] property,
   * except when indicating a change to the backend state which occurs
   * separately from the user's interaction.
   *
   * See [signal@Sit.Switch::state-set] for details.
   */
  switch_props[PROP_STATE] =
    g_param_spec_boolean ("state", NULL, NULL,
                          FALSE,
                          SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  gobject_class->set_property = sit_switch_set_property;
  gobject_class->get_property = sit_switch_get_property;
  gobject_class->dispose = sit_switch_dispose;
  gobject_class->finalize = sit_switch_finalize;

  g_object_class_install_properties (gobject_class, LAST_PROP, switch_props);

  widget_class->direction_changed = sit_switch_direction_changed;

  klass->activate = sit_switch_activate;
  klass->state_set = state_set;

  /**
   * SitSwitch::activate:
   * @widget: the object which received the signal
   *
   * Emitted to animate the switch.
   *
   * Applications should never connect to this signal,
   * but use the [property@Sit.Switch:active] property.
   */
  signals[ACTIVATE] =
    g_signal_new (I_("activate"),
                  G_OBJECT_CLASS_TYPE (gobject_class),
                  G_SIGNAL_RUN_FIRST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitSwitchClass, activate),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  sit_widget_class_set_activate_signal (widget_class, signals[ACTIVATE]);

  /**
   * SitSwitch::state-set:
   * @widget: the object on which the signal was emitted
   * @state: the new state of the switch
   *
   * Emitted to change the underlying state.
   *
   * The ::state-set signal is emitted when the user changes the switch
   * position. The default handler calls [method@Sit.Switch.set_state] with the
   * value of @state.
   *
   * To implement delayed state change, applications can connect to this
   * signal, initiate the change of the underlying state, and call
   * [method@Sit.Switch.set_state] when the underlying state change is
   * complete. The signal handler should return %TRUE to prevent the
   * default handler from running.
   *
   * Returns: %TRUE to stop the signal emission
   */
  signals[STATE_SET] =
    g_signal_new (I_("state-set"),
                  G_OBJECT_CLASS_TYPE (gobject_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitSwitchClass, state_set),
                  _sit_boolean_handled_accumulator, NULL,
                  _sit_marshal_BOOLEAN__BOOLEAN,
                  G_TYPE_BOOLEAN, 1,
                  G_TYPE_BOOLEAN);
  g_signal_set_va_marshaller (signals[STATE_SET],
                              G_TYPE_FROM_CLASS (gobject_class),
                              _sit_marshal_BOOLEAN__BOOLEANv);

  g_object_class_override_property (gobject_class, PROP_ACTION_NAME, "action-name");
  g_object_class_override_property (gobject_class, PROP_ACTION_TARGET, "action-target");

  sit_widget_class_set_css_name (widget_class, I_("switch"));

  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_SWITCH);
}

static void
sit_switch_init (SitSwitch *self)
{
  SitLayoutManager *layout;
  SitGesture *gesture;
  SitSettings *sit_settings;

  sit_widget_set_focusable (SIT_WIDGET (self), TRUE);

  gesture = sit_gesture_click_new ();
  sit_gesture_single_set_touch_only (SIT_GESTURE_SINGLE (gesture), FALSE);
  sit_gesture_single_set_exclusive (SIT_GESTURE_SINGLE (gesture), TRUE);
  g_signal_connect (gesture, "pressed",
                    G_CALLBACK (sit_switch_click_gesture_pressed), self);
  g_signal_connect (gesture, "released",
                    G_CALLBACK (sit_switch_click_gesture_released), self);
  sit_event_controller_set_propagation_phase (SIT_EVENT_CONTROLLER (gesture),
                                              SIT_PHASE_BUBBLE);
  sit_widget_add_controller (SIT_WIDGET (self), SIT_EVENT_CONTROLLER (gesture));
  self->click_gesture = gesture;

  gesture = sit_gesture_pan_new (SIT_ORIENTATION_HORIZONTAL);
  sit_gesture_single_set_touch_only (SIT_GESTURE_SINGLE (gesture), FALSE);
  sit_gesture_single_set_exclusive (SIT_GESTURE_SINGLE (gesture), TRUE);
  g_signal_connect (gesture, "pan",
                    G_CALLBACK (sit_switch_pan_gesture_pan), self);
  g_signal_connect (gesture, "drag-end",
                    G_CALLBACK (sit_switch_pan_gesture_drag_end), self);
  sit_event_controller_set_propagation_phase (SIT_EVENT_CONTROLLER (gesture),
                                              SIT_PHASE_CAPTURE);
  sit_widget_add_controller (SIT_WIDGET (self), SIT_EVENT_CONTROLLER (gesture));
  self->pan_gesture = gesture;

  layout = sit_custom_layout_new (NULL,
                                  sit_switch_measure,
                                  sit_switch_allocate);
  sit_widget_set_layout_manager (SIT_WIDGET (self), layout);

  sit_settings = sit_settings_get_default ();

  self->on_image = g_object_new (SIT_TYPE_IMAGE,
                                 "accessible-role", SIT_ACCESSIBLE_ROLE_NONE,
                                 "icon-name", "switch-on-symbolic",
                                 NULL);
  sit_widget_set_parent (self->on_image, SIT_WIDGET (self));

  g_object_bind_property_full (sit_settings, "sit-show-status-shapes",
                               self->on_image, "opacity",
                               G_BINDING_SYNC_CREATE,
                               translate_switch_shapes_to_opacity,
                               NULL, NULL, NULL);

  self->off_image = g_object_new (SIT_TYPE_IMAGE,
                                  "accessible-role", SIT_ACCESSIBLE_ROLE_NONE,
                                  "icon-name", "switch-off-symbolic",
                                  NULL);
  sit_widget_set_parent (self->off_image, SIT_WIDGET (self));

  g_object_bind_property_full (sit_settings, "sit-show-status-shapes",
                               self->off_image, "opacity",
                               G_BINDING_SYNC_CREATE,
                               translate_switch_shapes_to_opacity,
                               NULL, NULL, NULL);

  self->slider = sit_gizmo_new_with_role ("slider",
                                          SIT_ACCESSIBLE_ROLE_NONE,
                                          NULL, NULL, NULL, NULL, NULL, NULL);
  sit_widget_set_parent (self->slider, SIT_WIDGET (self));

  sit_accessible_update_state (SIT_ACCESSIBLE (self),
                               SIT_ACCESSIBLE_STATE_CHECKED, FALSE,
                               -1);
  if (is_right_side (SIT_WIDGET (self), FALSE))
    self->handle_pos = 1.0;
  else
    self->handle_pos = 0.0;
}

/**
 * sit_switch_new:
 *
 * Creates a new `SitSwitch` widget.
 *
 * Returns: the newly created `SitSwitch` instance
 */
SitWidget *
sit_switch_new (void)
{
  return g_object_new (SIT_TYPE_SWITCH, NULL);
}

/**
 * sit_switch_set_active:
 * @self: a `SitSwitch`
 * @is_active: %TRUE if @self should be active, and %FALSE otherwise
 *
 * Changes the state of @self to the desired one.
 */
void
sit_switch_set_active (SitSwitch *self,
                       gboolean   is_active)
{
  g_return_if_fail (SIT_IS_SWITCH (self));

  sit_switch_end_toggle_animation (self);

  is_active = !!is_active;

  if (self->is_active != is_active)
    {
      gboolean handled;

      self->is_active = is_active;

      if (is_right_side (SIT_WIDGET (self), self->is_active))
        self->handle_pos = 1.0;
      else
        self->handle_pos = 0.0;

      g_signal_emit (self, signals[STATE_SET], 0, is_active, &handled);

      g_object_notify_by_pspec (G_OBJECT (self), switch_props[PROP_ACTIVE]);

      sit_accessible_update_state (SIT_ACCESSIBLE (self),
                                   SIT_ACCESSIBLE_STATE_CHECKED, is_active,
                                   -1);

      sit_widget_queue_allocate (SIT_WIDGET (self));
    }
}

/**
 * sit_switch_get_active:
 * @self: a `SitSwitch`
 *
 * Gets whether the `SitSwitch` is in its “on” or “off” state.
 *
 * Returns: %TRUE if the `SitSwitch` is active, and %FALSE otherwise
 */
gboolean
sit_switch_get_active (SitSwitch *self)
{
  g_return_val_if_fail (SIT_IS_SWITCH (self), FALSE);

  return self->is_active;
}

/**
 * sit_switch_set_state:
 * @self: a `SitSwitch`
 * @state: the new state
 *
 * Sets the underlying state of the `SitSwitch`.
 *
 * This function is typically called from a [signal@Sit.Switch::state-set]
 * signal handler in order to set up delayed state changes.
 *
 * See [signal@Sit.Switch::state-set] for details.
 */
void
sit_switch_set_state (SitSwitch *self,
                      gboolean   state)
{
  g_return_if_fail (SIT_IS_SWITCH (self));

  state = state != FALSE;

  if (self->state == state)
    return;

  self->state = state;

  if (state)
    sit_widget_set_state_flags (SIT_WIDGET (self), SIT_STATE_FLAG_CHECKED, FALSE);
  else
    sit_widget_unset_state_flags (SIT_WIDGET (self), SIT_STATE_FLAG_CHECKED);

  g_object_notify_by_pspec (G_OBJECT (self), switch_props[PROP_STATE]);
}

/**
 * sit_switch_get_state:
 * @self: a `SitSwitch`
 *
 * Gets the underlying state of the `SitSwitch`.
 *
 * Returns: the underlying state
 */
gboolean
sit_switch_get_state (SitSwitch *self)
{
  g_return_val_if_fail (SIT_IS_SWITCH (self), FALSE);

  return self->state;
}
