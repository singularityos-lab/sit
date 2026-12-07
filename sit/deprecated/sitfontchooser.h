/* GTK - The GIMP Toolkit
 * sitfontchooser.h - Abstract interface for font file selectors GUIs
 *
 * Copyright (C) 2006, Emmanuele Bassi
 * Copyright (C) 2011 Alberto Ruiz <aruiz@gnome.org>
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

/**
 * SitFontFilterFunc:
 * @family: a `PangoFontFamily`
 * @face: a `PangoFontFace` belonging to @family
 * @data: (closure): user data passed to sit_font_chooser_set_filter_func()
 *
 * The type of function that is used for deciding what fonts get
 * shown in a `SitFontChooser`.
 *
 * See [method@Sit.FontChooser.set_filter_func].
 *
 * Returns: %TRUE if the font should be displayed
 *
 * Deprecated: 4.20: There is no replacement
 */
typedef gboolean (*SitFontFilterFunc) (const PangoFontFamily *family,
                                       const PangoFontFace   *face,
                                       gpointer               data);

/**
 * SitFontChooserLevel:
 * @SIT_FONT_CHOOSER_LEVEL_FAMILY: Allow selecting a font family
 * @SIT_FONT_CHOOSER_LEVEL_STYLE: Allow selecting a specific font face
 * @SIT_FONT_CHOOSER_LEVEL_SIZE: Allow selecting a specific font size
 * @SIT_FONT_CHOOSER_LEVEL_VARIATIONS: Allow changing OpenType font variation axes
 * @SIT_FONT_CHOOSER_LEVEL_FEATURES: Allow selecting specific OpenType font features
 *
 * Specifies the granularity of font selection
 * that is desired in a `SitFontChooser`.
 *
 * This enumeration may be extended in the future; applications should
 * ignore unknown values.
 *
 * Deprecated: 4.20: There is no replacement.
 */
typedef enum {
  SIT_FONT_CHOOSER_LEVEL_FAMILY     = 0,
  SIT_FONT_CHOOSER_LEVEL_STYLE      = 1 << 0,
  SIT_FONT_CHOOSER_LEVEL_SIZE       = 1 << 1,
  SIT_FONT_CHOOSER_LEVEL_VARIATIONS = 1 << 2,
  SIT_FONT_CHOOSER_LEVEL_FEATURES   = 1 << 3
} SitFontChooserLevel;

#define SIT_TYPE_FONT_CHOOSER			(sit_font_chooser_get_type ())
#define SIT_FONT_CHOOSER(obj)			(G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_FONT_CHOOSER, SitFontChooser))
#define SIT_IS_FONT_CHOOSER(obj)		(G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_FONT_CHOOSER))
#define SIT_FONT_CHOOSER_GET_IFACE(inst)	(G_TYPE_INSTANCE_GET_INTERFACE ((inst), SIT_TYPE_FONT_CHOOSER, SitFontChooserIface))

typedef struct _SitFontChooser      SitFontChooser; /* dummy */
typedef struct _SitFontChooserIface SitFontChooserIface;

struct _SitFontChooserIface
{
  GTypeInterface base_iface;

  /* Methods */
  PangoFontFamily * (* get_font_family)         (SitFontChooser  *fontchooser);
  PangoFontFace *   (* get_font_face)           (SitFontChooser  *fontchooser);
  int               (* get_font_size)           (SitFontChooser  *fontchooser);

  void              (* set_filter_func)         (SitFontChooser   *fontchooser,
                                                 SitFontFilterFunc filter,
                                                 gpointer          user_data,
                                                 GDestroyNotify    destroy);

  /* Signals */
  void (* font_activated) (SitFontChooser *chooser,
                           const char     *fontname);

  /* More methods */
  void              (* set_font_map)            (SitFontChooser   *fontchooser,
                                                 PangoFontMap     *fontmap);
  PangoFontMap *    (* get_font_map)            (SitFontChooser   *fontchooser);

  /*< private >*/
  /* Padding; remove in GTK-next */
  gpointer padding[10];
};

GDK_AVAILABLE_IN_ALL
GType            sit_font_chooser_get_type                 (void) G_GNUC_CONST;

GDK_DEPRECATED_IN_4_10
PangoFontFamily *sit_font_chooser_get_font_family          (SitFontChooser   *fontchooser);
GDK_DEPRECATED_IN_4_10
PangoFontFace   *sit_font_chooser_get_font_face            (SitFontChooser   *fontchooser);
GDK_DEPRECATED_IN_4_10
int              sit_font_chooser_get_font_size            (SitFontChooser   *fontchooser);

GDK_DEPRECATED_IN_4_10
PangoFontDescription *
                 sit_font_chooser_get_font_desc            (SitFontChooser             *fontchooser);
GDK_DEPRECATED_IN_4_10
void             sit_font_chooser_set_font_desc            (SitFontChooser             *fontchooser,
                                                            const PangoFontDescription *font_desc);

GDK_DEPRECATED_IN_4_10
char *           sit_font_chooser_get_font                 (SitFontChooser   *fontchooser);

GDK_DEPRECATED_IN_4_10
void             sit_font_chooser_set_font                 (SitFontChooser   *fontchooser,
                                                            const char       *fontname);
GDK_DEPRECATED_IN_4_10
char *           sit_font_chooser_get_preview_text         (SitFontChooser   *fontchooser);
GDK_DEPRECATED_IN_4_10
void             sit_font_chooser_set_preview_text         (SitFontChooser   *fontchooser,
                                                            const char       *text);
GDK_DEPRECATED_IN_4_10
gboolean         sit_font_chooser_get_show_preview_entry   (SitFontChooser   *fontchooser);
GDK_DEPRECATED_IN_4_10
void             sit_font_chooser_set_show_preview_entry   (SitFontChooser   *fontchooser,
                                                            gboolean          show_preview_entry);
GDK_DEPRECATED_IN_4_10
void             sit_font_chooser_set_filter_func          (SitFontChooser   *fontchooser,
                                                            SitFontFilterFunc filter,
                                                            gpointer          user_data,
                                                            GDestroyNotify    destroy);
GDK_DEPRECATED_IN_4_10
void             sit_font_chooser_set_font_map             (SitFontChooser   *fontchooser,
                                                            PangoFontMap     *fontmap);
GDK_DEPRECATED_IN_4_10
PangoFontMap *   sit_font_chooser_get_font_map             (SitFontChooser   *fontchooser);
GDK_DEPRECATED_IN_4_10
void             sit_font_chooser_set_level                (SitFontChooser   *fontchooser,
                                                            SitFontChooserLevel level);
GDK_DEPRECATED_IN_4_10
SitFontChooserLevel
                 sit_font_chooser_get_level                (SitFontChooser   *fontchooser);
GDK_DEPRECATED_IN_4_10
char *           sit_font_chooser_get_font_features        (SitFontChooser   *fontchooser);
GDK_DEPRECATED_IN_4_10
char *           sit_font_chooser_get_language             (SitFontChooser   *fontchooser);
GDK_DEPRECATED_IN_4_10
void             sit_font_chooser_set_language             (SitFontChooser   *fontchooser,
                                                            const char       *language);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitFontChooser, g_object_unref)

G_END_DECLS

