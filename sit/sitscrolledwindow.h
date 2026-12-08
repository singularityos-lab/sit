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
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>

G_BEGIN_DECLS


#define SIT_TYPE_SCROLLED_WINDOW            (sit_scrolled_window_get_type ())
#define SIT_SCROLLED_WINDOW(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_SCROLLED_WINDOW, SitScrolledWindow))
#define SIT_IS_SCROLLED_WINDOW(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_SCROLLED_WINDOW))


typedef struct _SitScrolledWindow SitScrolledWindow;

/**
 * SitCornerType:
 * @SIT_CORNER_TOP_LEFT: Place the scrollbars on the right and bottom of the
 *   widget (default behaviour).
 * @SIT_CORNER_BOTTOM_LEFT: Place the scrollbars on the top and right of the
 *   widget.
 * @SIT_CORNER_TOP_RIGHT: Place the scrollbars on the left and bottom of the
 *   widget.
 * @SIT_CORNER_BOTTOM_RIGHT: Place the scrollbars on the top and left of the
 *   widget.
 *
 * Specifies which corner a child widget should be placed in when packed into
 * a `SitScrolledWindow.`
 *
 * This is effectively the opposite of where the scroll bars are placed.
 */
typedef enum
{
  SIT_CORNER_TOP_LEFT,
  SIT_CORNER_BOTTOM_LEFT,
  SIT_CORNER_TOP_RIGHT,
  SIT_CORNER_BOTTOM_RIGHT
} SitCornerType;


/**
 * SitPolicyType:
 * @SIT_POLICY_ALWAYS: The scrollbar is always visible. The view size is
 *   independent of the content.
 * @SIT_POLICY_AUTOMATIC: The scrollbar will appear and disappear as necessary.
 *   For example, when all of a `SitTreeView` can not be seen.
 * @SIT_POLICY_NEVER: The scrollbar should never appear. In this mode the
 *   content determines the size.
 * @SIT_POLICY_EXTERNAL: Don't show a scrollbar, but don't force the
 *   size to follow the content. This can be used e.g. to make multiple
 *   scrolled windows share a scrollbar.
 *
 * Determines how the size should be computed to achieve the one of the
 * visibility mode for the scrollbars.
 */
typedef enum
{
  SIT_POLICY_ALWAYS,
  SIT_POLICY_AUTOMATIC,
  SIT_POLICY_NEVER,
  SIT_POLICY_EXTERNAL
} SitPolicyType;


GDK_AVAILABLE_IN_ALL
GType          sit_scrolled_window_get_type          (void) G_GNUC_CONST;
GDK_AVAILABLE_IN_ALL
SitWidget*     sit_scrolled_window_new               (void);
GDK_AVAILABLE_IN_ALL
void           sit_scrolled_window_set_hadjustment   (SitScrolledWindow *scrolled_window,
                                                      SitAdjustment     *hadjustment);
GDK_AVAILABLE_IN_ALL
void           sit_scrolled_window_set_vadjustment   (SitScrolledWindow *scrolled_window,
                                                      SitAdjustment     *vadjustment);
GDK_AVAILABLE_IN_ALL
SitAdjustment* sit_scrolled_window_get_hadjustment   (SitScrolledWindow *scrolled_window);
GDK_AVAILABLE_IN_ALL
SitAdjustment* sit_scrolled_window_get_vadjustment   (SitScrolledWindow *scrolled_window);
GDK_AVAILABLE_IN_ALL
SitWidget*     sit_scrolled_window_get_hscrollbar    (SitScrolledWindow *scrolled_window);
GDK_AVAILABLE_IN_ALL
SitWidget*     sit_scrolled_window_get_vscrollbar    (SitScrolledWindow *scrolled_window);
GDK_AVAILABLE_IN_ALL
void           sit_scrolled_window_set_policy        (SitScrolledWindow *scrolled_window,
                                                      SitPolicyType      hscrollbar_policy,
                                                      SitPolicyType      vscrollbar_policy);
GDK_AVAILABLE_IN_ALL
void           sit_scrolled_window_get_policy        (SitScrolledWindow *scrolled_window,
                                                      SitPolicyType     *hscrollbar_policy,
                                                      SitPolicyType     *vscrollbar_policy);
GDK_AVAILABLE_IN_ALL
void           sit_scrolled_window_set_placement     (SitScrolledWindow *scrolled_window,
                                                      SitCornerType      window_placement);
GDK_AVAILABLE_IN_ALL
void           sit_scrolled_window_unset_placement   (SitScrolledWindow *scrolled_window);

GDK_AVAILABLE_IN_ALL
SitCornerType  sit_scrolled_window_get_placement     (SitScrolledWindow *scrolled_window);
GDK_AVAILABLE_IN_ALL
void           sit_scrolled_window_set_has_frame     (SitScrolledWindow *scrolled_window,
                                                      gboolean           has_frame);
GDK_AVAILABLE_IN_ALL
gboolean       sit_scrolled_window_get_has_frame     (SitScrolledWindow *scrolled_window);

GDK_AVAILABLE_IN_ALL
int            sit_scrolled_window_get_min_content_width  (SitScrolledWindow *scrolled_window);
GDK_AVAILABLE_IN_ALL
void           sit_scrolled_window_set_min_content_width  (SitScrolledWindow *scrolled_window,
                                                           int                width);
GDK_AVAILABLE_IN_ALL
int            sit_scrolled_window_get_min_content_height (SitScrolledWindow *scrolled_window);
GDK_AVAILABLE_IN_ALL
void           sit_scrolled_window_set_min_content_height (SitScrolledWindow *scrolled_window,
                                                           int                height);
GDK_AVAILABLE_IN_ALL
void           sit_scrolled_window_set_kinetic_scrolling  (SitScrolledWindow *scrolled_window,
                                                           gboolean           kinetic_scrolling);
GDK_AVAILABLE_IN_ALL
gboolean       sit_scrolled_window_get_kinetic_scrolling  (SitScrolledWindow *scrolled_window);

GDK_AVAILABLE_IN_ALL
void           sit_scrolled_window_set_overlay_scrolling  (SitScrolledWindow *scrolled_window,
                                                           gboolean           overlay_scrolling);
GDK_AVAILABLE_IN_ALL
gboolean       sit_scrolled_window_get_overlay_scrolling (SitScrolledWindow   *scrolled_window);

GDK_AVAILABLE_IN_ALL
void           sit_scrolled_window_set_max_content_width  (SitScrolledWindow *scrolled_window,
                                                           int                width);
GDK_AVAILABLE_IN_ALL
int            sit_scrolled_window_get_max_content_width  (SitScrolledWindow *scrolled_window);

GDK_AVAILABLE_IN_ALL
void           sit_scrolled_window_set_max_content_height (SitScrolledWindow *scrolled_window,
                                                           int                height);
GDK_AVAILABLE_IN_ALL
int            sit_scrolled_window_get_max_content_height (SitScrolledWindow *scrolled_window);

GDK_AVAILABLE_IN_ALL
void           sit_scrolled_window_set_propagate_natural_width  (SitScrolledWindow *scrolled_window,
                                                                 gboolean           propagate);
GDK_AVAILABLE_IN_ALL
gboolean       sit_scrolled_window_get_propagate_natural_width  (SitScrolledWindow *scrolled_window);

GDK_AVAILABLE_IN_ALL
void           sit_scrolled_window_set_propagate_natural_height (SitScrolledWindow *scrolled_window,
                                                                 gboolean           propagate);
GDK_AVAILABLE_IN_ALL
gboolean       sit_scrolled_window_get_propagate_natural_height (SitScrolledWindow *scrolled_window);

GDK_AVAILABLE_IN_ALL
void           sit_scrolled_window_set_child        (SitScrolledWindow *scrolled_window,
                                                     SitWidget         *child);
GDK_AVAILABLE_IN_ALL
SitWidget     *sit_scrolled_window_get_child        (SitScrolledWindow *scrolled_window);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitScrolledWindow, g_object_unref)

G_END_DECLS


