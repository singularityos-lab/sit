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

#define SIT_TYPE_CONTENT_PROVIDER            (sit_content_provider_get_type ())
#define SIT_CONTENT_PROVIDER(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_CONTENT_PROVIDER, SitContentProvider))
#define SIT_IS_CONTENT_PROVIDER(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_CONTENT_PROVIDER))
#define SIT_CONTENT_PROVIDER_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_CONTENT_PROVIDER, SitContentProviderClass))
#define SIT_IS_CONTENT_PROVIDER_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_CONTENT_PROVIDER))
#define SIT_CONTENT_PROVIDER_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CONTENT_PROVIDER, SitContentProviderClass))

typedef struct _SitContentProviderClass SitContentProviderClass;

struct _SitContentProvider
{
  GObject parent;
};

/**
 * SitContentProviderClass:
 * @content_changed: Signal class closure for `SitContentProvider::content-changed`
 *
 * Class structure for `SitContentProvider`.
 */
struct _SitContentProviderClass
{
  GObjectClass parent_class;

  /* signals */
  void                  (* content_changed)                             (SitContentProvider     *provider);

  /*< private >*/
  /* vfuncs */
  void                  (* attach_clipboard)                            (SitContentProvider     *provider,
                                                                         SitClipboard           *clipboard);
  void                  (* detach_clipboard)                            (SitContentProvider     *provider,
                                                                         SitClipboard           *clipboard);

  SitContentFormats *   (* ref_formats)                                 (SitContentProvider     *provider);
  SitContentFormats *   (* ref_storable_formats)                        (SitContentProvider     *provider);
  void                  (* write_mime_type_async)                       (SitContentProvider     *provider,
                                                                         const char             *mime_type,
                                                                         GOutputStream          *stream,
                                                                         int                     io_priority,
                                                                         GCancellable           *cancellable,
                                                                         GAsyncReadyCallback     callback,
                                                                         gpointer                user_data);
  gboolean              (* write_mime_type_finish)                      (SitContentProvider     *provider,
                                                                         GAsyncResult           *result,
                                                                         GError                **error);
  gboolean              (* get_value)                                   (SitContentProvider     *provider,
                                                                         GValue                 *value,
                                                                         GError                **error);

  /*< private >*/
  gpointer padding[8];
};


SIT_AVAILABLE_IN_ALL
GType                   sit_content_provider_get_type                   (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitContentFormats *     sit_content_provider_ref_formats                (SitContentProvider     *provider);
SIT_AVAILABLE_IN_ALL
SitContentFormats *     sit_content_provider_ref_storable_formats       (SitContentProvider     *provider);

SIT_AVAILABLE_IN_ALL
void                    sit_content_provider_content_changed            (SitContentProvider     *provider);

SIT_AVAILABLE_IN_ALL
void                    sit_content_provider_write_mime_type_async      (SitContentProvider     *provider,
                                                                         const char             *mime_type,
                                                                         GOutputStream          *stream,
                                                                         int                     io_priority,
                                                                         GCancellable           *cancellable,
                                                                         GAsyncReadyCallback     callback,
                                                                         gpointer                user_data);
SIT_AVAILABLE_IN_ALL
gboolean                sit_content_provider_write_mime_type_finish     (SitContentProvider     *provider,
                                                                         GAsyncResult           *result,
                                                                         GError                **error);
SIT_AVAILABLE_IN_ALL
gboolean                sit_content_provider_get_value                  (SitContentProvider     *provider,
                                                                         GValue                 *value,
                                                                         GError                **error);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitContentProvider, g_object_unref)

G_END_DECLS

