/* sitentrybuffer.h
 * Copyright (C) 2009  Stefan Walter <stef@memberwebs.com>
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

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <glib-object.h>
#include <sit/display.h>

G_BEGIN_DECLS

/* Maximum size of text buffer, in bytes */
#define SIT_ENTRY_BUFFER_MAX_SIZE        G_MAXUSHORT

#define SIT_TYPE_ENTRY_BUFFER            (sit_entry_buffer_get_type ())
#define SIT_ENTRY_BUFFER(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_ENTRY_BUFFER, SitEntryBuffer))
#define SIT_ENTRY_BUFFER_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_ENTRY_BUFFER, SitEntryBufferClass))
#define SIT_IS_ENTRY_BUFFER(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_ENTRY_BUFFER))
#define SIT_IS_ENTRY_BUFFER_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_ENTRY_BUFFER))
#define SIT_ENTRY_BUFFER_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_ENTRY_BUFFER, SitEntryBufferClass))

typedef struct _SitEntryBuffer            SitEntryBuffer;
typedef struct _SitEntryBufferClass       SitEntryBufferClass;

struct _SitEntryBuffer
{
  GObject parent_instance;
};

struct _SitEntryBufferClass
{
  GObjectClass parent_class;

  /* Signals */

  void         (*inserted_text)          (SitEntryBuffer *buffer,
                                          guint           position,
                                          const char     *chars,
                                          guint           n_chars);

  void         (*deleted_text)           (SitEntryBuffer *buffer,
                                          guint           position,
                                          guint           n_chars);

  /* Virtual Methods */

  const char * (*get_text)               (SitEntryBuffer *buffer,
                                          gsize          *n_bytes);

  guint        (*get_length)             (SitEntryBuffer *buffer);

  guint        (*insert_text)            (SitEntryBuffer *buffer,
                                          guint           position,
                                          const char     *chars,
                                          guint           n_chars);

  guint        (*delete_text)            (SitEntryBuffer *buffer,
                                          guint           position,
                                          guint           n_chars);

  /* Padding for future expansion */
  void (*_sit_reserved1) (void);
  void (*_sit_reserved2) (void);
  void (*_sit_reserved3) (void);
  void (*_sit_reserved4) (void);
  void (*_sit_reserved5) (void);
  void (*_sit_reserved6) (void);
  void (*_sit_reserved7) (void);
  void (*_sit_reserved8) (void);
};

SIT_AVAILABLE_IN_ALL
GType                     sit_entry_buffer_get_type               (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitEntryBuffer*           sit_entry_buffer_new                    (const char      *initial_chars,
                                                                   int              n_initial_chars);

SIT_AVAILABLE_IN_ALL
gsize                     sit_entry_buffer_get_bytes              (SitEntryBuffer  *buffer);

SIT_AVAILABLE_IN_ALL
guint                     sit_entry_buffer_get_length             (SitEntryBuffer  *buffer);

SIT_AVAILABLE_IN_ALL
const char *              sit_entry_buffer_get_text               (SitEntryBuffer  *buffer);

SIT_AVAILABLE_IN_ALL
void                      sit_entry_buffer_set_text               (SitEntryBuffer  *buffer,
                                                                   const char      *chars,
                                                                   int              n_chars);

SIT_AVAILABLE_IN_ALL
void                      sit_entry_buffer_set_max_length         (SitEntryBuffer  *buffer,
                                                                   int              max_length);

SIT_AVAILABLE_IN_ALL
int                       sit_entry_buffer_get_max_length         (SitEntryBuffer  *buffer);

SIT_AVAILABLE_IN_ALL
guint                     sit_entry_buffer_insert_text            (SitEntryBuffer  *buffer,
                                                                   guint            position,
                                                                   const char      *chars,
                                                                   int              n_chars);

SIT_AVAILABLE_IN_ALL
guint                     sit_entry_buffer_delete_text            (SitEntryBuffer  *buffer,
                                                                   guint            position,
                                                                   int              n_chars);

SIT_AVAILABLE_IN_ALL
void                      sit_entry_buffer_emit_inserted_text     (SitEntryBuffer  *buffer,
                                                                   guint            position,
                                                                   const char      *chars,
                                                                   guint            n_chars);

SIT_AVAILABLE_IN_ALL
void                      sit_entry_buffer_emit_deleted_text      (SitEntryBuffer  *buffer,
                                                                   guint            position,
                                                                   guint            n_chars);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitEntryBuffer, g_object_unref)

G_END_DECLS

