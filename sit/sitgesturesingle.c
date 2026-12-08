/* GTK - The GIMP Toolkit
 * Copyright (C) 2012, One Laptop Per Child.
 * Copyright (C) 2014, Red Hat, Inc.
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
 * Author(s): Carlos Garnacho <carlosg@gnome.org>
 */

/**
 * SitGestureSingle:
 *
 * A `SitGesture` subclass optimized for singe-touch and mouse gestures.
 *
 * Under interaction, these gestures stick to the first interacting sequence,
 * which is accessible through [method@Sit.GestureSingle.get_current_sequence]
 * while the gesture is being interacted with.
 *
 * By default gestures react to both %SIT_BUTTON_PRIMARY and touch events.
 * [method@Sit.GestureSingle.set_touch_only] can be used to change the
 * touch behavior. Callers may also specify a different mouse button number
 * to interact with through [method@Sit.GestureSingle.set_button], or react
 * to any mouse button by setting it to 0. While the gesture is active, the
 * button being currently pressed can be known through
 * [method@Sit.GestureSingle.get_current_button].
 */

#include "config.h"
#include "sitgesturesingle.h"
#include "sitgesturesingleprivate.h"
#include "sitgestureclick.h"
#include "sitprivate.h"
#include "sitdebug.h"

typedef struct _SitGestureSinglePrivate SitGestureSinglePrivate;

struct _SitGestureSinglePrivate
{
  SitEventSequence *current_sequence;
  guint button;
  guint current_button;
  guint touch_only : 1;
  guint exclusive  : 1;
};

enum {
  PROP_TOUCH_ONLY = 1,
  PROP_EXCLUSIVE,
  PROP_BUTTON,
  LAST_PROP
};

static GParamSpec *properties[LAST_PROP] = { NULL, };

G_DEFINE_TYPE_WITH_PRIVATE (SitGestureSingle, sit_gesture_single, SIT_TYPE_GESTURE)

static void
sit_gesture_single_get_property (GObject    *object,
                                 guint       prop_id,
                                 GValue     *value,
                                 GParamSpec *pspec)
{
  SitGestureSinglePrivate *priv;

  priv = sit_gesture_single_get_instance_private (SIT_GESTURE_SINGLE (object));

  switch (prop_id)
    {
    case PROP_TOUCH_ONLY:
      g_value_set_boolean (value, priv->touch_only);
      break;
    case PROP_EXCLUSIVE:
      g_value_set_boolean (value, priv->exclusive);
      break;
    case PROP_BUTTON:
      g_value_set_uint (value, priv->button);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
sit_gesture_single_set_property (GObject      *object,
                                 guint         prop_id,
                                 const GValue *value,
                                 GParamSpec   *pspec)
{
  switch (prop_id)
    {
    case PROP_TOUCH_ONLY:
      sit_gesture_single_set_touch_only (SIT_GESTURE_SINGLE (object),
                                         g_value_get_boolean (value));
      break;
    case PROP_EXCLUSIVE:
      sit_gesture_single_set_exclusive (SIT_GESTURE_SINGLE (object),
                                        g_value_get_boolean (value));
      break;
    case PROP_BUTTON:
      sit_gesture_single_set_button (SIT_GESTURE_SINGLE (object),
                                     g_value_get_uint (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
sit_gesture_single_cancel (SitGesture       *gesture,
                           SitEventSequence *sequence)
{
  SitGestureSinglePrivate *priv;

  priv = sit_gesture_single_get_instance_private (SIT_GESTURE_SINGLE (gesture));

  if (sequence == priv->current_sequence)
    priv->current_button = 0;
}

static gboolean
sit_gesture_single_handle_event (SitEventController *controller,
                                 SitEvent           *event,
                                 double              x,
                                 double              y)
{
  SitEventSequence *sequence = NULL;
  SitGestureSinglePrivate *priv;
  SitDevice *source_device;
  SitInputSource source;
  guint button = 0, state, i;
  gboolean retval;
  SitEventType event_type;

  source_device = sit_event_get_device (event);

  if (!source_device)
    return FALSE;

  priv = sit_gesture_single_get_instance_private (SIT_GESTURE_SINGLE (controller));
  source = sit_device_get_source (source_device);

  event_type = sit_event_get_event_type (event);

  switch ((guint) event_type)
    {
    case SIT_TOUCH_BEGIN:
    case SIT_TOUCH_END:
    case SIT_TOUCH_UPDATE:
      if (priv->exclusive && !sit_touch_event_get_emulating_pointer (event))
        return FALSE;

      sequence = sit_event_get_event_sequence (event);
      if (SIT_IS_GESTURE_CLICK (controller) && priv->button == SIT_BUTTON_SECONDARY)
        button = SIT_BUTTON_SECONDARY;
      else
        button = 1;
      break;
    case SIT_BUTTON_PRESS:
    case SIT_BUTTON_RELEASE:
      if (priv->touch_only && source != SIT_SOURCE_TOUCHSCREEN)
        return FALSE;

      button = sit_button_event_get_button (event);
      break;
    case SIT_MOTION_NOTIFY:
      if (!sit_gesture_handles_sequence (SIT_GESTURE (controller), sequence))
        return FALSE;
      if (priv->touch_only && source != SIT_SOURCE_TOUCHSCREEN)
        return FALSE;
      state = sit_event_get_modifier_state (event);

      if (priv->current_button > 0 && priv->current_button <= 5 &&
          (state & (SIT_BUTTON1_MASK << (priv->current_button - 1))))
        button = priv->current_button;
      else if (priv->current_button == 0)
        {
          /* No current button, find out from the mask */
          for (i = 0; i < 3; i++)
            {
              if ((state & (SIT_BUTTON1_MASK << i)) == 0)
                continue;
              button = i + 1;
              break;
            }
        }

      break;
    case SIT_TOUCHPAD_HOLD:
      if (sit_touchpad_event_get_n_fingers (event) == 1)
        return FALSE;
      G_GNUC_FALLTHROUGH;
    case SIT_TOUCH_CANCEL:
    case SIT_GRAB_BROKEN:
    case SIT_TOUCHPAD_SWIPE:
      return SIT_EVENT_CONTROLLER_CLASS (sit_gesture_single_parent_class)->handle_event (controller, event, x, y);
      break;
    default:
      return FALSE;
    }

  if (button == 0 ||
      (priv->button != 0 && priv->button != button) ||
      (priv->current_button != 0 && priv->current_button != button))
    {
      if (sit_gesture_is_active (SIT_GESTURE (controller)))
        sit_event_controller_reset (controller);
      return FALSE;
    }

  if (event_type == SIT_BUTTON_PRESS || event_type == SIT_TOUCH_BEGIN ||
      event_type == SIT_MOTION_NOTIFY || event_type == SIT_TOUCH_UPDATE)
    {
      if (!sit_gesture_is_active (SIT_GESTURE (controller)))
        priv->current_sequence = sequence;

      priv->current_button = button;
    }

  retval = SIT_EVENT_CONTROLLER_CLASS (sit_gesture_single_parent_class)->handle_event (controller, event, x, y);

  if (sequence == priv->current_sequence &&
      (event_type == SIT_BUTTON_RELEASE || event_type == SIT_TOUCH_END))
    priv->current_button = 0;
  else if (priv->current_sequence == sequence &&
           !sit_gesture_handles_sequence (SIT_GESTURE (controller), sequence))
    {
      if (button == priv->current_button && event_type == SIT_BUTTON_PRESS)
        priv->current_button = 0;
      else if (sequence == priv->current_sequence && event_type == SIT_TOUCH_BEGIN)
        priv->current_sequence = NULL;
    }

  return retval;
}

static void
sit_gesture_single_class_init (SitGestureSingleClass *klass)
{
  SitEventControllerClass *controller_class = SIT_EVENT_CONTROLLER_CLASS (klass);
  SitGestureClass *gesture_class = SIT_GESTURE_CLASS (klass);
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->get_property = sit_gesture_single_get_property;
  object_class->set_property = sit_gesture_single_set_property;

  controller_class->handle_event = sit_gesture_single_handle_event;

  gesture_class->cancel = sit_gesture_single_cancel;

  /**
   * SitGestureSingle:touch-only:
   *
   * Whether the gesture handles only touch events.
   */
  properties[PROP_TOUCH_ONLY] =
      g_param_spec_boolean ("touch-only", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitGestureSingle:exclusive:
   *
   * Whether the gesture is exclusive.
   *
   * Exclusive gestures only listen to pointer and pointer emulated events.
   */
  properties[PROP_EXCLUSIVE] =
      g_param_spec_boolean ("exclusive", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitGestureSingle:button:
   *
   * Mouse button number to listen to, or 0 to listen for any button.
   */
  properties[PROP_BUTTON] =
      g_param_spec_uint ("button", NULL, NULL,
                         0, G_MAXUINT,
                         SIT_BUTTON_PRIMARY,
                         SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, LAST_PROP, properties);
}

static void
sit_gesture_single_init (SitGestureSingle *gesture)
{
  SitGestureSinglePrivate *priv;

  priv = sit_gesture_single_get_instance_private (gesture);
  priv->touch_only = FALSE;
  priv->button = SIT_BUTTON_PRIMARY;
}

/**
 * sit_gesture_single_get_touch_only:
 * @gesture: a `SitGestureSingle`
 *
 * Returns %TRUE if the gesture is only triggered by touch events.
 *
 * Returns: %TRUE if the gesture only handles touch events
 */
gboolean
sit_gesture_single_get_touch_only (SitGestureSingle *gesture)
{
  SitGestureSinglePrivate *priv;

  g_return_val_if_fail (SIT_IS_GESTURE_SINGLE (gesture), FALSE);

  priv = sit_gesture_single_get_instance_private (gesture);

  return priv->touch_only;
}

/**
 * sit_gesture_single_set_touch_only:
 * @gesture: a `SitGestureSingle`
 * @touch_only: whether @gesture handles only touch events
 *
 * Sets whether to handle only touch events.
 *
 * If @touch_only is %TRUE, @gesture will only handle events of type
 * %SIT_TOUCH_BEGIN, %SIT_TOUCH_UPDATE or %SIT_TOUCH_END. If %FALSE,
 * mouse events will be handled too.
 */
void
sit_gesture_single_set_touch_only (SitGestureSingle *gesture,
                                   gboolean          touch_only)
{
  SitGestureSinglePrivate *priv;

  g_return_if_fail (SIT_IS_GESTURE_SINGLE (gesture));

  touch_only = touch_only != FALSE;
  priv = sit_gesture_single_get_instance_private (gesture);

  if (priv->touch_only == touch_only)
    return;

  priv->touch_only = touch_only;
  g_object_notify_by_pspec (G_OBJECT (gesture), properties[PROP_TOUCH_ONLY]);
}

/**
 * sit_gesture_single_get_exclusive:
 * @gesture: a `SitGestureSingle`
 *
 * Gets whether a gesture is exclusive.
 *
 * For more information, see [method@Sit.GestureSingle.set_exclusive].
 *
 * Returns: Whether the gesture is exclusive
 */
gboolean
sit_gesture_single_get_exclusive (SitGestureSingle *gesture)
{
  SitGestureSinglePrivate *priv;

  g_return_val_if_fail (SIT_IS_GESTURE_SINGLE (gesture), FALSE);

  priv = sit_gesture_single_get_instance_private (gesture);

  return priv->exclusive;
}

/**
 * sit_gesture_single_set_exclusive:
 * @gesture: a `SitGestureSingle`
 * @exclusive: %TRUE to make @gesture exclusive
 *
 * Sets whether @gesture is exclusive.
 *
 * An exclusive gesture will only handle pointer and "pointer emulated"
 * touch events, so at any given time, there is only one sequence able
 * to interact with those.
 */
void
sit_gesture_single_set_exclusive (SitGestureSingle *gesture,
                                  gboolean          exclusive)
{
  SitGestureSinglePrivate *priv;

  g_return_if_fail (SIT_IS_GESTURE_SINGLE (gesture));

  exclusive = exclusive != FALSE;
  priv = sit_gesture_single_get_instance_private (gesture);

  if (priv->exclusive == exclusive)
    return;

  priv->exclusive = exclusive;
  g_object_notify_by_pspec (G_OBJECT (gesture), properties[PROP_EXCLUSIVE]);
}

/**
 * sit_gesture_single_get_button:
 * @gesture: a `SitGestureSingle`
 *
 * Returns the button number @gesture listens for.
 *
 * If this is 0, the gesture reacts to any button press.
 *
 * Returns: The button number, or 0 for any button
 */
guint
sit_gesture_single_get_button (SitGestureSingle *gesture)
{
  SitGestureSinglePrivate *priv;

  g_return_val_if_fail (SIT_IS_GESTURE_SINGLE (gesture), 0);

  priv = sit_gesture_single_get_instance_private (gesture);

  return priv->button;
}

/**
 * sit_gesture_single_set_button:
 * @gesture: a `SitGestureSingle`
 * @button: button number to listen to, or 0 for any button
 *
 * Sets the button number @gesture listens to.
 *
 * If non-0, every button press from a different button
 * number will be ignored. Touch events implicitly match
 * with button 1.
 */
void
sit_gesture_single_set_button (SitGestureSingle *gesture,
                               guint             button)
{
  SitGestureSinglePrivate *priv;

  g_return_if_fail (SIT_IS_GESTURE_SINGLE (gesture));

  priv = sit_gesture_single_get_instance_private (gesture);

  if (priv->button == button)
    return;

  priv->button = button;
  g_object_notify_by_pspec (G_OBJECT (gesture), properties[PROP_BUTTON]);
}

/**
 * sit_gesture_single_get_current_button:
 * @gesture: a `SitGestureSingle`
 *
 * Returns the button number currently interacting
 * with @gesture, or 0 if there is none.
 *
 * Returns: The current button number
 */
guint
sit_gesture_single_get_current_button (SitGestureSingle *gesture)
{
  SitGestureSinglePrivate *priv;

  g_return_val_if_fail (SIT_IS_GESTURE_SINGLE (gesture), 0);

  priv = sit_gesture_single_get_instance_private (gesture);

  return priv->current_button;
}

/**
 * sit_gesture_single_get_current_sequence:
 * @gesture: a `SitGestureSingle`
 *
 * Returns the event sequence currently interacting with @gesture.
 *
 * This is only meaningful if [method@Sit.Gesture.is_active]
 * returns %TRUE.
 *
 * Returns: (nullable): the current sequence
 */
SitEventSequence *
sit_gesture_single_get_current_sequence (SitGestureSingle *gesture)
{
  SitGestureSinglePrivate *priv;

  g_return_val_if_fail (SIT_IS_GESTURE_SINGLE (gesture), NULL);

  priv = sit_gesture_single_get_instance_private (gesture);

  return priv->current_sequence;
}
