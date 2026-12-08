/* sitentryprivate.h
 * Copyright (C) 2019 Red Hat, Inc.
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

#pragma once

#include "sittext.h"

#include "siteventcontroller.h"
#include  "sitimcontext.h"

G_BEGIN_DECLS

#define SIT_TEXT_CLASS(klass)          (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_TEXT, SitTextClass))
#define SIT_IS_TEXT_CLASS(klass)       (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_TEXT))
#define SIT_TEXT_GET_CLASS(obj)        (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_TEXT, SitTextClass))

typedef struct _SitTextClass         SitTextClass;

/*<private>
 * SitTextClass:
 * @parent_class: The parent class.
 * @activate: Class handler for the `SitText::activate` signal. The default
 *   implementation activates the sit.activate-default action.
 * @move_cursor: Class handler for the `SitText::move-cursor` signal. The
 *   default implementation specifies the standard `SitText` cursor movement
 *   behavior.
 * @insert_at_cursor: Class handler for the `SitText::insert-at-cursor` signal.
 *   The default implementation inserts text at the cursor.
 * @delete_from_cursor: Class handler for the `SitText::delete-from-cursor`
 *   signal. The default implementation deletes the selection or the specified
 *   number of characters or words.
 * @backspace: Class handler for the `SitText::backspace` signal. The default
 *   implementation deletes the selection or a single character or word.
 * @cut_clipboard: Class handler for the `SitText::cut-clipboard` signal. The
 *   default implementation cuts the selection, if one exists.
 * @copy_clipboard: Class handler for the `SitText::copy-clipboard` signal. The
 *   default implementation copies the selection, if one exists.
 * @paste_clipboard: Class handler for the `SitText::paste-clipboard` signal.
 *   The default implementation pastes at the current cursor position or over
 *   the current selection if one exists.
 * @toggle_overwrite: Class handler for the `SitText::toggle-overwrite` signal.
 *   The default implementation toggles overwrite mode and blinks the cursor.
 * @insert_emoji: Class handler for the `SitText::insert-emoji` signal.
 *
 * Class structure for `SitText`. All virtual functions have a default
 * implementation. Derived classes may set the virtual function pointers for the
 * signal handlers to %NULL, but must keep @get_text_area_size and
 * @get_frame_size non-%NULL; either use the default implementation, or provide
 * a custom one.
 */
struct _SitTextClass
{
  SitWidgetClass parent_class;

  /* Action signals
   */
  void (* activate)           (SitText         *self);
  void (* move_cursor)        (SitText         *self,
                               SitMovementStep  step,
                               int              count,
                               gboolean         extend);
  void (* insert_at_cursor)   (SitText         *self,
                               const char      *str);
  void (* delete_from_cursor) (SitText         *self,
                               SitDeleteType    type,
                               int              count);
  void (* backspace)          (SitText         *self);
  void (* cut_clipboard)      (SitText         *self);
  void (* copy_clipboard)     (SitText         *self);
  void (* paste_clipboard)    (SitText         *self);
  void (* toggle_overwrite)   (SitText         *self);
  void (* insert_emoji)       (SitText         *self);
  void (* undo)               (SitText         *self);
  void (* redo)               (SitText         *self);
};

char *              sit_text_get_display_text   (SitText    *entry,
                                                 int         start_pos,
                                                 int         end_pos);
void                sit_text_enter_text         (SitText    *entry,
                                                 const char *text);
void                sit_text_set_positions      (SitText    *entry,
                                                 int         current_pos,
                                                 int         selection_bound);
PangoLayout *       sit_text_get_layout         (SitText    *entry);
void                sit_text_get_layout_offsets (SitText    *entry,
                                                 int        *x,
                                                 int        *y);
void                sit_text_reset_im_context   (SitText    *entry);
SitEventController *sit_text_get_key_controller (SitText    *entry);

G_END_DECLS

