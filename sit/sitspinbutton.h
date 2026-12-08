/* GTK - The GIMP Toolkit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
 *
 * SitSpinButton widget for GTK+
 * Copyright (C) 1998 Lars Hamann and Stefan Jeske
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
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

#pragma once


#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>


G_BEGIN_DECLS

#define SIT_TYPE_SPIN_BUTTON                  (sit_spin_button_get_type ())
#define SIT_SPIN_BUTTON(obj)                  (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_SPIN_BUTTON, SitSpinButton))
#define SIT_IS_SPIN_BUTTON(obj)               (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_SPIN_BUTTON))

/**
 * SIT_INPUT_ERROR:
 *
 * Constant to return from a signal handler for the ::input
 * signal in case of conversion failure.
 *
 * See [signal@Sit.SpinButton::input].
 */
#define SIT_INPUT_ERROR -1

/**
 * SitSpinButtonUpdatePolicy:
 * @SIT_UPDATE_ALWAYS: When refreshing your `SitSpinButton`, the value is
 *   always displayed
 * @SIT_UPDATE_IF_VALID: When refreshing your `SitSpinButton`, the value is
 *   only displayed if it is valid within the bounds of the spin button's
 *   adjustment
 *
 * Determines whether the spin button displays values outside the adjustment
 * bounds.
 *
 * See [method@Sit.SpinButton.set_update_policy].
 */
typedef enum
{
  SIT_UPDATE_ALWAYS,
  SIT_UPDATE_IF_VALID
} SitSpinButtonUpdatePolicy;

/**
 * SitSpinType:
 * @SIT_SPIN_STEP_FORWARD: Increment by the adjustments step increment.
 * @SIT_SPIN_STEP_BACKWARD: Decrement by the adjustments step increment.
 * @SIT_SPIN_PAGE_FORWARD: Increment by the adjustments page increment.
 * @SIT_SPIN_PAGE_BACKWARD: Decrement by the adjustments page increment.
 * @SIT_SPIN_HOME: Go to the adjustments lower bound.
 * @SIT_SPIN_END: Go to the adjustments upper bound.
 * @SIT_SPIN_USER_DEFINED: Change by a specified amount.
 *
 * The values of the SitSpinType enumeration are used to specify the
 * change to make in sit_spin_button_spin().
 */
typedef enum
{
  SIT_SPIN_STEP_FORWARD,
  SIT_SPIN_STEP_BACKWARD,
  SIT_SPIN_PAGE_FORWARD,
  SIT_SPIN_PAGE_BACKWARD,
  SIT_SPIN_HOME,
  SIT_SPIN_END,
  SIT_SPIN_USER_DEFINED
} SitSpinType;


typedef struct _SitSpinButton              SitSpinButton;

GDK_AVAILABLE_IN_ALL
GType           sit_spin_button_get_type           (void) G_GNUC_CONST;

GDK_AVAILABLE_IN_ALL
void            sit_spin_button_configure          (SitSpinButton  *spin_button,
                                                    SitAdjustment  *adjustment,
                                                    double          climb_rate,
                                                    guint           digits);

GDK_AVAILABLE_IN_ALL
SitWidget*      sit_spin_button_new                (SitAdjustment  *adjustment,
                                                    double          climb_rate,
                                                    guint           digits);

GDK_AVAILABLE_IN_ALL
SitWidget*      sit_spin_button_new_with_range     (double   min,
                                                    double   max,
                                                    double   step);

GDK_AVAILABLE_IN_4_14
void            sit_spin_button_set_activates_default (SitSpinButton *spin_button,
                                                       gboolean       activates_default);

GDK_AVAILABLE_IN_4_14
gboolean        sit_spin_button_get_activates_default (SitSpinButton *spin_button);

GDK_AVAILABLE_IN_ALL
void            sit_spin_button_set_adjustment     (SitSpinButton  *spin_button,
                                                    SitAdjustment  *adjustment);

GDK_AVAILABLE_IN_ALL
SitAdjustment*  sit_spin_button_get_adjustment     (SitSpinButton  *spin_button);

GDK_AVAILABLE_IN_ALL
void            sit_spin_button_set_digits         (SitSpinButton  *spin_button,
                                                    guint           digits);
GDK_AVAILABLE_IN_ALL
guint           sit_spin_button_get_digits         (SitSpinButton  *spin_button);

GDK_AVAILABLE_IN_ALL
void            sit_spin_button_set_increments     (SitSpinButton  *spin_button,
                                                    double          step,
                                                    double          page);
GDK_AVAILABLE_IN_ALL
void            sit_spin_button_get_increments     (SitSpinButton  *spin_button,
                                                    double         *step,
                                                    double         *page);

GDK_AVAILABLE_IN_ALL
void            sit_spin_button_set_range          (SitSpinButton  *spin_button,
                                                    double          min,
                                                    double          max);
GDK_AVAILABLE_IN_ALL
void            sit_spin_button_get_range          (SitSpinButton  *spin_button,
                                                    double         *min,
                                                    double         *max);

GDK_AVAILABLE_IN_ALL
double          sit_spin_button_get_value          (SitSpinButton  *spin_button);

GDK_AVAILABLE_IN_ALL
int             sit_spin_button_get_value_as_int   (SitSpinButton  *spin_button);

GDK_AVAILABLE_IN_ALL
void            sit_spin_button_set_value          (SitSpinButton  *spin_button,
                                                    double          value);

GDK_AVAILABLE_IN_ALL
void            sit_spin_button_set_update_policy  (SitSpinButton  *spin_button,
                                                    SitSpinButtonUpdatePolicy  policy);
GDK_AVAILABLE_IN_ALL
SitSpinButtonUpdatePolicy sit_spin_button_get_update_policy (SitSpinButton *spin_button);

GDK_AVAILABLE_IN_ALL
void            sit_spin_button_set_numeric        (SitSpinButton  *spin_button,
                                                    gboolean        numeric);
GDK_AVAILABLE_IN_ALL
gboolean        sit_spin_button_get_numeric        (SitSpinButton  *spin_button);

GDK_AVAILABLE_IN_ALL
void            sit_spin_button_spin               (SitSpinButton  *spin_button,
                                                    SitSpinType     direction,
                                                    double          increment);

GDK_AVAILABLE_IN_ALL
void            sit_spin_button_set_wrap           (SitSpinButton  *spin_button,
                                                    gboolean        wrap);
GDK_AVAILABLE_IN_ALL
gboolean        sit_spin_button_get_wrap           (SitSpinButton  *spin_button);

GDK_AVAILABLE_IN_ALL
void            sit_spin_button_set_snap_to_ticks  (SitSpinButton  *spin_button,
                                                    gboolean        snap_to_ticks);
GDK_AVAILABLE_IN_ALL
gboolean        sit_spin_button_get_snap_to_ticks  (SitSpinButton  *spin_button);

GDK_AVAILABLE_IN_ALL
void            sit_spin_button_set_climb_rate     (SitSpinButton  *spin_button,
                                                    double          climb_rate);
GDK_AVAILABLE_IN_ALL
double          sit_spin_button_get_climb_rate     (SitSpinButton  *spin_button);

GDK_AVAILABLE_IN_ALL
void            sit_spin_button_update             (SitSpinButton  *spin_button);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitSpinButton, g_object_unref)

G_END_DECLS

