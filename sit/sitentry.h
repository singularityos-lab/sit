/* GTK - The GIMP Toolkit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
 *
 * Copyright (C) 2004-2006 Christian Hammond
 * Copyright (C) 2008 Cody Russell
 * Copyright (C) 2008 Red Hat, Inc.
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

#include <sit/siteditable.h>
#include <sit/sitimcontext.h>
#include <sit/sitentrybuffer.h>
#include <sit/deprecated/sitentrycompletion.h>
#include <sit/sitimage.h>


G_BEGIN_DECLS

#define SIT_TYPE_ENTRY                  (sit_entry_get_type ())
#define SIT_ENTRY(obj)                  (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_ENTRY, SitEntry))
#define SIT_ENTRY_CLASS(klass)          (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_ENTRY, SitEntryClass))
#define SIT_IS_ENTRY(obj)               (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_ENTRY))
#define SIT_IS_ENTRY_CLASS(klass)       (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_ENTRY))
#define SIT_ENTRY_GET_CLASS(obj)        (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_ENTRY, SitEntryClass))

/**
 * SitEntryIconPosition:
 * @SIT_ENTRY_ICON_PRIMARY: At the beginning of the entry (depending on the text direction).
 * @SIT_ENTRY_ICON_SECONDARY: At the end of the entry (depending on the text direction).
 *
 * Specifies the side of the entry at which an icon is placed.
 */
typedef enum
{
  SIT_ENTRY_ICON_PRIMARY,
  SIT_ENTRY_ICON_SECONDARY
} SitEntryIconPosition;

typedef struct _SitEntry              SitEntry;
typedef struct _SitEntryClass         SitEntryClass;

struct _SitEntry
{
  /*< private >*/
  SitWidget  parent_instance;
};

/**
 * SitEntryClass:
 * @parent_class: The parent class.
 * @activate: Class handler for the `SitEntry::activate` signal. The default
 *   implementation activates the gtk.activate-default action.
 *
 * Class structure for `SitEntry`. All virtual functions have a default
 * implementation. Derived classes may set the virtual function pointers for the
 * signal handlers to %NULL, but must keep @get_text_area_size and
 * @get_frame_size non-%NULL; either use the default implementation, or provide
 * a custom one.
 */
struct _SitEntryClass
{
  SitWidgetClass parent_class;

  /* Action signals
   */
  void (* activate)           (SitEntry             *entry);

  /*< private >*/

  gpointer padding[8];
};

GDK_AVAILABLE_IN_ALL
GType      sit_entry_get_type       		(void) G_GNUC_CONST;
GDK_AVAILABLE_IN_ALL
SitWidget* sit_entry_new            		(void);
GDK_AVAILABLE_IN_ALL
SitWidget* sit_entry_new_with_buffer            (SitEntryBuffer *buffer);

GDK_AVAILABLE_IN_ALL
SitEntryBuffer* sit_entry_get_buffer            (SitEntry       *entry);
GDK_AVAILABLE_IN_ALL
void       sit_entry_set_buffer                 (SitEntry       *entry,
                                                 SitEntryBuffer *buffer);

GDK_AVAILABLE_IN_ALL
void       sit_entry_set_visibility 		(SitEntry      *entry,
						 gboolean       visible);
GDK_AVAILABLE_IN_ALL
gboolean   sit_entry_get_visibility             (SitEntry      *entry);

GDK_AVAILABLE_IN_ALL
void       sit_entry_set_invisible_char         (SitEntry      *entry,
                                                 gunichar       ch);
GDK_AVAILABLE_IN_ALL
gunichar   sit_entry_get_invisible_char         (SitEntry      *entry);
GDK_AVAILABLE_IN_ALL
void       sit_entry_unset_invisible_char       (SitEntry      *entry);

GDK_AVAILABLE_IN_ALL
void       sit_entry_set_has_frame              (SitEntry      *entry,
                                                 gboolean       setting);
GDK_AVAILABLE_IN_ALL
gboolean   sit_entry_get_has_frame              (SitEntry      *entry);

GDK_AVAILABLE_IN_ALL
void       sit_entry_set_overwrite_mode         (SitEntry      *entry,
                                                 gboolean       overwrite);
GDK_AVAILABLE_IN_ALL
gboolean   sit_entry_get_overwrite_mode         (SitEntry      *entry);

/* text is truncated if needed */
GDK_AVAILABLE_IN_ALL
void       sit_entry_set_max_length 		(SitEntry      *entry,
						 int            max);
GDK_AVAILABLE_IN_ALL
int        sit_entry_get_max_length             (SitEntry      *entry);
GDK_AVAILABLE_IN_ALL
guint16    sit_entry_get_text_length            (SitEntry      *entry);

GDK_AVAILABLE_IN_ALL
void       sit_entry_set_activates_default      (SitEntry      *entry,
                                                 gboolean       setting);
GDK_AVAILABLE_IN_ALL
gboolean   sit_entry_get_activates_default      (SitEntry      *entry);

GDK_AVAILABLE_IN_ALL
void       sit_entry_set_alignment              (SitEntry      *entry,
                                                 float          xalign);
GDK_AVAILABLE_IN_ALL
float      sit_entry_get_alignment              (SitEntry      *entry);

GDK_DEPRECATED_IN_4_10
void                sit_entry_set_completion (SitEntry           *entry,
                                              SitEntryCompletion *completion);
GDK_DEPRECATED_IN_4_10
SitEntryCompletion *sit_entry_get_completion (SitEntry           *entry);

/* Progress API
 */
GDK_AVAILABLE_IN_ALL
void           sit_entry_set_progress_fraction   (SitEntry     *entry,
                                                  double        fraction);
GDK_AVAILABLE_IN_ALL
double         sit_entry_get_progress_fraction   (SitEntry     *entry);

GDK_AVAILABLE_IN_ALL
void           sit_entry_set_progress_pulse_step (SitEntry     *entry,
                                                  double        fraction);
GDK_AVAILABLE_IN_ALL
double         sit_entry_get_progress_pulse_step (SitEntry     *entry);

GDK_AVAILABLE_IN_ALL
void           sit_entry_progress_pulse          (SitEntry     *entry);
GDK_AVAILABLE_IN_ALL
const char *   sit_entry_get_placeholder_text    (SitEntry             *entry);
GDK_AVAILABLE_IN_ALL
void           sit_entry_set_placeholder_text    (SitEntry             *entry,
                                                  const char           *text);
/* Setting and managing icons
 */
GDK_AVAILABLE_IN_ALL
void           sit_entry_set_icon_from_paintable         (SitEntry             *entry,
							  SitEntryIconPosition  icon_pos,
							  GdkPaintable         *paintable);
GDK_AVAILABLE_IN_ALL
void           sit_entry_set_icon_from_icon_name         (SitEntry             *entry,
							  SitEntryIconPosition  icon_pos,
							  const char           *icon_name);
GDK_AVAILABLE_IN_ALL
void           sit_entry_set_icon_from_gicon             (SitEntry             *entry,
							  SitEntryIconPosition  icon_pos,
							  GIcon                *icon);
GDK_AVAILABLE_IN_ALL
SitImageType   sit_entry_get_icon_storage_type           (SitEntry             *entry,
							  SitEntryIconPosition  icon_pos);
GDK_AVAILABLE_IN_ALL
GdkPaintable * sit_entry_get_icon_paintable              (SitEntry             *entry,
							  SitEntryIconPosition  icon_pos);
GDK_AVAILABLE_IN_ALL
const char * sit_entry_get_icon_name                     (SitEntry             *entry,
							  SitEntryIconPosition  icon_pos);
GDK_AVAILABLE_IN_ALL
GIcon*       sit_entry_get_icon_gicon                    (SitEntry             *entry,
							  SitEntryIconPosition  icon_pos);
GDK_AVAILABLE_IN_ALL
void         sit_entry_set_icon_activatable              (SitEntry             *entry,
							  SitEntryIconPosition  icon_pos,
							  gboolean              activatable);
GDK_AVAILABLE_IN_ALL
gboolean     sit_entry_get_icon_activatable              (SitEntry             *entry,
							  SitEntryIconPosition  icon_pos);
GDK_AVAILABLE_IN_ALL
void         sit_entry_set_icon_sensitive                (SitEntry             *entry,
							  SitEntryIconPosition  icon_pos,
							  gboolean              sensitive);
GDK_AVAILABLE_IN_ALL
gboolean     sit_entry_get_icon_sensitive                (SitEntry             *entry,
							  SitEntryIconPosition  icon_pos);
GDK_AVAILABLE_IN_ALL
int          sit_entry_get_icon_at_pos                   (SitEntry             *entry,
							  int                   x,
							  int                   y);
GDK_AVAILABLE_IN_ALL
void         sit_entry_set_icon_tooltip_text             (SitEntry             *entry,
							  SitEntryIconPosition  icon_pos,
							  const char           *tooltip);
GDK_AVAILABLE_IN_ALL
char *      sit_entry_get_icon_tooltip_text             (SitEntry             *entry,
                                                          SitEntryIconPosition  icon_pos);
GDK_AVAILABLE_IN_ALL
void         sit_entry_set_icon_tooltip_markup           (SitEntry             *entry,
							  SitEntryIconPosition  icon_pos,
							  const char           *tooltip);
GDK_AVAILABLE_IN_ALL
char *      sit_entry_get_icon_tooltip_markup           (SitEntry             *entry,
                                                          SitEntryIconPosition  icon_pos);
GDK_AVAILABLE_IN_ALL
void         sit_entry_set_icon_drag_source              (SitEntry             *entry,
							  SitEntryIconPosition  icon_pos,
							  GdkContentProvider   *provider,
							  GdkDragAction         actions);
GDK_AVAILABLE_IN_ALL
int          sit_entry_get_current_icon_drag_source      (SitEntry             *entry);
GDK_AVAILABLE_IN_ALL
void         sit_entry_get_icon_area                     (SitEntry             *entry,
                                                          SitEntryIconPosition  icon_pos,
                                                          GdkRectangle         *icon_area);

GDK_AVAILABLE_IN_ALL
void        sit_entry_reset_im_context                   (SitEntry             *entry);

GDK_AVAILABLE_IN_ALL
void            sit_entry_set_input_purpose                  (SitEntry             *entry,
                                                              SitInputPurpose       purpose);
GDK_AVAILABLE_IN_ALL
SitInputPurpose sit_entry_get_input_purpose                  (SitEntry             *entry);

GDK_AVAILABLE_IN_ALL
void            sit_entry_set_input_hints                    (SitEntry             *entry,
                                                              SitInputHints         hints);
GDK_AVAILABLE_IN_ALL
SitInputHints   sit_entry_get_input_hints                    (SitEntry             *entry);

GDK_AVAILABLE_IN_ALL
void            sit_entry_set_attributes                     (SitEntry             *entry,
                                                              PangoAttrList        *attrs);
GDK_AVAILABLE_IN_ALL
PangoAttrList  *sit_entry_get_attributes                     (SitEntry             *entry);

GDK_AVAILABLE_IN_ALL
void            sit_entry_set_tabs                           (SitEntry             *entry,
                                                              PangoTabArray        *tabs);

GDK_AVAILABLE_IN_ALL
PangoTabArray  *sit_entry_get_tabs                           (SitEntry             *entry);

GDK_AVAILABLE_IN_ALL
gboolean       sit_entry_grab_focus_without_selecting        (SitEntry             *entry);

GDK_AVAILABLE_IN_ALL
void           sit_entry_set_extra_menu                      (SitEntry             *entry,
                                                              GMenuModel           *model);
GDK_AVAILABLE_IN_ALL
GMenuModel *   sit_entry_get_extra_menu                      (SitEntry             *entry);

GDK_AVAILABLE_IN_4_20
const gchar *  sit_entry_get_menu_entry_icon_text            (SitEntry             *entry,
                                                              SitEntryIconPosition  icon_pos);

GDK_AVAILABLE_IN_4_20
void           sit_entry_set_menu_entry_icon_text            (SitEntry             *entry,
                                                              SitEntryIconPosition  icon_pos,
                                                              const gchar          *text);
G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitEntry, g_object_unref)

G_END_DECLS

