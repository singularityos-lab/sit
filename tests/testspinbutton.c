/* testspinbutton.c
 * Copyright (C) 2004 Morten Welinder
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
#include <sit/sit.h>

static int num_windows = 0;

static gboolean done = FALSE;

static gboolean
on_delete (SitWindow *w)
{
  num_windows--;
  if (num_windows == 0)
    {
      done = TRUE;
      g_main_context_wakeup (NULL);
    }

  return FALSE;
}

static void
prepare_window_for_orientation (SitOrientation orientation)
{
  SitWidget *window, *mainbox, *wrap_button;
  int max;

  window = sit_window_new ();
  g_signal_connect (window, "close-request", G_CALLBACK (on_delete), NULL);

  mainbox = sit_box_new (SIT_ORIENTATION_VERTICAL ^ orientation, 2);
  sit_window_set_child (SIT_WINDOW (window), mainbox);

  wrap_button = sit_toggle_button_new_with_label ("Wrap");
  sit_box_append (SIT_BOX (mainbox), wrap_button);

  for (max = 9; max <= 999999999; max = max * 10 + 9)
    {
      SitAdjustment *adj = sit_adjustment_new (max,
                                               1, max,
                                               1,
                                               (max + 1) / 10,
                                               0.0);

      SitWidget *spin = sit_spin_button_new (adj, 1.0, 0);
      sit_orientable_set_orientation (SIT_ORIENTABLE (spin), orientation);
      sit_widget_set_halign (SIT_WIDGET (spin), SIT_ALIGN_CENTER);

      g_object_bind_property (wrap_button, "active", spin, "wrap", G_BINDING_SYNC_CREATE);

      SitWidget *hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 4);
      sit_box_append (SIT_BOX (hbox), spin);
      sit_box_append (SIT_BOX (mainbox), hbox);
    }

  sit_window_present (SIT_WINDOW (window));
  num_windows++;
}

int
main (int argc, char **argv)
{
  sit_init ();

  prepare_window_for_orientation (SIT_ORIENTATION_HORIZONTAL);
  prepare_window_for_orientation (SIT_ORIENTATION_VERTICAL);

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
