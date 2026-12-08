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

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/display.h>
#include <sit/sittypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_ADJUSTMENT                  (sit_adjustment_get_type ())
#define SIT_ADJUSTMENT(obj)                  (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_ADJUSTMENT, SitAdjustment))
#define SIT_ADJUSTMENT_CLASS(klass)          (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_ADJUSTMENT, SitAdjustmentClass))
#define SIT_IS_ADJUSTMENT(obj)               (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_ADJUSTMENT))
#define SIT_IS_ADJUSTMENT_CLASS(klass)       (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_ADJUSTMENT))
#define SIT_ADJUSTMENT_GET_CLASS(obj)        (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_ADJUSTMENT, SitAdjustmentClass))


typedef struct _SitAdjustmentClass    SitAdjustmentClass;

struct _SitAdjustment
{
  GInitiallyUnowned parent_instance;
};

struct _SitAdjustmentClass
{
  GInitiallyUnownedClass parent_class;

  void (* changed)       (SitAdjustment *adjustment);
  void (* value_changed) (SitAdjustment *adjustment);

  /* Padding for future expansion */
  void (*_sit_reserved1) (void);
  void (*_sit_reserved2) (void);
  void (*_sit_reserved3) (void);
  void (*_sit_reserved4) (void);
};


SIT_AVAILABLE_IN_ALL
GType      sit_adjustment_get_type              (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitAdjustment*   sit_adjustment_new             (double           value,
                                                 double           lower,
                                                 double           upper,
                                                 double           step_increment,
                                                 double           page_increment,
                                                 double           page_size);

SIT_AVAILABLE_IN_ALL
void       sit_adjustment_clamp_page            (SitAdjustment   *adjustment,
                                                 double           lower,
                                                 double           upper);

SIT_AVAILABLE_IN_ALL
double     sit_adjustment_get_value             (SitAdjustment   *adjustment);
SIT_AVAILABLE_IN_ALL
void       sit_adjustment_set_value             (SitAdjustment   *adjustment,
                                                 double           value);
SIT_AVAILABLE_IN_ALL
double     sit_adjustment_get_lower             (SitAdjustment   *adjustment);
SIT_AVAILABLE_IN_ALL
void       sit_adjustment_set_lower             (SitAdjustment   *adjustment,
                                                 double           lower);
SIT_AVAILABLE_IN_ALL
double     sit_adjustment_get_upper             (SitAdjustment   *adjustment);
SIT_AVAILABLE_IN_ALL
void       sit_adjustment_set_upper             (SitAdjustment   *adjustment,
                                                 double           upper);
SIT_AVAILABLE_IN_ALL
double     sit_adjustment_get_step_increment    (SitAdjustment   *adjustment);
SIT_AVAILABLE_IN_ALL
void       sit_adjustment_set_step_increment    (SitAdjustment   *adjustment,
                                                 double           step_increment);
SIT_AVAILABLE_IN_ALL
double     sit_adjustment_get_page_increment    (SitAdjustment   *adjustment);
SIT_AVAILABLE_IN_ALL
void       sit_adjustment_set_page_increment    (SitAdjustment   *adjustment,
                                                 double           page_increment);
SIT_AVAILABLE_IN_ALL
double     sit_adjustment_get_page_size         (SitAdjustment   *adjustment);
SIT_AVAILABLE_IN_ALL
void       sit_adjustment_set_page_size         (SitAdjustment   *adjustment,
                                                 double           page_size);

SIT_AVAILABLE_IN_ALL
void       sit_adjustment_configure             (SitAdjustment   *adjustment,
                                                 double           value,
                                                 double           lower,
                                                 double           upper,
                                                 double           step_increment,
                                                 double           page_increment,
                                                 double           page_size);
SIT_AVAILABLE_IN_ALL
double     sit_adjustment_get_minimum_increment (SitAdjustment   *adjustment);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitAdjustment, g_object_unref)

G_END_DECLS

