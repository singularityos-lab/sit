/* GTK - The GIMP Toolkit
 * Copyright (C) 2017, Red Hat, Inc.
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
 * SitEventControllerLegacy:
 *
 * Provides raw access to the event stream.
 *
 * It should only be used as a last resort if none of the other event
 * controllers or gestures do the job.
 */

#include "config.h"

#include "siteventcontrollerlegacy.h"
#include "siteventcontrollerprivate.h"
#include "sitmarshalers.h"
#include "sit/display/sitdisplaymarshalers.h"
#include "sitprivate.h"

struct _SitEventControllerLegacy
{
  SitEventController parent_instance;
};

struct _SitEventControllerLegacyClass
{
  SitEventControllerClass parent_class;
};

enum {
  EVENT,
  N_SIGNALS
};

static guint signals[N_SIGNALS] = { 0, };

G_DEFINE_TYPE (SitEventControllerLegacy, sit_event_controller_legacy,
               SIT_TYPE_EVENT_CONTROLLER)

static gboolean
sit_event_controller_legacy_handle_event (SitEventController *controller,
                                          SitEvent           *event,
                                          double              x,
                                          double              y)
{
  gboolean handled;

  g_signal_emit (controller, signals[EVENT], 0, event, &handled);

  return handled;
}

static void
sit_event_controller_legacy_class_init (SitEventControllerLegacyClass *klass)
{
  SitEventControllerClass *controller_class = SIT_EVENT_CONTROLLER_CLASS (klass);

  controller_class->handle_event = sit_event_controller_legacy_handle_event;

  /**
   * SitEventControllerLegacy::event:
   * @controller: the object which received the signal
   * @event: the `SitEvent` which triggered this signal
   *
   * Emitted for each SIT event delivered to @controller.
   *
   * Returns: %TRUE to stop other handlers from being invoked for the event
   *   and the emission of this signal. %FALSE to propagate the event further.
   */
  signals[EVENT] =
    g_signal_new (I_("event"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  0, _sit_boolean_handled_accumulator, NULL,
                  _sit_display_marshal_BOOLEAN__POINTER,
                  G_TYPE_BOOLEAN, 1,
                  SIT_TYPE_EVENT);

  g_signal_set_va_marshaller (signals[EVENT], G_TYPE_FROM_CLASS (klass),
                              _sit_display_marshal_BOOLEAN__POINTERv);
}

static void
sit_event_controller_legacy_init (SitEventControllerLegacy *controller)
{
}

/**
 * sit_event_controller_legacy_new:
 *
 * Creates a new legacy event controller.
 *
 * Returns: the newly created event controller.
 */
SitEventController *
sit_event_controller_legacy_new (void)
{
  return g_object_new (SIT_TYPE_EVENT_CONTROLLER_LEGACY,
                       NULL);
}
