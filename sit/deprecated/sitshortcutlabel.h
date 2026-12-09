/* sitshortcutlabelprivate.h
 *
 * Copyright (C) 2015 Christian Hergert <christian@hergert.me>
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Library General Public License as
 *  published by the Free Software Foundation; either version 2 of the
 *  License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Library General Public License for more details.
 *
 *  You should have received a copy of the GNU Library General Public
 *  License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_SHORTCUT_LABEL (sit_shortcut_label_get_type())
#define SIT_SHORTCUT_LABEL(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_SHORTCUT_LABEL, SitShortcutLabel))
#define SIT_IS_SHORTCUT_LABEL(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_SHORTCUT_LABEL))


typedef struct _SitShortcutLabel      SitShortcutLabel;
typedef struct _SitShortcutLabelClass SitShortcutLabelClass;

SIT_AVAILABLE_IN_ALL
GType        sit_shortcut_label_get_type        (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitWidget   *sit_shortcut_label_new             (const char       *accelerator);

SIT_AVAILABLE_IN_ALL
const char *sit_shortcut_label_get_accelerator (SitShortcutLabel *self);

SIT_AVAILABLE_IN_ALL
void         sit_shortcut_label_set_accelerator (SitShortcutLabel *self,
                                                 const char       *accelerator);

SIT_AVAILABLE_IN_ALL
const char *sit_shortcut_label_get_disabled_text (SitShortcutLabel *self);

SIT_AVAILABLE_IN_ALL
void         sit_shortcut_label_set_disabled_text (SitShortcutLabel *self,
                                                   const char       *disabled_text);

G_END_DECLS

