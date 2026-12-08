/* GTK - The GIMP Toolkit
 * Copyright (C) 2000 Red Hat Software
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

#define SIT_TYPE_IM_CONTEXT              (sit_im_context_get_type ())
#define SIT_IM_CONTEXT(obj)              (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_IM_CONTEXT, SitIMContext))
#define SIT_IM_CONTEXT_CLASS(klass)      (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_IM_CONTEXT, SitIMContextClass))
#define SIT_IS_IM_CONTEXT(obj)           (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_IM_CONTEXT))
#define SIT_IS_IM_CONTEXT_CLASS(klass)   (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_IM_CONTEXT))
#define SIT_IM_CONTEXT_GET_CLASS(obj)    (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_IM_CONTEXT, SitIMContextClass))


typedef struct _SitIMContext       SitIMContext;
typedef struct _SitIMContextClass  SitIMContextClass;

struct _SitIMContext
{
  GObject parent_instance;
};

struct _SitIMContextClass
{
  /*< private >*/
  GObjectClass parent_class;

  /*< public >*/
  /* Signals */
  void     (*preedit_start)        (SitIMContext *context);
  void     (*preedit_end)          (SitIMContext *context);
  void     (*preedit_changed)      (SitIMContext *context);
  void     (*commit)               (SitIMContext *context, const char *str);
  gboolean (*retrieve_surrounding) (SitIMContext *context);
  gboolean (*delete_surrounding)   (SitIMContext *context,
				    int           offset,
				    int           n_chars);

  /* Virtual functions */
  void     (*set_client_widget)   (SitIMContext   *context,
				   SitWidget      *widget);
  void     (*get_preedit_string)  (SitIMContext   *context,
				   char          **str,
				   PangoAttrList **attrs,
				   int            *cursor_pos);
  gboolean (*filter_keypress)     (SitIMContext   *context,
			           SitEvent       *event);
  void     (*focus_in)            (SitIMContext   *context);
  void     (*focus_out)           (SitIMContext   *context);
  void     (*reset)               (SitIMContext   *context);
  void     (*set_cursor_location) (SitIMContext   *context,
				   SitRectangle   *area);
  void     (*set_use_preedit)     (SitIMContext   *context,
				   gboolean        use_preedit);
  void     (*set_surrounding)     (SitIMContext   *context,
				   const char     *text,
				   int             len,
				   int             cursor_index);
  gboolean (*get_surrounding)     (SitIMContext   *context,
				   char          **text,
				   int            *cursor_index);
  void     (*set_surrounding_with_selection)
                                  (SitIMContext   *context,
				   const char     *text,
				   int             len,
				   int             cursor_index,
                                   int             anchor_index);
  gboolean (*get_surrounding_with_selection)
                                  (SitIMContext   *context,
				   char          **text,
				   int            *cursor_index,
                                   int            *anchor_index);

  /*< private >*/
  void (* activate_osk) (SitIMContext *context);
  gboolean (* activate_osk_with_event) (SitIMContext *context,
                                        SitEvent     *event);

  /* another signal */
  gboolean (*invalid_composition)  (SitIMContext *context,
				    const char *str);

  /* Padding for future expansion */
  void (*_sit_reserved3) (void);
  void (*_sit_reserved4) (void);
};

SIT_AVAILABLE_IN_ALL
GType    sit_im_context_get_type            (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
void     sit_im_context_set_client_widget   (SitIMContext       *context,
                                             SitWidget          *widget);
SIT_AVAILABLE_IN_ALL
void     sit_im_context_get_preedit_string  (SitIMContext       *context,
					     char              **str,
					     PangoAttrList     **attrs,
					     int                *cursor_pos);
SIT_AVAILABLE_IN_ALL
gboolean sit_im_context_filter_keypress     (SitIMContext       *context,
                                             SitEvent           *event);

SIT_AVAILABLE_IN_ALL
gboolean sit_im_context_filter_key          (SitIMContext       *context,
                                             gboolean            press,
                                             SitSurface         *surface,
                                             SitDevice          *device,
                                             guint32             time,
                                             guint               keycode,
                                             SitModifierType     state,
                                             int                 group);

SIT_AVAILABLE_IN_ALL
void     sit_im_context_focus_in            (SitIMContext       *context);
SIT_AVAILABLE_IN_ALL
void     sit_im_context_focus_out           (SitIMContext       *context);
SIT_AVAILABLE_IN_ALL
void     sit_im_context_reset               (SitIMContext       *context);
SIT_AVAILABLE_IN_ALL
void     sit_im_context_set_cursor_location (SitIMContext       *context,
					     const SitRectangle *area);
SIT_AVAILABLE_IN_ALL
void     sit_im_context_set_use_preedit     (SitIMContext       *context,
					     gboolean            use_preedit);
SIT_DEPRECATED_IN_4_2_FOR(sit_im_context_set_surrounding_with_selection)
void     sit_im_context_set_surrounding     (SitIMContext       *context,
                                             const char         *text,
                                             int                 len,
                                             int                 cursor_index);
SIT_DEPRECATED_IN_4_2_FOR(sit_im_context_get_surrounding_with_selection)
gboolean sit_im_context_get_surrounding     (SitIMContext       *context,
                                             char              **text,
                                             int                *cursor_index);
SIT_AVAILABLE_IN_4_2
void     sit_im_context_set_surrounding_with_selection
                                            (SitIMContext       *context,
                                             const char         *text,
                                             int                 len,
                                             int                 cursor_index,
                                             int                 anchor_index);
SIT_AVAILABLE_IN_4_2
gboolean sit_im_context_get_surrounding_with_selection
                                            (SitIMContext       *context,
                                             char              **text,
                                             int                *cursor_index,
                                             int                *anchor_index);
SIT_AVAILABLE_IN_ALL
gboolean sit_im_context_delete_surrounding  (SitIMContext       *context,
					     int                 offset,
					     int                 n_chars);

SIT_AVAILABLE_IN_4_14
gboolean sit_im_context_activate_osk (SitIMContext *context,
                                      SitEvent     *event);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitIMContext, g_object_unref)

G_END_DECLS

