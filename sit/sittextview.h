/* GTK - The GIMP Toolkit
 * sittextview.h Copyright (C) 2000 Red Hat, Inc.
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

#include <sit/sitwidget.h>
#include <sit/sitimcontext.h>
#include <sit/sittextbuffer.h>

G_BEGIN_DECLS

#define SIT_TYPE_TEXT_VIEW             (sit_text_view_get_type ())
#define SIT_TEXT_VIEW(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_TEXT_VIEW, SitTextView))
#define SIT_TEXT_VIEW_CLASS(klass)     (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_TEXT_VIEW, SitTextViewClass))
#define SIT_IS_TEXT_VIEW(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_TEXT_VIEW))
#define SIT_IS_TEXT_VIEW_CLASS(klass)  (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_TEXT_VIEW))
#define SIT_TEXT_VIEW_GET_CLASS(obj)   (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_TEXT_VIEW, SitTextViewClass))

/**
 * SitTextWindowType:
 * @SIT_TEXT_WINDOW_WIDGET: Window that floats over scrolling areas.
 * @SIT_TEXT_WINDOW_TEXT: Scrollable text window.
 * @SIT_TEXT_WINDOW_LEFT: Left side border window.
 * @SIT_TEXT_WINDOW_RIGHT: Right side border window.
 * @SIT_TEXT_WINDOW_TOP: Top border window.
 * @SIT_TEXT_WINDOW_BOTTOM: Bottom border window.
 *
 * Used to reference the parts of `SitTextView`.
 */
typedef enum
{
  SIT_TEXT_WINDOW_WIDGET = 1,
  SIT_TEXT_WINDOW_TEXT,
  SIT_TEXT_WINDOW_LEFT,
  SIT_TEXT_WINDOW_RIGHT,
  SIT_TEXT_WINDOW_TOP,
  SIT_TEXT_WINDOW_BOTTOM
} SitTextWindowType;

/**
 * SitTextViewLayer:
 * @SIT_TEXT_VIEW_LAYER_BELOW_TEXT: The layer rendered below the text (but above the background).
 * @SIT_TEXT_VIEW_LAYER_ABOVE_TEXT: The layer rendered above the text.
 *
 * Used to reference the layers of `SitTextView` for the purpose of customized
 * drawing with the ::snapshot_layer vfunc.
 */
typedef enum
{
  SIT_TEXT_VIEW_LAYER_BELOW_TEXT,
  SIT_TEXT_VIEW_LAYER_ABOVE_TEXT
} SitTextViewLayer;

/**
 * SitTextExtendSelection:
 * @SIT_TEXT_EXTEND_SELECTION_WORD: Selects the current word. It is triggered by
 *   a double-click for example.
 * @SIT_TEXT_EXTEND_SELECTION_LINE: Selects the current line. It is triggered by
 *   a triple-click for example.
 *
 * Granularity types that extend the text selection. Use the
 * `SitTextView::extend-selection` signal to customize the selection.
 */
typedef enum
{
  SIT_TEXT_EXTEND_SELECTION_WORD,
  SIT_TEXT_EXTEND_SELECTION_LINE
} SitTextExtendSelection;

/**
 * SIT_TEXT_VIEW_PRIORITY_VALIDATE: (value 125)
 *
 * The priority at which the text view validates onscreen lines
 * in an idle job in the background.
 */
#define SIT_TEXT_VIEW_PRIORITY_VALIDATE (GDK_PRIORITY_REDRAW + 5)

typedef struct _SitTextView        SitTextView;
typedef struct _SitTextViewPrivate SitTextViewPrivate;
typedef struct _SitTextViewClass   SitTextViewClass;

struct _SitTextView
{
  SitWidget parent_instance;

  /*< private >*/

  SitTextViewPrivate *priv;
};

/**
 * SitTextViewClass:
 * @parent_class: The object class structure needs to be the first
 * @move_cursor: The class handler for the `SitTextView::move-cursor`
 *   keybinding signal.
 * @set_anchor: The class handler for the `SitTextView::set-anchor`
 *   keybinding signal.
 * @insert_at_cursor: The class handler for the `SitTextView::insert-at-cursor`
 *   keybinding signal.
 * @delete_from_cursor: The class handler for the `SitTextView::delete-from-cursor`
 *   keybinding signal.
 * @backspace: The class handler for the `SitTextView::backspace`
 *   keybinding signal.
 * @cut_clipboard: The class handler for the `SitTextView::cut-clipboard`
 *   keybinding signal
 * @copy_clipboard: The class handler for the `SitTextView::copy-clipboard`
 *   keybinding signal.
 * @paste_clipboard: The class handler for the `SitTextView::paste-clipboard`
 *   keybinding signal.
 * @toggle_overwrite: The class handler for the `SitTextView::toggle-overwrite`
 *   keybinding signal.
 * @create_buffer: The create_buffer vfunc is called to create a `SitTextBuffer`
 *   for the text view. The default implementation is to just call
 *   sit_text_buffer_new().
 * @snapshot_layer: The snapshot_layer vfunc is called before and after the text
 *   view is drawing its own text. Applications can override this vfunc
 *   in a subclass to draw customized content underneath or above the
 *   text. In the %SIT_TEXT_VIEW_LAYER_BELOW_TEXT and %SIT_TEXT_VIEW_LAYER_ABOVE_TEXT
 *   layers the drawing is done in the buffer coordinate space.
 * @extend_selection: The class handler for the `SitTextView::extend-selection` signal.
 * @insert_emoji: The class handler for the `SitTextView::insert-emoji` signal.
 */
struct _SitTextViewClass
{
  SitWidgetClass parent_class;

  /*< public >*/

  void (* move_cursor)           (SitTextView      *text_view,
                                  SitMovementStep   step,
                                  int               count,
                                  gboolean          extend_selection);
  void (* set_anchor)            (SitTextView      *text_view);
  void (* insert_at_cursor)      (SitTextView      *text_view,
                                  const char       *str);
  void (* delete_from_cursor)    (SitTextView      *text_view,
                                  SitDeleteType     type,
                                  int               count);
  void (* backspace)             (SitTextView      *text_view);
  void (* cut_clipboard)         (SitTextView      *text_view);
  void (* copy_clipboard)        (SitTextView      *text_view);
  void (* paste_clipboard)       (SitTextView      *text_view);
  void (* toggle_overwrite)      (SitTextView      *text_view);
  SitTextBuffer * (* create_buffer) (SitTextView   *text_view);
  void (* snapshot_layer)        (SitTextView      *text_view,
			          SitTextViewLayer  layer,
			          SitSnapshot      *snapshot);
  gboolean (* extend_selection)  (SitTextView            *text_view,
                                  SitTextExtendSelection  granularity,
                                  const SitTextIter      *location,
                                  SitTextIter            *start,
                                  SitTextIter            *end);
  void (* insert_emoji)          (SitTextView      *text_view);

  /*< private >*/

  gpointer padding[8];
};

GDK_AVAILABLE_IN_ALL
GType          sit_text_view_get_type              (void) G_GNUC_CONST;
GDK_AVAILABLE_IN_ALL
SitWidget *    sit_text_view_new                   (void);
GDK_AVAILABLE_IN_ALL
SitWidget *    sit_text_view_new_with_buffer       (SitTextBuffer *buffer);
GDK_AVAILABLE_IN_ALL
void           sit_text_view_set_buffer            (SitTextView   *text_view,
                                                    SitTextBuffer *buffer);
GDK_AVAILABLE_IN_ALL
SitTextBuffer *sit_text_view_get_buffer            (SitTextView   *text_view);
GDK_AVAILABLE_IN_ALL
gboolean       sit_text_view_scroll_to_iter        (SitTextView   *text_view,
                                                    SitTextIter   *iter,
                                                    double         within_margin,
                                                    gboolean       use_align,
                                                    double         xalign,
                                                    double         yalign);
GDK_AVAILABLE_IN_ALL
void           sit_text_view_scroll_to_mark        (SitTextView   *text_view,
                                                    SitTextMark   *mark,
                                                    double         within_margin,
                                                    gboolean       use_align,
                                                    double         xalign,
                                                    double         yalign);
GDK_AVAILABLE_IN_ALL
void           sit_text_view_scroll_mark_onscreen  (SitTextView   *text_view,
                                                    SitTextMark   *mark);
GDK_AVAILABLE_IN_ALL
gboolean       sit_text_view_move_mark_onscreen    (SitTextView   *text_view,
                                                    SitTextMark   *mark);
GDK_AVAILABLE_IN_ALL
gboolean       sit_text_view_place_cursor_onscreen (SitTextView   *text_view);

GDK_AVAILABLE_IN_ALL
void           sit_text_view_get_visible_rect      (SitTextView   *text_view,
                                                    GdkRectangle  *visible_rect);
GDK_AVAILABLE_IN_4_18
void           sit_text_view_get_visible_offset    (SitTextView   *text_view,
                                                    double        *x_offset,
                                                    double        *y_offset);
GDK_AVAILABLE_IN_ALL
void           sit_text_view_set_cursor_visible    (SitTextView   *text_view,
                                                    gboolean       setting);
GDK_AVAILABLE_IN_ALL
gboolean       sit_text_view_get_cursor_visible    (SitTextView   *text_view);

GDK_AVAILABLE_IN_ALL
void           sit_text_view_reset_cursor_blink    (SitTextView   *text_view);

GDK_AVAILABLE_IN_ALL
void           sit_text_view_get_cursor_locations  (SitTextView       *text_view,
                                                    const SitTextIter *iter,
                                                    GdkRectangle      *strong,
                                                    GdkRectangle      *weak);
GDK_AVAILABLE_IN_ALL
void           sit_text_view_get_iter_location     (SitTextView   *text_view,
                                                    const SitTextIter *iter,
                                                    GdkRectangle  *location);
GDK_AVAILABLE_IN_ALL
gboolean       sit_text_view_get_iter_at_location  (SitTextView   *text_view,
                                                    SitTextIter   *iter,
                                                    int            x,
                                                    int            y);
GDK_AVAILABLE_IN_ALL
gboolean       sit_text_view_get_iter_at_position  (SitTextView   *text_view,
                                                    SitTextIter   *iter,
						    int           *trailing,
                                                    int            x,
                                                    int            y);
GDK_AVAILABLE_IN_ALL
void           sit_text_view_get_line_yrange       (SitTextView       *text_view,
                                                    const SitTextIter *iter,
                                                    int               *y,
                                                    int               *height);

GDK_AVAILABLE_IN_ALL
void           sit_text_view_get_line_at_y         (SitTextView       *text_view,
                                                    SitTextIter       *target_iter,
                                                    int                y,
                                                    int               *line_top);

GDK_AVAILABLE_IN_ALL
void sit_text_view_buffer_to_window_coords (SitTextView       *text_view,
                                            SitTextWindowType  win,
                                            int                buffer_x,
                                            int                buffer_y,
                                            int               *window_x,
                                            int               *window_y);
GDK_AVAILABLE_IN_ALL
void sit_text_view_window_to_buffer_coords (SitTextView       *text_view,
                                            SitTextWindowType  win,
                                            int                window_x,
                                            int                window_y,
                                            int               *buffer_x,
                                            int               *buffer_y);

GDK_AVAILABLE_IN_ALL
gboolean sit_text_view_forward_display_line           (SitTextView       *text_view,
                                                       SitTextIter       *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_view_backward_display_line          (SitTextView       *text_view,
                                                       SitTextIter       *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_view_forward_display_line_end       (SitTextView       *text_view,
                                                       SitTextIter       *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_view_backward_display_line_start    (SitTextView       *text_view,
                                                       SitTextIter       *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_view_starts_display_line            (SitTextView       *text_view,
                                                       const SitTextIter *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_view_move_visually                  (SitTextView       *text_view,
                                                       SitTextIter       *iter,
                                                       int                count);

GDK_AVAILABLE_IN_ALL
gboolean        sit_text_view_im_context_filter_keypress (SitTextView    *text_view,
                                                          GdkEvent       *event);
GDK_AVAILABLE_IN_ALL
void            sit_text_view_reset_im_context           (SitTextView    *text_view);

/* Adding child widgets */
GDK_AVAILABLE_IN_ALL
SitWidget *sit_text_view_get_gutter          (SitTextView          *text_view,
                                              SitTextWindowType     win);
GDK_AVAILABLE_IN_ALL
void       sit_text_view_set_gutter          (SitTextView          *text_view,
                                              SitTextWindowType     win,
                                              SitWidget            *widget);
GDK_AVAILABLE_IN_ALL
void       sit_text_view_add_child_at_anchor (SitTextView          *text_view,
                                              SitWidget            *child,
                                              SitTextChildAnchor   *anchor);

GDK_AVAILABLE_IN_ALL
void       sit_text_view_add_overlay         (SitTextView          *text_view,
                                              SitWidget            *child,
                                              int                   xpos,
                                              int                   ypos);

GDK_AVAILABLE_IN_ALL
void       sit_text_view_move_overlay        (SitTextView          *text_view,
                                              SitWidget            *child,
                                              int                   xpos,
                                              int                   ypos);

GDK_AVAILABLE_IN_ALL
void       sit_text_view_remove              (SitTextView          *text_view,
                                              SitWidget            *child);

/* Default style settings (fallbacks if no tag affects the property) */

GDK_AVAILABLE_IN_ALL
void             sit_text_view_set_wrap_mode          (SitTextView      *text_view,
                                                       SitWrapMode       wrap_mode);
GDK_AVAILABLE_IN_ALL
SitWrapMode      sit_text_view_get_wrap_mode          (SitTextView      *text_view);
GDK_AVAILABLE_IN_ALL
void             sit_text_view_set_editable           (SitTextView      *text_view,
                                                       gboolean          setting);
GDK_AVAILABLE_IN_ALL
gboolean         sit_text_view_get_editable           (SitTextView      *text_view);
GDK_AVAILABLE_IN_ALL
void             sit_text_view_set_overwrite          (SitTextView      *text_view,
						       gboolean          overwrite);
GDK_AVAILABLE_IN_ALL
gboolean         sit_text_view_get_overwrite          (SitTextView      *text_view);
GDK_AVAILABLE_IN_ALL
void		 sit_text_view_set_accepts_tab        (SitTextView	*text_view,
						       gboolean		 accepts_tab);
GDK_AVAILABLE_IN_ALL
gboolean	 sit_text_view_get_accepts_tab        (SitTextView	*text_view);
GDK_AVAILABLE_IN_ALL
void             sit_text_view_set_pixels_above_lines (SitTextView      *text_view,
                                                       int               pixels_above_lines);
GDK_AVAILABLE_IN_ALL
int              sit_text_view_get_pixels_above_lines (SitTextView      *text_view);
GDK_AVAILABLE_IN_ALL
void             sit_text_view_set_pixels_below_lines (SitTextView      *text_view,
                                                       int               pixels_below_lines);
GDK_AVAILABLE_IN_ALL
int              sit_text_view_get_pixels_below_lines (SitTextView      *text_view);
GDK_AVAILABLE_IN_ALL
void             sit_text_view_set_pixels_inside_wrap (SitTextView      *text_view,
                                                       int               pixels_inside_wrap);
GDK_AVAILABLE_IN_ALL
int              sit_text_view_get_pixels_inside_wrap (SitTextView      *text_view);
GDK_AVAILABLE_IN_ALL
void             sit_text_view_set_justification      (SitTextView      *text_view,
                                                       SitJustification  justification);
GDK_AVAILABLE_IN_ALL
SitJustification sit_text_view_get_justification      (SitTextView      *text_view);
GDK_AVAILABLE_IN_ALL
void             sit_text_view_set_left_margin        (SitTextView      *text_view,
                                                       int               left_margin);
GDK_AVAILABLE_IN_ALL
int              sit_text_view_get_left_margin        (SitTextView      *text_view);
GDK_AVAILABLE_IN_ALL
void             sit_text_view_set_right_margin       (SitTextView      *text_view,
                                                       int               right_margin);
GDK_AVAILABLE_IN_ALL
int              sit_text_view_get_right_margin       (SitTextView      *text_view);
GDK_AVAILABLE_IN_ALL
void             sit_text_view_set_top_margin         (SitTextView      *text_view,
                                                       int               top_margin);
GDK_AVAILABLE_IN_ALL
int              sit_text_view_get_top_margin         (SitTextView      *text_view);
GDK_AVAILABLE_IN_ALL
void             sit_text_view_set_bottom_margin      (SitTextView      *text_view,
                                                       int               bottom_margin);
GDK_AVAILABLE_IN_ALL
int              sit_text_view_get_bottom_margin       (SitTextView      *text_view);
GDK_AVAILABLE_IN_ALL
void             sit_text_view_set_indent             (SitTextView      *text_view,
                                                       int               indent);
GDK_AVAILABLE_IN_ALL
int              sit_text_view_get_indent             (SitTextView      *text_view);
GDK_AVAILABLE_IN_ALL
void             sit_text_view_set_tabs               (SitTextView      *text_view,
                                                       PangoTabArray    *tabs);
GDK_AVAILABLE_IN_ALL
PangoTabArray*   sit_text_view_get_tabs               (SitTextView      *text_view);

GDK_AVAILABLE_IN_ALL
void             sit_text_view_set_input_purpose      (SitTextView      *text_view,
                                                       SitInputPurpose   purpose);
GDK_AVAILABLE_IN_ALL
SitInputPurpose  sit_text_view_get_input_purpose      (SitTextView      *text_view);

GDK_AVAILABLE_IN_ALL
void             sit_text_view_set_input_hints        (SitTextView      *text_view,
                                                       SitInputHints     hints);
GDK_AVAILABLE_IN_ALL
SitInputHints    sit_text_view_get_input_hints        (SitTextView      *text_view);

GDK_AVAILABLE_IN_ALL
void             sit_text_view_set_monospace          (SitTextView      *text_view,
                                                       gboolean          monospace);
GDK_AVAILABLE_IN_ALL
gboolean         sit_text_view_get_monospace          (SitTextView      *text_view);

GDK_AVAILABLE_IN_ALL
void             sit_text_view_set_extra_menu         (SitTextView      *text_view,
                                                       GMenuModel       *model);
GDK_AVAILABLE_IN_ALL
GMenuModel *     sit_text_view_get_extra_menu         (SitTextView      *text_view);
GDK_AVAILABLE_IN_ALL
PangoContext    *sit_text_view_get_rtl_context        (SitTextView      *text_view);
GDK_AVAILABLE_IN_ALL
PangoContext    *sit_text_view_get_ltr_context        (SitTextView      *text_view);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitTextView, g_object_unref)

G_END_DECLS

