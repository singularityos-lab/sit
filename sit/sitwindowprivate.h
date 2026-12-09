
/* GTK - The GIMP Toolkit
 * Copyright (C) 2010 Red Hat, Inc.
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

#pragma once

#include <sit/display.h>
#include <sit/render.h>

#include "sitwindow.h"
#include "sitpointerfocusprivate.h"

G_BEGIN_DECLS

gboolean        _sit_window_set_border_widget      (SitWindow *window,
                                                    SitWidget *widget);

gboolean        _sit_window_get_border_box         (SitWindow      *window,
                                                    SitRoundedRect *box);
gboolean        _sit_window_update_border_geometry (SitWindow      *window,
                                                    SitRoundedRect *box);

void            _sit_window_group_add_grab    (SitWindowGroup *window_group,
                                               SitWidget      *widget);
void            _sit_window_group_remove_grab (SitWindowGroup *window_group,
                                               SitWidget      *widget);

void            _sit_window_unset_focus_and_default (SitWindow *window,
                                                     SitWidget *widget);

void            _sit_window_update_focus_visible (SitWindow       *window,
                                                  guint            keyval,
                                                  SitModifierType  state,
                                                  gboolean         visible);

void            _sit_window_set_allocation         (SitWindow     *window,
                                                    int            width,
                                                    int            height,
                                                    SitAllocation *allocation_out);

typedef void (*SitWindowKeysForeachFunc) (SitWindow      *window,
                                          guint           keyval,
                                          SitModifierType modifiers,
                                          gpointer        data);

gboolean sit_window_emit_close_request (SitWindow *window);

/* --- internal (SitAcceleratable) --- */
void            _sit_window_schedule_mnemonics_visible (SitWindow *window);

void            _sit_window_notify_keys_changed (SitWindow *window);

void            _sit_window_toggle_maximized (SitWindow *window);

/* Window groups */

SitWindowGroup *_sit_window_get_window_group (SitWindow *window);

void            _sit_window_set_window_group (SitWindow      *window,
                                              SitWindowGroup *group);


SitPaintable *    sit_window_get_icon_for_size (SitWindow *window,
                                                int        size);

/* Exported handles */

typedef void (*SitWindowHandleExported)  (SitWindow               *window,
                                          const char              *handle,
                                          gpointer                 user_data);

gboolean      sit_window_export_handle   (SitWindow               *window,
                                          SitWindowHandleExported  callback,
                                          gpointer                 user_data);
void          sit_window_unexport_handle (SitWindow               *window,
                                          const char              *handle);

SitWidget *      sit_window_lookup_pointer_focus_widget (SitWindow        *window,
                                                         SitDevice        *device,
                                                         SitEventSequence *sequence);
SitWidget *      sit_window_lookup_effective_pointer_focus_widget (SitWindow        *window,
                                                                   SitDevice        *device,
                                                                   SitEventSequence *sequence);
SitWidget *      sit_window_lookup_pointer_focus_implicit_grab (SitWindow        *window,
                                                                SitDevice        *device,
                                                                SitEventSequence *sequence);

void             sit_window_update_pointer_focus (SitWindow        *window,
                                                  SitDevice        *device,
                                                  SitEventSequence *sequence,
                                                  SitWidget        *target,
                                                  double            x,
                                                  double            y);
void             sit_window_set_pointer_focus_grab (SitWindow        *window,
                                                    SitDevice        *device,
                                                    SitEventSequence *sequence,
                                                    SitWidget        *grab_widget);

void             sit_window_update_pointer_focus_on_state_change (SitWindow *window,
                                                                  SitWidget *widget);
void             sit_window_update_pointer_focus_on_transform (SitWindow *window,
                                                               SitWidget *widget);

void             sit_window_maybe_revoke_implicit_grab (SitWindow *window,
                                                        SitDevice *device,
                                                        SitWidget *grab_widget);
void             sit_window_maybe_update_cursor (SitWindow *window,
                                                 SitWidget *widget,
                                                 SitDevice *device);
SitWidget *      sit_window_pick_popover (SitWindow   *window,
                                          double       x,
                                          double       y,
                                          SitPickFlags flags);
SitDevice** sit_window_get_foci_on_widget (SitWindow *window,
                                           SitWidget *widget,
                                           guint     *n_devices);
void sit_window_grab_notify (SitWindow *window,
                             SitWidget *old_grab_widget,
                             SitWidget *new_grab_widget,
                             gboolean   from_grab);

void _sit_window_invalidate_border_region (SitWindow *window,
                                           SitWidget *widget);

G_END_DECLS

