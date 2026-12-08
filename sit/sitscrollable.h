/* sitscrollable.h
 * Copyright (C) 2008 Tadej Borovšak <tadeboro@gmail.com>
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

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/display.h>
#include <sit/sitenums.h>
#include <sit/sittypes.h>
#include <sit/sitborder.h>

G_BEGIN_DECLS

#define SIT_TYPE_SCROLLABLE            (sit_scrollable_get_type ())
#define SIT_SCROLLABLE(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj),     SIT_TYPE_SCROLLABLE, SitScrollable))
#define SIT_IS_SCROLLABLE(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj),     SIT_TYPE_SCROLLABLE))
#define SIT_SCROLLABLE_GET_IFACE(inst) (G_TYPE_INSTANCE_GET_INTERFACE ((inst), SIT_TYPE_SCROLLABLE, SitScrollableInterface))

typedef struct _SitScrollable          SitScrollable; /* Dummy */
typedef struct _SitScrollableInterface SitScrollableInterface;

struct _SitScrollableInterface
{
  GTypeInterface base_iface;

  gboolean (* get_border) (SitScrollable *scrollable,
                           SitBorder     *border);
};

/* Public API */
SIT_AVAILABLE_IN_ALL
GType                sit_scrollable_get_type               (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitAdjustment       *sit_scrollable_get_hadjustment        (SitScrollable       *scrollable);
SIT_AVAILABLE_IN_ALL
void                 sit_scrollable_set_hadjustment        (SitScrollable       *scrollable,
							    SitAdjustment       *hadjustment);
SIT_AVAILABLE_IN_ALL
SitAdjustment       *sit_scrollable_get_vadjustment        (SitScrollable       *scrollable);
SIT_AVAILABLE_IN_ALL
void                 sit_scrollable_set_vadjustment        (SitScrollable       *scrollable,
							    SitAdjustment       *vadjustment);
SIT_AVAILABLE_IN_ALL
SitScrollablePolicy  sit_scrollable_get_hscroll_policy     (SitScrollable       *scrollable);
SIT_AVAILABLE_IN_ALL
void                 sit_scrollable_set_hscroll_policy     (SitScrollable       *scrollable,
							    SitScrollablePolicy  policy);
SIT_AVAILABLE_IN_ALL
SitScrollablePolicy  sit_scrollable_get_vscroll_policy     (SitScrollable       *scrollable);
SIT_AVAILABLE_IN_ALL
void                 sit_scrollable_set_vscroll_policy     (SitScrollable       *scrollable,
							    SitScrollablePolicy  policy);

SIT_AVAILABLE_IN_ALL
gboolean             sit_scrollable_get_border             (SitScrollable       *scrollable,
                                                            SitBorder           *border);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitScrollable, g_object_unref)

G_END_DECLS

