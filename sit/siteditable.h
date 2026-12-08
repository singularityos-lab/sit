/* GTK - The GIMP Toolkit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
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

/*
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

#pragma once


#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitaccessible.h>
#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_EDITABLE             (sit_editable_get_type ())
#define SIT_EDITABLE(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_EDITABLE, SitEditable))
#define SIT_IS_EDITABLE(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_EDITABLE))
#define SIT_EDITABLE_GET_IFACE(inst)  (G_TYPE_INSTANCE_GET_INTERFACE ((inst), SIT_TYPE_EDITABLE, SitEditableInterface))

typedef struct _SitEditable          SitEditable;         /* Dummy typedef */
typedef struct _SitEditableInterface SitEditableInterface;

struct _SitEditableInterface
{
  GTypeInterface                   base_iface;

  /* signals */
  void (* insert_text)              (SitEditable    *editable,
                                     const char     *text,
                                     int             length,
                                     int            *position);
  void (* delete_text)              (SitEditable    *editable,
                                     int             start_pos,
                                     int             end_pos);
  void (* changed)                  (SitEditable    *editable);

  /* vtable */
  const char * (* get_text)         (SitEditable    *editable);
  void     (* do_insert_text)       (SitEditable    *editable,
                                     const char     *text,
                                     int             length,
                                     int            *position);
  void     (* do_delete_text)       (SitEditable    *editable,
                                     int             start_pos,
                                     int             end_pos);

  gboolean (* get_selection_bounds) (SitEditable    *editable,
                                     int            *start_pos,
                                     int            *end_pos);
  void     (* set_selection_bounds) (SitEditable    *editable,
                                     int             start_pos,
                                     int             end_pos);
  SitEditable * (* get_delegate)    (SitEditable    *editable);
};

GDK_AVAILABLE_IN_ALL
GType    sit_editable_get_type             (void) G_GNUC_CONST;

GDK_AVAILABLE_IN_ALL
const char * sit_editable_get_text         (SitEditable *editable);
GDK_AVAILABLE_IN_ALL
void     sit_editable_set_text             (SitEditable *editable,
                                            const char  *text);
GDK_AVAILABLE_IN_ALL
char *   sit_editable_get_chars            (SitEditable *editable,
                                            int          start_pos,
                                            int          end_pos) G_GNUC_MALLOC;
GDK_AVAILABLE_IN_ALL
void     sit_editable_insert_text          (SitEditable *editable,
                                            const char  *text,
                                            int          length,
                                            int         *position);
GDK_AVAILABLE_IN_ALL
void     sit_editable_delete_text          (SitEditable *editable,
                                            int          start_pos,
                                            int          end_pos);

GDK_AVAILABLE_IN_ALL
gboolean sit_editable_get_selection_bounds (SitEditable *editable,
                                            int         *start_pos,
                                            int         *end_pos);
GDK_AVAILABLE_IN_ALL
void     sit_editable_delete_selection     (SitEditable *editable);
GDK_AVAILABLE_IN_ALL
void     sit_editable_select_region        (SitEditable *editable,
                                            int          start_pos,
                                            int          end_pos);

GDK_AVAILABLE_IN_ALL
void     sit_editable_set_position         (SitEditable *editable,
                                            int          position);
GDK_AVAILABLE_IN_ALL
int      sit_editable_get_position         (SitEditable *editable);

GDK_AVAILABLE_IN_ALL
gboolean sit_editable_get_editable         (SitEditable *editable);
GDK_AVAILABLE_IN_ALL
void     sit_editable_set_editable         (SitEditable *editable,
                                            gboolean     is_editable);

GDK_AVAILABLE_IN_ALL
float    sit_editable_get_alignment        (SitEditable *editable);
GDK_AVAILABLE_IN_ALL
void     sit_editable_set_alignment        (SitEditable *editable,
                                            float        xalign);

GDK_AVAILABLE_IN_ALL
int      sit_editable_get_width_chars      (SitEditable *editable);
GDK_AVAILABLE_IN_ALL
void     sit_editable_set_width_chars      (SitEditable *editable,
                                            int          n_chars);

GDK_AVAILABLE_IN_ALL
int      sit_editable_get_max_width_chars  (SitEditable *editable);
GDK_AVAILABLE_IN_ALL
void     sit_editable_set_max_width_chars  (SitEditable *editable,
                                            int          n_chars);
GDK_AVAILABLE_IN_ALL
gboolean sit_editable_get_enable_undo      (SitEditable *editable);
GDK_AVAILABLE_IN_ALL
void     sit_editable_set_enable_undo      (SitEditable *editable,
                                            gboolean     enable_undo);

/* api for implementations */

/**
 * SitEditableProperties:
 * @SIT_EDITABLE_PROP_TEXT: the property id for [property@Sit.Editable:text]
 * @SIT_EDITABLE_PROP_CURSOR_POSITION: the property id for [property@Sit.Editable:cursor-position]
 * @SIT_EDITABLE_PROP_SELECTION_BOUND: the property id for [property@Sit.Editable:selection-bound]
 * @SIT_EDITABLE_PROP_EDITABLE: the property id for [property@Sit.Editable:editable]
 * @SIT_EDITABLE_PROP_WIDTH_CHARS: the property id for [property@Sit.Editable:width-chars]
 * @SIT_EDITABLE_PROP_MAX_WIDTH_CHARS: the property id for [property@Sit.Editable:max-width-chars]
 * @SIT_EDITABLE_PROP_XALIGN: the property id for [property@Sit.Editable:xalign]
 * @SIT_EDITABLE_PROP_ENABLE_UNDO: the property id for [property@Sit.Editable:enable-undo]
 * @SIT_EDITABLE_NUM_PROPERTIES: the number of properties
 *
 * The identifiers for [iface@Sit.Editable] properties.
 *
 * See [func@Sit.Editable.install_properties] for details on how to
 * implement the `SitEditable` interface.
 */
typedef enum {
  SIT_EDITABLE_PROP_TEXT,
  SIT_EDITABLE_PROP_CURSOR_POSITION,
  SIT_EDITABLE_PROP_SELECTION_BOUND,
  SIT_EDITABLE_PROP_EDITABLE,
  SIT_EDITABLE_PROP_WIDTH_CHARS,
  SIT_EDITABLE_PROP_MAX_WIDTH_CHARS,
  SIT_EDITABLE_PROP_XALIGN,
  SIT_EDITABLE_PROP_ENABLE_UNDO,
  SIT_EDITABLE_NUM_PROPERTIES
} SitEditableProperties;

GDK_AVAILABLE_IN_ALL
guint        sit_editable_install_properties    (GObjectClass *object_class,
                                                 guint         first_prop);
GDK_AVAILABLE_IN_ALL
SitEditable *sit_editable_get_delegate          (SitEditable *editable);
GDK_AVAILABLE_IN_ALL
void         sit_editable_init_delegate         (SitEditable  *editable);
GDK_AVAILABLE_IN_ALL
void         sit_editable_finish_delegate       (SitEditable  *editable);
GDK_AVAILABLE_IN_ALL
gboolean     sit_editable_delegate_set_property (GObject      *object,
                                                 guint         prop_id,
                                                 const GValue *value,
                                                 GParamSpec   *pspec);
GDK_AVAILABLE_IN_ALL
gboolean     sit_editable_delegate_get_property (GObject      *object,
                                                 guint         prop_id,
                                                 GValue       *value,
                                                 GParamSpec   *pspec);
GDK_AVAILABLE_IN_4_10
gboolean sit_editable_delegate_get_accessible_platform_state (SitEditable                *editable,
                                                              SitAccessiblePlatformState  state);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitEditable, g_object_unref)

G_END_DECLS

