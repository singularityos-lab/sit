/* SIT - The GIMP Drawing Kit
 *
 * Copyright (C) 2017 Benjamin Otte <otte@gnome.org>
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

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_CLIPBOARD            (sit_clipboard_get_type ())
#define SIT_CLIPBOARD(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_CLIPBOARD, SitClipboard))
#define SIT_IS_CLIPBOARD(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_CLIPBOARD))

SIT_AVAILABLE_IN_ALL
GType                   sit_clipboard_get_type          (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitDisplay *            sit_clipboard_get_display       (SitClipboard          *clipboard);
SIT_AVAILABLE_IN_ALL
SitContentFormats *     sit_clipboard_get_formats       (SitClipboard          *clipboard);
SIT_AVAILABLE_IN_ALL
gboolean                sit_clipboard_is_local          (SitClipboard          *clipboard);
SIT_AVAILABLE_IN_ALL
SitContentProvider *    sit_clipboard_get_content       (SitClipboard          *clipboard);

SIT_AVAILABLE_IN_ALL
void                    sit_clipboard_store_async       (SitClipboard          *clipboard,
                                                         int                    io_priority,
                                                         GCancellable          *cancellable,
                                                         GAsyncReadyCallback    callback,
                                                         gpointer               user_data);
SIT_AVAILABLE_IN_ALL
gboolean                sit_clipboard_store_finish      (SitClipboard          *clipboard,
                                                         GAsyncResult          *result,
                                                         GError               **error);

SIT_AVAILABLE_IN_ALL
void                    sit_clipboard_read_async        (SitClipboard          *clipboard,
                                                         const char           **mime_types,
                                                         int                    io_priority,
                                                         GCancellable          *cancellable,
                                                         GAsyncReadyCallback    callback,
                                                         gpointer               user_data);
SIT_AVAILABLE_IN_ALL
GInputStream *          sit_clipboard_read_finish       (SitClipboard          *clipboard,
                                                         GAsyncResult          *result,
                                                         const char           **out_mime_type,
                                                         GError               **error);
SIT_AVAILABLE_IN_ALL
void                    sit_clipboard_read_value_async  (SitClipboard          *clipboard,
                                                         GType                  type,
                                                         int                    io_priority,
                                                         GCancellable          *cancellable,
                                                         GAsyncReadyCallback    callback,
                                                         gpointer               user_data);
SIT_AVAILABLE_IN_ALL
const GValue *          sit_clipboard_read_value_finish (SitClipboard          *clipboard,
                                                         GAsyncResult          *result,
                                                         GError               **error);
SIT_AVAILABLE_IN_ALL
void                    sit_clipboard_read_texture_async (SitClipboard          *clipboard,
                                                          GCancellable          *cancellable,
                                                          GAsyncReadyCallback    callback,
                                                          gpointer               user_data);
SIT_AVAILABLE_IN_ALL
SitTexture *            sit_clipboard_read_texture_finish (SitClipboard         *clipboard,
                                                           GAsyncResult          *result,
                                                           GError               **error);
SIT_AVAILABLE_IN_ALL
void                    sit_clipboard_read_text_async   (SitClipboard          *clipboard,
                                                         GCancellable          *cancellable,
                                                         GAsyncReadyCallback    callback,
                                                         gpointer               user_data);
SIT_AVAILABLE_IN_ALL
char *                  sit_clipboard_read_text_finish  (SitClipboard          *clipboard,
                                                         GAsyncResult          *result,
                                                         GError               **error);

SIT_AVAILABLE_IN_ALL
gboolean                sit_clipboard_set_content       (SitClipboard          *clipboard,
                                                         SitContentProvider    *provider);
SIT_AVAILABLE_IN_ALL
void                    sit_clipboard_set               (SitClipboard          *clipboard,
                                                         GType                  type,
                                                         ...);
SIT_AVAILABLE_IN_ALL
void                    sit_clipboard_set_valist        (SitClipboard          *clipboard,
                                                         GType                  type,
                                                         va_list                args);
SIT_AVAILABLE_IN_ALL
void                    sit_clipboard_set_value         (SitClipboard          *clipboard,
                                                         const GValue          *value);
SIT_AVAILABLE_IN_ALL
void                    sit_clipboard_set_text          (SitClipboard          *clipboard,
                                                         const char            *text);
SIT_AVAILABLE_IN_ALL
void                    sit_clipboard_set_texture       (SitClipboard          *clipboard,
                                                         SitTexture            *texture);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitClipboard, g_object_unref)

G_END_DECLS

