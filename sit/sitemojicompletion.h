/* sitemojicompletion.h: An Emoji picker widget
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

#include <sit/sittext.h>

G_BEGIN_DECLS

#define SIT_TYPE_EMOJI_COMPLETION                 (sit_emoji_completion_get_type ())
#define SIT_EMOJI_COMPLETION(obj)                 (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_EMOJI_COMPLETION, SitEmojiCompletion))
#define SIT_EMOJI_COMPLETION_CLASS(klass)         (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_EMOJI_COMPLETION, SitEmojiCompletionClass))
#define SIT_IS_EMOJI_COMPLETION(obj)              (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_EMOJI_COMPLETION))
#define SIT_IS_EMOJI_COMPLETION_CLASS(klass)      (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_EMOJI_COMPLETION))
#define SIT_EMOJI_COMPLETION_GET_CLASS(obj)       (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_EMOJI_COMPLETION, SitEmojiCompletionClass))

typedef struct _SitEmojiCompletion      SitEmojiCompletion;
typedef struct _SitEmojiCompletionClass SitEmojiCompletionClass;

GType      sit_emoji_completion_get_type (void) G_GNUC_CONST;
SitWidget *sit_emoji_completion_new      (SitText *text);

G_END_DECLS
