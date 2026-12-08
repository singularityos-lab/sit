/*
 * Copyright © 2020 Benjamin Otte
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#pragma once


#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sittypes.h>


G_BEGIN_DECLS

typedef struct _SitDropTarget SitDropTarget;


#define SIT_TYPE_DROP_TARGET         (sit_drop_target_get_type ())
#define SIT_DROP_TARGET(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_DROP_TARGET, SitDropTarget))
#define SIT_DROP_TARGET_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_DROP_TARGET, SitDropTargetClass))
#define SIT_IS_DROP_TARGET(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_DROP_TARGET))
#define SIT_IS_DROP_TARGET_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_DROP_TARGET))
#define SIT_DROP_TARGET_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_DROP_TARGET, SitDropTargetClass))

typedef struct _SitDropTargetClass SitDropTargetClass;

SIT_AVAILABLE_IN_ALL
GType                   sit_drop_target_get_type         (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitDropTarget *         sit_drop_target_new              (GType                  type,
                                                          SitDragAction          actions);

SIT_AVAILABLE_IN_ALL
void                    sit_drop_target_set_gtypes       (SitDropTarget         *self,
                                                          GType                 *types,
                                                          gsize                  n_types);
SIT_AVAILABLE_IN_ALL
const GType *           sit_drop_target_get_gtypes       (SitDropTarget         *self,
                                                          gsize                 *n_types);
SIT_AVAILABLE_IN_ALL
SitContentFormats *     sit_drop_target_get_formats      (SitDropTarget         *self);

SIT_AVAILABLE_IN_ALL
void                    sit_drop_target_set_actions      (SitDropTarget         *self,
                                                          SitDragAction          actions);
SIT_AVAILABLE_IN_ALL
SitDragAction           sit_drop_target_get_actions      (SitDropTarget         *self);

SIT_AVAILABLE_IN_ALL
void                    sit_drop_target_set_preload      (SitDropTarget         *self,
                                                          gboolean               preload);
SIT_AVAILABLE_IN_ALL
gboolean                sit_drop_target_get_preload      (SitDropTarget         *self);

SIT_DEPRECATED_IN_4_4_FOR(sit_drop_target_get_current_drop)
SitDropOperation *               sit_drop_target_get_drop         (SitDropTarget         *self);

SIT_AVAILABLE_IN_4_4
SitDropOperation *               sit_drop_target_get_current_drop (SitDropTarget         *self);

SIT_AVAILABLE_IN_ALL
const GValue *          sit_drop_target_get_value        (SitDropTarget         *self);

SIT_AVAILABLE_IN_ALL
void                    sit_drop_target_reject           (SitDropTarget         *self);


G_END_DECLS

