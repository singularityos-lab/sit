/* sitcombobox.h
 * Copyright (C) 2002, 2003  Kristian Rietveld <kris@gtk.org>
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

#include <sit/sitwidget.h>
#include <sit/deprecated/sittreemodel.h>
#include <sit/deprecated/sittreeview.h>

G_BEGIN_DECLS

#define SIT_TYPE_COMBO_BOX             (sit_combo_box_get_type ())
#define SIT_COMBO_BOX(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_COMBO_BOX, SitComboBox))
#define SIT_COMBO_BOX_CLASS(vtable)    (G_TYPE_CHECK_CLASS_CAST ((vtable), SIT_TYPE_COMBO_BOX, SitComboBoxClass))
#define SIT_IS_COMBO_BOX(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_COMBO_BOX))
#define SIT_IS_COMBO_BOX_CLASS(vtable) (G_TYPE_CHECK_CLASS_TYPE ((vtable), SIT_TYPE_COMBO_BOX))
#define SIT_COMBO_BOX_GET_CLASS(inst)  (G_TYPE_INSTANCE_GET_CLASS ((inst), SIT_TYPE_COMBO_BOX, SitComboBoxClass))

typedef struct _SitComboBox        SitComboBox;
typedef struct _SitComboBoxClass   SitComboBoxClass;

struct _SitComboBox
{
  SitWidget parent_instance;
};

/**
 * SitComboBoxClass:
 * @parent_class: The parent class.
 * @changed: Signal is emitted when the active item is changed.
 * @format_entry_text: Signal which allows you to change how the text
 *    displayed in a combo box’s entry is displayed.
 */
struct _SitComboBoxClass
{
  SitWidgetClass parent_class;

  /*< public >*/

  /* signals */
  void     (* changed)           (SitComboBox *combo_box);
  char    *(* format_entry_text) (SitComboBox *combo_box,
                                  const char *path);
  void     (* activate)          (SitComboBox *combo_box);

  /*< private >*/

  gpointer padding[7];
};


/* construction */
SIT_AVAILABLE_IN_ALL
GType         sit_combo_box_get_type                 (void) G_GNUC_CONST;
SIT_DEPRECATED_IN_4_10_FOR(SitDropDown)
SitWidget    *sit_combo_box_new                      (void);
SIT_DEPRECATED_IN_4_10_FOR(SitDropDown)
SitWidget    *sit_combo_box_new_with_entry           (void);
SIT_DEPRECATED_IN_4_10_FOR(SitDropDown)
SitWidget    *sit_combo_box_new_with_model           (SitTreeModel *model);
SIT_DEPRECATED_IN_4_10_FOR(SitDropDown)
SitWidget    *sit_combo_box_new_with_model_and_entry (SitTreeModel *model);

/* get/set active item */
SIT_DEPRECATED_IN_4_10_FOR(SitDropDown)
int           sit_combo_box_get_active       (SitComboBox     *combo_box);
SIT_DEPRECATED_IN_4_10_FOR(SitDropDown)
void          sit_combo_box_set_active       (SitComboBox     *combo_box,
                                              int              index_);
SIT_DEPRECATED_IN_4_10_FOR(SitDropDown)
gboolean      sit_combo_box_get_active_iter  (SitComboBox     *combo_box,
                                              SitTreeIter     *iter);
SIT_DEPRECATED_IN_4_10_FOR(SitDropDown)
void          sit_combo_box_set_active_iter  (SitComboBox     *combo_box,
                                              SitTreeIter     *iter);

/* getters and setters */
SIT_DEPRECATED_IN_4_10_FOR(SitDropDown)
void          sit_combo_box_set_model        (SitComboBox     *combo_box,
                                              SitTreeModel    *model);
SIT_DEPRECATED_IN_4_10_FOR(SitDropDown)
SitTreeModel *sit_combo_box_get_model        (SitComboBox     *combo_box);

SIT_DEPRECATED_IN_4_10_FOR(SitDropDown)
SitTreeViewRowSeparatorFunc sit_combo_box_get_row_separator_func (SitComboBox                *combo_box);
SIT_DEPRECATED_IN_4_10_FOR(SitDropDown)
void                        sit_combo_box_set_row_separator_func (SitComboBox                *combo_box,
                                                                  SitTreeViewRowSeparatorFunc func,
                                                                  gpointer                    data,
                                                                  GDestroyNotify              destroy);

SIT_DEPRECATED_IN_4_10_FOR(SitDropDown)
void               sit_combo_box_set_button_sensitivity (SitComboBox        *combo_box,
                                                         SitSensitivityType  sensitivity);
SIT_DEPRECATED_IN_4_10_FOR(SitDropDown)
SitSensitivityType sit_combo_box_get_button_sensitivity (SitComboBox        *combo_box);

SIT_DEPRECATED_IN_4_10_FOR(SitDropDown)
gboolean           sit_combo_box_get_has_entry          (SitComboBox        *combo_box);
SIT_DEPRECATED_IN_4_10_FOR(SitDropDown)
void               sit_combo_box_set_entry_text_column  (SitComboBox        *combo_box,
                                                         int                 text_column);
SIT_DEPRECATED_IN_4_10_FOR(SitDropDown)
int                sit_combo_box_get_entry_text_column  (SitComboBox        *combo_box);

SIT_DEPRECATED_IN_4_10_FOR(SitDropDown)
void               sit_combo_box_set_popup_fixed_width  (SitComboBox      *combo_box,
                                                         gboolean          fixed);
SIT_DEPRECATED_IN_4_10_FOR(SitDropDown)
gboolean           sit_combo_box_get_popup_fixed_width  (SitComboBox      *combo_box);

/* programmatic control */
SIT_DEPRECATED_IN_4_10_FOR(SitDropDown)
void          sit_combo_box_popup            (SitComboBox     *combo_box);
SIT_DEPRECATED_IN_4_10_FOR(SitDropDown)
void          sit_combo_box_popup_for_device (SitComboBox     *combo_box,
                                              SitDevice       *device);
SIT_DEPRECATED_IN_4_10_FOR(SitDropDown)
void          sit_combo_box_popdown          (SitComboBox     *combo_box);

SIT_DEPRECATED_IN_4_10_FOR(SitDropDown)
int           sit_combo_box_get_id_column        (SitComboBox *combo_box);
SIT_DEPRECATED_IN_4_10_FOR(SitDropDown)
void          sit_combo_box_set_id_column        (SitComboBox *combo_box,
                                                  int          id_column);
SIT_DEPRECATED_IN_4_10_FOR(SitDropDown)
const char * sit_combo_box_get_active_id        (SitComboBox *combo_box);
SIT_DEPRECATED_IN_4_10_FOR(SitDropDown)
gboolean      sit_combo_box_set_active_id        (SitComboBox *combo_box,
                                                  const char *active_id);

SIT_DEPRECATED_IN_4_10_FOR(SitDropDown)
void          sit_combo_box_set_child            (SitComboBox *combo_box,
                                                  SitWidget   *child);
SIT_DEPRECATED_IN_4_10_FOR(SitDropDown)
SitWidget *   sit_combo_box_get_child            (SitComboBox *combo_box);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitComboBox, g_object_unref)

G_END_DECLS

