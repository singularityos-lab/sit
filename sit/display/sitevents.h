/* SIT - The GIMP Drawing Kit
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

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>
#include <sit/display/sitdevice.h>
#include <sit/display/sitdevicetool.h>
#include <sit/display/sitdrag.h>

G_BEGIN_DECLS

#define SIT_TYPE_EVENT          (sit_event_get_type ())
#define SIT_TYPE_EVENT_SEQUENCE (sit_event_sequence_get_type ())

#define SIT_IS_EVENT(obj)       (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_EVENT))
#define SIT_EVENT(obj)          (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_EVENT, SitEvent))

#define SIT_IS_EVENT_TYPE(event, type)  (sit_event_get_event_type ((event)) == (type))

/**
 * SIT_PRIORITY_EVENTS: (value 0)
 *
 * This is the priority that events from the X server are given in the main loop.
 */
#define SIT_PRIORITY_EVENTS	(G_PRIORITY_DEFAULT)

/**
 * SIT_PRIORITY_REDRAW: (value 120)
 *
 * This is the priority that the idle handler processing surface updates
 * is given in the main loop.
 */
#define SIT_PRIORITY_REDRAW     (G_PRIORITY_HIGH_IDLE + 20)

/**
 * SIT_EVENT_PROPAGATE:
 *
 * Use this macro as the return value for continuing the propagation of
 * an event handler.
 */
#define SIT_EVENT_PROPAGATE     (FALSE)

/**
 * SIT_EVENT_STOP:
 *
 * Use this macro as the return value for stopping the propagation of
 * an event handler.
 */
#define SIT_EVENT_STOP          (TRUE)

/**
 * SIT_BUTTON_PRIMARY:
 *
 * The primary button. This is typically the left mouse button, or the
 * right button in a left-handed setup.
 */
#define SIT_BUTTON_PRIMARY      (1)

/**
 * SIT_BUTTON_MIDDLE:
 *
 * The middle button.
 */
#define SIT_BUTTON_MIDDLE       (2)

/**
 * SIT_BUTTON_SECONDARY:
 *
 * The secondary button. This is typically the right mouse button, or the
 * left button in a left-handed setup.
 */
#define SIT_BUTTON_SECONDARY    (3)

typedef struct _SitEventSequence        SitEventSequence;
typedef struct _SitEvent                SitEvent;

#define SIT_TYPE_BUTTON_EVENT (sit_button_event_get_type())
#define SIT_TYPE_CROSSING_EVENT (sit_crossing_event_get_type())
#define SIT_TYPE_DELETE_EVENT (sit_delete_event_get_type())
#define SIT_TYPE_DND_EVENT (sit_dnd_event_get_type())
#define SIT_TYPE_FOCUS_EVENT (sit_focus_event_get_type())
#define SIT_TYPE_GRAB_BROKEN_EVENT (sit_grab_broken_event_get_type())
#define SIT_TYPE_KEY_EVENT (sit_key_event_get_type())
#define SIT_TYPE_MOTION_EVENT (sit_motion_event_get_type())
#define SIT_TYPE_PAD_EVENT (sit_pad_event_get_type())
#define SIT_TYPE_PROXIMITY_EVENT (sit_proximity_event_get_type())
#define SIT_TYPE_SCROLL_EVENT (sit_scroll_event_get_type())
#define SIT_TYPE_TOUCH_EVENT (sit_touch_event_get_type())
#define SIT_TYPE_TOUCHPAD_EVENT (sit_touchpad_event_get_type())

typedef struct _SitButtonEvent          SitButtonEvent;
typedef struct _SitCrossingEvent        SitCrossingEvent;
typedef struct _SitDeleteEvent          SitDeleteEvent;
typedef struct _SitDNDEvent             SitDNDEvent;
typedef struct _SitFocusEvent           SitFocusEvent;
typedef struct _SitGrabBrokenEvent      SitGrabBrokenEvent;
typedef struct _SitKeyEvent             SitKeyEvent;
typedef struct _SitMotionEvent          SitMotionEvent;
typedef struct _SitPadEvent             SitPadEvent;
typedef struct _SitProximityEvent       SitProximityEvent;
typedef struct _SitScrollEvent          SitScrollEvent;
typedef struct _SitTouchEvent           SitTouchEvent;
typedef struct _SitTouchpadEvent        SitTouchpadEvent;

/**
 * SitEventType:
 * @SIT_DELETE: the window manager has requested that the toplevel surface be
 *   hidden or destroyed, usually when the user clicks on a special icon in the
 *   title bar.
 * @SIT_MOTION_NOTIFY: the pointer (usually a mouse) has moved.
 * @SIT_BUTTON_PRESS: a mouse button has been pressed.
 * @SIT_BUTTON_RELEASE: a mouse button has been released.
 * @SIT_KEY_PRESS: a key has been pressed.
 * @SIT_KEY_RELEASE: a key has been released.
 * @SIT_ENTER_NOTIFY: the pointer has entered the surface.
 * @SIT_LEAVE_NOTIFY: the pointer has left the surface.
 * @SIT_FOCUS_CHANGE: the keyboard focus has entered or left the surface.
 * @SIT_PROXIMITY_IN: an input device has moved into contact with a sensing
 *   surface (e.g. a touchscreen or graphics tablet).
 * @SIT_PROXIMITY_OUT: an input device has moved out of contact with a sensing
 *   surface.
 * @SIT_DRAG_ENTER: the mouse has entered the surface while a drag is in progress.
 * @SIT_DRAG_LEAVE: the mouse has left the surface while a drag is in progress.
 * @SIT_DRAG_MOTION: the mouse has moved in the surface while a drag is in
 *   progress.
 * @SIT_DROP_START: a drop operation onto the surface has started.
 * @SIT_SCROLL: the scroll wheel was turned
 * @SIT_GRAB_BROKEN: a pointer or keyboard grab was broken.
 * @SIT_TOUCH_BEGIN: A new touch event sequence has just started.
 * @SIT_TOUCH_UPDATE: A touch event sequence has been updated.
 * @SIT_TOUCH_END: A touch event sequence has finished.
 * @SIT_TOUCH_CANCEL: A touch event sequence has been canceled.
 * @SIT_TOUCHPAD_SWIPE: A touchpad swipe gesture event, the current state
 *   is determined by its phase field.
 * @SIT_TOUCHPAD_PINCH: A touchpad pinch gesture event, the current state
 *   is determined by its phase field.
 * @SIT_PAD_BUTTON_PRESS: A tablet pad button press event.
 * @SIT_PAD_BUTTON_RELEASE: A tablet pad button release event.
 * @SIT_PAD_RING: A tablet pad axis event from a "ring".
 * @SIT_PAD_STRIP: A tablet pad axis event from a "strip".
 * @SIT_PAD_GROUP_MODE: A tablet pad group mode change.
 * @SIT_PAD_DIAL: A tablet pad axis event from a "dial".
 * @SIT_EVENT_LAST: marks the end of the SitEventType enumeration.
 *
 * Specifies the type of the event.
 */
/**
  * SIT_TOUCHPAD_HOLD:
  *
  * A touchpad hold gesture event, the current state is determined by its phase
  * field.
  *
  * Since: 4.6
  */
typedef enum
{
  SIT_DELETE,
  SIT_MOTION_NOTIFY,
  SIT_BUTTON_PRESS,
  SIT_BUTTON_RELEASE,
  SIT_KEY_PRESS,
  SIT_KEY_RELEASE,
  SIT_ENTER_NOTIFY,
  SIT_LEAVE_NOTIFY,
  SIT_FOCUS_CHANGE,
  SIT_PROXIMITY_IN,
  SIT_PROXIMITY_OUT,
  SIT_DRAG_ENTER,
  SIT_DRAG_LEAVE,
  SIT_DRAG_MOTION,
  SIT_DROP_START,
  SIT_SCROLL,
  SIT_GRAB_BROKEN,
  SIT_TOUCH_BEGIN,
  SIT_TOUCH_UPDATE,
  SIT_TOUCH_END,
  SIT_TOUCH_CANCEL,
  SIT_TOUCHPAD_SWIPE,
  SIT_TOUCHPAD_PINCH,
  SIT_PAD_BUTTON_PRESS,
  SIT_PAD_BUTTON_RELEASE,
  SIT_PAD_RING,
  SIT_PAD_STRIP,
  SIT_PAD_GROUP_MODE,
  SIT_TOUCHPAD_HOLD,
  SIT_PAD_DIAL,
  SIT_EVENT_LAST        /* helper variable for decls */
} SitEventType;

/**
 * SitTouchpadGesturePhase:
 * @SIT_TOUCHPAD_GESTURE_PHASE_BEGIN: The gesture has begun.
 * @SIT_TOUCHPAD_GESTURE_PHASE_UPDATE: The gesture has been updated.
 * @SIT_TOUCHPAD_GESTURE_PHASE_END: The gesture was finished, changes
 *   should be permanently applied.
 * @SIT_TOUCHPAD_GESTURE_PHASE_CANCEL: The gesture was cancelled, all
 *   changes should be undone.
 *
 * Specifies the current state of a touchpad gesture.
 *
 * All gestures are guaranteed to begin with an event with phase
 * %SIT_TOUCHPAD_GESTURE_PHASE_BEGIN, followed by 0 or several events
 * with phase %SIT_TOUCHPAD_GESTURE_PHASE_UPDATE.
 *
 * A finished gesture may have 2 possible outcomes, an event with phase
 * %SIT_TOUCHPAD_GESTURE_PHASE_END will be emitted when the gesture is
 * considered successful, this should be used as the hint to perform any
 * permanent changes.

 * Cancelled gestures may be so for a variety of reasons, due to hardware
 * or the compositor, or due to the gesture recognition layers hinting the
 * gesture did not finish resolutely (eg. a 3rd finger being added during
 * a pinch gesture). In these cases, the last event will report the phase
 * %SIT_TOUCHPAD_GESTURE_PHASE_CANCEL, this should be used as a hint
 * to undo any visible/permanent changes that were done throughout the
 * progress of the gesture.
 */
typedef enum
{
  SIT_TOUCHPAD_GESTURE_PHASE_BEGIN,
  SIT_TOUCHPAD_GESTURE_PHASE_UPDATE,
  SIT_TOUCHPAD_GESTURE_PHASE_END,
  SIT_TOUCHPAD_GESTURE_PHASE_CANCEL
} SitTouchpadGesturePhase;

/**
 * SitScrollDirection:
 * @SIT_SCROLL_UP: the surface is scrolled up.
 * @SIT_SCROLL_DOWN: the surface is scrolled down.
 * @SIT_SCROLL_LEFT: the surface is scrolled to the left.
 * @SIT_SCROLL_RIGHT: the surface is scrolled to the right.
 * @SIT_SCROLL_SMOOTH: the scrolling is determined by the delta values
 *   in scroll events. See sit_scroll_event_get_deltas()
 *
 * Specifies the direction for scroll events.
 */
typedef enum
{
  SIT_SCROLL_UP,
  SIT_SCROLL_DOWN,
  SIT_SCROLL_LEFT,
  SIT_SCROLL_RIGHT,
  SIT_SCROLL_SMOOTH
} SitScrollDirection;

/**
 * SitScrollUnit:
 * @SIT_SCROLL_UNIT_WHEEL: The delta is in number of wheel clicks.
 * @SIT_SCROLL_UNIT_SURFACE: The delta is in surface pixels to scroll directly
 *   on screen.
 *
 * Specifies the unit of scroll deltas.
 *
 * When you get %SIT_SCROLL_UNIT_WHEEL, a delta of 1.0 means 1 wheel detent
 * click in the south direction, 2.0 means 2 wheel detent clicks in the south
 * direction... This is the same logic for negative values but in the north
 * direction.
 *
 * If you get %SIT_SCROLL_UNIT_SURFACE, are managing a scrollable view and get a
 * value of 123, you have to scroll 123 surface logical pixels right if it's
 * @delta_x or down if it's @delta_y. This is the same logic for negative values
 * but you have to scroll left instead of right if it's @delta_x and up instead
 * of down if it's @delta_y.
 *
 * 1 surface logical pixel is equal to 1 real screen pixel multiplied by the
 * final scale factor of your graphical interface (the product of the desktop
 * scale factor and eventually a custom scale factor in your app).
 *
 * Since: 4.8
 */
typedef enum
{
  SIT_SCROLL_UNIT_WHEEL,
  SIT_SCROLL_UNIT_SURFACE
} SitScrollUnit;

/**
 * SitNotifyType:
 * @SIT_NOTIFY_ANCESTOR: the surface is entered from an ancestor or
 *   left towards an ancestor.
 * @SIT_NOTIFY_VIRTUAL: the pointer moves between an ancestor and an
 *   inferior of the surface.
 * @SIT_NOTIFY_INFERIOR: the surface is entered from an inferior or
 *   left towards an inferior.
 * @SIT_NOTIFY_NONLINEAR: the surface is entered from or left towards
 *   a surface which is neither an ancestor nor an inferior.
 * @SIT_NOTIFY_NONLINEAR_VIRTUAL: the pointer moves between two surfaces
 *   which are not ancestors of each other and the surface is part of
 *   the ancestor chain between one of these surfaces and their least
 *   common ancestor.
 * @SIT_NOTIFY_UNKNOWN: an unknown type of enter/leave event occurred.
 *
 * Specifies the kind of crossing for enter and leave events.
 *
 * See the X11 protocol specification of LeaveNotify for
 * full details of crossing event generation.
 */
typedef enum
{
  SIT_NOTIFY_ANCESTOR		= 0,
  SIT_NOTIFY_VIRTUAL		= 1,
  SIT_NOTIFY_INFERIOR		= 2,
  SIT_NOTIFY_NONLINEAR		= 3,
  SIT_NOTIFY_NONLINEAR_VIRTUAL	= 4,
  SIT_NOTIFY_UNKNOWN		= 5
} SitNotifyType;

/**
 * SitCrossingMode:
 * @SIT_CROSSING_NORMAL: crossing because of pointer motion.
 * @SIT_CROSSING_GRAB: crossing because a grab is activated.
 * @SIT_CROSSING_UNGRAB: crossing because a grab is deactivated.
 * @SIT_CROSSING_SIT_GRAB: crossing because a SIT grab is activated.
 * @SIT_CROSSING_SIT_UNGRAB: crossing because a SIT grab is deactivated.
 * @SIT_CROSSING_STATE_CHANGED: crossing because a SIT widget changed
 *   state (e.g. sensitivity).
 * @SIT_CROSSING_TOUCH_BEGIN: crossing because a touch sequence has begun,
 *   this event is synthetic as the pointer might have not left the surface.
 * @SIT_CROSSING_TOUCH_END: crossing because a touch sequence has ended,
 *   this event is synthetic as the pointer might have not left the surface.
 * @SIT_CROSSING_DEVICE_SWITCH: crossing because of a device switch (i.e.
 *   a mouse taking control of the pointer after a touch device), this event
 *   is synthetic as the pointer didn’t leave the surface.
 *
 * Specifies the crossing mode for enter and leave events.
 */
typedef enum
{
  SIT_CROSSING_NORMAL,
  SIT_CROSSING_GRAB,
  SIT_CROSSING_UNGRAB,
  SIT_CROSSING_SIT_GRAB,
  SIT_CROSSING_SIT_UNGRAB,
  SIT_CROSSING_STATE_CHANGED,
  SIT_CROSSING_TOUCH_BEGIN,
  SIT_CROSSING_TOUCH_END,
  SIT_CROSSING_DEVICE_SWITCH
} SitCrossingMode;

SIT_AVAILABLE_IN_ALL
GType                   sit_event_get_type              (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
GType                   sit_event_sequence_get_type     (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitEvent *              sit_event_ref                   (SitEvent *event);
SIT_AVAILABLE_IN_ALL
void                    sit_event_unref                 (SitEvent *event);

SIT_AVAILABLE_IN_ALL
SitEventType            sit_event_get_event_type        (SitEvent *event);

SIT_AVAILABLE_IN_ALL
SitSurface *            sit_event_get_surface           (SitEvent *event);

SIT_AVAILABLE_IN_ALL
SitSeat *               sit_event_get_seat              (SitEvent *event);

SIT_AVAILABLE_IN_ALL
SitDevice *             sit_event_get_device            (SitEvent *event);

SIT_AVAILABLE_IN_ALL
SitDeviceTool *         sit_event_get_device_tool       (SitEvent *event);

SIT_AVAILABLE_IN_ALL
guint32                 sit_event_get_time              (SitEvent *event);

SIT_AVAILABLE_IN_ALL
SitDisplay *            sit_event_get_display           (SitEvent *event);

SIT_AVAILABLE_IN_ALL
SitEventSequence *      sit_event_get_event_sequence    (SitEvent *event);

SIT_AVAILABLE_IN_ALL
SitModifierType         sit_event_get_modifier_state    (SitEvent *event);

SIT_AVAILABLE_IN_ALL
gboolean                sit_event_get_position          (SitEvent  *event,
					                 double	   *x,
					                 double	   *y);
SIT_AVAILABLE_IN_ALL
gboolean                sit_event_get_axes              (SitEvent  *event,
                                                         double   **axes,
                                                         guint     *n_axes);
SIT_AVAILABLE_IN_ALL
gboolean                sit_event_get_axis              (SitEvent   *event,
                                                         SitAxisUse  axis_use,
                                                         double     *value);
SIT_AVAILABLE_IN_ALL
SitTimeCoord *          sit_event_get_history           (SitEvent *event,
                                                         guint    *out_n_coords);
SIT_AVAILABLE_IN_ALL
gboolean                sit_event_get_pointer_emulated (SitEvent *event);

SIT_AVAILABLE_IN_ALL
GType                   sit_button_event_get_type       (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
guint                   sit_button_event_get_button     (SitEvent *event);
SIT_AVAILABLE_IN_ALL
GType                   sit_scroll_event_get_type       (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitScrollDirection      sit_scroll_event_get_direction  (SitEvent *event);
SIT_AVAILABLE_IN_ALL
void                    sit_scroll_event_get_deltas     (SitEvent *event,
                                                         double   *delta_x,
                                                         double   *delta_y);
SIT_AVAILABLE_IN_4_8
SitScrollUnit           sit_scroll_event_get_unit       (SitEvent *event);

SIT_AVAILABLE_IN_ALL
gboolean                sit_scroll_event_is_stop        (SitEvent *event);
SIT_AVAILABLE_IN_4_20
SitScrollRelativeDirection
                        sit_scroll_event_get_relative_direction (SitEvent *event);
SIT_AVAILABLE_IN_ALL
GType                   sit_key_event_get_type          (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
guint                   sit_key_event_get_keyval        (SitEvent *event);
SIT_AVAILABLE_IN_ALL
guint                   sit_key_event_get_keycode       (SitEvent *event);
SIT_AVAILABLE_IN_ALL
SitModifierType         sit_key_event_get_consumed_modifiers (SitEvent *event);
SIT_AVAILABLE_IN_ALL
guint                   sit_key_event_get_layout        (SitEvent *event);
SIT_AVAILABLE_IN_ALL
guint                   sit_key_event_get_level         (SitEvent *event);
SIT_AVAILABLE_IN_ALL
gboolean                sit_key_event_is_modifier       (SitEvent *event);
SIT_AVAILABLE_IN_ALL
GType                   sit_focus_event_get_type        (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
gboolean                sit_focus_event_get_in          (SitEvent *event);
SIT_AVAILABLE_IN_ALL
GType                   sit_touch_event_get_type        (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
gboolean                sit_touch_event_get_emulating_pointer (SitEvent *event);
SIT_AVAILABLE_IN_ALL
GType                   sit_crossing_event_get_type     (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitCrossingMode         sit_crossing_event_get_mode     (SitEvent *event);
SIT_AVAILABLE_IN_ALL
SitNotifyType           sit_crossing_event_get_detail   (SitEvent *event);
SIT_AVAILABLE_IN_ALL
gboolean                sit_crossing_event_get_focus    (SitEvent *event);
SIT_AVAILABLE_IN_ALL
GType                   sit_touchpad_event_get_type     (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitTouchpadGesturePhase
                        sit_touchpad_event_get_gesture_phase (SitEvent *event);
SIT_AVAILABLE_IN_ALL
guint                   sit_touchpad_event_get_n_fingers     (SitEvent *event);
SIT_AVAILABLE_IN_ALL
void                    sit_touchpad_event_get_deltas        (SitEvent *event,
                                                              double   *dx,
                                                              double   *dy);
SIT_AVAILABLE_IN_ALL
double                  sit_touchpad_event_get_pinch_angle_delta (SitEvent *event);
SIT_AVAILABLE_IN_ALL
double                  sit_touchpad_event_get_pinch_scale       (SitEvent *event);
SIT_AVAILABLE_IN_ALL
GType                   sit_pad_event_get_type          (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
guint                   sit_pad_event_get_button        (SitEvent *event);
SIT_AVAILABLE_IN_ALL
void                    sit_pad_event_get_axis_value    (SitEvent *event,
                                                         guint    *index,
                                                         double   *value);
SIT_AVAILABLE_IN_ALL
void                    sit_pad_event_get_group_mode    (SitEvent *event,
                                                         guint    *group,
                                                         guint    *mode);
SIT_AVAILABLE_IN_ALL
GType                   sit_dnd_event_get_type          (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitDropOperation *               sit_dnd_event_get_drop          (SitEvent *event);
SIT_AVAILABLE_IN_ALL
GType                   sit_grab_broken_event_get_type  (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitSurface *            sit_grab_broken_event_get_grab_surface (SitEvent *event);
SIT_AVAILABLE_IN_ALL
gboolean                sit_grab_broken_event_get_implicit     (SitEvent *event);

SIT_AVAILABLE_IN_ALL
GType                   sit_motion_event_get_type       (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
GType                   sit_delete_event_get_type       (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
GType                   sit_proximity_event_get_type    (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
gboolean                sit_event_triggers_context_menu (SitEvent *event);

SIT_AVAILABLE_IN_ALL
gboolean                sit_events_get_distance         (SitEvent *event1,
                                                         SitEvent *event2,
                                                         double   *distance);
SIT_AVAILABLE_IN_ALL
gboolean                sit_events_get_angle            (SitEvent *event1,
                                                         SitEvent *event2,
                                                         double   *angle);
SIT_AVAILABLE_IN_ALL
gboolean                sit_events_get_center           (SitEvent *event1,
                                                         SitEvent *event2,
                                                         double   *x,
                                                         double   *y);

/**
 * SitKeyMatch:
 * @SIT_KEY_MATCH_NONE: The key event does not match
 * @SIT_KEY_MATCH_PARTIAL: The key event matches if keyboard state
 *   (specifically, the currently active group) is ignored
 * @SIT_KEY_MATCH_EXACT: The key event matches
 *
 * Describes how well an event matches a given keyval and modifiers.
 *
 * `SitKeyMatch` values are returned by [method@Sit.KeyEvent.matches].
 */
typedef enum {
  SIT_KEY_MATCH_NONE,
  SIT_KEY_MATCH_PARTIAL,
  SIT_KEY_MATCH_EXACT
} SitKeyMatch;

SIT_AVAILABLE_IN_ALL
SitKeyMatch            sit_key_event_matches (SitEvent        *event,
                                              guint            keyval,
                                              SitModifierType  modifiers);

SIT_AVAILABLE_IN_ALL
gboolean               sit_key_event_get_match (SitEvent        *event,
                                                guint           *keyval,
                                                SitModifierType *modifiers);


G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitEvent, sit_event_unref)

G_END_DECLS

