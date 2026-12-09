/* sitemojichooser.h: An Emoji chooser widget
 * Copyright 2017, Red Hat, Inc.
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

#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_EMOJI_CHOOSER                 (sit_emoji_chooser_get_type ())
#define SIT_EMOJI_CHOOSER(obj)                 (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_EMOJI_CHOOSER, SitEmojiChooser))
#define SIT_EMOJI_CHOOSER_CLASS(klass)         (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_EMOJI_CHOOSER, SitEmojiChooserClass))
#define SIT_IS_EMOJI_CHOOSER(obj)              (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_EMOJI_CHOOSER))
#define SIT_IS_EMOJI_CHOOSER_CLASS(klass)      (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_EMOJI_CHOOSER))
#define SIT_EMOJI_CHOOSER_GET_CLASS(obj)       (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_EMOJI_CHOOSER, SitEmojiChooserClass))

typedef struct _SitEmojiChooser      SitEmojiChooser;
typedef struct _SitEmojiChooserClass SitEmojiChooserClass;

SIT_AVAILABLE_IN_ALL
GType      sit_emoji_chooser_get_type (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitWidget *sit_emoji_chooser_new      (void);

G_END_DECLS
