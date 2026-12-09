/*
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

#include <sit/display/sitclipboard.h>

G_BEGIN_DECLS

#define SIT_CLIPBOARD_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_CLIPBOARD, SitClipboardClass))
#define SIT_IS_CLIPBOARD_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_CLIPBOARD))
#define SIT_CLIPBOARD_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CLIPBOARD, SitClipboardClass))

typedef struct _SitClipboardClass SitClipboardClass;

struct _SitClipboard
{
  GObject parent;
};

struct _SitClipboardClass
{
  GObjectClass parent_class;

  /* signals */
  void                  (* changed)                             (SitClipboard           *clipboard);

  /* vfuncs */
  gboolean              (* claim)                               (SitClipboard           *clipboard,
                                                                 SitContentFormats      *formats,
                                                                 gboolean                local,
                                                                 SitContentProvider     *content);
  void                  (* store_async)                         (SitClipboard           *clipboard,
                                                                 int                     io_priority,
                                                                 GCancellable           *cancellable,
                                                                 GAsyncReadyCallback     callback,
                                                                 gpointer                user_data);
  gboolean              (* store_finish)                        (SitClipboard           *clipboard,
                                                                 GAsyncResult           *result,
                                                                 GError                **error);
  void                  (* read_async)                          (SitClipboard           *clipboard,
                                                                 SitContentFormats      *formats,
                                                                 int                      io_priority,
                                                                 GCancellable           *cancellable,
                                                                 GAsyncReadyCallback     callback,
                                                                 gpointer                user_data);
  GInputStream *        (* read_finish)                         (SitClipboard           *clipboard,
                                                                 GAsyncResult           *result,
                                                                 const char            **out_mime_type,
                                                                 GError                **error);
};

SitClipboard *          sit_clipboard_new                       (SitDisplay             *display);

void                    sit_clipboard_claim_remote              (SitClipboard           *clipboard,
                                                                 SitContentFormats      *formats);
void                    sit_clipboard_write_async               (SitClipboard           *clipboard,
                                                                 const char             *mime_type,
                                                                 GOutputStream          *stream,
                                                                 int                     io_priority,
                                                                 GCancellable           *cancellable,
                                                                 GAsyncReadyCallback     callback,
                                                                 gpointer                user_data);
gboolean                sit_clipboard_write_finish              (SitClipboard           *clipboard,
                                                                 GAsyncResult           *result,
                                                                 GError                **error);

G_END_DECLS

