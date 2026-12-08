/* -*- Mode: C; tab-width: 8; indent-tabs-mode: nil; c-basic-offset: 2 -*- */
/* GTK - The GIMP Toolkit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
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

#include "config.h"

#include "sittextprivate.h"

#include "sitaccessibletextprivate.h"
#include "sitactionable.h"
#include "sitactionmuxerprivate.h"
#include "sitadjustment.h"
#include "sitbox.h"
#include "sitbutton.h"
#include "sitdebug.h"
#include "sitdragicon.h"
#include "sitdragsourceprivate.h"
#include "sitdroptarget.h"
#include "siteditable.h"
#include "sitemojichooser.h"
#include "sitemojicompletion.h"
#include "sitentrybuffer.h"
#include "siteventcontrollerfocus.h"
#include "siteventcontrollerkey.h"
#include "siteventcontrollermotion.h"
#include "sitgesturedrag.h"
#include "sitgestureclick.h"
#include "sitgesturesingle.h"
#include "sitimageprivate.h"
#include "sitimcontextsimple.h"
#include "sitimmulticontext.h"
#include "sitjoinedmenuprivate.h"
#include "sitlabel.h"
#include "sitmagnifierprivate.h"
#include "sitmain.h"
#include "sitmarshalers.h"
#include "sitnative.h"
#include "sitpangoprivate.h"
#include "sitpopovermenu.h"
#include "sitprivate.h"
#include "sitrenderbackgroundprivate.h"
#include "sitrenderborderprivate.h"
#include "sitrenderlayoutprivate.h"
#include "sitsettings.h"
#include "sitsnapshot.h"
#include "sittexthandleprivate.h"
#include "sittexthistoryprivate.h"
#include "sitextras.h"
#include "sittextutilprivate.h"
#include "sittooltip.h"
#include "sittypebuiltins.h"
#include "sitwidgetprivate.h"
#include "sitotpprivate.h"
#include "sitwindow.h"

#include "deprecated/sitrender.h"
#include "a11y/sitatspipangoprivate.h"

#include <string.h>
#include <cairo-gobject.h>
#include <glib/gi18n-lib.h>

/**
 * SitText:
 *
 * A single-line text entry.
 *
 * `SitText` is the common implementation of single-line text editing
 * that is shared between [class@Sit.Entry], [class@Sit.PasswordEntry],
 * [class@Sit.SpinButton], and other widgets. In all of these, a `SitText`
 * instance is used as the delegate for the [iface@Sit.Editable] implementation.
 *
 * A large number of key bindings s supported by default. If the entered
 * text is longer than the allocation of the widget, the widget will scroll
 * so that the cursor position is visible.
 *
 * When using an entry for passwords and other sensitive information,
 * it can be put into “password mode” using [method@Sit.Text.set_visibility].
 * In this mode, entered text is displayed using an “invisible” character.
 * By default, GTK picks the best invisible character that is available
 * in the current font, but it can be changed with
 * [method@Sit.Text.set_invisible_char].
 *
 * If you want to add icons or progress display in an entry, look at
 * [class@Sit.Entry]. There are other alternatives for more specialized
 * use cases, such as [class@Sit.SearchEntry].
 *
 * If you need multi-line editable text, use [class@Sit.TextView].
 *
 * # Shortcuts and Gestures
 *
 * `SitText` supports the following keyboard shortcuts:
 *
 * - <kbd>Shift</kbd>+<kbd>F10</kbd> or <kbd>Menu</kbd> opens the context menu.
 * - <kbd>Ctrl</kbd>+<kbd>A</kbd> or <kbd>Ctrl</kbd>+<kbd>&sol;</kbd>
 *   selects all the text.
 * - <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>A</kbd> or
 *   <kbd>Ctrl</kbd>+<kbd>&bsol;</kbd> unselects all.
 * - <kbd>Ctrl</kbd>+<kbd>Z</kbd> undoes the last modification.
 * - <kbd>Ctrl</kbd>+<kbd>Y</kbd> or <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>Z</kbd>
 *   redoes the last undone modification.
 * - <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>T</kbd> toggles the text direction.
 * - <kbd>Clear</kbd> clears the content.
 *
 * Additionally, the following signals have default keybindings:
 *
 * - [signal@Sit.Text::activate]
 * - [signal@Sit.Text::backspace]
 * - [signal@Sit.Text::copy-clipboard]
 * - [signal@Sit.Text::cut-clipboard]
 * - [signal@Sit.Text::delete-from-cursor]
 * - [signal@Sit.Text::insert-emoji]
 * - [signal@Sit.Text::move-cursor]
 * - [signal@Sit.Text::paste-clipboard]
 * - [signal@Sit.Text::toggle-overwrite]
 *
 * # Actions
 *
 * `SitText` defines a set of built-in actions:
 *
 * - `clipboard.copy` copies the contents to the clipboard.
 * - `clipboard.cut` copies the contents to the clipboard and deletes it from
 *   the widget.
 * - `clipboard.paste` inserts the contents of the clipboard into the widget.
 * - `menu.popup` opens the context menu.
 * - `misc.insert-emoji` opens the Emoji chooser.
 * - `misc.toggle-visibility` toggles the `SitText`:visibility property.
 * - `misc.toggle-direction` toggles the text direction.
 * - `selection.delete` deletes the current selection.
 * - `selection.select-all` selects all of the widgets content.
 * - `text.redo` redoes the last change to the contents.
 * - `text.undo` undoes the last change to the contents.
 * - `text.clear` removes all content.
 *
 * # CSS nodes
 *
 * ```
 * text[.read-only]
 * ├── placeholder
 * ├── undershoot.left
 * ├── undershoot.right
 * ├── [selection]
 * ├── [cursor-handle[.top]
 * ├── [cursor-handle.bottom]
 * ├── [block-cursor]
 * ├── [cursor-handle[.top/.bottom][.insertion-cursor]]
 * ╰── [window.popup]
 * ```
 *
 * `SitText` has a main node with the name `text`. Depending on the properties
 * of the widget, the `.read-only` style class may appear.
 *
 * When the entry has a selection, it adds a subnode with the name `selection`.
 *
 * When the entry is in overwrite mode, it adds a subnode with the name
 * `block-cursor` that determines how the block cursor is drawn.
 *
 * The CSS node for a context menu is added as a subnode with the name `popup`.
 *
 * The `undershoot` nodes are used to draw the underflow indication when content
 * is scrolled out of view. These nodes get the `.left` or `.right` style class
 * added depending on where the indication is drawn.
 *
 * When touch is used and touch selection handles are shown, they are using
 * CSS nodes with name `cursor-handle`. They get the `.top` or `.bottom` style
 * class depending on where they are shown in relation to the selection. If
 * there is just a single handle for the text cursor, it gets the style class
 * `.insertion-cursor`.
 *
 * # Accessibility
 *
 * `SitText` uses the [enum@Sit.AccessibleRole.none] role, which causes it to be
 * skipped for accessibility. This is because `SitText` is expected to be used
 * as a delegate for a `SitEditable` implementation that will be represented
 * to accessibility.
 */

#define NAT_ENTRY_WIDTH  150

#define UNDERSHOOT_SIZE 20

#define DEFAULT_MAX_UNDO 200

static GQuark          quark_password_hint  = 0;

enum
{
  TEXT_HANDLE_CURSOR,
  TEXT_HANDLE_SELECTION_BOUND,
  TEXT_HANDLE_N_HANDLES
};

typedef struct _SitTextPasswordHint SitTextPasswordHint;

typedef struct _SitTextPrivate SitTextPrivate;
struct _SitTextPrivate
{
  SitEntryBuffer *buffer;
  SitIMContext   *im_context;

  int             text_baseline;

  PangoLayout    *cached_layout;
  PangoAttrList  *attrs;
  PangoTabArray  *tabs;

  GdkContentProvider *selection_content;

  char         *im_module;

  SitWidget     *emoji_completion;
  SitTextHandle *text_handles[TEXT_HANDLE_N_HANDLES];
  SitWidget     *selection_bubble;
  guint          selection_bubble_timeout_id;

  SitWidget     *magnifier_popover;
  SitWidget     *magnifier;

  SitWidget     *placeholder;

  SitGesture    *drag_gesture;
  SitEventController *key_controller;
  SitEventController *focus_controller;

  SitCssNode    *selection_node;
  SitCssNode    *block_cursor_node;
  SitCssNode    *undershoot_node[2];

  SitWidget     *popup_menu;
  GMenuModel    *extra_menu;
  GMenu         *otp_section;

  SitTextHistory *history;

  GdkDrag       *drag;

  float         xalign;

  int           ascent;                     /* font ascent in pango units  */
  int           current_pos;
  int           descent;                    /* font descent in pango units */
  int           dnd_position;               /* In chars, -1 == no DND cursor */
  int           drag_start_x;
  int           drag_start_y;
  int           insert_pos;
  int           selection_bound;
  int           scroll_offset;
  int           width_chars;
  int           max_width_chars;
  guint32       obscured_cursor_timestamp;

  gunichar      invisible_char;

  guint64       blink_start_time;
  guint         blink_tick;
  float         cursor_alpha;

  guint16       preedit_length;              /* length of preedit string, in bytes */
  guint16       preedit_cursor;              /* offset of cursor within preedit string, in chars */

  gint64        handle_place_time;

  guint         editable                : 1;
  guint         enable_emoji_completion : 1;
  guint         in_drag                 : 1;
  guint         overwrite_mode          : 1;
  guint         visible                 : 1;

  guint         activates_default       : 1;
  guint         cache_includes_preedit  : 1;
  guint         change_count            : 8;
  guint         in_click                : 1; /* Flag so we don't select all when clicking in entry to focus in */
  guint         invisible_char_set      : 1;
  guint         mouse_cursor_obscured   : 1;
  guint         need_im_reset           : 1;
  guint         real_changed            : 1;
  guint         resolved_dir            : 4; /* PangoDirection */
  guint         select_words            : 1;
  guint         select_lines            : 1;
  guint         truncate_multiline      : 1;
  guint         cursor_handle_dragged   : 1;
  guint         selection_handle_dragged : 1;
  guint         populate_all            : 1;
  guint         propagate_text_width    : 1;
  guint         text_handles_enabled    : 1;
  guint         enable_undo             : 1;
};

struct _SitTextPasswordHint
{
  int position;      /* Position (in text) of the last password hint */
  guint source_id;    /* Timeout source id */
};

enum {
  ACTIVATE,
  MOVE_CURSOR,
  INSERT_AT_CURSOR,
  DELETE_FROM_CURSOR,
  BACKSPACE,
  CUT_CLIPBOARD,
  COPY_CLIPBOARD,
  PASTE_CLIPBOARD,
  TOGGLE_OVERWRITE,
  PREEDIT_CHANGED,
  INSERT_EMOJI,
  LAST_SIGNAL
};

enum {
  PROP_0,
  PROP_BUFFER,
  PROP_MAX_LENGTH,
  PROP_VISIBILITY,
  PROP_INVISIBLE_CHAR,
  PROP_INVISIBLE_CHAR_SET,
  PROP_ACTIVATES_DEFAULT,
  PROP_SCROLL_OFFSET,
  PROP_TRUNCATE_MULTILINE,
  PROP_OVERWRITE_MODE,
  PROP_IM_MODULE,
  PROP_PLACEHOLDER_TEXT,
  PROP_INPUT_PURPOSE,
  PROP_INPUT_HINTS,
  PROP_ATTRIBUTES,
  PROP_TABS,
  PROP_ENABLE_EMOJI_COMPLETION,
  PROP_PROPAGATE_TEXT_WIDTH,
  PROP_EXTRA_MENU,
  NUM_PROPERTIES
};

static GParamSpec *text_props[NUM_PROPERTIES] = { NULL, };

static guint signals[LAST_SIGNAL] = { 0 };

typedef enum {
  CURSOR_STANDARD,
  CURSOR_DND
} CursorType;

typedef enum
{
  DISPLAY_NORMAL,       /* The text is being shown */
  DISPLAY_INVISIBLE,    /* In invisible mode, text replaced by (eg) bullets */
  DISPLAY_BLANK         /* In invisible mode, nothing shown at all */
} DisplayMode;

/* GObject methods
 */
static void   sit_text_set_property         (GObject      *object,
                                             guint         prop_id,
                                             const GValue *value,
                                             GParamSpec   *pspec);
static void   sit_text_get_property         (GObject      *object,
                                             guint         prop_id,
                                             GValue       *value,
                                             GParamSpec   *pspec);
static void   sit_text_notify               (GObject      *object,
                                             GParamSpec   *pspec);
static void   sit_text_finalize             (GObject      *object);
static void   sit_text_dispose              (GObject      *object);

/* SitWidget methods
 */
static void   sit_text_realize              (SitWidget        *widget);
static void   sit_text_unrealize            (SitWidget        *widget);
static void   sit_text_map                  (SitWidget        *widget);
static void   sit_text_unmap                (SitWidget        *widget);
static void   sit_text_measure              (SitWidget        *widget,
                                             SitOrientation    orientation,
                                             int               for_size,
                                             int              *minimum,
                                             int              *natural,
                                             int              *minimum_baseline,
                                             int              *natural_baseline);
static void   sit_text_size_allocate        (SitWidget        *widget,
                                             int               width,
                                             int               height,
                                             int               baseline);
static void   sit_text_snapshot             (SitWidget        *widget,
                                             SitSnapshot      *snapshot);
static void   sit_text_focus_changed        (SitEventControllerFocus *focus,
                                             GParamSpec              *pspec,
                                             SitWidget               *widget);
static gboolean sit_text_grab_focus         (SitWidget        *widget);
static void   sit_text_css_changed          (SitWidget        *widget,
                                             SitCssStyleChange *change);
static void   sit_text_direction_changed    (SitWidget        *widget,
                                             SitTextDirection  previous_dir);
static void   sit_text_state_flags_changed  (SitWidget        *widget,
                                             SitStateFlags     previous_state);

static gboolean sit_text_drag_drop          (SitDropTarget    *dest,
                                             const GValue     *value,
                                             double            x,
                                             double            y,
                                             SitText          *text);
static gboolean sit_text_drag_accept        (SitDropTarget    *dest,
                                             GdkDrop          *drop,
                                             SitText          *self);
static GdkDragAction sit_text_drag_motion   (SitDropTarget    *dest,
                                             double            x,
                                             double            y,
                                             SitText          *text);
static void     sit_text_drag_leave         (SitDropTarget    *dest,
                                             SitText          *text);


/* SitEditable method implementations
 */
static void        sit_text_editable_init        (SitEditableInterface *iface);
static void        sit_text_insert_text          (SitText    *self,
                                                  const char *text,
                                                  int         length,
                                                  int        *position);
static void        sit_text_delete_text          (SitText    *self,
                                                  int         start_pos,
                                                  int         end_pos);
static void        sit_text_delete_selection     (SitText    *self);
static void        sit_text_set_selection_bounds (SitText    *self,
                                                  int         start,
                                                  int         end);
static gboolean    sit_text_get_selection_bounds (SitText    *self,
                                                  int        *start,
                                                  int        *end);

static void        sit_text_set_editable         (SitText    *self,
                                                  gboolean    is_editable);
static void        sit_text_set_text             (SitText    *self,
                                                  const char *text);
static void        sit_text_set_width_chars      (SitText    *self,
                                                  int         n_chars);
static void        sit_text_set_max_width_chars  (SitText    *self,
                                                  int         n_chars);
static void        sit_text_set_alignment        (SitText    *self,
                                                  float       xalign);

static void        sit_text_set_enable_undo      (SitText    *self,
                                                  gboolean    enable_undo);

/* Default signal handlers
 */
static GMenuModel *sit_text_get_menu_model  (SitText         *self);
static void sit_text_update_otp_section (SitText *self);
static void sit_text_activate_misc_paste_code (SitWidget *widget, const char *action_name, GVariant *parameter);
static void     sit_text_popup_menu         (SitWidget       *widget,
                                             const char      *action_name,
                                             GVariant        *parameters);
static void     sit_text_move_cursor        (SitText         *self,
                                             SitMovementStep  step,
                                             int              count,
                                             gboolean         extend);
static void     sit_text_insert_at_cursor   (SitText         *self,
                                             const char      *str);
static void     sit_text_delete_from_cursor (SitText         *self,
                                             SitDeleteType    type,
                                             int              count);
static void     sit_text_backspace          (SitText         *self);
static void     sit_text_cut_clipboard      (SitText         *self);
static void     sit_text_copy_clipboard     (SitText         *self);
static void     sit_text_paste_clipboard    (SitText         *self);
static void     sit_text_toggle_overwrite   (SitText         *self);
static void     sit_text_insert_emoji       (SitText         *self);
static gboolean sit_text_select_all         (SitText         *self);
static void     sit_text_real_activate      (SitText         *self);

/* IM Context Callbacks
 */
static void     sit_text_commit_cb               (SitIMContext *context,
                                                  const char   *str,
                                                  SitText      *self);
static void     sit_text_preedit_start_cb        (SitIMContext *context,
                                                  SitText      *self);
static void     sit_text_preedit_changed_cb      (SitIMContext *context,
                                                  SitText      *self);
static gboolean sit_text_retrieve_surrounding_cb (SitIMContext *context,
                                                  SitText      *self);
static gboolean sit_text_delete_surrounding_cb   (SitIMContext *context,
                                                  int           offset,
                                                  int           n_chars,
                                                  SitText      *self);

/* Entry buffer signal handlers
 */
static void buffer_inserted_text     (SitEntryBuffer *buffer,
                                      guint           position,
                                      const char     *chars,
                                      guint           n_chars,
                                      SitText        *self);
static void buffer_deleted_text      (SitEntryBuffer *buffer,
                                      guint           position,
                                      guint           n_chars,
                                      SitText        *self);
static void buffer_notify_text       (SitEntryBuffer *buffer,
                                      GParamSpec     *spec,
                                      SitText        *self);
static void buffer_notify_max_length (SitEntryBuffer *buffer,
                                      GParamSpec     *spec,
                                      SitText        *self);

/* Event controller callbacks
 */
static void     sit_text_motion_controller_motion   (SitEventControllerMotion *controller,
                                                     double                    x,
                                                     double                    y,
                                                     SitText                  *self);
static void     sit_text_click_gesture_pressed (SitGestureClick     *gesture,
                                                int                       n_press,
                                                double                    x,
                                                double                    y,
                                                SitText                  *self);
static void     sit_text_click_gesture_released (SitGestureClick     *gesture,
                                                 int                       n_press,
                                                 double                    x,
                                                 double                    y,
                                                 SitText                  *self);
static void     sit_text_drag_gesture_update        (SitGestureDrag           *gesture,
                                                     double                    offset_x,
                                                     double                    offset_y,
                                                     SitText                  *self);
static void     sit_text_drag_gesture_end           (SitGestureDrag           *gesture,
                                                     double                     offset_x,
                                                     double                    offset_y,
                                                     SitText                  *self);
static gboolean sit_text_key_controller_key_pressed  (SitEventControllerKey   *controller,
                                                      guint                    keyval,
                                                      guint                    keycode,
                                                      GdkModifierType          state,
                                                      SitText                 *self);


/* SitTextHandle handlers */
static void sit_text_handle_drag_started  (SitTextHandle          *handle,
                                           SitText                *self);
static void sit_text_handle_dragged       (SitTextHandle          *handle,
                                           int                     x,
                                           int                     y,
                                           SitText                *self);
static void sit_text_handle_drag_finished (SitTextHandle          *handle,
                                           SitText                *self);

/* Internal routines
 */
static void         sit_text_draw_text                (SitText       *self,
                                                       SitSnapshot   *snapshot);
static void         sit_text_draw_cursor              (SitText       *self,
                                                       SitSnapshot   *snapshot,
                                                       CursorType     type);
static PangoLayout *sit_text_ensure_layout            (SitText       *self,
                                                       gboolean       include_preedit);
static void         sit_text_reset_layout             (SitText       *self);
static void         sit_text_recompute                (SitText       *self);
static int          sit_text_find_position            (SitText       *self,
                                                       int            x);
static void         sit_text_get_cursor_locations     (SitText       *self,
                                                       int           *strong_x,
                                                       int           *weak_x);
static void         sit_text_adjust_scroll            (SitText       *self);
static int          sit_text_move_visually            (SitText        *editable,
                                                       int             start,
                                                       int             count);
static int          sit_text_move_logically           (SitText        *self,
                                                       int             start,
                                                       int             count);
static int          sit_text_move_forward_word        (SitText        *self,
                                                       int             start,
                                                       gboolean        allow_whitespace);
static int          sit_text_move_backward_word       (SitText        *self,
                                                       int             start,
                                                       gboolean        allow_whitespace);
static void         sit_text_delete_whitespace        (SitText        *self);
static void         sit_text_select_word              (SitText        *self);
static void         sit_text_select_line              (SitText        *self);
static void         sit_text_paste                    (SitText        *self,
                                                       GdkClipboard   *clipboard);
static void         sit_text_update_primary_selection (SitText        *self);
static void         sit_text_schedule_im_reset        (SitText        *self);
static gboolean     sit_text_mnemonic_activate        (SitWidget      *widget,
                                                       gboolean        group_cycling);
static void         sit_text_check_cursor_blink       (SitText        *self);
static void         remove_blink_timeout              (SitText        *self);
static void         sit_text_pend_cursor_blink        (SitText        *self);
static void         sit_text_reset_blink_time         (SitText        *self);
static void         sit_text_update_cached_style_values(SitText       *self);
static gboolean     get_middle_click_paste             (SitText       *self);
static void         sit_text_get_scroll_limits        (SitText        *self,
                                                       int            *min_offset,
                                                       int            *max_offset);
static SitEntryBuffer *get_buffer                      (SitText       *self);
static void         set_text_cursor                    (SitWidget     *widget);
static void         update_placeholder_visibility      (SitText       *self);

static void         buffer_connect_signals             (SitText       *self);
static void         buffer_disconnect_signals          (SitText       *self);

static void         sit_text_selection_bubble_popup_set   (SitText *self);
static void         sit_text_selection_bubble_popup_unset (SitText *self);

static void         begin_change                       (SitText *self);
static void         end_change                         (SitText *self);
static void         emit_changed                       (SitText *self);

static void         sit_text_update_history           (SitText *self);
static void         sit_text_update_clipboard_actions (SitText *self);
static void         sit_text_update_emoji_action      (SitText *self);
static void         sit_text_update_clear_action      (SitText *self);
static void         sit_text_update_handles           (SitText *self);

static void sit_text_activate_clipboard_cut          (SitWidget  *widget,
                                                      const char *action_name,
                                                      GVariant   *parameter);
static void sit_text_activate_clipboard_copy         (SitWidget  *widget,
                                                      const char *action_name,
                                                      GVariant   *parameter);
static void sit_text_activate_clipboard_paste        (SitWidget  *widget,
                                                      const char *action_name,
                                                      GVariant   *parameter);
static void sit_text_activate_selection_delete       (SitWidget  *widget,
                                                      const char *action_name,
                                                      GVariant   *parameter);
static void sit_text_activate_selection_select_all   (SitWidget  *widget,
                                                      const char *action_name,
                                                      GVariant   *parameter);
static void sit_text_clear                           (SitWidget  *widget,
                                                      const char *action_name,
                                                      GVariant   *parameter);
static void sit_text_activate_misc_toggle_direction  (SitWidget  *widget,
                                                      const char *action_name,
                                                      GVariant   *parameter);
static void sit_text_activate_misc_insert_emoji      (SitWidget  *widget,
                                                      const char *action_name,
                                                      GVariant   *parameter);
static void sit_text_real_undo                       (SitWidget  *widget,
                                                      const char *action_name,
                                                      GVariant   *parameters);
static void sit_text_real_redo                       (SitWidget  *widget,
                                                      const char *action_name,
                                                      GVariant   *parameters);
static void sit_text_history_change_state_cb         (gpointer    funcs_data,
                                                      gboolean    is_modified,
                                                      gboolean    can_undo,
                                                      gboolean    can_redo);
static void sit_text_history_insert_cb               (gpointer    funcs_data,
                                                      guint       begin,
                                                      guint       end,
                                                      const char *text,
                                                      guint       len);
static void sit_text_history_delete_cb               (gpointer    funcs_data,
                                                      guint       begin,
                                                      guint       end,
                                                      const char *expected_text,
                                                      guint       len);
static void sit_text_history_select_cb               (gpointer    funcs_data,
                                                      int         selection_insert,
                                                      int         selection_bound);

/* SitTextContent implementation
 */
#define SIT_TYPE_TEXT_CONTENT            (sit_text_content_get_type ())
#define SIT_TEXT_CONTENT(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_TEXT_CONTENT, SitTextContent))
#define SIT_IS_TEXT_CONTENT(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_TEXT_CONTENT))
#define SIT_TEXT_CONTENT_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_TEXT_CONTENT, SitTextContentClass))
#define SIT_IS_TEXT_CONTENT_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_TEXT_CONTENT))
#define SIT_TEXT_CONTENT_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_TEXT_CONTENT, SitTextContentClass))

typedef struct _SitTextContent SitTextContent;
typedef struct _SitTextContentClass SitTextContentClass;

struct _SitTextContent
{
  GdkContentProvider parent;

  SitText *self;
};

struct _SitTextContentClass
{
  GdkContentProviderClass parent_class;
};

GType sit_text_content_get_type (void) G_GNUC_CONST;

G_DEFINE_TYPE (SitTextContent, sit_text_content, GDK_TYPE_CONTENT_PROVIDER)

static GdkContentFormats *
sit_text_content_ref_formats (GdkContentProvider *provider)
{
  return gdk_content_formats_new_for_gtype (G_TYPE_STRING);
}

static gboolean
sit_text_content_get_value (GdkContentProvider  *provider,
                            GValue              *value,
                            GError             **error)
{
  SitTextContent *content = SIT_TEXT_CONTENT (provider);

  if (G_VALUE_HOLDS (value, G_TYPE_STRING))
    {
      int start, end;

      if (sit_text_get_selection_bounds (content->self, &start, &end))
        {
          char *str = sit_text_get_display_text (content->self, start, end);
          g_value_take_string (value, str);
        }
      return TRUE;
    }

  return GDK_CONTENT_PROVIDER_CLASS (sit_text_content_parent_class)->get_value (provider, value, error);
}

static void
sit_text_content_detach (GdkContentProvider *provider,
                          GdkClipboard       *clipboard)
{
  SitTextContent *content = SIT_TEXT_CONTENT (provider);
  int current_pos, selection_bound;

  sit_text_get_selection_bounds (content->self, &current_pos, &selection_bound);
  sit_text_set_selection_bounds (content->self, current_pos, current_pos);
}

static void
sit_text_content_class_init (SitTextContentClass *class)
{
  GdkContentProviderClass *provider_class = GDK_CONTENT_PROVIDER_CLASS (class);

  provider_class->ref_formats = sit_text_content_ref_formats;
  provider_class->get_value = sit_text_content_get_value;
  provider_class->detach_clipboard = sit_text_content_detach;
}

static void
sit_text_content_init (SitTextContent *content)
{
}

/* SitText
 */

static const SitTextHistoryFuncs history_funcs = {
  sit_text_history_change_state_cb,
  sit_text_history_insert_cb,
  sit_text_history_delete_cb,
  sit_text_history_select_cb,
};

static void     sit_text_accessible_text_init (SitAccessibleTextInterface *iface);

G_DEFINE_TYPE_WITH_CODE (SitText, sit_text, SIT_TYPE_WIDGET,
                         G_ADD_PRIVATE (SitText)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_EDITABLE, sit_text_editable_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_ACCESSIBLE_TEXT,
                                                sit_text_accessible_text_init))


static void
add_move_binding (SitWidgetClass *widget_class,
                  guint           keyval,
                  guint           modmask,
                  SitMovementStep step,
                  int             count)
{
  g_return_if_fail ((modmask & GDK_SHIFT_MASK) == 0);

  sit_widget_class_add_binding_signal (widget_class,
                                       keyval, modmask,
                                       "move-cursor",
                                       "(iib)", step, count, FALSE);
  /* Selection-extending version */
  sit_widget_class_add_binding_signal (widget_class,
                                       keyval, modmask | GDK_SHIFT_MASK,
                                       "move-cursor",
                                       "(iib)", step, count, TRUE);
}

static void
sit_text_class_init (SitTextClass *class)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);

  gobject_class->dispose = sit_text_dispose;
  gobject_class->finalize = sit_text_finalize;
  gobject_class->set_property = sit_text_set_property;
  gobject_class->get_property = sit_text_get_property;
  gobject_class->notify = sit_text_notify;

  widget_class->map = sit_text_map;
  widget_class->unmap = sit_text_unmap;
  widget_class->realize = sit_text_realize;
  widget_class->unrealize = sit_text_unrealize;
  widget_class->measure = sit_text_measure;
  widget_class->size_allocate = sit_text_size_allocate;
  widget_class->snapshot = sit_text_snapshot;
  widget_class->grab_focus = sit_text_grab_focus;
  widget_class->css_changed = sit_text_css_changed;
  widget_class->direction_changed = sit_text_direction_changed;
  widget_class->state_flags_changed = sit_text_state_flags_changed;
  widget_class->mnemonic_activate = sit_text_mnemonic_activate;

  class->move_cursor = sit_text_move_cursor;
  class->insert_at_cursor = sit_text_insert_at_cursor;
  class->delete_from_cursor = sit_text_delete_from_cursor;
  class->backspace = sit_text_backspace;
  class->cut_clipboard = sit_text_cut_clipboard;
  class->copy_clipboard = sit_text_copy_clipboard;
  class->paste_clipboard = sit_text_paste_clipboard;
  class->toggle_overwrite = sit_text_toggle_overwrite;
  class->insert_emoji = sit_text_insert_emoji;
  class->activate = sit_text_real_activate;

  quark_password_hint = g_quark_from_static_string ("gtk-entry-password-hint");

  /**
   * SitText:buffer:
   *
   * The `SitEntryBuffer` object which stores the text.
   */
  text_props[PROP_BUFFER] =
      g_param_spec_object ("buffer", NULL, NULL,
                           SIT_TYPE_ENTRY_BUFFER,
                           SIT_PARAM_READWRITE|G_PARAM_CONSTRUCT|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitText:max-length:
   *
   * Maximum number of characters that are allowed.
   *
   * Zero indicates no limit.
   */
  text_props[PROP_MAX_LENGTH] =
      g_param_spec_int ("max-length", NULL, NULL,
                        0, SIT_ENTRY_BUFFER_MAX_SIZE,
                        0,
                        SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitText:invisible-char:
   *
   * The character to used when masking contents (in “password mode”).
   */
  text_props[PROP_INVISIBLE_CHAR] =
      g_param_spec_unichar ("invisible-char", NULL, NULL,
                            '*',
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitText:activates-default:
   *
   * Whether to activate the default widget when <kbd>Enter</kbd> is pressed.
   */
  text_props[PROP_ACTIVATES_DEFAULT] =
      g_param_spec_boolean ("activates-default", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitText:scroll-offset:
   *
   * Number of pixels scrolled of the screen to the left.
   */
  text_props[PROP_SCROLL_OFFSET] =
      g_param_spec_int ("scroll-offset", NULL, NULL,
                        0, G_MAXINT,
                        0,
                        SIT_PARAM_READABLE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitText:truncate-multiline:
   *
   * When true, pasted multi-line text is truncated to the first line.
   */
  text_props[PROP_TRUNCATE_MULTILINE] =
      g_param_spec_boolean ("truncate-multiline", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitText:overwrite-mode:
   *
   * If text is overwritten when typing.
   */
  text_props[PROP_OVERWRITE_MODE] =
      g_param_spec_boolean ("overwrite-mode", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitText:invisible-char-set:
   *
   * Whether the invisible char has been set.
   */
  text_props[PROP_INVISIBLE_CHAR_SET] =
      g_param_spec_boolean ("invisible-char-set", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE);

  /**
  * SitText:placeholder-text:
  *
  * The text that will be displayed in the `SitText` when it is empty
  * and unfocused.
  */
  text_props[PROP_PLACEHOLDER_TEXT] =
      g_param_spec_string ("placeholder-text", NULL, NULL,
                           NULL,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitText:im-module:
   *
   * Which input method module should be used.
   *
   * See [class@Sit.IMMulticontext].
   *
   * Setting this to a non-`NULL` value overrides the system-wide
   * input method. See the [property@Sit.Settings:gtk-im-module]
   * setting.
   */
  text_props[PROP_IM_MODULE] =
      g_param_spec_string ("im-module", NULL, NULL,
                           NULL,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitText:input-purpose:
   *
   * The purpose of this text field.
   *
   * This information can be used by on-screen keyboards and other input
   * methods to adjust their behaviour.
   *
   * Note that setting the purpose to [enum@Sit.InputPurpose.password]
   * or [enum@Sit.InputPurpose.pin] is independent from setting
   * [property@Sit.Text:visibility].
   */
  text_props[PROP_INPUT_PURPOSE] =
      g_param_spec_enum ("input-purpose", NULL, NULL,
                         SIT_TYPE_INPUT_PURPOSE,
                         SIT_INPUT_PURPOSE_FREE_FORM,
                         SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitText:input-hints:
   *
   * Additional hints that allow input methods to fine-tune
   * their behaviour.
   */
  text_props[PROP_INPUT_HINTS] =
      g_param_spec_flags ("input-hints", NULL, NULL,
                          SIT_TYPE_INPUT_HINTS,
                          SIT_INPUT_HINT_NONE,
                          SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitText:attributes:
   *
   * A list of Pango attributes to apply to the text.
   *
   * This is mainly useful to change the size or weight of the text.
   *
   * The `PangoAttribute`'s @start_index and @end_index must refer to the
   * `SitEntryBuffer` text, i.e. without the preedit string.
   */
  text_props[PROP_ATTRIBUTES] =
      g_param_spec_boxed ("attributes", NULL, NULL,
                          PANGO_TYPE_ATTR_LIST,
                          SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitText:tabs:
   *
   * Custom tabs for this text widget.
   */
  text_props[PROP_TABS] =
      g_param_spec_boxed ("tabs", NULL, NULL,
                          PANGO_TYPE_TAB_ARRAY,
                          SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitText:enable-emoji-completion:
   *
   * Whether to suggest Emoji replacements.
   */
  text_props[PROP_ENABLE_EMOJI_COMPLETION] =
      g_param_spec_boolean ("enable-emoji-completion", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitText:visibility:
   *
   * If false, the text is masked with the “invisible char”.
   */
  text_props[PROP_VISIBILITY] =
      g_param_spec_boolean ("visibility", NULL, NULL,
                            TRUE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitText:propagate-text-width:
   *
   * Whether the widget should grow and shrink with the content.
   */
  text_props[PROP_PROPAGATE_TEXT_WIDTH] =
      g_param_spec_boolean ("propagate-text-width", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitText:extra-menu:
   *
   * A menu model whose contents will be appended to the context menu.
   */
  text_props[PROP_EXTRA_MENU] =
      g_param_spec_object ("extra-menu", NULL, NULL,
                          G_TYPE_MENU_MODEL,
                          SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (gobject_class, NUM_PROPERTIES, text_props);

  sit_editable_install_properties (gobject_class, NUM_PROPERTIES);

 /* Action signals */

  /**
   * SitText::activate:
   * @self: the text widget which emitted the signal
   *
   * Emitted when the user hits the <kbd>Enter</kbd> key.
   *
   * The default bindings for this signal are all forms
   * of the <kbd>Enter</kbd> key.
   */
  signals[ACTIVATE] =
    g_signal_new (I_("activate"),
                  G_OBJECT_CLASS_TYPE (gobject_class),
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitTextClass, activate),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  /**
   * SitText::move-cursor:
   * @self: the text widget which emitted the signal
   * @step: the granularity of the move
   * @count: the number of @step units to move
   * @extend: true if the move should extend the selection
   *
   * Emitted when the user initiates a cursor movement.
   *
   * If the cursor is not visible in @self, this signal causes
   * the viewport to be moved instead.
   *
   * This is a [keybinding signal](class.SignalAction.html).
   *
   * Applications should not connect to it, but may emit it with
   * [func@GObject.signal_emit_by_name] if they need to control
   * the cursor programmatically.
   *
   * The default bindings for this signal come in two variants,
   * the variant with the <kbd>Shift</kbd> modifier extends the
   * selection, the variant without it does not.
   * There are too many key combinations to list them all here.
   *
   * - <kbd>←</kbd>, <kbd>→</kbd>, <kbd>↑</kbd>, <kbd>↓</kbd>
   *   move by individual characters/lines
   * - <kbd>Ctrl</kbd>+<kbd>←</kbd>, etc. move by words/paragraphs
   * - <kbd>Home</kbd> and <kbd>End</kbd> move to the ends of the buffer
   */
  signals[MOVE_CURSOR] =
    g_signal_new (I_("move-cursor"),
                  G_OBJECT_CLASS_TYPE (gobject_class),
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitTextClass, move_cursor),
                  NULL, NULL,
                  _sit_marshal_VOID__ENUM_INT_BOOLEAN,
                  G_TYPE_NONE, 3,
                  SIT_TYPE_MOVEMENT_STEP,
                  G_TYPE_INT,
                  G_TYPE_BOOLEAN);
  g_signal_set_va_marshaller (signals[MOVE_CURSOR],
                              G_OBJECT_CLASS_TYPE (gobject_class),
                              _sit_marshal_VOID__ENUM_INT_BOOLEANv);

  /**
   * SitText::insert-at-cursor:
   * @self: the text widget which emitted the signal
   * @string: the string to insert
   *
   * Emitted when the user initiates the insertion of a
   * fixed string at the cursor.
   *
   * This is a [keybinding signal](class.SignalAction.html).
   *
   * This signal has no default bindings.
   */
  signals[INSERT_AT_CURSOR] =
    g_signal_new (I_("insert-at-cursor"),
                  G_OBJECT_CLASS_TYPE (gobject_class),
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitTextClass, insert_at_cursor),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 1,
                  G_TYPE_STRING);

  /**
   * SitText::delete-from-cursor:
   * @self: the text widget which emitted the signal
   * @type: the granularity of the deletion
   * @count: the number of @type units to delete
   *
   * Emitted when the user initiates a text deletion.
   *
   * This is a [keybinding signal](class.SignalAction.html).
   *
   * If the @type is [enum@Sit.DeleteType.chars], GTK deletes the
   * selection if there is one, otherwise it deletes the requested
   * number of characters.
   *
   * The default bindings for this signal are <kbd>Delete</kbd>
   * for deleting a character and <kbd>Ctrl</kbd>+<kbd>Delete</kbd>
   * for deleting a word.
   */
  signals[DELETE_FROM_CURSOR] =
    g_signal_new (I_("delete-from-cursor"),
                  G_OBJECT_CLASS_TYPE (gobject_class),
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitTextClass, delete_from_cursor),
                  NULL, NULL,
                  _sit_marshal_VOID__ENUM_INT,
                  G_TYPE_NONE, 2,
                  SIT_TYPE_DELETE_TYPE,
                  G_TYPE_INT);
  g_signal_set_va_marshaller (signals[DELETE_FROM_CURSOR],
                              G_OBJECT_CLASS_TYPE (gobject_class),
                              _sit_marshal_VOID__ENUM_INTv);

  /**
   * SitText::backspace:
   * @self: the text widget which emitted the signal
   *
   * Emitted when the user asks for it.
   *
   * This is a [keybinding signal](class.SignalAction.html).
   *
   * The default bindings for this signal are
   * <kbd>Backspace</kbd> and <kbd>Shift</kbd>+<kbd>Backspace</kbd>.
   */
  signals[BACKSPACE] =
    g_signal_new (I_("backspace"),
                  G_OBJECT_CLASS_TYPE (gobject_class),
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitTextClass, backspace),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  /**
   * SitText::cut-clipboard:
   * @self: the text widget which emitted the signal
   *
   * Emitted to cut the selection to the clipboard.
   *
   * This is a [keybinding signal](class.SignalAction.html).
   *
   * The default bindings for this signal are
   * <kbd>Ctrl</kbd>+<kbd>x</kbd> and
   * <kbd>Shift</kbd>+<kbd>Delete</kbd>.
   */
  signals[CUT_CLIPBOARD] =
    g_signal_new (I_("cut-clipboard"),
                  G_OBJECT_CLASS_TYPE (gobject_class),
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitTextClass, cut_clipboard),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  /**
   * SitText::copy-clipboard:
   * @self: the text widget which emitted the signal
   *
   * Emitted to copy the selection to the clipboard.
   *
   * This is a [keybinding signal](class.SignalAction.html).
   *
   * The default bindings for this signal are
   * <kbd>Ctrl</kbd>+<kbd>c</kbd> and
   * <kbd>Ctrl</kbd>+<kbd>Insert</kbd>.
   */
  signals[COPY_CLIPBOARD] =
    g_signal_new (I_("copy-clipboard"),
                  G_OBJECT_CLASS_TYPE (gobject_class),
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitTextClass, copy_clipboard),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  /**
   * SitText::paste-clipboard:
   * @self: the text widget which emitted the signal
   *
   * Emitted to paste the contents of the clipboard.
   *
   * This is a [keybinding signal](class.SignalAction.html).
   *
   * The default bindings for this signal are
   * <kbd>Ctrl</kbd>+<kbd>v</kbd> and <kbd>Shift</kbd>+<kbd>Insert</kbd>.
   */
  signals[PASTE_CLIPBOARD] =
    g_signal_new (I_("paste-clipboard"),
                  G_OBJECT_CLASS_TYPE (gobject_class),
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitTextClass, paste_clipboard),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  /**
   * SitText::toggle-overwrite:
   * @self: the text widget which emitted the signal
   *
   * Emitted to toggle the overwrite mode.
   *
   * This is a [keybinding signal](class.SignalAction.html).
   *
   * The default bindings for this signal is <kbd>Insert</kbd>.
   */
  signals[TOGGLE_OVERWRITE] =
    g_signal_new (I_("toggle-overwrite"),
                  G_OBJECT_CLASS_TYPE (gobject_class),
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitTextClass, toggle_overwrite),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  /**
   * SitText::preedit-changed:
   * @self: the text widget which emitted the signal
   * @preedit: the current preedit string
   *
   * Emitted when the preedit text changes.
   *
   * If an input method is used, the typed text will not immediately
   * be committed to the buffer. So if you are interested in the text,
   * connect to this signal.
   */
  signals[PREEDIT_CHANGED] =
    g_signal_new_class_handler (I_("preedit-changed"),
                                G_OBJECT_CLASS_TYPE (gobject_class),
                                G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                                NULL,
                                NULL, NULL,
                                NULL,
                                G_TYPE_NONE, 1,
                                G_TYPE_STRING);

  /**
   * SitText::insert-emoji:
   * @self: the text widget which emitted the signal
   *
   * Emitted to present the Emoji chooser.
   *
   * This is a [keybinding signal](class.SignalAction.html).
   *
   * The default bindings for this signal are
   * <kbd>Ctrl</kbd>+<kbd>.</kbd> and
   * <kbd>Ctrl</kbd>+<kbd>;</kbd>
   */
  signals[INSERT_EMOJI] =
    g_signal_new (I_("insert-emoji"),
                  G_OBJECT_CLASS_TYPE (gobject_class),
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitTextClass, insert_emoji),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  /*
   * Actions
   */

  /**
   * SitText|clipboard.cut:
   *
   * Copies the contents to the clipboard and deletes it from the widget.
   */
  sit_widget_class_install_action (widget_class, "clipboard.cut", NULL,
                                   sit_text_activate_clipboard_cut);

  /**
   * SitText|clipboard.copy:
   *
   * Copies the contents to the clipboard.
   */
  sit_widget_class_install_action (widget_class, "clipboard.copy", NULL,
                                   sit_text_activate_clipboard_copy);

  /**
   * SitText|clipboard.paste:
   *
   * Inserts the contents of the clipboard into the widget.
   */
  sit_widget_class_install_action (widget_class, "clipboard.paste", NULL,
                                   sit_text_activate_clipboard_paste);

  /**
   * SitText|selection.delete:
   *
   * Deletes the current selection.
   */
  sit_widget_class_install_action (widget_class, "selection.delete", NULL,
                                   sit_text_activate_selection_delete);

  /**
   * SitText|selection.select-all:
   *
   * Selects all of the widgets content.
   */
  sit_widget_class_install_action (widget_class, "selection.select-all", NULL,
                                   sit_text_activate_selection_select_all);

  sit_widget_class_install_action (widget_class, "text.clear", NULL, sit_text_clear);

  /**
   * SitText|misc.insert-emoji:
   *
   * Opens the Emoji chooser.
   */
  sit_widget_class_install_action (widget_class, "misc.insert-emoji", NULL,
                                   sit_text_activate_misc_insert_emoji);

  /**
   * SitText|misc.toggle-direction:
   *
   * Toggles the text direction.
   */
  sit_widget_class_install_action (widget_class, "misc.toggle-direction", NULL,
                                   sit_text_activate_misc_toggle_direction);

  sit_widget_class_install_action (widget_class, "misc.paste-code", NULL,
                                   sit_text_activate_misc_paste_code);

  /**
   * SitText|misc.toggle-visibility:
   *
   * Toggles the `SitText`:visibility property.
   */
  sit_widget_class_install_property_action (widget_class,
                                            "misc.toggle-visibility",
                                            "visibility");


  /**
   * SitText|text.undo:
   *
   * Undoes the last change to the contents.
   */
  sit_widget_class_install_action (widget_class, "text.undo", NULL, sit_text_real_undo);

  /**
   * SitText|text.redo:
   *
   * Redoes the last change to the contents.
   */
  sit_widget_class_install_action (widget_class, "text.redo", NULL, sit_text_real_redo);

  /**
   * SitText|menu.popup:
   *
   * Opens the context menu.
   */
  sit_widget_class_install_action (widget_class, "menu.popup", NULL, sit_text_popup_menu);

  /*
   * Key bindings
   */

  sit_widget_class_add_binding_action (widget_class,
                                       GDK_KEY_F10, GDK_SHIFT_MASK,
                                       "menu.popup",
                                       NULL);
  sit_widget_class_add_binding_action (widget_class,
                                       GDK_KEY_Menu, 0,
                                       "menu.popup",
                                       NULL);

  sit_widget_class_add_binding_action (widget_class,
                                       GDK_KEY_t, GDK_CONTROL_MASK | GDK_SHIFT_MASK,
                                       "misc.toggle-direction",
                                       NULL);

  sit_widget_class_add_binding_action (widget_class,
                                       GDK_KEY_Clear, GDK_NO_MODIFIER_MASK,
                                       "text.clear",
                                       NULL);

  /* Moving the insertion point */
  add_move_binding (widget_class, GDK_KEY_Right, 0,
                    SIT_MOVEMENT_VISUAL_POSITIONS, 1);

  add_move_binding (widget_class, GDK_KEY_Left, 0,
                    SIT_MOVEMENT_VISUAL_POSITIONS, -1);

  add_move_binding (widget_class, GDK_KEY_KP_Right, 0,
                    SIT_MOVEMENT_VISUAL_POSITIONS, 1);

  add_move_binding (widget_class, GDK_KEY_KP_Left, 0,
                    SIT_MOVEMENT_VISUAL_POSITIONS, -1);

  add_move_binding (widget_class, GDK_KEY_Right, GDK_CONTROL_MASK,
                    SIT_MOVEMENT_WORDS, 1);

  add_move_binding (widget_class, GDK_KEY_Left, GDK_CONTROL_MASK,
                    SIT_MOVEMENT_WORDS, -1);

  add_move_binding (widget_class, GDK_KEY_KP_Right, GDK_CONTROL_MASK,
                    SIT_MOVEMENT_WORDS, 1);

  add_move_binding (widget_class, GDK_KEY_KP_Left, GDK_CONTROL_MASK,
                    SIT_MOVEMENT_WORDS, -1);

  add_move_binding (widget_class, GDK_KEY_Home, 0,
                    SIT_MOVEMENT_DISPLAY_LINE_ENDS, -1);

  add_move_binding (widget_class, GDK_KEY_End, 0,
                    SIT_MOVEMENT_DISPLAY_LINE_ENDS, 1);

  add_move_binding (widget_class, GDK_KEY_KP_Home, 0,
                    SIT_MOVEMENT_DISPLAY_LINE_ENDS, -1);

  add_move_binding (widget_class, GDK_KEY_KP_End, 0,
                    SIT_MOVEMENT_DISPLAY_LINE_ENDS, 1);

  add_move_binding (widget_class, GDK_KEY_Home, GDK_CONTROL_MASK,
                    SIT_MOVEMENT_BUFFER_ENDS, -1);

  add_move_binding (widget_class, GDK_KEY_End, GDK_CONTROL_MASK,
                    SIT_MOVEMENT_BUFFER_ENDS, 1);

  add_move_binding (widget_class, GDK_KEY_KP_Home, GDK_CONTROL_MASK,
                    SIT_MOVEMENT_BUFFER_ENDS, -1);

  add_move_binding (widget_class, GDK_KEY_KP_End, GDK_CONTROL_MASK,
                    SIT_MOVEMENT_BUFFER_ENDS, 1);

#ifdef __APPLE__
  add_move_binding (widget_class, GDK_KEY_Right, GDK_ALT_MASK,
                    SIT_MOVEMENT_WORDS, 1);

  add_move_binding (widget_class, GDK_KEY_Left, GDK_ALT_MASK,
                    SIT_MOVEMENT_WORDS, -1);

  add_move_binding (widget_class, GDK_KEY_KP_Right, GDK_ALT_MASK,
                    SIT_MOVEMENT_WORDS, 1);

  add_move_binding (widget_class, GDK_KEY_KP_Left, GDK_ALT_MASK,
                    SIT_MOVEMENT_WORDS, -1);

  add_move_binding (widget_class, GDK_KEY_Right, GDK_META_MASK,
                    SIT_MOVEMENT_DISPLAY_LINE_ENDS, 1);

  add_move_binding (widget_class, GDK_KEY_Left, GDK_META_MASK,
                    SIT_MOVEMENT_DISPLAY_LINE_ENDS, -1);

  add_move_binding (widget_class, GDK_KEY_KP_Right, GDK_META_MASK,
                    SIT_MOVEMENT_DISPLAY_LINE_ENDS, 1);

  add_move_binding (widget_class, GDK_KEY_KP_Left, GDK_META_MASK,
                    SIT_MOVEMENT_DISPLAY_LINE_ENDS, -1);

  add_move_binding (widget_class, GDK_KEY_Up, GDK_META_MASK,
                    SIT_MOVEMENT_BUFFER_ENDS, -1);

  add_move_binding (widget_class, GDK_KEY_Down, GDK_META_MASK,
                    SIT_MOVEMENT_BUFFER_ENDS, 1);

  add_move_binding (widget_class, GDK_KEY_KP_Up, GDK_META_MASK,
                    SIT_MOVEMENT_BUFFER_ENDS, -1);

  add_move_binding (widget_class, GDK_KEY_KP_Down, GDK_META_MASK,
                    SIT_MOVEMENT_BUFFER_ENDS, 1);
#endif

  /* Select all */
#ifdef __APPLE__
  sit_widget_class_add_binding (widget_class,
                                GDK_KEY_a, GDK_META_MASK,
                                (SitShortcutFunc) sit_text_select_all,
                                NULL);
#else
  sit_widget_class_add_binding (widget_class,
                                GDK_KEY_a, GDK_CONTROL_MASK,
                                (SitShortcutFunc) sit_text_select_all,
                                NULL);

  sit_widget_class_add_binding (widget_class,
                                GDK_KEY_slash, GDK_CONTROL_MASK,
                                (SitShortcutFunc) sit_text_select_all,
                                NULL);
#endif

  /* Unselect all */
#ifdef __APPLE__
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_a, GDK_SHIFT_MASK | GDK_META_MASK,
                                       "move-cursor",
                                       "(iib)", SIT_MOVEMENT_VISUAL_POSITIONS, 0, FALSE);
#else
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_backslash, GDK_CONTROL_MASK,
                                       "move-cursor",
                                       "(iib)", SIT_MOVEMENT_VISUAL_POSITIONS, 0, FALSE);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_a, GDK_SHIFT_MASK | GDK_CONTROL_MASK,
                                       "move-cursor",
                                       "(iib)", SIT_MOVEMENT_VISUAL_POSITIONS, 0, FALSE);
#endif

  /* Activate
   */
  sit_widget_class_add_binding_signal (widget_class, GDK_KEY_Return, 0,
                                       "activate",
                                       NULL);
  sit_widget_class_add_binding_signal (widget_class, GDK_KEY_ISO_Enter, 0,
                                       "activate",
                                       NULL);
  sit_widget_class_add_binding_signal (widget_class, GDK_KEY_KP_Enter, 0,
                                       "activate",
                                       NULL);

  /* Deleting text */
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_Delete, 0,
                                       "delete-from-cursor",
                                       "(ii)", SIT_DELETE_CHARS, 1);

  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_KP_Delete, 0,
                                       "delete-from-cursor",
                                       "(ii)", SIT_DELETE_CHARS, 1);

  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_BackSpace, 0,
                                       "backspace",
                                       NULL);

  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_u, GDK_CONTROL_MASK,
                                       "delete-from-cursor",
                                       "(ii)", SIT_DELETE_PARAGRAPH_ENDS, -1);

  /* Make this do the same as Backspace, to help with mis-typing */
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_BackSpace, GDK_SHIFT_MASK,
                                       "backspace",
                                       NULL);

#ifdef __APPLE__
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_Delete, GDK_ALT_MASK,
                                       "delete-from-cursor",
                                       "(ii)", SIT_DELETE_WORD_ENDS, 1);

  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_BackSpace, GDK_ALT_MASK,
                                       "delete-from-cursor",
                                       "(ii)", SIT_DELETE_WORD_ENDS, -1);
#else
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_Delete, GDK_CONTROL_MASK,
                                       "delete-from-cursor",
                                       "(ii)", SIT_DELETE_WORD_ENDS, 1);

  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_KP_Delete, GDK_CONTROL_MASK,
                                       "delete-from-cursor",
                                       "(ii)", SIT_DELETE_WORD_ENDS, 1);

  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_BackSpace, GDK_CONTROL_MASK,
                                       "delete-from-cursor",
                                       "(ii)", SIT_DELETE_WORD_ENDS, -1);
#endif

  /* Cut/copy/paste */
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_Cut, GDK_NO_MODIFIER_MASK,
                                       "cut-clipboard",
                                       NULL);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_Copy, GDK_NO_MODIFIER_MASK,
                                       "copy-clipboard",
                                       NULL);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_Paste, GDK_NO_MODIFIER_MASK,
                                       "paste-clipboard",
                                       NULL);
#ifdef __APPLE__
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_x, GDK_META_MASK,
                                       "cut-clipboard",
                                       NULL);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_c, GDK_META_MASK,
                                       "copy-clipboard",
                                       NULL);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_v, GDK_META_MASK,
                                       "paste-clipboard",
                                       NULL);
#else
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_x, GDK_CONTROL_MASK,
                                       "cut-clipboard",
                                       NULL);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_c, GDK_CONTROL_MASK,
                                       "copy-clipboard",
                                       NULL);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_v, GDK_CONTROL_MASK,
                                       "paste-clipboard",
                                       NULL);

  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_Delete, GDK_SHIFT_MASK,
                                       "cut-clipboard",
                                       NULL);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_Insert, GDK_CONTROL_MASK,
                                       "copy-clipboard",
                                       NULL);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_Insert, GDK_SHIFT_MASK,
                                       "paste-clipboard",
                                       NULL);

  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_KP_Delete, GDK_SHIFT_MASK,
                                       "cut-clipboard",
                                       NULL);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_KP_Insert, GDK_CONTROL_MASK,
                                       "copy-clipboard",
                                       NULL);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_KP_Insert, GDK_SHIFT_MASK,
                                       "paste-clipboard",
                                       NULL);
#endif

  /* Overwrite */
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_Insert, 0,
                                       "toggle-overwrite",
                                       NULL);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_KP_Insert, 0,
                                       "toggle-overwrite",
                                       NULL);

  /* Emoji */
  sit_widget_class_add_binding_action (widget_class,
                                       GDK_KEY_period, GDK_CONTROL_MASK,
                                       "misc.insert-emoji",
                                       NULL);
  sit_widget_class_add_binding_action (widget_class,
                                       GDK_KEY_semicolon, GDK_CONTROL_MASK,
                                       "misc.insert-emoji",
                                       NULL);

  /* Undo/Redo */
  sit_widget_class_add_binding_action (widget_class,
                                       GDK_KEY_Undo, GDK_NO_MODIFIER_MASK,
                                       "text.undo", NULL);
  sit_widget_class_add_binding_action (widget_class,
                                       GDK_KEY_Redo, GDK_NO_MODIFIER_MASK,
                                       "text.redo", NULL);
#ifdef __APPLE__
  sit_widget_class_add_binding_action (widget_class,
                                       GDK_KEY_z, GDK_META_MASK,
                                       "text.undo", NULL);
  sit_widget_class_add_binding_action (widget_class,
                                       GDK_KEY_z, GDK_META_MASK | GDK_SHIFT_MASK,
                                       "text.redo", NULL);
#else
  sit_widget_class_add_binding_action (widget_class,
                                       GDK_KEY_z, GDK_CONTROL_MASK,
                                       "text.undo", NULL);
  sit_widget_class_add_binding_action (widget_class,
                                       GDK_KEY_y, GDK_CONTROL_MASK,
                                       "text.redo", NULL);
  sit_widget_class_add_binding_action (widget_class,
                                       GDK_KEY_z, GDK_CONTROL_MASK | GDK_SHIFT_MASK,
                                       "text.redo", NULL);
#endif

  sit_widget_class_set_css_name (widget_class, I_("text"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_NONE);
}

static void
editable_insert_text (SitEditable *editable,
                      const char  *text,
                      int          length,
                      int         *position)
{
  sit_text_insert_text (SIT_TEXT (editable), text, length, position);
}

static void
editable_delete_text (SitEditable *editable,
                      int          start_pos,
                      int          end_pos)
{
  sit_text_delete_text (SIT_TEXT (editable), start_pos, end_pos);
}

static const char *
editable_get_text (SitEditable *editable)
{
  return sit_entry_buffer_get_text (get_buffer (SIT_TEXT (editable)));
}

static void
editable_set_selection_bounds (SitEditable *editable,
                               int          start_pos,
                               int          end_pos)
{
  sit_text_set_selection_bounds (SIT_TEXT (editable), start_pos, end_pos);
}

static gboolean
editable_get_selection_bounds (SitEditable *editable,
                               int         *start_pos,
                               int         *end_pos)
{
  return sit_text_get_selection_bounds (SIT_TEXT (editable), start_pos, end_pos);
}

static void
sit_text_editable_init (SitEditableInterface *iface)
{
  iface->insert_text = editable_insert_text;
  iface->delete_text = editable_delete_text;
  iface->get_text = editable_get_text;
  iface->set_selection_bounds = editable_set_selection_bounds;
  iface->get_selection_bounds = editable_get_selection_bounds;
}

static void
sit_text_set_property (GObject      *object,
                       guint         prop_id,
                       const GValue *value,
                       GParamSpec   *pspec)
{
  SitText *self = SIT_TEXT (object);
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  switch (prop_id)
    {
    /* SitEditable properties */
    case NUM_PROPERTIES + SIT_EDITABLE_PROP_EDITABLE:
      sit_text_set_editable (self, g_value_get_boolean (value));
      break;

    case NUM_PROPERTIES + SIT_EDITABLE_PROP_WIDTH_CHARS:
      sit_text_set_width_chars (self, g_value_get_int (value));
      break;

    case NUM_PROPERTIES + SIT_EDITABLE_PROP_MAX_WIDTH_CHARS:
      sit_text_set_max_width_chars (self, g_value_get_int (value));
      break;

    case NUM_PROPERTIES + SIT_EDITABLE_PROP_TEXT:
      sit_text_set_text (self, g_value_get_string (value));
      break;

    case NUM_PROPERTIES + SIT_EDITABLE_PROP_XALIGN:
      sit_text_set_alignment (self, g_value_get_float (value));
      break;

    case NUM_PROPERTIES + SIT_EDITABLE_PROP_ENABLE_UNDO:
      sit_text_set_enable_undo (self, g_value_get_boolean (value));
      break;

    /* SitText properties */
    case PROP_BUFFER:
      sit_text_set_buffer (self, g_value_get_object (value));
      break;

    case PROP_MAX_LENGTH:
      sit_text_set_max_length (self, g_value_get_int (value));
      break;

    case PROP_VISIBILITY:
      sit_text_set_visibility (self, g_value_get_boolean (value));
      break;

    case PROP_INVISIBLE_CHAR:
      sit_text_set_invisible_char (self, g_value_get_uint (value));
      break;

    case PROP_ACTIVATES_DEFAULT:
      sit_text_set_activates_default (self, g_value_get_boolean (value));
      break;

    case PROP_TRUNCATE_MULTILINE:
      sit_text_set_truncate_multiline (self, g_value_get_boolean (value));
      break;

    case PROP_OVERWRITE_MODE:
      sit_text_set_overwrite_mode (self, g_value_get_boolean (value));
      break;

    case PROP_INVISIBLE_CHAR_SET:
      if (g_value_get_boolean (value))
        priv->invisible_char_set = TRUE;
      else
        sit_text_unset_invisible_char (self);
      break;

    case PROP_PLACEHOLDER_TEXT:
      sit_text_set_placeholder_text (self, g_value_get_string (value));
      break;

    case PROP_IM_MODULE:
      g_free (priv->im_module);
      priv->im_module = g_value_dup_string (value);
      if (SIT_IS_IM_MULTICONTEXT (priv->im_context))
        sit_im_multicontext_set_context_id (SIT_IM_MULTICONTEXT (priv->im_context), priv->im_module);
      g_object_notify_by_pspec (object, pspec);
      break;

    case PROP_INPUT_PURPOSE:
      sit_text_set_input_purpose (self, g_value_get_enum (value));
      break;

    case PROP_INPUT_HINTS:
      sit_text_set_input_hints (self, g_value_get_flags (value));
      break;

    case PROP_ATTRIBUTES:
      sit_text_set_attributes (self, g_value_get_boxed (value));
      break;

    case PROP_TABS:
      sit_text_set_tabs (self, g_value_get_boxed (value));
      break;

    case PROP_ENABLE_EMOJI_COMPLETION:
      sit_text_set_enable_emoji_completion (self, g_value_get_boolean (value));
      break;

    case PROP_PROPAGATE_TEXT_WIDTH:
      sit_text_set_propagate_text_width (self, g_value_get_boolean (value));
      break;

    case PROP_EXTRA_MENU:
      sit_text_set_extra_menu (self, g_value_get_object (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_text_get_property (GObject    *object,
                       guint       prop_id,
                       GValue     *value,
                       GParamSpec *pspec)
{
  SitText *self = SIT_TEXT (object);
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  switch (prop_id)
    {
    /* SitEditable properties */
    case NUM_PROPERTIES + SIT_EDITABLE_PROP_CURSOR_POSITION:
      g_value_set_int (value, priv->current_pos);
      break;

    case NUM_PROPERTIES + SIT_EDITABLE_PROP_SELECTION_BOUND:
      g_value_set_int (value, priv->selection_bound);
      break;

    case NUM_PROPERTIES + SIT_EDITABLE_PROP_EDITABLE:
      g_value_set_boolean (value, priv->editable);
      break;

    case NUM_PROPERTIES + SIT_EDITABLE_PROP_WIDTH_CHARS:
      g_value_set_int (value, priv->width_chars);
      break;

    case NUM_PROPERTIES + SIT_EDITABLE_PROP_MAX_WIDTH_CHARS:
      g_value_set_int (value, priv->max_width_chars);
      break;

    case NUM_PROPERTIES + SIT_EDITABLE_PROP_TEXT:
      g_value_set_string (value, sit_entry_buffer_get_text (get_buffer (self)));
      break;

    case NUM_PROPERTIES + SIT_EDITABLE_PROP_XALIGN:
      g_value_set_float (value, priv->xalign);
      break;

    case NUM_PROPERTIES + SIT_EDITABLE_PROP_ENABLE_UNDO:
      g_value_set_boolean (value, priv->enable_undo);
      break;

    /* SitText properties */
    case PROP_BUFFER:
      g_value_set_object (value, get_buffer (self));
      break;

    case PROP_MAX_LENGTH:
      g_value_set_int (value, sit_entry_buffer_get_max_length (get_buffer (self)));
      break;

    case PROP_VISIBILITY:
      g_value_set_boolean (value, priv->visible);
      break;

    case PROP_INVISIBLE_CHAR:
      g_value_set_uint (value, priv->invisible_char);
      break;

    case PROP_ACTIVATES_DEFAULT:
      g_value_set_boolean (value, priv->activates_default);
      break;

    case PROP_SCROLL_OFFSET:
      g_value_set_int (value, priv->scroll_offset);
      break;

    case PROP_TRUNCATE_MULTILINE:
      g_value_set_boolean (value, priv->truncate_multiline);
      break;

    case PROP_OVERWRITE_MODE:
      g_value_set_boolean (value, priv->overwrite_mode);
      break;

    case PROP_INVISIBLE_CHAR_SET:
      g_value_set_boolean (value, priv->invisible_char_set);
      break;

    case PROP_IM_MODULE:
      g_value_set_string (value, priv->im_module);
      break;

    case PROP_PLACEHOLDER_TEXT:
      g_value_set_string (value, sit_text_get_placeholder_text (self));
      break;

    case PROP_INPUT_PURPOSE:
      g_value_set_enum (value, sit_text_get_input_purpose (self));
      break;

    case PROP_INPUT_HINTS:
      g_value_set_flags (value, sit_text_get_input_hints (self));
      break;

    case PROP_ATTRIBUTES:
      g_value_set_boxed (value, priv->attrs);
      break;

    case PROP_TABS:
      g_value_set_boxed (value, priv->tabs);
      break;

    case PROP_ENABLE_EMOJI_COMPLETION:
      g_value_set_boolean (value, priv->enable_emoji_completion);
      break;

    case PROP_PROPAGATE_TEXT_WIDTH:
      g_value_set_boolean (value, priv->propagate_text_width);
      break;

    case PROP_EXTRA_MENU:
      g_value_set_object (value, priv->extra_menu);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_text_notify (GObject    *object,
                 GParamSpec *pspec)
{
  if (pspec->name == I_("has-focus"))
    sit_text_check_cursor_blink (SIT_TEXT (object));

  if (G_OBJECT_CLASS (sit_text_parent_class)->notify)
    G_OBJECT_CLASS (sit_text_parent_class)->notify (object, pspec);
}

static void
sit_text_ensure_text_handles (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  int i;

  for (i = 0; i < TEXT_HANDLE_N_HANDLES; i++)
    {
      if (priv->text_handles[i])
        continue;
      priv->text_handles[i] = sit_text_handle_new (SIT_WIDGET (self));
      g_signal_connect (priv->text_handles[i], "drag-started",
                        G_CALLBACK (sit_text_handle_drag_started), self);
      g_signal_connect (priv->text_handles[i], "handle-dragged",
                        G_CALLBACK (sit_text_handle_dragged), self);
      g_signal_connect (priv->text_handles[i], "drag-finished",
                        G_CALLBACK (sit_text_handle_drag_finished), self);
    }
}

static void
sit_text_init (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  SitCssNode *widget_node;
  SitGesture *gesture;
  SitEventController *controller;
  int i;
  SitDropTarget *target;

  sit_widget_set_focusable (SIT_WIDGET (self), TRUE);
  sit_widget_set_overflow (SIT_WIDGET (self), SIT_OVERFLOW_HIDDEN);

  priv->editable = TRUE;
  priv->visible = TRUE;
  priv->dnd_position = -1;
  priv->width_chars = -1;
  priv->max_width_chars = -1;
  priv->truncate_multiline = FALSE;
  priv->xalign = 0.0;
  priv->insert_pos = -1;
  priv->cursor_alpha = 1.0;
  priv->invisible_char = 0;
  priv->history = sit_text_history_new (&history_funcs, self);
  priv->enable_undo = TRUE;

  sit_text_history_set_max_undo_levels (priv->history, DEFAULT_MAX_UNDO);

  priv->selection_content = g_object_new (SIT_TYPE_TEXT_CONTENT, NULL);
  SIT_TEXT_CONTENT (priv->selection_content)->self = self;

  target = sit_drop_target_new (G_TYPE_STRING, GDK_ACTION_COPY | GDK_ACTION_MOVE);
  sit_event_controller_set_static_name (SIT_EVENT_CONTROLLER (target), "gtk-text-drop-target");
  g_signal_connect (target, "accept", G_CALLBACK (sit_text_drag_accept), self);
  g_signal_connect (target, "enter", G_CALLBACK (sit_text_drag_motion), self);
  g_signal_connect (target, "motion", G_CALLBACK (sit_text_drag_motion), self);
  g_signal_connect (target, "leave", G_CALLBACK (sit_text_drag_leave), self);
  g_signal_connect (target, "drop", G_CALLBACK (sit_text_drag_drop), self);
  sit_widget_add_controller (SIT_WIDGET (self), SIT_EVENT_CONTROLLER (target));

  /* This object is completely private. No external entity can gain a reference
   * to it; so we create it here and destroy it in finalize().
   */
  priv->im_context = sit_im_multicontext_new ();

  g_signal_connect (priv->im_context, "preedit-start",
                    G_CALLBACK (sit_text_preedit_start_cb), self);
  g_signal_connect (priv->im_context, "commit",
                    G_CALLBACK (sit_text_commit_cb), self);
  g_signal_connect (priv->im_context, "preedit-changed",
                    G_CALLBACK (sit_text_preedit_changed_cb), self);
  g_signal_connect (priv->im_context, "retrieve-surrounding",
                    G_CALLBACK (sit_text_retrieve_surrounding_cb), self);
  g_signal_connect (priv->im_context, "delete-surrounding",
                    G_CALLBACK (sit_text_delete_surrounding_cb), self);

  priv->drag_gesture = sit_gesture_drag_new ();
  sit_event_controller_set_static_name (SIT_EVENT_CONTROLLER (priv->drag_gesture), "gtk-text-drag-gesture");
  g_signal_connect (priv->drag_gesture, "drag-update",
                    G_CALLBACK (sit_text_drag_gesture_update), self);
  g_signal_connect (priv->drag_gesture, "drag-end",
                    G_CALLBACK (sit_text_drag_gesture_end), self);
  sit_gesture_single_set_button (SIT_GESTURE_SINGLE (priv->drag_gesture), 0);
  sit_gesture_single_set_exclusive (SIT_GESTURE_SINGLE (priv->drag_gesture), TRUE);
  sit_widget_add_controller (SIT_WIDGET (self), SIT_EVENT_CONTROLLER (priv->drag_gesture));

  gesture = sit_gesture_click_new ();
  sit_event_controller_set_static_name (SIT_EVENT_CONTROLLER (gesture), "gtk-text-click-gesture");
  g_signal_connect (gesture, "pressed",
                    G_CALLBACK (sit_text_click_gesture_pressed), self);
  g_signal_connect (gesture, "released",
                    G_CALLBACK (sit_text_click_gesture_released), self);
  sit_gesture_single_set_button (SIT_GESTURE_SINGLE (gesture), 0);
  sit_gesture_single_set_exclusive (SIT_GESTURE_SINGLE (gesture), TRUE);
  sit_widget_add_controller (SIT_WIDGET (self), SIT_EVENT_CONTROLLER (gesture));

  controller = sit_event_controller_motion_new ();
  sit_event_controller_set_static_name (controller, "gtk-text-motion-controller");
  g_signal_connect (controller, "motion",
                    G_CALLBACK (sit_text_motion_controller_motion), self);
  sit_widget_add_controller (SIT_WIDGET (self), controller);

  priv->key_controller = sit_event_controller_key_new ();
  sit_event_controller_set_propagation_phase (priv->key_controller, SIT_PHASE_TARGET);
  sit_event_controller_set_static_name (priv->key_controller, "gtk-text-key-controller");
  g_signal_connect (priv->key_controller, "key-pressed",
                    G_CALLBACK (sit_text_key_controller_key_pressed), self);
  g_signal_connect_swapped (priv->key_controller, "im-update",
                            G_CALLBACK (sit_text_schedule_im_reset), self);
  sit_event_controller_key_set_im_context (SIT_EVENT_CONTROLLER_KEY (priv->key_controller),
                                           priv->im_context);
  sit_widget_add_controller (SIT_WIDGET (self), priv->key_controller);

  priv->focus_controller = sit_event_controller_focus_new ();
  sit_event_controller_set_static_name (priv->focus_controller, "gtk-text-focus-controller");
  g_signal_connect (priv->focus_controller, "notify::is-focus",
                    G_CALLBACK (sit_text_focus_changed), self);
  sit_widget_add_controller (SIT_WIDGET (self), priv->focus_controller);

  widget_node = sit_widget_get_css_node (SIT_WIDGET (self));
  for (i = 0; i < 2; i++)
    {
      priv->undershoot_node[i] = sit_css_node_new ();
      sit_css_node_set_name (priv->undershoot_node[i], g_quark_from_static_string ("undershoot"));
      sit_css_node_add_class (priv->undershoot_node[i], g_quark_from_static_string (i == 0 ? "left" : "right"));
      sit_css_node_set_parent (priv->undershoot_node[i], widget_node);
      sit_css_node_set_state (priv->undershoot_node[i], sit_css_node_get_state (widget_node) & ~SIT_STATE_FLAG_DROP_ACTIVE);
      g_object_unref (priv->undershoot_node[i]);
    }

  set_text_cursor (SIT_WIDGET (self));
}

static void
sit_text_dispose (GObject *object)
{
  SitText *self = SIT_TEXT (object);
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  SitWidget *chooser;

  priv->current_pos = priv->selection_bound = 0;
  sit_text_reset_im_context (self);
  sit_text_reset_layout (self);

  if (priv->blink_tick)
    {
      sit_widget_remove_tick_callback (SIT_WIDGET (object), priv->blink_tick);
      priv->blink_tick = 0;
    }

  if (priv->magnifier)
    _sit_magnifier_set_inspected (SIT_MAGNIFIER (priv->magnifier), NULL);

  if (priv->buffer)
    {
      buffer_disconnect_signals (self);
      g_object_unref (priv->buffer);
      priv->buffer = NULL;
    }

  g_clear_pointer (&priv->emoji_completion, sit_widget_unparent);
  chooser = g_object_get_data (object, "gtk-emoji-chooser");
  if (chooser)
    sit_widget_unparent (chooser);

  g_clear_pointer (&priv->selection_bubble, sit_widget_unparent);
  g_clear_pointer (&priv->popup_menu, sit_widget_unparent);
  g_clear_object (&priv->otp_section);
  sit_otp_detach (SIT_WIDGET (self));
  g_clear_pointer ((SitWidget **) &priv->text_handles[TEXT_HANDLE_CURSOR], sit_widget_unparent);
  g_clear_pointer ((SitWidget **) &priv->text_handles[TEXT_HANDLE_SELECTION_BOUND], sit_widget_unparent);
  g_clear_object (&priv->extra_menu);

  g_clear_pointer (&priv->magnifier_popover, sit_widget_unparent);
  g_clear_pointer (&priv->placeholder, sit_widget_unparent);

  G_OBJECT_CLASS (sit_text_parent_class)->dispose (object);
}

static void
sit_text_finalize (GObject *object)
{
  SitText *self = SIT_TEXT (object);
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  g_clear_object (&priv->selection_content);

  g_clear_object (&priv->history);
  g_clear_object (&priv->cached_layout);
  g_clear_object (&priv->im_context);
  g_free (priv->im_module);

  if (priv->tabs)
    pango_tab_array_free (priv->tabs);

  if (priv->attrs)
    pango_attr_list_unref (priv->attrs);


  G_OBJECT_CLASS (sit_text_parent_class)->finalize (object);
}

static void
sit_text_ensure_magnifier (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (priv->magnifier_popover)
    return;

  priv->magnifier = _sit_magnifier_new (SIT_WIDGET (self));
  sit_widget_set_size_request (priv->magnifier, 100, 60);
  _sit_magnifier_set_magnification (SIT_MAGNIFIER (priv->magnifier), 2.0);
  priv->magnifier_popover = sit_popover_new ();
  sit_popover_set_position (SIT_POPOVER (priv->magnifier_popover), SIT_POS_TOP);
  sit_widget_set_parent (priv->magnifier_popover, SIT_WIDGET (self));
  sit_widget_add_css_class (priv->magnifier_popover, "magnifier");
  sit_popover_set_autohide (SIT_POPOVER (priv->magnifier_popover), FALSE);
  sit_popover_set_child (SIT_POPOVER (priv->magnifier_popover), priv->magnifier);
  sit_widget_set_visible (priv->magnifier, TRUE);
}

static void
begin_change (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  priv->change_count++;

  g_object_freeze_notify (G_OBJECT (self));
}

static void
end_change (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  g_return_if_fail (priv->change_count > 0);

  g_object_thaw_notify (G_OBJECT (self));

  priv->change_count--;

  if (priv->change_count == 0)
    {
       if (priv->real_changed)
         {
           g_signal_emit_by_name (self, "changed");
           priv->real_changed = FALSE;
         }
    }
}

static void
emit_changed (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (priv->change_count == 0)
    g_signal_emit_by_name (self, "changed");
  else
    priv->real_changed = TRUE;
}

static DisplayMode
sit_text_get_display_mode (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (priv->visible)
    return DISPLAY_NORMAL;

  if (priv->invisible_char == 0 && priv->invisible_char_set)
    return DISPLAY_BLANK;

  return DISPLAY_INVISIBLE;
}

char *
sit_text_get_display_text (SitText *self,
                           int      start_pos,
                           int      end_pos)
{
  SitTextPasswordHint *password_hint;
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  gunichar invisible_char;
  const char *start;
  const char *end;
  const char *text;
  char char_str[7];
  int char_len;
  GString *str;
  guint length;
  int i;

  text = sit_entry_buffer_get_text (get_buffer (self));
  length = sit_entry_buffer_get_length (get_buffer (self));

  if (end_pos < 0 || end_pos > length)
    end_pos = length;
  if (start_pos > length)
    start_pos = length;

  if (end_pos <= start_pos)
      return g_strdup ("");
  else if (priv->visible)
    {
      start = g_utf8_offset_to_pointer (text, start_pos);
      end = g_utf8_offset_to_pointer (start, end_pos - start_pos);
      return g_strndup (start, end - start);
    }
  else
    {
      str = g_string_sized_new (length * 2);

      /* Figure out what our invisible char is and encode it */
      if (!priv->invisible_char)
          invisible_char = priv->invisible_char_set ? ' ' : '*';
      else
          invisible_char = priv->invisible_char;
      char_len = g_unichar_to_utf8 (invisible_char, char_str);

      /*
       * Add hidden characters for each character in the text
       * buffer. If there is a password hint, then keep that
       * character visible.
       */

      password_hint = g_object_get_qdata (G_OBJECT (self), quark_password_hint);
      for (i = start_pos; i < end_pos; ++i)
        {
          if (password_hint && i == password_hint->position)
            {
              start = g_utf8_offset_to_pointer (text, i);
              g_string_append_len (str, start, g_utf8_next_char (start) - start);
            }
          else
            {
              g_string_append_len (str, char_str, char_len);
            }
        }

      return g_string_free (str, FALSE);
    }
}

static void
sit_text_map (SitWidget *widget)
{
  SitText *self = SIT_TEXT (widget);

  SIT_WIDGET_CLASS (sit_text_parent_class)->map (widget);

  sit_text_recompute (self);
}

static void
sit_text_unmap (SitWidget *widget)
{
  SitText *self = SIT_TEXT (widget);
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  priv->text_handles_enabled = FALSE;
  sit_text_update_handles (self);
  priv->cursor_alpha = 1.0;

  SIT_WIDGET_CLASS (sit_text_parent_class)->unmap (widget);
}

static void
sit_text_im_set_focus_in (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (!priv->editable)
    return;

  sit_text_schedule_im_reset (self);
  sit_im_context_focus_in (priv->im_context);
}

static void
sit_text_realize (SitWidget *widget)
{
  SitText *self = SIT_TEXT (widget);
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  SIT_WIDGET_CLASS (sit_text_parent_class)->realize (widget);

  sit_im_context_set_client_widget (priv->im_context, widget);
  if (sit_widget_is_focus (SIT_WIDGET (self)))
    sit_text_im_set_focus_in (self);

  sit_text_adjust_scroll (self);
  sit_text_update_primary_selection (self);
}

static void
sit_text_unrealize (SitWidget *widget)
{
  SitText *self = SIT_TEXT (widget);
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  GdkClipboard *clipboard;

  sit_text_reset_layout (self);

  sit_im_context_set_client_widget (priv->im_context, NULL);

  clipboard = sit_widget_get_primary_clipboard (widget);
  if (gdk_clipboard_get_content (clipboard) == priv->selection_content)
    gdk_clipboard_set_content (clipboard, NULL);

  SIT_WIDGET_CLASS (sit_text_parent_class)->unrealize (widget);
}

static void
update_im_cursor_location (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  const int text_width = sit_widget_get_width (SIT_WIDGET (self));
  GdkRectangle area;
  int strong_x;
  int strong_xoffset;

  sit_text_get_cursor_locations (self, &strong_x, NULL);

  strong_xoffset = strong_x - priv->scroll_offset;
  if (strong_xoffset < 0)
    strong_xoffset = 0;
  else if (strong_xoffset > text_width)
    strong_xoffset = text_width;

  area.x = strong_xoffset;
  area.y = 0;
  area.width = 0;
  area.height = sit_widget_get_height (SIT_WIDGET (self));

  sit_im_context_set_cursor_location (priv->im_context, &area);
}

static void
sit_text_move_handle (SitText       *self,
                      SitTextHandle *handle,
                      int            x,
                      int            y,
                      int            height)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (!sit_text_handle_get_is_dragged (handle) &&
      (x < 0 || x > sit_widget_get_width (SIT_WIDGET (self))))
    {
      /* Hide the handle if it's not being manipulated
       * and fell outside of the visible text area.
       */
      sit_widget_set_visible (SIT_WIDGET (handle), FALSE);
    }
  else
    {
      GdkRectangle rect;

      rect.x = x;
      rect.y = y;
      rect.width = 1;
      rect.height = height;

      sit_text_handle_set_position (handle, &rect);
      sit_widget_set_direction (SIT_WIDGET (handle), priv->resolved_dir);
      sit_widget_set_visible (SIT_WIDGET (handle), TRUE);
    }
}

static int
sit_text_get_selection_bound_location (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  PangoLayout *layout;
  PangoRectangle pos;
  int x;
  const char *text;
  int index;

  layout = sit_text_ensure_layout (self, FALSE);
  text = pango_layout_get_text (layout);
  index = g_utf8_offset_to_pointer (text, priv->selection_bound) - text;
  pango_layout_index_to_pos (layout, index, &pos);

  if (sit_widget_get_direction (SIT_WIDGET (self)) == SIT_TEXT_DIR_RTL)
    x = (pos.x + pos.width) / PANGO_SCALE;
  else
    x = pos.x / PANGO_SCALE;

  return x;
}

static void
sit_text_update_handles (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  const int text_height = sit_widget_get_height (SIT_WIDGET (self));
  int strong_x;
  int cursor, bound;

  if (!priv->text_handles_enabled)
    {
      if (priv->text_handles[TEXT_HANDLE_CURSOR])
        sit_widget_set_visible (SIT_WIDGET (priv->text_handles[TEXT_HANDLE_CURSOR]), FALSE);
      if (priv->text_handles[TEXT_HANDLE_SELECTION_BOUND])
        sit_widget_set_visible (SIT_WIDGET (priv->text_handles[TEXT_HANDLE_SELECTION_BOUND]), FALSE);
    }
  else
    {
      sit_text_ensure_text_handles (self);
      sit_text_get_cursor_locations (self, &strong_x, NULL);
      cursor = strong_x - priv->scroll_offset;

      if (priv->selection_bound != priv->current_pos)
        {
          int start, end;

          bound = sit_text_get_selection_bound_location (self) - priv->scroll_offset;

          if (priv->selection_bound > priv->current_pos)
            {
              start = cursor;
              end = bound;
            }
          else
            {
              start = bound;
              end = cursor;
            }

          /* Update start selection bound */
          sit_text_handle_set_role (priv->text_handles[TEXT_HANDLE_SELECTION_BOUND],
                                    SIT_TEXT_HANDLE_ROLE_SELECTION_END);
          sit_text_move_handle (self,
                                priv->text_handles[TEXT_HANDLE_SELECTION_BOUND],
                                end, 0, text_height);
          sit_text_handle_set_role (priv->text_handles[TEXT_HANDLE_CURSOR],
                                    SIT_TEXT_HANDLE_ROLE_SELECTION_START);
          sit_text_move_handle (self,
                                priv->text_handles[TEXT_HANDLE_CURSOR],
                                start, 0, text_height);
        }
      else
        {
          sit_widget_set_visible (SIT_WIDGET (priv->text_handles[TEXT_HANDLE_SELECTION_BOUND]), FALSE);
          sit_text_handle_set_role (priv->text_handles[TEXT_HANDLE_CURSOR],
                                    SIT_TEXT_HANDLE_ROLE_CURSOR);
          sit_text_move_handle (self,
                                priv->text_handles[TEXT_HANDLE_CURSOR],
                                cursor, 0, text_height);
        }
    }
}

static void
sit_text_measure (SitWidget      *widget,
                  SitOrientation  orientation,
                  int             for_size,
                  int            *minimum,
                  int            *natural,
                  int            *minimum_baseline,
                  int            *natural_baseline)
{
  SitText *self = SIT_TEXT (widget);
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  PangoContext *context;
  PangoFontMetrics *metrics;

  context = sit_widget_get_pango_context (widget);
  metrics = pango_context_get_metrics (context, NULL, NULL);

  if (orientation == SIT_ORIENTATION_HORIZONTAL)
    {
      int min, nat;
      int char_width;
      int digit_width;
      int char_pixels;

      char_width = pango_font_metrics_get_approximate_char_width (metrics);
      digit_width = pango_font_metrics_get_approximate_digit_width (metrics);
      char_pixels = (MAX (char_width, digit_width) + PANGO_SCALE - 1) / PANGO_SCALE;

      if (priv->width_chars >= 0)
        min = char_pixels * priv->width_chars;
      else
        min = 0;

      if (priv->max_width_chars < 0)
        nat = NAT_ENTRY_WIDTH;
      else
        nat = char_pixels * priv->max_width_chars;

      if (priv->propagate_text_width)
        {
          PangoLayout *layout;
          int act;

          layout = sit_text_ensure_layout (self, TRUE);
          pango_layout_get_pixel_size (layout, &act, NULL);

          nat = MIN (act, nat);
        }

      nat = MAX (min, nat);

      if (priv->placeholder)
        {
          int pmin, pnat;

          sit_widget_measure (priv->placeholder, SIT_ORIENTATION_HORIZONTAL, -1,
                              &pmin, &pnat, NULL, NULL);
          min = MAX (min, pmin);
          nat = MAX (nat, pnat);
        }

      *minimum = min;
      *natural = nat;
    }
  else
    {
      int height, baseline;
      PangoLayout *layout;

      layout = sit_text_ensure_layout (self, TRUE);

      priv->ascent = pango_font_metrics_get_ascent (metrics);
      priv->descent = pango_font_metrics_get_descent (metrics);

      pango_layout_get_pixel_size (layout, NULL, &height);

      height = MAX (height, PANGO_PIXELS (priv->ascent + priv->descent));

      baseline = pango_layout_get_baseline (layout) / PANGO_SCALE;

      *minimum = *natural = height;

      if (priv->placeholder)
        {
          int min, nat;

          sit_widget_measure (priv->placeholder, SIT_ORIENTATION_VERTICAL, -1,
                              &min, &nat, NULL, NULL);
          *minimum = MAX (*minimum, min);
          *natural = MAX (*natural, nat);
        }

      if (minimum_baseline)
        *minimum_baseline = baseline;
      if (natural_baseline)
        *natural_baseline = baseline;
    }

  pango_font_metrics_unref (metrics);
}

static void
sit_text_size_allocate (SitWidget *widget,
                        int        width,
                        int        height,
                        int        baseline)
{
  SitText *self = SIT_TEXT (widget);
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  SitEmojiChooser *chooser;

  priv->text_baseline = baseline;

  if (priv->placeholder)
    {
      sit_widget_size_allocate (priv->placeholder,
                                &(SitAllocation) { 0, 0, width, height },
                                -1);
    }

  sit_text_adjust_scroll (self);
  sit_text_check_cursor_blink (self);
  update_im_cursor_location (self);

  chooser = g_object_get_data (G_OBJECT (self), "gtk-emoji-chooser");
  if (chooser)
    sit_popover_present (SIT_POPOVER (chooser));

  sit_text_update_handles (self);

  if (priv->emoji_completion)
    sit_popover_present (SIT_POPOVER (priv->emoji_completion));

  if (priv->magnifier_popover)
    sit_popover_present (SIT_POPOVER (priv->magnifier_popover));

  if (priv->popup_menu)
    sit_popover_present (SIT_POPOVER (priv->popup_menu));

  if (priv->selection_bubble)
    sit_popover_present (SIT_POPOVER (priv->selection_bubble));

  if (priv->text_handles[TEXT_HANDLE_CURSOR])
    sit_text_handle_present (priv->text_handles[TEXT_HANDLE_CURSOR]);

  if (priv->text_handles[TEXT_HANDLE_SELECTION_BOUND])
    sit_text_handle_present (priv->text_handles[TEXT_HANDLE_SELECTION_BOUND]);
}

static void
sit_text_draw_undershoot (SitText     *self,
                          SitSnapshot *snapshot)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  const int text_width = sit_widget_get_width (SIT_WIDGET (self));
  const int text_height = sit_widget_get_height (SIT_WIDGET (self));
  SitCssStyle *style;
  int min_offset, max_offset;
  SitCssBoxes boxes;

  sit_text_get_scroll_limits (self, &min_offset, &max_offset);

  if (priv->scroll_offset > min_offset)
    {
      style = sit_css_node_get_style (priv->undershoot_node[0]);
      sit_css_boxes_init_border_box (&boxes, style, 0, 0, UNDERSHOOT_SIZE, text_height);
      sit_css_style_snapshot_background (&boxes, snapshot);
      sit_css_style_snapshot_border (&boxes, snapshot);
    }

  if (priv->scroll_offset < max_offset)
    {
      style = sit_css_node_get_style (priv->undershoot_node[1]);
      sit_css_boxes_init_border_box (&boxes, style,
                                     text_width - UNDERSHOOT_SIZE, 0, UNDERSHOOT_SIZE, text_height);
      sit_css_style_snapshot_background (&boxes, snapshot);
      sit_css_style_snapshot_border (&boxes, snapshot);
    }
}

static void
sit_text_snapshot (SitWidget   *widget,
                   SitSnapshot *snapshot)
{
  SitText *self = SIT_TEXT (widget);
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  /* Draw text and cursor */
  if (priv->dnd_position != -1)
    sit_text_draw_cursor (self, snapshot, CURSOR_DND);

  if (priv->placeholder)
    sit_widget_snapshot_child (widget, priv->placeholder, snapshot);

  sit_text_draw_text (self, snapshot);

  /* When no text is being displayed at all, don't show the cursor */
  if (sit_text_get_display_mode (self) != DISPLAY_BLANK &&
      sit_widget_has_focus (widget) &&
      priv->selection_bound == priv->current_pos)
    {
      sit_snapshot_push_opacity (snapshot, priv->cursor_alpha);
      sit_text_draw_cursor (self, snapshot, CURSOR_STANDARD);
      sit_snapshot_pop (snapshot);
    }

  sit_text_draw_undershoot (self, snapshot);
}

static void
sit_text_get_pixel_ranges (SitText  *self,
                           int     **ranges,
                           int      *n_ranges)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (priv->selection_bound != priv->current_pos)
    {
      PangoLayout *layout = sit_text_ensure_layout (self, TRUE);
      PangoLayoutLine *line = pango_layout_get_lines_readonly (layout)->data;
      const char *text = pango_layout_get_text (layout);
      int start_index = g_utf8_offset_to_pointer (text, priv->selection_bound) - text;
      int end_index = g_utf8_offset_to_pointer (text, priv->current_pos) - text;
      int real_n_ranges, i;

      pango_layout_line_get_x_ranges (line,
                                      MIN (start_index, end_index),
                                      MAX (start_index, end_index),
                                      ranges,
                                      &real_n_ranges);

      if (ranges)
        {
          int *r = *ranges;

          for (i = 0; i < real_n_ranges; ++i)
            {
              r[2 * i + 1] = (r[2 * i + 1] - r[2 * i]) / PANGO_SCALE;
              r[2 * i] = r[2 * i] / PANGO_SCALE;
            }
        }

      if (n_ranges)
        *n_ranges = real_n_ranges;
    }
  else
    {
      if (n_ranges)
        *n_ranges = 0;
      if (ranges)
        *ranges = NULL;
    }
}

static gboolean
in_selection (SitText *self,
              int      x)
{
  int *ranges;
  int n_ranges, i;
  int retval = FALSE;

  sit_text_get_pixel_ranges (self, &ranges, &n_ranges);

  for (i = 0; i < n_ranges; ++i)
    {
      if (x >= ranges[2 * i] && x < ranges[2 * i] + ranges[2 * i + 1])
        {
          retval = TRUE;
          break;
        }
    }

  g_free (ranges);
  return retval;
}

static int
gesture_get_current_point_in_layout (SitGestureSingle *gesture,
                                     SitText          *self)
{
  int tx;
  GdkEventSequence *sequence;
  double px;

  sequence = sit_gesture_single_get_current_sequence (gesture);
  sit_gesture_get_point (SIT_GESTURE (gesture), sequence, &px, NULL);
  sit_text_get_layout_offsets (self, &tx, NULL);

  return px - tx;
}

static void
sit_text_do_popup (SitText *self,
                   double   x,
                   double   y)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  sit_text_update_clipboard_actions (self);
  sit_text_update_emoji_action (self);
  sit_text_update_otp_section (self);

  if (!priv->popup_menu)
    {
      GMenuModel *model;

      model = sit_text_get_menu_model (self);
      priv->popup_menu = sit_popover_menu_new_from_model (model);
      sit_widget_set_parent (priv->popup_menu, SIT_WIDGET (self));
      sit_popover_set_position (SIT_POPOVER (priv->popup_menu), SIT_POS_BOTTOM);

      sit_popover_set_has_arrow (SIT_POPOVER (priv->popup_menu), FALSE);
      sit_widget_set_halign (priv->popup_menu, SIT_ALIGN_START);

      sit_accessible_update_property (SIT_ACCESSIBLE (priv->popup_menu),
                                      SIT_ACCESSIBLE_PROPERTY_LABEL, _("Context menu"),
                                      -1);

      g_object_unref (model);
    }

  if (x != -1 && y != -1)
    {
      GdkRectangle rect = { x, y, 1, 1 };
      sit_popover_set_pointing_to (SIT_POPOVER (priv->popup_menu), &rect);
    }
  else
    sit_popover_set_pointing_to (SIT_POPOVER (priv->popup_menu), NULL);

  sit_popover_popup (SIT_POPOVER (priv->popup_menu));
}

static void
sit_text_click_gesture_pressed (SitGestureClick *gesture,
                                int              n_press,
                                double           widget_x,
                                double           widget_y,
                                SitText         *self)
{
  SitWidget *widget = SIT_WIDGET (self);
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  GdkEventSequence *current;
  GdkEvent *event;
  int x, y, sel_start, sel_end;
  guint button;
  int tmp_pos;

  if (!sit_widget_has_focus (widget))
    {
      if (!sit_widget_get_focus_on_click (widget))
        return;
      priv->in_click = TRUE;
      sit_widget_grab_focus (widget);
      sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_CLAIMED);
      priv->in_click = FALSE;
    }

  button = sit_gesture_single_get_current_button (SIT_GESTURE_SINGLE (gesture));
  current = sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (gesture));
  event = sit_gesture_get_last_event (SIT_GESTURE (gesture), current);

  x = gesture_get_current_point_in_layout (SIT_GESTURE_SINGLE (gesture), self);
  y = widget_y;
  sit_text_reset_blink_time (self);

  tmp_pos = sit_text_find_position (self, x);

  if (gdk_event_triggers_context_menu (event))
    {
      sit_text_do_popup (self, widget_x, widget_y);
      sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_CLAIMED);
    }
  else if (n_press == 1 && button == GDK_BUTTON_MIDDLE &&
           get_middle_click_paste (self))
    {
      if (priv->editable)
        {
          priv->insert_pos = tmp_pos;
          sit_text_paste (self, sit_widget_get_primary_clipboard (widget));
        }
      else
        {
          sit_widget_error_bell (widget);
        }

      sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_CLAIMED);
    }
  else if (button == GDK_BUTTON_PRIMARY)
    {
      gboolean have_selection;
      gboolean is_touchscreen, extend_selection;
      GdkDisplay *display;
      GdkDevice *source;
      guint state;

      sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_CLAIMED);

      sel_start = priv->selection_bound;
      sel_end = priv->current_pos;
      have_selection = sel_start != sel_end;

      display = sit_widget_get_display (widget);
      source = gdk_event_get_device (event);
      is_touchscreen = SIT_DISPLAY_DEBUG_CHECK (display, TOUCHSCREEN) ||
                       gdk_device_get_source (source) == GDK_SOURCE_TOUCHSCREEN;

      priv->text_handles_enabled = is_touchscreen;

      priv->in_drag = FALSE;
      priv->select_words = FALSE;
      priv->select_lines = FALSE;

      state = gdk_event_get_modifier_state (event);

      extend_selection = (state & GDK_SHIFT_MASK) != 0;

      /* Always emit reset when preedit is shown */
      priv->need_im_reset = TRUE;
      sit_text_reset_im_context (self);

      switch (n_press)
        {
        case 1:
          if (in_selection (self, x))
            {
              if (is_touchscreen)
                {
                  if (priv->selection_bubble &&
                      sit_widget_get_visible (priv->selection_bubble))
                    sit_text_selection_bubble_popup_unset (self);
                  else
                    sit_text_selection_bubble_popup_set (self);
                }
              else if (extend_selection)
                {
                  /* Truncate current selection, but keep it as big as possible */
                  if (tmp_pos - sel_start > sel_end - tmp_pos)
                    sit_text_set_positions (self, sel_start, tmp_pos);
                  else
                    sit_text_set_positions (self, tmp_pos, sel_end);

                  /* all done, so skip the extend_to_left stuff later */
                  extend_selection = FALSE;
                }
              else
                {
                  /* We'll either start a drag, or clear the selection */
                  priv->in_drag = TRUE;
                  priv->drag_start_x = x;
                  priv->drag_start_y = y;
                }
            }
          else
            {
              sit_text_selection_bubble_popup_unset (self);

              if (!extend_selection)
                {
                  sit_text_set_selection_bounds (self, tmp_pos, tmp_pos);
                  priv->handle_place_time = g_get_monotonic_time ();
                }
              else
                {
                  /* select from the current position to the clicked position */
                  if (!have_selection)
                    sel_start = sel_end = priv->current_pos;

                  sit_text_set_positions (self, tmp_pos, tmp_pos);
                }
            }

          break;

        case 2:
          priv->select_words = TRUE;
          sit_text_select_word (self);
          break;

        case 3:
          priv->select_lines = TRUE;
          sit_text_select_line (self);
          break;

        default:
          break;
        }

      if (extend_selection)
        {
          gboolean extend_to_left;
          int start, end;

          start = MIN (priv->current_pos, priv->selection_bound);
          start = MIN (sel_start, start);

          end = MAX (priv->current_pos, priv->selection_bound);
          end = MAX (sel_end, end);

          if (tmp_pos == sel_start || tmp_pos == sel_end)
            extend_to_left = (tmp_pos == start);
          else
            extend_to_left = (end == sel_end);

          if (extend_to_left)
            sit_text_set_positions (self, start, end);
          else
            sit_text_set_positions (self, end, start);
        }

      sit_text_update_handles (self);
    }

  if (n_press >= 3)
    sit_event_controller_reset (SIT_EVENT_CONTROLLER (gesture));
}

static void
sit_text_click_gesture_released (SitGestureClick *gesture,
                                 int              n_press,
                                 double           widget_x,
                                 double           widget_y,
                                 SitText         *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  GdkEvent *event =
    sit_event_controller_get_current_event (SIT_EVENT_CONTROLLER (gesture));

  if (n_press == 1 &&
      !priv->in_drag &&
      priv->current_pos == priv->selection_bound)
    sit_im_context_activate_osk (priv->im_context, event);
}

static char *
_sit_text_get_selected_text (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (priv->selection_bound != priv->current_pos)
    {
      const int start = MIN (priv->selection_bound, priv->current_pos);
      const int end = MAX (priv->selection_bound, priv->current_pos);
      const char *text = sit_entry_buffer_get_text (get_buffer (self));
      const int start_index = g_utf8_offset_to_pointer (text, start) - text;
      const int end_index = g_utf8_offset_to_pointer (text, end) - text;

      return g_strndup (text + start_index, end_index - start_index);
    }

  return NULL;
}

static void
sit_text_show_magnifier (SitText *self,
                         int      x,
                         int      y)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  const int text_height = sit_widget_get_height (SIT_WIDGET (self));
  cairo_rectangle_int_t rect;

  sit_text_ensure_magnifier (self);

  rect.x = x;
  rect.width = 1;
  rect.y = 0;
  rect.height = text_height;

  _sit_magnifier_set_coords (SIT_MAGNIFIER (priv->magnifier), rect.x,
                             rect.y + rect.height / 2);
  sit_popover_set_pointing_to (SIT_POPOVER (priv->magnifier_popover),
                               &rect);
  sit_popover_popup (SIT_POPOVER (priv->magnifier_popover));
}

static void
sit_text_motion_controller_motion (SitEventControllerMotion *controller,
                                   double                    x,
                                   double                    y,
                                   SitText                  *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  GdkDevice *device;

  device = sit_event_controller_get_current_event_device (SIT_EVENT_CONTROLLER (controller));

  if (priv->mouse_cursor_obscured &&
      gdk_device_get_timestamp (device) != priv->obscured_cursor_timestamp)
    {
      set_text_cursor (SIT_WIDGET (self));
      priv->mouse_cursor_obscured = FALSE;
    }
}

static void
dnd_finished_cb (GdkDrag *drag,
                 SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (gdk_drag_get_selected_action (drag) == GDK_ACTION_MOVE)
    sit_text_delete_selection (self);

  priv->drag = NULL;
}

static void
dnd_cancel_cb (GdkDrag             *drag,
               GdkDragCancelReason  reason,
               SitText             *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  priv->drag = NULL;
}

static void
sit_text_drag_gesture_update (SitGestureDrag *gesture,
                              double          offset_x,
                              double          offset_y,
                              SitText        *self)
{
  SitWidget *widget = SIT_WIDGET (self);
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  GdkEventSequence *sequence;
  GdkEvent *event;
  int x, y;
  double start_y;

  sit_text_selection_bubble_popup_unset (self);

  x = gesture_get_current_point_in_layout (SIT_GESTURE_SINGLE (gesture), self);
  sit_gesture_drag_get_start_point (gesture, NULL, &start_y);
  y = start_y + offset_y;

  sequence = sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (gesture));
  event = sit_gesture_get_last_event (SIT_GESTURE (gesture), sequence);

  if (priv->mouse_cursor_obscured)
    {
      set_text_cursor (widget);
      priv->mouse_cursor_obscured = FALSE;
    }

  if (priv->select_lines)
    return;

  if (priv->in_drag)
    {
      if (sit_text_get_display_mode (self) == DISPLAY_NORMAL &&
          sit_drag_check_threshold_double (widget, 0, 0, offset_x, offset_y))
        {
          int *ranges;
          int n_ranges;
          char *text;
          GdkDragAction actions;
          GdkDrag *drag;
          GdkPaintable *paintable;
          GdkContentProvider *content;

          text = _sit_text_get_selected_text (self);
          sit_text_get_pixel_ranges (self, &ranges, &n_ranges);

          g_assert (n_ranges > 0);

          if (priv->editable)
            actions = GDK_ACTION_COPY|GDK_ACTION_MOVE;
          else
            actions = GDK_ACTION_COPY;

          content = gdk_content_provider_new_typed (G_TYPE_STRING, text);

          drag = gdk_drag_begin (gdk_event_get_surface ((GdkEvent*) event),
                                 gdk_event_get_device ((GdkEvent*) event),
                                 content,
                                 actions,
                                 priv->drag_start_x,
                                 priv->drag_start_y);
          g_object_unref (content);

          g_signal_connect (drag, "dnd-finished", G_CALLBACK (dnd_finished_cb), self);
          g_signal_connect (drag, "cancel", G_CALLBACK (dnd_cancel_cb), self);

          paintable = sit_text_util_create_drag_icon (widget, text, -1);
          sit_drag_icon_set_from_paintable (drag, paintable,
                                            (priv->drag_start_x - ranges[0]),
                                            priv->drag_start_y);
          g_clear_object (&paintable);

          priv->drag = drag;

          g_object_unref (drag);

          g_free (ranges);
          g_free (text);

          priv->in_drag = FALSE;

          /* Deny the gesture so we don't get further updates */
          sit_gesture_set_state (priv->drag_gesture, SIT_EVENT_SEQUENCE_DENIED);
        }
    }
  else
    {
      GdkInputSource input_source;
      GdkDisplay *display;
      GdkDevice *source;
      guint length;
      int tmp_pos;
      int pos, bound;

      length = sit_entry_buffer_get_length (get_buffer (self));

      if (y < 0)
        tmp_pos = 0;
      else if (y >= sit_widget_get_height (SIT_WIDGET (self)))
        tmp_pos = length;
      else
        tmp_pos = sit_text_find_position (self, x);

      display = sit_widget_get_display (SIT_WIDGET (self));
      source = gdk_event_get_device (event);
      input_source = gdk_device_get_source (source);

      if (priv->select_words)
        {
          int min, max;
          int old_min, old_max;

          min = sit_text_move_backward_word (self, tmp_pos, TRUE);
          max = sit_text_move_forward_word (self, tmp_pos, TRUE);

          pos = priv->current_pos;
          bound = priv->selection_bound;

          old_min = MIN (priv->current_pos, priv->selection_bound);
          old_max = MAX (priv->current_pos, priv->selection_bound);

          if (min < old_min)
            {
              pos = min;
              bound = old_max;
            }
          else if (old_max < max)
            {
              pos = max;
              bound = old_min;
            }
          else if (pos == old_min)
            {
              if (priv->current_pos != min)
                pos = max;
            }
          else
            {
              if (priv->current_pos != max)
                pos = min;
            }
        }
      else
        {
          pos = tmp_pos;
          bound = -1;
        }

      if (pos != priv->current_pos)
        sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_CLAIMED);

      sit_text_set_positions (self, pos, bound);

      /* Update touch handles' position */
      if (SIT_DISPLAY_DEBUG_CHECK (display, TOUCHSCREEN) ||
          input_source == GDK_SOURCE_TOUCHSCREEN)
        {
          priv->text_handles_enabled = TRUE;
          sit_text_update_handles (self);
          sit_text_show_magnifier (self, x - priv->scroll_offset, y);
        }
    }
}

static void
sit_text_drag_gesture_end (SitGestureDrag *gesture,
                           double          offset_x,
                           double          offset_y,
                           SitText        *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  gboolean in_drag;
  GdkEventSequence *sequence;

  sequence = sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (gesture));
  in_drag = priv->in_drag;
  priv->in_drag = FALSE;

  if (priv->magnifier_popover)
    sit_popover_popdown (SIT_POPOVER (priv->magnifier_popover));

  /* Check whether the drag was cancelled rather than finished */
  if (!sit_gesture_handles_sequence (SIT_GESTURE (gesture), sequence))
    return;

  if (in_drag)
    {
      int tmp_pos = sit_text_find_position (self, priv->drag_start_x);

      sit_text_set_selection_bounds (self, tmp_pos, tmp_pos);
    }

  sit_text_update_handles (self);

  sit_text_update_primary_selection (self);
}

static void
sit_text_obscure_mouse_cursor (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  GdkDisplay *display;
  GdkSeat *seat;
  GdkDevice *device;

  if (priv->mouse_cursor_obscured)
    return;

  sit_widget_set_cursor_from_name (SIT_WIDGET (self), "none");

  display = sit_widget_get_display (SIT_WIDGET (self));
  seat = gdk_display_get_default_seat (display);
  device = gdk_seat_get_pointer (seat);

  priv->obscured_cursor_timestamp = gdk_device_get_timestamp (device);
  priv->mouse_cursor_obscured = TRUE;
}

static gboolean
sit_text_key_controller_key_pressed (SitEventControllerKey *controller,
                                      guint                  keyval,
                                      guint                  keycode,
                                      GdkModifierType        state,
                                      SitText               *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  gunichar unichar;

  sit_text_reset_blink_time (self);
  sit_text_pend_cursor_blink (self);

  sit_text_selection_bubble_popup_unset (self);

  priv->text_handles_enabled = FALSE;
  sit_text_update_handles (self);

  if (keyval == GDK_KEY_Return ||
      keyval == GDK_KEY_KP_Enter ||
      keyval == GDK_KEY_ISO_Enter ||
      keyval == GDK_KEY_Escape)
    sit_text_reset_im_context (self);

  unichar = gdk_keyval_to_unicode (keyval);

  if (!priv->editable && unichar != 0)
    sit_widget_error_bell (SIT_WIDGET (self));

  sit_text_obscure_mouse_cursor (self);

  return FALSE;
}

static void
sit_text_focus_changed (SitEventControllerFocus *controller,
                        GParamSpec              *pspec,
                        SitWidget               *widget)
{
  SitText *self = SIT_TEXT (widget);
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  sit_widget_queue_draw (widget);

  if (sit_event_controller_focus_is_focus (controller))
    {
      sit_text_im_set_focus_in (self);
      sit_text_reset_blink_time (self);
      sit_text_check_cursor_blink (self);
      sit_text_update_primary_selection (self);
      if (priv->editable)
        sit_otp_focus_in (widget);
    }
  else /* Focus out */
    {
      sit_otp_focus_out (widget);
      sit_text_selection_bubble_popup_unset (self);

      priv->text_handles_enabled = FALSE;
      sit_text_update_handles (self);

      if (priv->editable)
        {
          sit_text_schedule_im_reset (self);
          sit_im_context_focus_out (priv->im_context);
        }

      if (priv->blink_tick)
        remove_blink_timeout (self);
    }
}

static gboolean
sit_text_grab_focus (SitWidget *widget)
{
  SitText *self = SIT_TEXT (widget);
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  gboolean select_on_focus;
  SitWidget *prev_focus;
  gboolean prev_focus_was_child;

  prev_focus = sit_root_get_focus (sit_widget_get_root (widget));
  prev_focus_was_child = prev_focus && sit_widget_is_ancestor (prev_focus, widget);

  if (!SIT_WIDGET_CLASS (sit_text_parent_class)->grab_focus (SIT_WIDGET (self)))
    return FALSE;

  if (priv->editable && !priv->in_click && !prev_focus_was_child)
    {
      g_object_get (sit_widget_get_settings (widget),
                    "gtk-entry-select-on-focus",
                    &select_on_focus,
                    NULL);

      if (select_on_focus)
        sit_text_set_selection_bounds (self, 0, -1);
    }

  return TRUE;
}

/**
 * sit_text_grab_focus_without_selecting:
 * @self: a text widget
 *
 * Causes the text widget to have the keyboard focus.
 *
 * It behaves like [method@Sit.Widget.grab_focus],
 * except that it does not select the contents of @self.
 *
 * You only want to call this on some special entries
 * which the user usually doesn't want to replace all
 * text in, such as search-as-you-type entries.
 *
 * Returns: true if focus is now inside @self
 */
gboolean
sit_text_grab_focus_without_selecting (SitText *self)
{
  g_return_val_if_fail (SIT_IS_TEXT (self), FALSE);

  return SIT_WIDGET_CLASS (sit_text_parent_class)->grab_focus (SIT_WIDGET (self));
}

static void
sit_text_direction_changed (SitWidget        *widget,
                            SitTextDirection  previous_dir)
{
  SitText *self = SIT_TEXT (widget);

  sit_text_recompute (self);

  SIT_WIDGET_CLASS (sit_text_parent_class)->direction_changed (widget, previous_dir);
}

static void
sit_text_state_flags_changed (SitWidget     *widget,
                              SitStateFlags  previous_state)
{
  SitText *self = SIT_TEXT (widget);
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  SitStateFlags state;

  state = sit_widget_get_state_flags (SIT_WIDGET (self));

  if (sit_widget_get_realized (widget))
    {
      set_text_cursor (widget);
      priv->mouse_cursor_obscured = FALSE;
    }

  if (!sit_widget_is_sensitive (widget))
    {
      /* Clear any selection */
      sit_text_set_selection_bounds (self, priv->current_pos, priv->current_pos);

      /* Stop blinking */
      remove_blink_timeout (self);
    }

  state &= ~SIT_STATE_FLAG_DROP_ACTIVE;
  if (priv->selection_node)
    sit_css_node_set_state (priv->selection_node, state);

  if (priv->block_cursor_node)
    sit_css_node_set_state (priv->block_cursor_node, state);

  sit_css_node_set_state (priv->undershoot_node[0], state);
  sit_css_node_set_state (priv->undershoot_node[1], state);

  sit_text_update_cached_style_values (self);

  sit_widget_queue_draw (widget);
}

/* SitEditable method implementations
 */
static void
sit_text_insert_text (SitText    *self,
                      const char *text,
                      int         length,
                      int        *position)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  int n_inserted;
  int n_chars;

  if (length == 0)
    return;

  n_chars = g_utf8_strlen (text, length);

  /*
   * The incoming text may a password or other secret. We make sure
   * not to copy it into temporary buffers.
   */
  if (priv->change_count == 0)
    sit_text_history_begin_irreversible_action (priv->history);
  begin_change (self);

  n_inserted = sit_entry_buffer_insert_text (get_buffer (self), *position, text, n_chars);

  end_change (self);
  if (priv->change_count == 0)
    sit_text_history_end_irreversible_action (priv->history);

  if (n_inserted != n_chars)
    sit_widget_error_bell (SIT_WIDGET (self));

  sit_accessible_text_update_contents (SIT_ACCESSIBLE_TEXT (self),
                                       SIT_ACCESSIBLE_TEXT_CONTENT_CHANGE_INSERT,
                                       *position,
                                       *position + n_inserted);

  *position += n_inserted;

  update_placeholder_visibility (self);
  if (priv->propagate_text_width)
    sit_widget_queue_resize (SIT_WIDGET (self));
}

static void
sit_text_delete_text (SitText *self,
                      int      start_pos,
                      int      end_pos)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (end_pos < 0)
    end_pos = sit_entry_buffer_get_length (get_buffer (self));

  if (start_pos == end_pos)
    return;

  sit_accessible_text_update_contents (SIT_ACCESSIBLE_TEXT (self),
                                       SIT_ACCESSIBLE_TEXT_CONTENT_CHANGE_REMOVE,
                                       start_pos,
                                       end_pos);

  if (priv->change_count == 0)
    sit_text_history_begin_irreversible_action (priv->history);
  begin_change (self);

  sit_entry_buffer_delete_text (get_buffer (self), start_pos, end_pos - start_pos);

  end_change (self);
  if (priv->change_count == 0)
    sit_text_history_end_irreversible_action (priv->history);

  update_placeholder_visibility (self);
  if (priv->propagate_text_width)
    sit_widget_queue_resize (SIT_WIDGET (self));
}

static void
sit_text_delete_selection (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  int start_pos = MIN (priv->selection_bound, priv->current_pos);
  int end_pos = MAX (priv->selection_bound, priv->current_pos);

  sit_editable_delete_text (SIT_EDITABLE (self), start_pos, end_pos);
  sit_accessible_text_update_contents (SIT_ACCESSIBLE_TEXT (self),
                                       SIT_ACCESSIBLE_TEXT_CONTENT_CHANGE_REMOVE,
                                       start_pos, end_pos);
}

static void
sit_text_set_selection_bounds (SitText *self,
                               int      start,
                               int      end)
{
  guint length;

  length = sit_entry_buffer_get_length (get_buffer (self));
  if (start < 0)
    start = length;
  if (end < 0)
    end = length;

  sit_text_reset_im_context (self);

  sit_text_set_positions (self, MIN (end, length), MIN (start, length));
}

static gboolean
sit_text_get_selection_bounds (SitText *self,
                               int     *start,
                               int     *end)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  *start = priv->selection_bound;
  *end = priv->current_pos;

  return (priv->selection_bound != priv->current_pos);
}

static gunichar
find_invisible_char (SitWidget *widget)
{
  PangoLayout *layout;
  PangoAttrList *attr_list;
  int i;
  gunichar invisible_chars [] = {
    0x25cf, /* BLACK CIRCLE */
    0x2022, /* BULLET */
    0x2731, /* HEAVY ASTERISK */
    0x273a  /* SIXTEEN POINTED ASTERISK */
  };

  layout = sit_widget_create_pango_layout (widget, NULL);

  attr_list = pango_attr_list_new ();
  pango_attr_list_insert (attr_list, pango_attr_fallback_new (FALSE));

  pango_layout_set_attributes (layout, attr_list);
  pango_attr_list_unref (attr_list);

  for (i = 0; i < G_N_ELEMENTS (invisible_chars); i++)
    {
      char text[7] = { 0, };
      int len, count;

      len = g_unichar_to_utf8 (invisible_chars[i], text);
      pango_layout_set_text (layout, text, len);

      count = pango_layout_get_unknown_glyphs_count (layout);

      if (count == 0)
        {
          g_object_unref (layout);
          return invisible_chars[i];
        }
    }

  g_object_unref (layout);

  return '*';
}

static void
sit_text_update_cached_style_values (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (!priv->visible && !priv->invisible_char_set)
    {
      gunichar ch = find_invisible_char (SIT_WIDGET (self));

      if (priv->invisible_char != ch)
        {
          priv->invisible_char = ch;
          g_object_notify_by_pspec (G_OBJECT (self), text_props[PROP_INVISIBLE_CHAR]);
        }
    }
}

static void
sit_text_css_changed (SitWidget         *widget,
                      SitCssStyleChange *change)
{
  SitText *self = SIT_TEXT (widget);

  SIT_WIDGET_CLASS (sit_text_parent_class)->css_changed (widget, change);

  sit_text_update_cached_style_values (self);

  if (sit_css_style_change_affects (change, SIT_CSS_AFFECTS_TEXT |
                                            SIT_CSS_AFFECTS_BACKGROUND |
                                            SIT_CSS_AFFECTS_CONTENT))
    sit_widget_queue_draw (widget);

  if (sit_css_style_change_affects (change, SIT_CSS_AFFECTS_TEXT_ATTRS))
    sit_text_recompute (self);
}

static void
sit_text_password_hint_free (SitTextPasswordHint *password_hint)
{
  if (password_hint->source_id)
    g_source_remove (password_hint->source_id);

  g_free (password_hint);
}


static gboolean
sit_text_remove_password_hint (gpointer data)
{
  SitTextPasswordHint *password_hint = g_object_get_qdata (data, quark_password_hint);
  password_hint->position = -1;
  password_hint->source_id = 0;

  /* Force the string to be redrawn, but now without a visible character */
  sit_text_recompute (SIT_TEXT (data));

  return G_SOURCE_REMOVE;
}

static void
update_placeholder_visibility (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (priv->placeholder)
    sit_widget_set_child_visible (priv->placeholder,
                                  priv->preedit_length == 0 &&
                                  (priv->buffer == NULL ||
                                   sit_entry_buffer_get_length (priv->buffer) == 0));
}

/* SitEntryBuffer signal handlers
 */
static void
buffer_inserted_text (SitEntryBuffer *buffer,
                      guint           position,
                      const char     *chars,
                      guint           n_chars,
                      SitText        *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  guint password_hint_timeout;
  guint current_pos;
  int selection_bound;

  current_pos = priv->current_pos;
  if (current_pos > position)
    current_pos += n_chars;

  selection_bound = priv->selection_bound;
  if (selection_bound > position)
    selection_bound += n_chars;

  sit_text_set_positions (self, current_pos, selection_bound);
  sit_text_recompute (self);

  sit_text_history_text_inserted (priv->history, position, chars, -1);

  /* Calculate the password hint if it needs to be displayed. */
  if (n_chars == 1 && !priv->visible)
    {
      g_object_get (sit_widget_get_settings (SIT_WIDGET (self)),
                    "gtk-entry-password-hint-timeout", &password_hint_timeout,
                    NULL);

      if (password_hint_timeout > 0)
        {
          SitTextPasswordHint *password_hint = g_object_get_qdata (G_OBJECT (self),
                                                                    quark_password_hint);
          if (!password_hint)
            {
              password_hint = g_new0 (SitTextPasswordHint, 1);
              g_object_set_qdata_full (G_OBJECT (self), quark_password_hint, password_hint,
                                       (GDestroyNotify)sit_text_password_hint_free);
            }

          password_hint->position = position;
          if (password_hint->source_id)
            g_source_remove (password_hint->source_id);
          password_hint->source_id = g_timeout_add (password_hint_timeout,
                                                    (GSourceFunc)sit_text_remove_password_hint,
                                                    self);
          gdk_source_set_static_name_by_id (password_hint->source_id, "[gtk] sit_text_remove_password_hint");
        }
    }
}

static void
buffer_deleted_text (SitEntryBuffer *buffer,
                     guint           position,
                     guint           n_chars,
                     SitText        *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  guint end_pos = position + n_chars;

  if (sit_text_history_get_enabled (priv->history))
    {
      char *deleted_text;

      deleted_text = sit_editable_get_chars (SIT_EDITABLE (self),
                                             position,
                                             end_pos);
      sit_text_history_selection_changed (priv->history,
                                          priv->current_pos,
                                          priv->selection_bound);
      sit_text_history_text_deleted (priv->history,
                                     position,
                                     end_pos,
                                     deleted_text,
                                     -1);

      g_free (deleted_text);
    }
}

static void
buffer_deleted_text_after (SitEntryBuffer *buffer,
                           guint           position,
                           guint           n_chars,
                           SitText        *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  guint end_pos = position + n_chars;
  int selection_bound;
  guint current_pos;

  current_pos = priv->current_pos;
  if (current_pos > position)
    current_pos -= MIN (current_pos, end_pos) - position;

  selection_bound = priv->selection_bound;
  if (selection_bound > position)
    selection_bound -= MIN (selection_bound, end_pos) - position;

  sit_text_set_positions (self, current_pos, selection_bound);
  sit_text_recompute (self);

  /* We might have deleted the selection */
  sit_text_update_primary_selection (self);

  /* Disable the password hint if one exists. */
  if (!priv->visible)
    {
      SitTextPasswordHint *password_hint = g_object_get_qdata (G_OBJECT (self),
                                                                quark_password_hint);
      if (password_hint)
        {
          if (password_hint->source_id)
            g_source_remove (password_hint->source_id);
          password_hint->source_id = 0;
          password_hint->position = -1;
        }
    }
}

static void
buffer_notify_text (SitEntryBuffer *buffer,
                    GParamSpec     *spec,
                    SitText        *self)
{
  emit_changed (self);
  update_placeholder_visibility (self);
  g_object_notify (G_OBJECT (self), "text");
}

static void
buffer_notify_max_length (SitEntryBuffer *buffer,
                          GParamSpec     *spec,
                          SitText        *self)
{
  g_object_notify_by_pspec (G_OBJECT (self), text_props[PROP_MAX_LENGTH]);
}

static void
buffer_connect_signals (SitText *self)
{
  g_signal_connect (get_buffer (self), "inserted-text", G_CALLBACK (buffer_inserted_text), self);
  g_signal_connect (get_buffer (self), "deleted-text", G_CALLBACK (buffer_deleted_text), self);
  g_signal_connect_after (get_buffer (self), "deleted-text", G_CALLBACK (buffer_deleted_text_after), self);
  g_signal_connect (get_buffer (self), "notify::text", G_CALLBACK (buffer_notify_text), self);
  g_signal_connect (get_buffer (self), "notify::max-length", G_CALLBACK (buffer_notify_max_length), self);
}

static void
buffer_disconnect_signals (SitText *self)
{
  g_signal_handlers_disconnect_by_func (get_buffer (self), buffer_inserted_text, self);
  g_signal_handlers_disconnect_by_func (get_buffer (self), buffer_deleted_text, self);
  g_signal_handlers_disconnect_by_func (get_buffer (self), buffer_deleted_text_after, self);
  g_signal_handlers_disconnect_by_func (get_buffer (self), buffer_notify_text, self);
  g_signal_handlers_disconnect_by_func (get_buffer (self), buffer_notify_max_length, self);
}

/* Compute the X position for an offset that corresponds to the "more important
 * cursor position for that offset. We use this when trying to guess to which
 * end of the selection we should go to when the user hits the left or
 * right arrow key.
 */
static int
get_better_cursor_x (SitText *self,
                     int      offset)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  GdkSeat *seat;
  GdkDevice *keyboard = NULL;
  PangoDirection direction = PANGO_DIRECTION_LTR;
  gboolean split_cursor;
  PangoLayout *layout = sit_text_ensure_layout (self, TRUE);
  const char *text = pango_layout_get_text (layout);
  int index = g_utf8_offset_to_pointer (text, offset) - text;
  PangoRectangle strong_pos, weak_pos;

  seat = gdk_display_get_default_seat (sit_widget_get_display (SIT_WIDGET (self)));
  if (seat)
    keyboard = gdk_seat_get_keyboard (seat);
  if (keyboard)
    direction = gdk_device_get_direction (keyboard);

  g_object_get (sit_widget_get_settings (SIT_WIDGET (self)),
                "gtk-split-cursor", &split_cursor,
                NULL);

  pango_layout_get_cursor_pos (layout, index, &strong_pos, &weak_pos);

  if (split_cursor)
    return strong_pos.x / PANGO_SCALE;
  else
    return (direction == priv->resolved_dir) ? strong_pos.x / PANGO_SCALE : weak_pos.x / PANGO_SCALE;
}

static void
selection_style_changed_cb (SitCssNode        *node,
                            SitCssStyleChange *change,
                            SitText           *self)
{
  if (sit_css_style_change_affects (change, SIT_CSS_AFFECTS_REDRAW))
    sit_widget_queue_draw (SIT_WIDGET (self));
}

static void
sit_text_move_cursor (SitText         *self,
                      SitMovementStep  step,
                      int              count,
                      gboolean         extend_selection)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  int new_pos = priv->current_pos;

  if (priv->current_pos != priv->selection_bound && !extend_selection)
    {
      /* If we have a current selection and aren't extending it, move to the
       * start/or end of the selection as appropriate
       */
      switch (step)
        {
        case SIT_MOVEMENT_VISUAL_POSITIONS:
          {
            int current_x = get_better_cursor_x (self, priv->current_pos);
            int bound_x = get_better_cursor_x (self, priv->selection_bound);

            if (count <= 0)
              new_pos = current_x < bound_x ? priv->current_pos : priv->selection_bound;
            else
              new_pos = current_x > bound_x ? priv->current_pos : priv->selection_bound;
          }
          break;

        case SIT_MOVEMENT_WORDS:
          if (priv->resolved_dir == PANGO_DIRECTION_RTL)
            count *= -1;
          G_GNUC_FALLTHROUGH;

        case SIT_MOVEMENT_LOGICAL_POSITIONS:
          if (count < 0)
            new_pos = MIN (priv->current_pos, priv->selection_bound);
          else
            new_pos = MAX (priv->current_pos, priv->selection_bound);

          break;

        case SIT_MOVEMENT_DISPLAY_LINE_ENDS:
        case SIT_MOVEMENT_PARAGRAPH_ENDS:
        case SIT_MOVEMENT_BUFFER_ENDS:
          new_pos = count < 0 ? 0 : sit_entry_buffer_get_length (get_buffer (self));
          break;

        case SIT_MOVEMENT_DISPLAY_LINES:
        case SIT_MOVEMENT_PARAGRAPHS:
        case SIT_MOVEMENT_PAGES:
        case SIT_MOVEMENT_HORIZONTAL_PAGES:
        default:
          break;
        }
    }
  else
    {
      switch (step)
        {
        case SIT_MOVEMENT_LOGICAL_POSITIONS:
          new_pos = sit_text_move_logically (self, new_pos, count);
          break;

        case SIT_MOVEMENT_VISUAL_POSITIONS:
          new_pos = sit_text_move_visually (self, new_pos, count);

          if (priv->current_pos == new_pos)
            {
              if (!extend_selection)
                {
                  if (!sit_widget_keynav_failed (SIT_WIDGET (self),
                                                 count > 0 ?
                                                 SIT_DIR_RIGHT : SIT_DIR_LEFT))
                    {
                      SitWidget *toplevel = SIT_WIDGET (sit_widget_get_root (SIT_WIDGET (self)));

                      if (toplevel)
                        sit_widget_child_focus (toplevel,
                                                count > 0 ?
                                                SIT_DIR_RIGHT : SIT_DIR_LEFT);
                    }
                }
              else
                {
                  sit_widget_error_bell (SIT_WIDGET (self));
                }
            }
          break;

        case SIT_MOVEMENT_WORDS:
          if (priv->resolved_dir == PANGO_DIRECTION_RTL)
            count *= -1;

          while (count > 0)
            {
              new_pos = sit_text_move_forward_word (self, new_pos, FALSE);
              count--;
            }

          while (count < 0)
            {
              new_pos = sit_text_move_backward_word (self, new_pos, FALSE);
              count++;
            }

          if (priv->current_pos == new_pos)
            sit_widget_error_bell (SIT_WIDGET (self));

          break;

        case SIT_MOVEMENT_DISPLAY_LINE_ENDS:
        case SIT_MOVEMENT_PARAGRAPH_ENDS:
        case SIT_MOVEMENT_BUFFER_ENDS:
          new_pos = count < 0 ? 0 : sit_entry_buffer_get_length (get_buffer (self));

          if (priv->current_pos == new_pos)
            sit_widget_error_bell (SIT_WIDGET (self));

          break;

        case SIT_MOVEMENT_DISPLAY_LINES:
        case SIT_MOVEMENT_PARAGRAPHS:
        case SIT_MOVEMENT_PAGES:
        case SIT_MOVEMENT_HORIZONTAL_PAGES:
        default:
          break;
        }
    }

  if (extend_selection)
    sit_text_set_selection_bounds (self, priv->selection_bound, new_pos);
  else
    sit_text_set_selection_bounds (self, new_pos, new_pos);

  sit_text_pend_cursor_blink (self);

  priv->need_im_reset = TRUE;
  sit_text_reset_im_context (self);
}

static void
sit_text_insert_at_cursor (SitText    *self,
                           const char *str)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  int pos = priv->current_pos;

  if (priv->editable)
    {
      begin_change (self);
      sit_text_reset_im_context (self);
      sit_editable_insert_text (SIT_EDITABLE (self), str, -1, &pos);
      sit_accessible_text_update_contents (SIT_ACCESSIBLE_TEXT (self),
                                           SIT_ACCESSIBLE_TEXT_CONTENT_CHANGE_INSERT,
                                           pos,
                                           pos + g_utf8_strlen (str, -1));
      sit_text_set_selection_bounds (self, pos, pos);
      end_change (self);
    }
}

static void
sit_text_delete_from_cursor (SitText       *self,
                             SitDeleteType  type,
                             int            count)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  int start_pos = priv->current_pos;
  int end_pos = priv->current_pos;
  int old_n_bytes = sit_entry_buffer_get_bytes (get_buffer (self));

  if (!priv->editable)
    {
      sit_widget_error_bell (SIT_WIDGET (self));
      return;
    }

  begin_change (self);

  if (priv->selection_bound != priv->current_pos)
    {
      sit_text_delete_selection (self);
      sit_text_schedule_im_reset (self);
      sit_text_reset_im_context (self);
      goto done;
    }

  switch (type)
    {
    case SIT_DELETE_CHARS:
      end_pos = sit_text_move_logically (self, priv->current_pos, count);
      sit_editable_delete_text (SIT_EDITABLE (self), MIN (start_pos, end_pos), MAX (start_pos, end_pos));
      break;

    case SIT_DELETE_WORDS:
      if (count < 0)
        {
          /* Move to end of current word, or if not on a word, end of previous word */
          end_pos = sit_text_move_backward_word (self, end_pos, FALSE);
          end_pos = sit_text_move_forward_word (self, end_pos, FALSE);
        }
      else if (count > 0)
        {
          /* Move to beginning of current word, or if not on a word, beginning of next word */
          start_pos = sit_text_move_forward_word (self, start_pos, FALSE);
          start_pos = sit_text_move_backward_word (self, start_pos, FALSE);
        }
      G_GNUC_FALLTHROUGH;
    case SIT_DELETE_WORD_ENDS:
      while (count < 0)
        {
          start_pos = sit_text_move_backward_word (self, start_pos, FALSE);
          count++;
        }

      while (count > 0)
        {
          end_pos = sit_text_move_forward_word (self, end_pos, FALSE);
          count--;
        }

      sit_editable_delete_text (SIT_EDITABLE (self), start_pos, end_pos);
      break;

    case SIT_DELETE_DISPLAY_LINE_ENDS:
    case SIT_DELETE_PARAGRAPH_ENDS:
      if (count < 0)
        sit_editable_delete_text (SIT_EDITABLE (self), 0, priv->current_pos);
      else
        sit_editable_delete_text (SIT_EDITABLE (self), priv->current_pos, -1);
      break;

    case SIT_DELETE_DISPLAY_LINES:
    case SIT_DELETE_PARAGRAPHS:
      sit_editable_delete_text (SIT_EDITABLE (self), 0, -1);
      break;

    case SIT_DELETE_WHITESPACE:
      sit_text_delete_whitespace (self);
      break;

    default:
      break;
    }

  if (sit_entry_buffer_get_bytes (get_buffer (self)) == old_n_bytes)
    sit_widget_error_bell (SIT_WIDGET (self));
  else
    {
      sit_text_schedule_im_reset (self);
      sit_text_reset_im_context (self);
    }

done:
  end_change (self);
  sit_text_pend_cursor_blink (self);
}

static void
sit_text_backspace (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  int prev_pos;

  if (!priv->editable)
    {
      sit_widget_error_bell (SIT_WIDGET (self));
      return;
    }

  begin_change (self);

  if (priv->selection_bound != priv->current_pos)
    {
      sit_text_delete_selection (self);
      sit_text_schedule_im_reset (self);
      sit_text_reset_im_context (self);
      goto done;
    }

  prev_pos = sit_text_move_logically (self, priv->current_pos, -1);

  if (prev_pos < priv->current_pos)
    {
      PangoLayout *layout = sit_text_ensure_layout (self, FALSE);
      const PangoLogAttr *log_attrs;
      int n_attrs;

      log_attrs = pango_layout_get_log_attrs_readonly (layout, &n_attrs);

      /* Deleting parts of characters */
      if (log_attrs[priv->current_pos].backspace_deletes_character)
        {
          char *cluster_text;
          char *normalized_text;
          glong  len;

          cluster_text = sit_text_get_display_text (self, prev_pos, priv->current_pos);
          normalized_text = g_utf8_normalize (cluster_text,
                                              strlen (cluster_text),
                                              G_NORMALIZE_NFD);
          len = g_utf8_strlen (normalized_text, -1);

          sit_editable_delete_text (SIT_EDITABLE (self), prev_pos, priv->current_pos);
          if (len > 1)
            {
              int pos = priv->current_pos;

              sit_editable_insert_text (SIT_EDITABLE (self), normalized_text,
                                        g_utf8_offset_to_pointer (normalized_text, len - 1) - normalized_text,
                                        &pos);
              sit_accessible_text_update_contents (SIT_ACCESSIBLE_TEXT (self),
                                                   SIT_ACCESSIBLE_TEXT_CONTENT_CHANGE_INSERT,
                                                   pos,
                                                   pos + len);
              sit_text_set_selection_bounds (self, pos, pos);
            }

          g_free (normalized_text);
          g_free (cluster_text);
        }
      else
        {
          sit_editable_delete_text (SIT_EDITABLE (self), prev_pos, priv->current_pos);
        }

      sit_text_schedule_im_reset (self);
      sit_text_reset_im_context (self);
    }
  else
    {
      sit_widget_error_bell (SIT_WIDGET (self));
    }

done:
  end_change (self);
  sit_text_pend_cursor_blink (self);
}

static void
sit_text_copy_clipboard (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (priv->selection_bound != priv->current_pos)
    {
      char *str;

      if (!priv->visible)
        {
          sit_widget_error_bell (SIT_WIDGET (self));
          return;
        }

      if (priv->selection_bound < priv->current_pos)
        str = sit_text_get_display_text (self, priv->selection_bound, priv->current_pos);
      else
        str = sit_text_get_display_text (self, priv->current_pos, priv->selection_bound);

      gdk_clipboard_set_text (sit_widget_get_clipboard (SIT_WIDGET (self)), str);
      g_free (str);
    }
}

static void
sit_text_cut_clipboard (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (!priv->visible)
    {
      sit_widget_error_bell (SIT_WIDGET (self));
      return;
    }

  sit_text_copy_clipboard (self);

  if (priv->editable)
    {
      if (priv->selection_bound != priv->current_pos)
        {
          begin_change (self);
          sit_text_delete_selection (self);
          end_change (self);
        }
    }
  else
    {
      sit_widget_error_bell (SIT_WIDGET (self));
    }

  sit_text_selection_bubble_popup_unset (self);

  sit_text_update_handles (self);
}

static void
sit_text_paste_clipboard (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (priv->editable)
    {
      begin_change (self);
      sit_text_paste (self, sit_widget_get_clipboard (SIT_WIDGET (self)));
      end_change (self);
    }
  else
    {
      sit_widget_error_bell (SIT_WIDGET (self));
    }

  sit_text_update_handles (self);
}

static void
sit_text_delete_cb (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (priv->editable)
    {
      if (priv->selection_bound != priv->current_pos)
        sit_text_delete_selection (self);
    }
}

static void
sit_text_toggle_overwrite (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  priv->overwrite_mode = !priv->overwrite_mode;

  if (priv->overwrite_mode)
    {
      if (!priv->block_cursor_node)
        {
          SitCssNode *widget_node = sit_widget_get_css_node (SIT_WIDGET (self));

          priv->block_cursor_node = sit_css_node_new ();
          sit_css_node_set_name (priv->block_cursor_node, g_quark_from_static_string ("block-cursor"));
          sit_css_node_set_parent (priv->block_cursor_node, widget_node);
          sit_css_node_set_state (priv->block_cursor_node, sit_css_node_get_state (widget_node));
          g_object_unref (priv->block_cursor_node);
        }
    }
  else
    {
      if (priv->block_cursor_node)
        {
          sit_css_node_set_parent (priv->block_cursor_node, NULL);
          priv->block_cursor_node = NULL;
        }
    }

  sit_text_pend_cursor_blink (self);
  sit_widget_queue_draw (SIT_WIDGET (self));
}

static gboolean
sit_text_select_all (SitText *self)
{
  sit_text_select_line (self);
  return TRUE;
}

static void
sit_text_real_activate (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (priv->activates_default)
    sit_widget_activate_default (SIT_WIDGET (self));
}

/* IM Context Callbacks
 */

static void
sit_text_preedit_start_cb (SitIMContext *context,
                           SitText      *self)
{
  sit_text_delete_selection (self);
}

static void
sit_text_commit_cb (SitIMContext *context,
                    const char   *str,
                    SitText      *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (priv->editable)
    {
      sit_text_enter_text (self, str);
      sit_text_obscure_mouse_cursor (self);
    }
}

static void
sit_text_preedit_changed_cb (SitIMContext *context,
                             SitText      *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (priv->editable)
    {
      char *preedit_string;
      int cursor_pos;

      sit_text_obscure_mouse_cursor (self);

      sit_im_context_get_preedit_string (priv->im_context,
                                         &preedit_string, NULL,
                                         &cursor_pos);
      g_signal_emit (self, signals[PREEDIT_CHANGED], 0, preedit_string);
      priv->preedit_length = strlen (preedit_string);
      cursor_pos = CLAMP (cursor_pos, 0, g_utf8_strlen (preedit_string, -1));
      priv->preedit_cursor = cursor_pos;
      g_free (preedit_string);

      sit_text_recompute (self);
      update_placeholder_visibility (self);
    }
}

static gboolean
sit_text_retrieve_surrounding_cb (SitIMContext *context,
                                  SitText      *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  char *text;

  /* XXXX ??? does this even make sense when text is not visible? Should we return FALSE? */
  text = sit_text_get_display_text (self, 0, -1);
  sit_im_context_set_surrounding_with_selection (context, text, strlen (text), /* Length in bytes */
                                                 g_utf8_offset_to_pointer (text, priv->current_pos) - text,
                                                 g_utf8_offset_to_pointer (text, priv->selection_bound) - text);
  g_free (text);

  return TRUE;
}

static gboolean
sit_text_delete_surrounding_cb (SitIMContext *context,
                                int           offset,
                                int           n_chars,
                                SitText      *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (priv->editable)
    {
      sit_editable_delete_text (SIT_EDITABLE (self),
                                priv->current_pos + offset,
                                priv->current_pos + offset + n_chars);
    }

  return TRUE;
}

/* Internal functions
 */

/* Used for im_commit_cb and inserting Unicode chars */
void
sit_text_enter_text (SitText    *self,
                     const char *str)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  int tmp_pos;
  guint text_length;

  sit_text_history_begin_user_action (priv->history);
  begin_change (self);

  priv->need_im_reset = FALSE;

  if (priv->selection_bound != priv->current_pos)
    sit_text_delete_selection (self);
  else
    {
      if (priv->overwrite_mode)
        {
          text_length = sit_entry_buffer_get_length (get_buffer (self));
          if (priv->current_pos < text_length)
            sit_text_delete_from_cursor (self, SIT_DELETE_CHARS, 1);
        }
    }

  tmp_pos = priv->current_pos;
  /* We do not need to notify the accessible text contents change
   * here, the insert_text() call will take care of it
   */
  sit_editable_insert_text (SIT_EDITABLE (self), str, strlen (str), &tmp_pos);
  sit_text_set_selection_bounds (self, tmp_pos, tmp_pos);

  end_change (self);
  sit_text_history_end_user_action (priv->history);
}

/* All changes to priv->current_pos and priv->selection_bound
 * should go through this function.
 */
void
sit_text_set_positions (SitText *self,
                        int      current_pos,
                        int      selection_bound)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  gboolean changed = FALSE;

  g_object_freeze_notify (G_OBJECT (self));

  if (current_pos != -1 &&
      priv->current_pos != current_pos)
    {
      priv->current_pos = current_pos;
      changed = TRUE;

      g_object_notify (G_OBJECT (self), "cursor-position");
    }

  if (selection_bound != -1 &&
      priv->selection_bound != selection_bound)
    {
      priv->selection_bound = selection_bound;
      changed = TRUE;

      g_object_notify (G_OBJECT (self), "selection-bound");
    }

  g_object_thaw_notify (G_OBJECT (self));

  if (priv->current_pos != priv->selection_bound)
    {
      if (!priv->selection_node)
        {
          SitCssNode *widget_node = sit_widget_get_css_node (SIT_WIDGET (self));

          priv->selection_node = sit_css_node_new ();
          sit_css_node_set_name (priv->selection_node, g_quark_from_static_string ("selection"));
          sit_css_node_set_parent (priv->selection_node, widget_node);
          sit_css_node_set_state (priv->selection_node, sit_css_node_get_state (widget_node));
          g_signal_connect (priv->selection_node, "style-changed",
                            G_CALLBACK (selection_style_changed_cb), self);
          g_object_unref (priv->selection_node);
        }
    }
  else
    {
      if (priv->selection_node)
        {
          sit_css_node_set_parent (priv->selection_node, NULL);
          priv->selection_node = NULL;
        }
    }

  if (changed)
    {
      sit_text_update_clipboard_actions (self);
      sit_text_recompute (self);

      sit_text_update_primary_selection (self);
      sit_accessible_text_update_caret_position (SIT_ACCESSIBLE_TEXT (self));
      sit_accessible_text_update_selection_bound (SIT_ACCESSIBLE_TEXT (self));
    }
}

static void
sit_text_reset_layout (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (priv->cached_layout)
    {
      g_object_unref (priv->cached_layout);
      priv->cached_layout = NULL;
    }
}

static void
sit_text_recompute (SitText *self)
{
  sit_text_reset_layout (self);
  sit_widget_queue_draw (SIT_WIDGET (self));

  if (!sit_widget_get_mapped (SIT_WIDGET (self)))
    return;

  sit_text_check_cursor_blink (self);
  sit_text_adjust_scroll (self);
  update_im_cursor_location (self);
  sit_text_update_handles (self);
}

static void
update_resolved_dir (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (sit_widget_get_direction (SIT_WIDGET (self)) == SIT_TEXT_DIR_RTL)
    priv->resolved_dir = PANGO_DIRECTION_RTL;
  else
    priv->resolved_dir = PANGO_DIRECTION_LTR;
}

static PangoLayout *
sit_text_create_layout (SitText  *self,
                        gboolean  include_preedit)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  SitWidget *widget = SIT_WIDGET (self);
  PangoLayout *layout;
  PangoAttrList *tmp_attrs = NULL;
  char *preedit_string = NULL;
  int preedit_length = 0;
  PangoAttrList *preedit_attrs = NULL;
  char *display_text;
  guint n_bytes;

  layout = sit_widget_create_pango_layout (widget, NULL);
  pango_layout_set_single_paragraph_mode (layout, TRUE);

  tmp_attrs = sit_css_style_get_pango_attributes (sit_css_node_get_style (sit_widget_get_css_node (widget)));
  if (!tmp_attrs)
    tmp_attrs = pango_attr_list_new ();
  tmp_attrs = _sit_pango_attr_list_merge (tmp_attrs, priv->attrs);

  display_text = sit_text_get_display_text (self, 0, -1);

  n_bytes = strlen (display_text);

  if (include_preedit)
    {
      sit_im_context_get_preedit_string (priv->im_context,
                                         &preedit_string, &preedit_attrs, NULL);
      preedit_length = priv->preedit_length;
    }

  if (preedit_length)
    {
      GString *tmp_string = g_string_new (display_text);
      int pos;

      pos = g_utf8_offset_to_pointer (display_text, priv->current_pos) - display_text;
      g_string_insert (tmp_string, pos, preedit_string);
      pango_layout_set_text (layout, tmp_string->str, tmp_string->len);
      pango_attr_list_splice (tmp_attrs, preedit_attrs, pos, preedit_length);
      g_string_free (tmp_string, TRUE);
    }
  else
    {
      pango_layout_set_text (layout, display_text, n_bytes);
    }

  update_resolved_dir (self);

  pango_layout_set_attributes (layout, tmp_attrs);

  if (priv->tabs)
    pango_layout_set_tabs (layout, priv->tabs);

  g_free (preedit_string);
  g_free (display_text);

  pango_attr_list_unref (preedit_attrs);
  pango_attr_list_unref (tmp_attrs);

  return layout;
}

static PangoLayout *
sit_text_ensure_layout (SitText  *self,
                        gboolean  include_preedit)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (priv->preedit_length > 0 &&
      !include_preedit != !priv->cache_includes_preedit)
    sit_text_reset_layout (self);

  if (!priv->cached_layout)
    {
      priv->cached_layout = sit_text_create_layout (self, include_preedit);
      priv->cache_includes_preedit = include_preedit;
    }

  return priv->cached_layout;
}

static void
get_layout_position (SitText *self,
                     int     *x,
                     int     *y)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  const int text_height = sit_widget_get_height (SIT_WIDGET (self));
  PangoLayout *layout;
  PangoRectangle logical_rect;
  int y_pos, area_height;
  PangoLayoutLine *line;

  layout = sit_text_ensure_layout (self, TRUE);

  area_height = PANGO_SCALE * text_height;

  line = pango_layout_get_lines_readonly (layout)->data;
  pango_layout_line_get_extents (line, NULL, &logical_rect);

  /* Align primarily for locale's ascent/descent */
  if (priv->text_baseline < 0)
    y_pos = ((area_height - priv->ascent - priv->descent) / 2 +
             priv->ascent + logical_rect.y);
  else
    y_pos = PANGO_SCALE * priv->text_baseline - pango_layout_get_baseline (layout);

  /* Now see if we need to adjust to fit in actual drawn string */
  if (logical_rect.height > area_height)
    y_pos = (area_height - logical_rect.height) / 2;
  else if (y_pos < 0)
    y_pos = 0;
  else if (y_pos + logical_rect.height > area_height)
    y_pos = area_height - logical_rect.height;

  y_pos = y_pos / PANGO_SCALE;

  if (x)
    *x = - priv->scroll_offset;

  if (y)
    *y = y_pos;
}

#define GRAPHENE_RECT_FROM_RECT(_r) (GRAPHENE_RECT_INIT ((_r)->x, (_r)->y, (_r)->width, (_r)->height))

static void
sit_text_draw_text (SitText     *self,
                    SitSnapshot *snapshot)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  SitWidget *widget = SIT_WIDGET (self);
  SitCssStyle *style;
  PangoLayout *layout;
  int x, y;
  SitCssBoxes boxes;

  /* Nothing to display at all */
  if (sit_text_get_display_mode (self) == DISPLAY_BLANK)
    return;

  layout = sit_text_ensure_layout (self, TRUE);

  sit_text_get_layout_offsets (self, &x, &y);

  sit_css_boxes_init (&boxes, widget);
  sit_css_style_snapshot_layout (&boxes, snapshot, x, y, layout);

  if (priv->selection_bound != priv->current_pos)
    {
      const char *text = pango_layout_get_text (layout);
      int start_index = g_utf8_offset_to_pointer (text, priv->selection_bound) - text;
      int end_index = g_utf8_offset_to_pointer (text, priv->current_pos) - text;
      cairo_region_t *clip;
      cairo_rectangle_int_t clip_extents;
      int range[2];
      int width, height;

      width = sit_widget_get_width (widget);
      height = sit_widget_get_height (widget);

      range[0] = MIN (start_index, end_index);
      range[1] = MAX (start_index, end_index);

      style = sit_css_node_get_style (priv->selection_node);

      clip = gdk_pango_layout_get_clip_region (layout, x, y, range, 1);
      cairo_region_get_extents (clip, &clip_extents);

      sit_css_boxes_init_border_box (&boxes, style, 0, 0, width, height);
      sit_snapshot_push_clip (snapshot, &GRAPHENE_RECT_FROM_RECT (&clip_extents));
      sit_css_style_snapshot_background (&boxes, snapshot);
      sit_css_style_snapshot_layout (&boxes, snapshot, x, y, layout);
      sit_snapshot_pop (snapshot);

      cairo_region_destroy (clip);
    }
}

static void
sit_text_draw_cursor (SitText     *self,
                      SitSnapshot *snapshot,
                      CursorType   type)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  SitWidget *widget = SIT_WIDGET (self);
  SitCssStyle *style;
  PangoRectangle cursor_rect;
  int cursor_index;
  gboolean block_at_line_end;
  PangoLayout *layout;
  const char *text;
  int x, y;
  SitCssBoxes boxes;
  GdkDisplay *display;

  display = sit_widget_get_display (widget);

  layout = g_object_ref (sit_text_ensure_layout (self, TRUE));
  text = pango_layout_get_text (layout);
  sit_text_get_layout_offsets (self, &x, &y);

  if (type == CURSOR_DND)
    cursor_index = g_utf8_offset_to_pointer (text, priv->dnd_position) - text;
  else
    cursor_index = g_utf8_offset_to_pointer (text, priv->current_pos + priv->preedit_cursor) - text;

  if (!priv->overwrite_mode ||
      !_sit_text_util_get_block_cursor_location (layout,
                                                 cursor_index, &cursor_rect, &block_at_line_end))
    {
      sit_css_boxes_init (&boxes, widget);
      sit_css_style_snapshot_caret (&boxes, display, snapshot,
                                    x, y,
                                    layout, cursor_index, priv->resolved_dir);
    }
  else /* overwrite_mode */
    {
      int width = sit_widget_get_width (widget);
      int height = sit_widget_get_height (widget);
      graphene_rect_t bounds;

      bounds.origin.x = PANGO_PIXELS (cursor_rect.x) + x;
      bounds.origin.y = PANGO_PIXELS (cursor_rect.y) + y;
      bounds.size.width = PANGO_PIXELS (cursor_rect.width);
      bounds.size.height = PANGO_PIXELS (cursor_rect.height);

      style = sit_css_node_get_style (priv->block_cursor_node);
      sit_css_boxes_init_border_box (&boxes, style, 0, 0, width, height);
      sit_snapshot_push_clip (snapshot, &bounds);
      sit_css_style_snapshot_background (&boxes, snapshot);
      sit_css_style_snapshot_layout (&boxes, snapshot, x, y, layout);
      sit_snapshot_pop (snapshot);
    }

  g_object_unref (layout);
}

static void
sit_text_handle_dragged (SitTextHandle *handle,
                         int            x,
                         int            y,
                         SitText       *self)
{
  int cursor_pos, selection_bound_pos, tmp_pos, *old_pos;
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  sit_text_selection_bubble_popup_unset (self);

  cursor_pos = priv->current_pos;
  selection_bound_pos = priv->selection_bound;

  tmp_pos = sit_text_find_position (self, x + priv->scroll_offset);

  if (handle == priv->text_handles[TEXT_HANDLE_CURSOR])
    {
      /* Avoid running past the other handle in selection mode */
      if (tmp_pos >= selection_bound_pos &&
          sit_widget_is_visible (SIT_WIDGET (priv->text_handles[TEXT_HANDLE_SELECTION_BOUND])))
        {
          tmp_pos = selection_bound_pos - 1;
        }

      old_pos = &cursor_pos;
    }
  else if (handle == priv->text_handles[TEXT_HANDLE_SELECTION_BOUND])
    {
      /* Avoid running past the other handle */
      if (tmp_pos <= cursor_pos)
        tmp_pos = cursor_pos + 1;

      old_pos = &selection_bound_pos;
    }
  else
    g_assert_not_reached ();

  if (tmp_pos != *old_pos)
    {
      *old_pos = tmp_pos;

      if (handle == priv->text_handles[TEXT_HANDLE_CURSOR] &&
          !sit_widget_is_visible (SIT_WIDGET (priv->text_handles[TEXT_HANDLE_SELECTION_BOUND])))
        sit_text_set_positions (self, cursor_pos, cursor_pos);
      else
        sit_text_set_positions (self, cursor_pos, selection_bound_pos);

      if (handle == priv->text_handles[TEXT_HANDLE_CURSOR])
        priv->cursor_handle_dragged = TRUE;
      else if (handle == priv->text_handles[TEXT_HANDLE_SELECTION_BOUND])
        priv->selection_handle_dragged = TRUE;

      sit_text_update_handles (self);
    }

  sit_text_show_magnifier (self, x, y);
}

static void
sit_text_handle_drag_started (SitTextHandle *handle,
                              SitText       *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  priv->cursor_handle_dragged = FALSE;
  priv->selection_handle_dragged = FALSE;
}

static void
sit_text_handle_drag_finished (SitTextHandle *handle,
                               SitText       *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (!priv->cursor_handle_dragged && !priv->selection_handle_dragged)
    {
      SitSettings *settings;
      guint double_click_time;

      settings = sit_widget_get_settings (SIT_WIDGET (self));
      g_object_get (settings, "gtk-double-click-time", &double_click_time, NULL);
      if (g_get_monotonic_time() - priv->handle_place_time < double_click_time * 1000)
        {
          sit_text_select_word (self);
          sit_text_update_handles (self);
        }
      else
        sit_text_selection_bubble_popup_set (self);
    }

  if (priv->magnifier_popover)
    sit_popover_popdown (SIT_POPOVER (priv->magnifier_popover));
}

static void
sit_text_schedule_im_reset (SitText *self)
{
  SitTextPrivate *priv;

  priv = sit_text_get_instance_private (self);

  priv->need_im_reset = TRUE;
}

void
sit_text_reset_im_context (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  g_return_if_fail (SIT_IS_TEXT (self));

  if (priv->need_im_reset)
    {
      priv->need_im_reset = FALSE;
      sit_im_context_reset (priv->im_context);
    }
}

static int
sit_text_find_position (SitText *self,
                        int      x)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  PangoLayout *layout;
  PangoLayoutLine *line;
  int index;
  int pos;
  int trailing;
  const char *text;
  int cursor_index;

  layout = sit_text_ensure_layout (self, TRUE);
  text = pango_layout_get_text (layout);
  cursor_index = g_utf8_offset_to_pointer (text, priv->current_pos) - text;

  line = pango_layout_get_lines_readonly (layout)->data;
  pango_layout_line_x_to_index (line, x * PANGO_SCALE, &index, &trailing);

  if (index >= cursor_index && priv->preedit_length)
    {
      if (index >= cursor_index + priv->preedit_length)
        index -= priv->preedit_length;
      else
        {
          index = cursor_index;
          trailing = 0;
        }
    }

  pos = g_utf8_pointer_to_offset (text, text + index);
  pos += trailing;

  return pos;
}

static void
sit_text_get_caret_locations (SitText        *self,
                              PangoRectangle *strong,
                              PangoRectangle *weak)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  DisplayMode mode = sit_text_get_display_mode (self);

  if (mode == DISPLAY_BLANK)
    {
      if (strong)
        {
          strong->x = 0;
          strong->width = 0;
        }

      if (weak)
        {
          weak->x = 0;
          weak->width = 0;
        }
    }
  else
    {
      PangoLayout *layout = sit_text_ensure_layout (self, TRUE);
      const char *text = pango_layout_get_text (layout);
      int index;

      index = g_utf8_offset_to_pointer (text, priv->current_pos + priv->preedit_cursor) - text;

      pango_layout_get_caret_pos (layout, index, strong, weak);

      if (strong)
        pango_extents_to_pixels (strong, NULL);

      if (weak)
        pango_extents_to_pixels (weak, NULL);
    }
}

static void
sit_text_get_cursor_locations (SitText   *self,
                               int       *strong_x,
                               int       *weak_x)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  DisplayMode mode = sit_text_get_display_mode (self);

  /* Nothing to display at all, so no cursor is relevant */
  if (mode == DISPLAY_BLANK)
    {
      if (strong_x)
        *strong_x = 0;

      if (weak_x)
        *weak_x = 0;
    }
  else
    {
      PangoLayout *layout = sit_text_ensure_layout (self, TRUE);
      const char *text = pango_layout_get_text (layout);
      PangoRectangle strong_pos, weak_pos;
      int index;

      index = g_utf8_offset_to_pointer (text, priv->current_pos + priv->preedit_cursor) - text;

      pango_layout_get_cursor_pos (layout, index, &strong_pos, &weak_pos);

      if (strong_x)
        *strong_x = strong_pos.x / PANGO_SCALE;

      if (weak_x)
        *weak_x = weak_pos.x / PANGO_SCALE;
    }
}

static gboolean
sit_text_get_is_selection_handle_dragged (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  SitTextHandle *handle;

  if (priv->current_pos >= priv->selection_bound)
    handle = priv->text_handles[TEXT_HANDLE_CURSOR];
  else
    handle = priv->text_handles[TEXT_HANDLE_SELECTION_BOUND];

  return handle && sit_text_handle_get_is_dragged (handle);
}

static void
sit_text_get_scroll_limits (SitText *self,
                            int     *min_offset,
                            int     *max_offset)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  float xalign;
  PangoLayout *layout;
  PangoLayoutLine *line;
  PangoRectangle logical_rect;
  int text_width, width;

  layout = sit_text_ensure_layout (self, TRUE);
  line = pango_layout_get_lines_readonly (layout)->data;

  pango_layout_line_get_extents (line, NULL, &logical_rect);

  /* Display as much text as we can */

  if (priv->resolved_dir == PANGO_DIRECTION_LTR)
      xalign = priv->xalign;
  else
      xalign = 1.0 - priv->xalign;

  text_width = PANGO_PIXELS(logical_rect.width);
  width = sit_widget_get_width (SIT_WIDGET (self));

  if (text_width > width)
    {
      *min_offset = 0;
      *max_offset = text_width - width;
    }
  else
    {
      *min_offset = (text_width - width) * xalign;
      *max_offset = *min_offset;
    }
}

static void
sit_text_adjust_scroll (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  const int text_width = sit_widget_get_width (SIT_WIDGET (self));
  int min_offset, max_offset;
  PangoRectangle strong, weak;

  if (!sit_widget_get_realized (SIT_WIDGET (self)))
    return;

  sit_text_get_scroll_limits (self, &min_offset, &max_offset);

  priv->scroll_offset = CLAMP (priv->scroll_offset, min_offset, max_offset);

  if (sit_text_get_is_selection_handle_dragged (self))
    {
      /* The text handle corresponding to the selection bound is
       * being dragged, ensure it stays onscreen even if we scroll
       * cursors away, this is so both handles can cause content
       * to scroll.
       */
      strong.x = weak.x = sit_text_get_selection_bound_location (self);
      strong.width = weak.width = 1;
    }
  else
    {
      /* And make sure cursors are on screen.
       *
       * We always make sure that the strong cursor is on screen, and
       * put the weak cursor on screen if possible.
       */
      sit_text_get_caret_locations (self, &strong, &weak);
    }

  if (strong.x - priv->scroll_offset < 0)
    {
      priv->scroll_offset = strong.x;
    }
  else if (strong.x + strong.width - priv->scroll_offset > text_width)
    {
      priv->scroll_offset = strong.x + strong.width - text_width;
    }

  if (weak.x - priv->scroll_offset < 0 &&
      strong.x + strong.width - weak.x <= text_width)
    {
      priv->scroll_offset = weak.x;
    }
  else if (weak.x + weak.width - priv->scroll_offset > text_width &&
           weak.x + weak.width - strong.x <= text_width)
    {
      priv->scroll_offset = weak.x + weak.width - text_width;
    }

  g_object_notify_by_pspec (G_OBJECT (self), text_props[PROP_SCROLL_OFFSET]);

  sit_text_update_handles (self);
}

static int
sit_text_move_visually (SitText *self,
                        int      start,
                        int      count)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  int index;
  PangoLayout *layout = sit_text_ensure_layout (self, FALSE);
  const char *text;
  gboolean split_cursor;
  gboolean strong;

  text = pango_layout_get_text (layout);

  index = g_utf8_offset_to_pointer (text, start) - text;


  g_object_get (sit_widget_get_settings (SIT_WIDGET (self)),
                "gtk-split-cursor", &split_cursor,
                NULL);

  if (split_cursor)
    strong = TRUE;
  else
    {
      GdkDisplay *display;
      GdkSeat *seat;
      GdkDevice *keyboard = NULL;
      PangoDirection direction = PANGO_DIRECTION_LTR;

      display = sit_widget_get_display (SIT_WIDGET (self));
      seat = gdk_display_get_default_seat (display);
      if (seat)
        keyboard = gdk_seat_get_keyboard (seat);
      if (keyboard)
        direction = gdk_device_get_direction (keyboard);

      strong = direction == priv->resolved_dir;
    }

  while (count != 0)
    {
      int new_index, new_trailing;

      if (count > 0)
        {
          pango_layout_move_cursor_visually (layout, strong, index, 0, 1, &new_index, &new_trailing);
          count--;
        }
      else
        {
          pango_layout_move_cursor_visually (layout, strong, index, 0, -1, &new_index, &new_trailing);
          count++;
        }

      if (new_index < 0)
        index = 0;
      else if (new_index != G_MAXINT)
        index = new_index;

      while (new_trailing--)
        index = g_utf8_next_char (text + index) - text;
    }

  return g_utf8_pointer_to_offset (text, text + index);
}

static int
sit_text_move_logically (SitText *self,
                         int      start,
                         int      count)
{
  int new_pos = start;
  guint length;

  length = sit_entry_buffer_get_length (get_buffer (self));

  /* Prevent any leak of information */
  if (sit_text_get_display_mode (self) != DISPLAY_NORMAL)
    {
      new_pos = CLAMP (start + count, 0, length);
    }
  else
    {
      PangoLayout *layout = sit_text_ensure_layout (self, FALSE);
      const PangoLogAttr *log_attrs;
      int n_attrs;

      log_attrs = pango_layout_get_log_attrs_readonly (layout, &n_attrs);

      while (count > 0 && new_pos < length)
        {
          do
            new_pos++;
          while (new_pos < length && !log_attrs[new_pos].is_cursor_position);

          count--;
        }
      while (count < 0 && new_pos > 0)
        {
          do
            new_pos--;
          while (new_pos > 0 && !log_attrs[new_pos].is_cursor_position);

          count++;
        }
    }

  return new_pos;
}

static int
sit_text_move_forward_word (SitText  *self,
                            int       start,
                            gboolean  allow_whitespace)
{
  int new_pos = start;
  guint length;

  length = sit_entry_buffer_get_length (get_buffer (self));

  /* Prevent any leak of information */
  if (sit_text_get_display_mode (self) != DISPLAY_NORMAL)
    {
      new_pos = length;
    }
  else if (new_pos < length)
    {
      PangoLayout *layout = sit_text_ensure_layout (self, FALSE);
      const PangoLogAttr *log_attrs;
      int n_attrs;

      log_attrs = pango_layout_get_log_attrs_readonly (layout, &n_attrs);

      /* Find the next word boundary */
      new_pos++;
      while (new_pos < n_attrs - 1 && !(log_attrs[new_pos].is_word_end ||
                                        (log_attrs[new_pos].is_word_start && allow_whitespace)))
        new_pos++;
    }

  return new_pos;
}


static int
sit_text_move_backward_word (SitText  *self,
                             int       start,
                             gboolean  allow_whitespace)
{
  int new_pos = start;

  /* Prevent any leak of information */
  if (sit_text_get_display_mode (self) != DISPLAY_NORMAL)
    {
      new_pos = 0;
    }
  else if (start > 0)
    {
      PangoLayout *layout = sit_text_ensure_layout (self, FALSE);
      const PangoLogAttr *log_attrs;
      int n_attrs;

      log_attrs = pango_layout_get_log_attrs_readonly (layout, &n_attrs);

      new_pos = start - 1;

      /* Find the previous word boundary */
      while (new_pos > 0 && !(log_attrs[new_pos].is_word_start ||
                              (log_attrs[new_pos].is_word_end && allow_whitespace)))
        new_pos--;
    }

  return new_pos;
}

static void
sit_text_delete_whitespace (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  PangoLayout *layout = sit_text_ensure_layout (self, FALSE);
  const PangoLogAttr *log_attrs;
  int n_attrs;
  int start, end;

  log_attrs = pango_layout_get_log_attrs_readonly (layout, &n_attrs);

  start = end = priv->current_pos;

  while (start > 0 && log_attrs[start-1].is_white)
    start--;

  while (end < n_attrs && log_attrs[end].is_white)
    end++;

  if (start != end)
    sit_editable_delete_text (SIT_EDITABLE (self), start, end);
}


static void
sit_text_select_word (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  int start_pos = sit_text_move_backward_word (self, priv->current_pos, TRUE);
  int end_pos = sit_text_move_forward_word (self, priv->current_pos, TRUE);

  sit_text_set_selection_bounds (self, start_pos, end_pos);
}

static void
sit_text_select_line (SitText *self)
{
  sit_text_set_selection_bounds (self, 0, -1);
}

static int
truncate_multiline (const char *text)
{
  int length;

  for (length = 0;
       text[length] && text[length] != '\n' && text[length] != '\r';
       length++);

  return length;
}

static void
paste_received (GObject      *clipboard,
                GAsyncResult *result,
                gpointer      data)
{
  SitText *self = SIT_TEXT (data);
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  char *text;
  int pos, start, end;
  int length = -1;

  text = gdk_clipboard_read_text_finish (GDK_CLIPBOARD (clipboard), result, NULL);
  if (text == NULL)
    {
      sit_widget_error_bell (SIT_WIDGET (self));
      return;
    }

  if (priv->insert_pos >= 0)
    {
      pos = priv->insert_pos;
      start = priv->selection_bound;
      end = priv->current_pos;
      if (!((start <= pos && pos <= end) || (end <= pos && pos <= start)))
        sit_text_set_selection_bounds (self, pos, pos);
      priv->insert_pos = -1;
    }

  if (priv->truncate_multiline)
    length = truncate_multiline (text);
  else
    length = strlen (text);

  begin_change (self);
  if (priv->selection_bound != priv->current_pos)
    sit_text_delete_selection (self);

  pos = priv->current_pos;
  sit_editable_insert_text (SIT_EDITABLE (self), text, length, &pos);
  sit_accessible_text_update_contents (SIT_ACCESSIBLE_TEXT (self),
                                       SIT_ACCESSIBLE_TEXT_CONTENT_CHANGE_INSERT,
                                       pos, pos + length);
  sit_text_set_selection_bounds (self, pos, pos);
  end_change (self);

  g_free (text);
  g_object_unref (self);
}

static void
sit_text_paste (SitText      *self,
                GdkClipboard *clipboard)
{
  gdk_clipboard_read_text_async (clipboard, NULL, paste_received, g_object_ref (self));
}

static void
sit_text_update_primary_selection (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  GdkClipboard *clipboard;

  if (!sit_widget_get_realized (SIT_WIDGET (self)))
    return;

  if (!sit_widget_has_focus (SIT_WIDGET (self)))
    return;

  clipboard = sit_widget_get_primary_clipboard (SIT_WIDGET (self));

  if (priv->selection_bound != priv->current_pos)
    {
      gdk_clipboard_set_content (clipboard, priv->selection_content);
    }
  else
    {
      if (gdk_clipboard_get_content (clipboard) == priv->selection_content)
        gdk_clipboard_set_content (clipboard, NULL);
    }
}

/* Public API
 */

/**
 * sit_text_new:
 *
 * Creates a new `SitText`.
 *
 * Returns: the new `SitText`
 */
SitWidget *
sit_text_new (void)
{
  return g_object_new (SIT_TYPE_TEXT, NULL);
}

/**
 * sit_text_new_with_buffer:
 * @buffer: the buffer to use
 *
 * Creates a new `SitText` with the specified buffer.
 *
 * Returns: a new `SitText`
 */
SitWidget *
sit_text_new_with_buffer (SitEntryBuffer *buffer)
{
  g_return_val_if_fail (SIT_IS_ENTRY_BUFFER (buffer), NULL);

  return g_object_new (SIT_TYPE_TEXT, "buffer", buffer, NULL);
}

static SitEntryBuffer *
get_buffer (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (priv->buffer == NULL)
    {
      SitEntryBuffer *buffer;
      buffer = sit_entry_buffer_new (NULL, 0);
      sit_text_set_buffer (self, buffer);
      g_object_unref (buffer);
    }

  return priv->buffer;
}

/**
 * sit_text_get_buffer:
 * @self: a text widget
 *
 * Get the entry buffer object which holds the text for
 * this widget.
 *
 * Returns: (transfer none): the entry buffer object
 */
SitEntryBuffer *
sit_text_get_buffer (SitText *self)
{
  g_return_val_if_fail (SIT_IS_TEXT (self), NULL);

  return get_buffer (self);
}

/**
 * sit_text_set_buffer:
 * @self: a text widget
 * @buffer: an entry buffer object
 *
 * Set the entry buffer object which holds the text for
 * this widget.
 */
void
sit_text_set_buffer (SitText        *self,
                     SitEntryBuffer *buffer)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  GObject *obj;
  gboolean had_buffer = FALSE;
  guint old_length = 0;
  guint new_length = 0;

  g_return_if_fail (SIT_IS_TEXT (self));

  if (buffer)
    {
      g_return_if_fail (SIT_IS_ENTRY_BUFFER (buffer));
      g_object_ref (buffer);
    }

  if (priv->buffer)
    {
      had_buffer = TRUE;
      old_length = sit_entry_buffer_get_length (priv->buffer);
      buffer_disconnect_signals (self);
      g_object_unref (priv->buffer);
    }

  priv->buffer = buffer;

  if (priv->buffer)
    {
      new_length = sit_entry_buffer_get_length (priv->buffer);
      buffer_connect_signals (self);
    }

  update_placeholder_visibility (self);

  obj = G_OBJECT (self);
  g_object_freeze_notify (obj);
  g_object_notify_by_pspec (obj, text_props[PROP_BUFFER]);
  g_object_notify_by_pspec (obj, text_props[PROP_MAX_LENGTH]);
  if (old_length != 0 || new_length != 0)
    g_object_notify (obj, "text");

  if (had_buffer)
    {
      sit_text_set_selection_bounds (self, 0, 0);
      sit_text_recompute (self);
    }

  g_object_thaw_notify (obj);
}

static void
sit_text_set_editable (SitText  *self,
                       gboolean  is_editable)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (is_editable != priv->editable)
    {
      SitWidget *widget = SIT_WIDGET (self);

      if (!is_editable)
        {
          sit_text_reset_im_context (self);
          if (sit_widget_has_focus (widget))
            sit_im_context_focus_out (priv->im_context);

          priv->preedit_length = 0;
          priv->preedit_cursor = 0;

          sit_widget_remove_css_class (SIT_WIDGET (self), "read-only");
        }
      else
        {
          sit_widget_add_css_class (SIT_WIDGET (self), "read-only");
        }

      priv->editable = is_editable;

      if (is_editable && sit_widget_has_focus (widget))
        sit_im_context_focus_in (priv->im_context);

      sit_event_controller_key_set_im_context (SIT_EVENT_CONTROLLER_KEY (priv->key_controller),
                                               is_editable ? priv->im_context : NULL);

      sit_text_update_history (self);
      sit_text_update_clipboard_actions (self);
      sit_text_update_emoji_action (self);
      sit_text_update_clear_action (self);

      sit_accessible_update_property (SIT_ACCESSIBLE (self),
                                      SIT_ACCESSIBLE_PROPERTY_READ_ONLY, !priv->editable,
                                      -1);

      g_object_notify (G_OBJECT (self), "editable");
    }
}

static void
sit_text_set_text (SitText     *self,
                   const char *text)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  int tmp_pos;

  g_return_if_fail (SIT_IS_TEXT (self));
  g_return_if_fail (text != NULL);

  /* Actually setting the text will affect the cursor and selection;
   * if the contents don't actually change, this will look odd to the user.
   */
  if (strcmp (sit_entry_buffer_get_text (get_buffer (self)), text) == 0)
    return;

  sit_text_history_begin_irreversible_action (priv->history);

  begin_change (self);
  sit_editable_delete_text (SIT_EDITABLE (self), 0, -1);
  sit_accessible_text_update_contents (SIT_ACCESSIBLE_TEXT (self),
                                       SIT_ACCESSIBLE_TEXT_CONTENT_CHANGE_REMOVE,
                                       0, G_MAXUINT);
  tmp_pos = 0;
  sit_editable_insert_text (SIT_EDITABLE (self), text, strlen (text), &tmp_pos);
  sit_accessible_text_update_contents (SIT_ACCESSIBLE_TEXT (self),
                                       SIT_ACCESSIBLE_TEXT_CONTENT_CHANGE_INSERT,
                                       tmp_pos, tmp_pos + g_utf8_strlen (text, -1));
  end_change (self);

  sit_text_history_end_irreversible_action (priv->history);
}

/**
 * sit_text_set_visibility:
 * @self: a text widget
 * @visible: true if the contents of the text widget are displayed
 *   as plain text
 *
 * Sets whether the contents of the text widget are visible or not.
 *
 * When visibility is set to false, characters are displayed
 * as the invisible char, and it will also appear that way when
 * the text in the widget is copied to the clipboard.
 *
 * By default, GTK picks the best invisible character available
 * in the current font, but it can be changed with
 * [method@Sit.Text.set_invisible_char].
 *
 * Note that you probably want to set [property@Sit.Text:input-purpose]
 * to [enum@Sit.InputPurpose.password] or [enum@Sit.InputPurpose.pin]
 * to inform input methods about the purpose of this widget, in addition
 * to setting visibility to false.
 */
void
sit_text_set_visibility (SitText  *self,
                         gboolean  visible)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  g_return_if_fail (SIT_IS_TEXT (self));

  visible = visible != FALSE;

  if (priv->visible != visible)
    {
      priv->visible = visible;

      g_object_notify (G_OBJECT (self), "visibility");
      sit_text_update_cached_style_values (self);
      sit_text_recompute (self);

      /* disable undo when invisible text is used */
      sit_text_update_history (self);

      sit_text_update_clipboard_actions (self);
    }
}

/**
 * sit_text_get_visibility:
 * @self: a text widget
 *
 * Retrieves whether the text is visible.
 *
 * Returns: true if the text is visible
 */
gboolean
sit_text_get_visibility (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  g_return_val_if_fail (SIT_IS_TEXT (self), FALSE);

  return priv->visible;
}

/**
 * sit_text_set_invisible_char:
 * @self: a text widget
 * @ch: a Unicode character
 *
 * Sets the character to use when in “password mode”.
 *
 * By default, GTK picks the best invisible char available in the
 * current font. If you set the invisible char to 0, then the user
 * will get no feedback at all; there will be no text on the screen
 * as they type.
 */
void
sit_text_set_invisible_char (SitText  *self,
                             gunichar  ch)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  g_return_if_fail (SIT_IS_TEXT (self));

  if (!priv->invisible_char_set)
    {
      priv->invisible_char_set = TRUE;
      g_object_notify_by_pspec (G_OBJECT (self), text_props[PROP_INVISIBLE_CHAR_SET]);
    }

  if (ch == priv->invisible_char)
    return;

  priv->invisible_char = ch;
  g_object_notify_by_pspec (G_OBJECT (self), text_props[PROP_INVISIBLE_CHAR]);
  sit_text_recompute (self);
}

/**
 * sit_text_get_invisible_char:
 * @self: a text widget
 *
 * Retrieves the character displayed when visibility is set to false.
 *
 * Note that GTK does not compute this value unless it needs it,
 * so the value returned by this function is not very useful unless
 * it has been explicitly set with [method@Sit.Text.set_invisible_char].
 *
 * Returns: the current invisible char, or 0, if @text does not
 *   show invisible text at all
 */
gunichar
sit_text_get_invisible_char (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  g_return_val_if_fail (SIT_IS_TEXT (self), 0);

  return priv->invisible_char;
}

/**
 * sit_text_unset_invisible_char:
 * @self: a text widget
 *
 * Unsets the invisible char.
 *
 * After calling this, the default invisible char is used again.
 */
void
sit_text_unset_invisible_char (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  gunichar ch;

  g_return_if_fail (SIT_IS_TEXT (self));

  if (!priv->invisible_char_set)
    return;

  priv->invisible_char_set = FALSE;
  ch = find_invisible_char (SIT_WIDGET (self));

  if (priv->invisible_char != ch)
    {
      priv->invisible_char = ch;
      g_object_notify_by_pspec (G_OBJECT (self), text_props[PROP_INVISIBLE_CHAR]);
    }

  g_object_notify_by_pspec (G_OBJECT (self), text_props[PROP_INVISIBLE_CHAR_SET]);
  sit_text_recompute (self);
}

/**
 * sit_text_set_overwrite_mode:
 * @self: a text widget
 * @overwrite: new value
 *
 * Sets whether the text is overwritten when typing.
 */
void
sit_text_set_overwrite_mode (SitText  *self,
                             gboolean  overwrite)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  g_return_if_fail (SIT_IS_TEXT (self));

  if (priv->overwrite_mode == overwrite)
    return;

  sit_text_toggle_overwrite (self);

  g_object_notify_by_pspec (G_OBJECT (self), text_props[PROP_OVERWRITE_MODE]);
}

/**
 * sit_text_get_overwrite_mode:
 * @self: a text widget
 *
 * Gets whether text is overwritten when typing.
 *
 * See [method@Sit.Text.set_overwrite_mode].
 *
 * Returns: whether text is overwritten when typing
 */
gboolean
sit_text_get_overwrite_mode (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  g_return_val_if_fail (SIT_IS_TEXT (self), FALSE);

  return priv->overwrite_mode;

}

/**
 * sit_text_set_max_length:
 * @self: a text widget
 * @length: the maximum length of the text, or 0 for no maximum.
 *   (other than the maximum length of entries.) The value passed
 *   in will be clamped to the range 0-65536
 *
 * Sets the maximum allowed length of the contents.
 *
 * If the current contents are longer than the given length,
 * they will be truncated to fit.
 *
 * This is equivalent to getting @self's `SitEntryBuffer` and
 * calling [method@Sit.EntryBuffer.set_max_length] on it.
 */
void
sit_text_set_max_length (SitText *self,
                         int      length)
{
  g_return_if_fail (SIT_IS_TEXT (self));
  sit_entry_buffer_set_max_length (get_buffer (self), length);
}

/**
 * sit_text_get_max_length:
 * @self: a text widget
 *
 * Retrieves the maximum allowed length of the contents.
 *
 * See [method@Sit.Text.set_max_length].
 *
 * This is equivalent to getting @self's `SitEntryBuffer` and
 * calling [method@Sit.EntryBuffer.get_max_length] on it.
 *
 * Returns: the maximum allowed number of characters, or 0 if
 *   there is no limit
 */
int
sit_text_get_max_length (SitText *self)
{
  g_return_val_if_fail (SIT_IS_TEXT (self), 0);

  return sit_entry_buffer_get_max_length (get_buffer (self));
}

/**
 * sit_text_get_text_length:
 * @self: a text widget
 *
 * Retrieves the length of the contents.
 *
 * This is equivalent to getting @self's `SitEntryBuffer`
 * and calling [method@Sit.EntryBuffer.get_length] on it.
 *
 * Returns: the length of the contents, in characters
 */
guint16
sit_text_get_text_length (SitText *self)
{
  g_return_val_if_fail (SIT_IS_TEXT (self), 0);

  return sit_entry_buffer_get_length (get_buffer (self));
}

/**
 * sit_text_set_activates_default:
 * @self: a text widget
 * @activates: true to activate window’s default widget on
 *   <kbd>Enter</kbd> keypress
 *
 * Sets whether pressing <kbd>Enter</kbd> will activate
 * the default widget.
 *
 * This usually means that the dialog containing @self will
 * be closed, since the default widget is usually one of
 * the dialog buttons.
 */
void
sit_text_set_activates_default (SitText  *self,
                                gboolean  activates)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  g_return_if_fail (SIT_IS_TEXT (self));

  activates = activates != FALSE;

  if (priv->activates_default != activates)
    {
      priv->activates_default = activates;
      g_object_notify_by_pspec (G_OBJECT (self), text_props[PROP_ACTIVATES_DEFAULT]);
    }
}

/**
 * sit_text_get_activates_default:
 * @self: a text widget
 *
 * Returns whether pressing <kbd>Enter</kbd> will activate
 * the default widget for the window containing the widget.
 *
 * See [method@Sit.Text.set_activates_default].
 *
 * Returns: true if @self will activate the default widget
 */
gboolean
sit_text_get_activates_default (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  g_return_val_if_fail (SIT_IS_TEXT (self), FALSE);

  return priv->activates_default;
}

static void
sit_text_set_width_chars (SitText *self,
                          int      n_chars)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (priv->width_chars != n_chars)
    {
      priv->width_chars = n_chars;
      g_object_notify (G_OBJECT (self), "width-chars");
      sit_widget_queue_resize (SIT_WIDGET (self));
    }
}

static void
sit_text_set_max_width_chars (SitText *self,
                              int      n_chars)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (priv->max_width_chars != n_chars)
    {
      priv->max_width_chars = n_chars;
      g_object_notify (G_OBJECT (self), "max-width-chars");
      sit_widget_queue_resize (SIT_WIDGET (self));
    }
}

PangoLayout *
sit_text_get_layout (SitText *self)
{
  PangoLayout *layout;

  g_return_val_if_fail (SIT_IS_TEXT (self), NULL);

  layout = sit_text_ensure_layout (self, TRUE);

  return layout;
}

void
sit_text_get_layout_offsets (SitText *self,
                             int     *x,
                             int     *y)
{
  g_return_if_fail (SIT_IS_TEXT (self));

  get_layout_position (self, x, y);
}

static void
sit_text_set_alignment (SitText *self,
                        float    xalign)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (xalign < 0.0)
    xalign = 0.0;
  else if (xalign > 1.0)
    xalign = 1.0;

  if (xalign != priv->xalign)
    {
      priv->xalign = xalign;
      sit_text_recompute (self);
      if (priv->placeholder)
        sit_label_set_xalign (SIT_LABEL (priv->placeholder), xalign);

      g_object_notify (G_OBJECT (self), "xalign");
    }
}

static void
hide_selection_bubble (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (priv->selection_bubble && sit_widget_get_visible (priv->selection_bubble))
    sit_widget_set_visible (priv->selection_bubble, FALSE);
}

static void
sit_text_activate_clipboard_cut (SitWidget  *widget,
                                 const char *action_name,
                                 GVariant   *parameter)
{
  SitText *self = SIT_TEXT (widget);
  g_signal_emit_by_name (self, "cut-clipboard");
  hide_selection_bubble (self);
}

static void
sit_text_activate_clipboard_copy (SitWidget  *widget,
                                  const char *action_name,
                                  GVariant   *parameter)
{
  SitText *self = SIT_TEXT (widget);
  g_signal_emit_by_name (self, "copy-clipboard");
  hide_selection_bubble (self);
}

static void
sit_text_activate_clipboard_paste (SitWidget  *widget,
                                   const char *action_name,
                                   GVariant   *parameter)
{
  SitText *self = SIT_TEXT (widget);
  g_signal_emit_by_name (self, "paste-clipboard");
  hide_selection_bubble (self);
}

static void
sit_text_activate_selection_delete (SitWidget  *widget,
                                    const char *action_name,
                                    GVariant   *parameter)
{
  SitText *self = SIT_TEXT (widget);
  sit_text_delete_cb (self);
  hide_selection_bubble (self);
}

static void
sit_text_activate_selection_select_all (SitWidget  *widget,
                                        const char *action_name,
                                        GVariant   *parameter)
{
  SitText *self = SIT_TEXT (widget);
  sit_text_select_line (self);
}

static void
sit_text_clear (SitWidget  *widget,
                const char *action_name,
                GVariant   *parameter)
{
  sit_editable_delete_text (SIT_EDITABLE (widget), 0, -1);
}

static void
sit_text_activate_misc_insert_emoji (SitWidget  *widget,
                                     const char *action_name,
                                     GVariant   *parameter)
{
  SitText *self = SIT_TEXT (widget);
  sit_text_insert_emoji (self);
  hide_selection_bubble (self);
}

static void
sit_text_activate_misc_toggle_direction (SitWidget  *widget,
                                         const char *action_name,
                                         GVariant   *parameter)
{
  SitText *self = SIT_TEXT (widget);
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (sit_widget_get_direction (widget) == SIT_TEXT_DIR_RTL)
    sit_widget_set_direction (widget, SIT_TEXT_DIR_LTR);
  else
    sit_widget_set_direction (widget, SIT_TEXT_DIR_RTL);

  update_resolved_dir (self);

  if (priv->cached_layout)
    pango_layout_context_changed (priv->cached_layout);
}

static void
sit_text_update_clipboard_actions (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  DisplayMode mode;
  GdkClipboard *clipboard;
  gboolean has_clipboard;
  gboolean has_selection;
  gboolean has_content;
  gboolean visible;

  clipboard = sit_widget_get_clipboard (SIT_WIDGET (self));
  mode = sit_text_get_display_mode (self);
  has_clipboard = gdk_content_formats_contain_gtype (gdk_clipboard_get_formats (clipboard), G_TYPE_STRING);
  has_selection = priv->current_pos != priv->selection_bound;
  has_content = priv->buffer && (sit_entry_buffer_get_length (priv->buffer) > 0);
  visible = mode == DISPLAY_NORMAL;

  sit_widget_action_set_enabled (SIT_WIDGET (self), "clipboard.cut",
                                 visible && priv->editable && has_selection);
  sit_widget_action_set_enabled (SIT_WIDGET (self), "clipboard.copy",
                                 visible && has_selection);
  sit_widget_action_set_enabled (SIT_WIDGET (self), "clipboard.paste",
                                 priv->editable && has_clipboard);

  sit_widget_action_set_enabled (SIT_WIDGET (self), "selection.delete",
                                 priv->editable && has_selection);
  sit_widget_action_set_enabled (SIT_WIDGET (self), "selection.select-all",
                                 has_content);
}

static void
sit_text_update_emoji_action (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  sit_widget_action_set_enabled (SIT_WIDGET (self), "misc.insert-emoji",
                                 priv->editable &&
                                 (sit_text_get_input_hints (self) & SIT_INPUT_HINT_NO_EMOJI) == 0);
}

static void
sit_text_update_clear_action (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  sit_widget_action_set_enabled (SIT_WIDGET (self), "text.clear", priv->editable);
}

static void
sit_text_update_otp_section (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  SitOtpCode code = { 0 };
  gboolean have;

  have = priv->editable && sit_otp_current (&code);
  sit_widget_action_set_enabled (SIT_WIDGET (self), "misc.paste-code", have);
  if (!priv->otp_section)
    priv->otp_section = g_menu_new ();
  g_menu_remove_all (priv->otp_section);
  if (have)
    {
      char *label = sit_otp_menu_label (&code);
      GMenuItem *item = g_menu_item_new (label, "misc.paste-code");
      g_menu_item_set_attribute (item, "touch-icon", "s", "dialog-password-symbolic");
      g_menu_append_item (priv->otp_section, item);
      g_object_unref (item);
      g_free (label);
    }
  sit_otp_code_clear (&code);
}

static void
sit_text_activate_misc_paste_code (SitWidget  *widget,
                                   const char *action_name,
                                   GVariant   *parameter)
{
  SitText *self = SIT_TEXT (widget);
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  SitOtpCode code = { 0 };

  if (!priv->editable || !sit_otp_current (&code))
    return;
  begin_change (self);
  sit_otp_fill (widget, &code);
  end_change (self);
  sit_otp_code_clear (&code);
}

static GMenuModel *
sit_text_get_menu_model (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  SitJoinedMenu *joined;
  GMenu *menu, *section;
  GMenuItem *item;

  joined = sit_joined_menu_new ();

  if (!priv->otp_section)
    priv->otp_section = g_menu_new ();
  menu = g_menu_new ();
  g_menu_append_section (menu, NULL, G_MENU_MODEL (priv->otp_section));
  sit_joined_menu_append_menu (joined, G_MENU_MODEL (menu));
  g_object_unref (menu);

  menu = g_menu_new ();

  section = g_menu_new ();
  item = g_menu_item_new (_("Cu_t"), "clipboard.cut");
  g_menu_item_set_attribute (item, "touch-icon", "s", "edit-cut-symbolic");
  g_menu_append_item (section, item);
  g_object_unref (item);
  item = g_menu_item_new (_("_Copy"), "clipboard.copy");
  g_menu_item_set_attribute (item, "touch-icon", "s", "edit-copy-symbolic");
  g_menu_append_item (section, item);
  g_object_unref (item);
  item = g_menu_item_new (_("_Paste"), "clipboard.paste");
  g_menu_item_set_attribute (item, "touch-icon", "s", "edit-paste-symbolic");
  g_menu_append_item (section, item);
  g_object_unref (item);
  item = g_menu_item_new (_("_Delete"), "selection.delete");
  g_menu_item_set_attribute (item, "touch-icon", "s", "edit-delete-symbolic");
  g_menu_append_item (section, item);
  g_object_unref (item);
  g_menu_append_section (menu, NULL, G_MENU_MODEL (section));
  g_object_unref (section);

  section = g_menu_new ();

  item = g_menu_item_new (_("Select _All"), "selection.select-all");
  g_menu_item_set_attribute (item, "touch-icon", "s", "edit-select-all-symbolic");
  g_menu_append_item (section, item);
  g_object_unref (item);

  item = g_menu_item_new (_("Change di_rection"), "misc.toggle-direction");
  g_menu_item_set_attribute (item, "hidden-when", "s", "action-disabled");
  g_menu_append_item (section, item);
  g_object_unref (item);

  item = g_menu_item_new ( _("Insert _Emoji"), "misc.insert-emoji");
  g_menu_item_set_attribute (item, "hidden-when", "s", "action-disabled");
  g_menu_item_set_attribute (item, "touch-icon", "s", "face-smile-symbolic");
  g_menu_append_item (section, item);
  g_object_unref (item);
  g_menu_append_section (menu, NULL, G_MENU_MODEL (section));
  g_object_unref (section);

  sit_joined_menu_append_menu (joined, G_MENU_MODEL (menu));
  g_object_unref (menu);

  if (priv->extra_menu)
    sit_joined_menu_append_menu (joined, priv->extra_menu);

  return G_MENU_MODEL (joined);
}

static gboolean
sit_text_mnemonic_activate (SitWidget *widget,
                            gboolean   group_cycling)
{
  sit_widget_grab_focus (widget);
  return GDK_EVENT_STOP;
}

static void
sit_text_popup_menu (SitWidget  *widget,
                     const char *action_name,
                     GVariant   *parameters)
{
  sit_text_do_popup (SIT_TEXT (widget), -1, -1);
}

static void
show_or_hide_handles (SitWidget  *popover,
                      GParamSpec *pspec,
                      SitText    *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  gboolean visible;

  visible = sit_widget_get_visible (popover);
  priv->text_handles_enabled = !visible;
  sit_text_update_handles (self);
}

static void
append_bubble_item (SitText    *self,
                    SitWidget  *toolbar,
                    GMenuModel *model,
                    int         index)
{
  SitActionMuxer *muxer;
  SitWidget *item, *image;
  GVariant *att;
  const char *icon_name;
  const char *action_name;
  GMenuModel *link;
  gboolean enabled;

  link = g_menu_model_get_item_link (model, index, "section");
  if (link)
    {
      int i;
      for (i = 0; i < g_menu_model_get_n_items (link); i++)
        append_bubble_item (self, toolbar, link, i);
      g_object_unref (link);
      return;
    }

  att = g_menu_model_get_item_attribute_value (model, index, "touch-icon", G_VARIANT_TYPE_STRING);
  if (att == NULL)
    return;

  icon_name = g_variant_get_string (att, NULL);
  g_variant_unref (att);

  att = g_menu_model_get_item_attribute_value (model, index, "action", G_VARIANT_TYPE_STRING);
  if (att == NULL)
    return;
  action_name = g_variant_get_string (att, NULL);
  g_variant_unref (att);

  muxer = _sit_widget_get_action_muxer (SIT_WIDGET (self), FALSE);
  if (!sit_action_muxer_query_action (muxer, action_name, &enabled,
                                      NULL, NULL, NULL, NULL) ||
      !enabled)
    return;

  item = sit_button_new ();
  sit_widget_set_focus_on_click (item, FALSE);
  image = sit_image_new_from_icon_name (icon_name);
  sit_button_set_child (SIT_BUTTON (item), image);
  sit_widget_add_css_class (item, "image-button");
  sit_actionable_set_action_name (SIT_ACTIONABLE (item), action_name);
  sit_box_append (SIT_BOX (toolbar), item);
}

static gboolean
sit_text_selection_bubble_popup_show (gpointer user_data)
{
  SitText *self = user_data;
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  const int text_width = sit_widget_get_width (SIT_WIDGET (self));
  const int text_height = sit_widget_get_height (SIT_WIDGET (self));
  cairo_rectangle_int_t rect;
  graphene_point_t p;
  gboolean has_selection;
  int start_x, end_x;
  SitWidget *box;
  SitWidget *toolbar;
  GMenuModel *model;
  int i;

  sit_text_update_clipboard_actions (self);

  has_selection = priv->selection_bound != priv->current_pos;

  if (!has_selection && !priv->editable)
    {
      priv->selection_bubble_timeout_id = 0;
      return G_SOURCE_REMOVE;
    }

  g_clear_pointer (&priv->selection_bubble, sit_widget_unparent);

  priv->selection_bubble = sit_popover_new ();
  sit_widget_set_parent (priv->selection_bubble, SIT_WIDGET (self));
  sit_widget_add_css_class (priv->selection_bubble, "touch-selection");
  sit_popover_set_position (SIT_POPOVER (priv->selection_bubble), SIT_POS_BOTTOM);
  sit_popover_set_autohide (SIT_POPOVER (priv->selection_bubble), FALSE);
  g_signal_connect (priv->selection_bubble, "notify::visible",
                    G_CALLBACK (show_or_hide_handles), self);

  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 5);
  sit_widget_set_margin_start (box, 10);
  sit_widget_set_margin_end (box, 10);
  sit_widget_set_margin_top (box, 10);
  sit_widget_set_margin_bottom (box, 10);
  toolbar = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_widget_add_css_class (toolbar, "linked");
  sit_popover_set_child (SIT_POPOVER (priv->selection_bubble), box);
  sit_box_append (SIT_BOX (box), toolbar);

  model = sit_text_get_menu_model (self);

  for (i = 0; i < g_menu_model_get_n_items (model); i++)
    append_bubble_item (self, toolbar, model, i);

  g_object_unref (model);

  if (!sit_widget_compute_point (SIT_WIDGET (self), sit_widget_get_parent (SIT_WIDGET (self)),
                                 &GRAPHENE_POINT_INIT (0, 0), &p))
    graphene_point_init (&p, 0, 0);

  sit_text_get_cursor_locations (self, &start_x, NULL);

  start_x -= priv->scroll_offset;
  start_x = CLAMP (start_x, 0, text_width);
  rect.y = - p.y;
  rect.height = text_height;

  if (has_selection)
    {
      end_x = sit_text_get_selection_bound_location (self) - priv->scroll_offset;
      end_x = CLAMP (end_x, 0, text_width);

      rect.x = - p.x + MIN (start_x, end_x);
      rect.width = ABS (end_x - start_x);
    }
  else
    {
      rect.x = - p.x + start_x;
      rect.width = 0;
    }

  rect.x -= 5;
  rect.y -= 5;
  rect.width += 10;
  rect.height += 10;

  sit_popover_set_pointing_to (SIT_POPOVER (priv->selection_bubble), &rect);
  sit_popover_popup (SIT_POPOVER (priv->selection_bubble));

  priv->selection_bubble_timeout_id = 0;

  return G_SOURCE_REMOVE;
}

static void
sit_text_selection_bubble_popup_unset (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (priv->selection_bubble)
    sit_widget_set_visible (priv->selection_bubble, FALSE);

  if (priv->selection_bubble_timeout_id)
    {
      g_source_remove (priv->selection_bubble_timeout_id);
      priv->selection_bubble_timeout_id = 0;
    }
}

static void
sit_text_selection_bubble_popup_set (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (priv->selection_bubble_timeout_id)
    g_source_remove (priv->selection_bubble_timeout_id);

  priv->selection_bubble_timeout_id =
    g_timeout_add (50, sit_text_selection_bubble_popup_show, self);
  gdk_source_set_static_name_by_id (priv->selection_bubble_timeout_id, "[gtk] sit_text_selection_bubble_popup_cb");
}

static void
sit_text_drag_leave (SitDropTarget *dest,
                     SitText       *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  SitWidget *widget = SIT_WIDGET (self);

  priv->dnd_position = -1;
  sit_widget_queue_draw (widget);
}

static gboolean
sit_text_drag_drop (SitDropTarget *dest,
                    const GValue  *value,
                    double         x,
                    double         y,
                    SitText       *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  int drop_position;
  int length;
  const char *str;

  if (!priv->editable)
    return FALSE;

  drop_position = sit_text_find_position (self, x + priv->scroll_offset);

  str = g_value_get_string (value);
  if (str == NULL)
    str = "";

  if (priv->truncate_multiline)
    length = truncate_multiline (str);
  else
    length = -1;

  if (priv->selection_bound == priv->current_pos ||
      drop_position < priv->selection_bound ||
      drop_position > priv->current_pos)
    {
      sit_editable_insert_text (SIT_EDITABLE (self), str, length, &drop_position);
      sit_accessible_text_update_contents (SIT_ACCESSIBLE_TEXT (self),
                                           SIT_ACCESSIBLE_TEXT_CONTENT_CHANGE_INSERT,
                                           drop_position, drop_position + g_utf8_strlen (str, length));
    }
  else
    {
      int pos;
      /* Replacing selection */
      begin_change (self);
      sit_text_delete_selection (self);
      pos = MIN (priv->selection_bound, priv->current_pos);
      sit_editable_insert_text (SIT_EDITABLE (self), str, length, &pos);
      sit_accessible_text_update_contents (SIT_ACCESSIBLE_TEXT (self),
                                           SIT_ACCESSIBLE_TEXT_CONTENT_CHANGE_INSERT,
                                           pos, pos + g_utf8_strlen (str, length));
      end_change (self);
    }

  return TRUE;
}

static gboolean
sit_text_drag_accept (SitDropTarget *dest,
                      GdkDrop       *drop,
                      SitText       *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (!priv->editable)
    return FALSE;

  if ((gdk_drop_get_actions (drop) & sit_drop_target_get_actions (dest)) == GDK_ACTION_NONE)
    return FALSE;

  return gdk_content_formats_match (sit_drop_target_get_formats (dest), gdk_drop_get_formats (drop));
}

static GdkDragAction
sit_text_drag_motion (SitDropTarget *target,
                      double         x,
                      double         y,
                      SitText       *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  int new_position, old_position;

  if (!priv->editable)
    {
      sit_drop_target_reject (target);
      return 0;
    }

  old_position = priv->dnd_position;
  new_position = sit_text_find_position (self, x + priv->scroll_offset);

  if (priv->selection_bound == priv->current_pos ||
      new_position < priv->selection_bound ||
      new_position > priv->current_pos)
    {
      priv->dnd_position = new_position;
    }
  else
    {
      priv->dnd_position = -1;
    }

  if (priv->dnd_position != old_position)
    sit_widget_queue_draw (SIT_WIDGET (self));

  if (priv->drag)
    return GDK_ACTION_MOVE;
  else
    return GDK_ACTION_COPY;
}

/* We display the cursor when
 *
 *  - the selection is empty, AND
 *  - the widget has focus
 */

#define CURSOR_ON_MULTIPLIER 2
#define CURSOR_OFF_MULTIPLIER 1
#define CURSOR_PEND_MULTIPLIER 3
#define CURSOR_DIVIDER 3

static gboolean
cursor_blinks (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  SitRoot *root = sit_widget_get_root (SIT_WIDGET (self));

  if (sit_widget_get_mapped (SIT_WIDGET (self)) &&
      sit_window_is_active (SIT_WINDOW (root)) &&
      sit_event_controller_focus_is_focus (SIT_EVENT_CONTROLLER_FOCUS (priv->focus_controller)) &&
      priv->editable &&
      priv->selection_bound == priv->current_pos)
    {
      SitSettings *settings;
      gboolean blink;

      settings = sit_widget_get_settings (SIT_WIDGET (self));
      g_object_get (settings, "gtk-cursor-blink", &blink, NULL);

      return blink;
    }
  else
    return FALSE;
}

static gboolean
get_middle_click_paste (SitText *self)
{
  SitSettings *settings;
  gboolean paste;

  settings = sit_widget_get_settings (SIT_WIDGET (self));
  g_object_get (settings, "gtk-enable-primary-paste", &paste, NULL);

  return paste;
}

static int
get_cursor_time (SitText *self)
{
  SitSettings *settings = sit_widget_get_settings (SIT_WIDGET (self));
  int time;

  g_object_get (settings, "gtk-cursor-blink-time", &time, NULL);

  return time;
}

static int
get_cursor_blink_timeout (SitText *self)
{
  SitSettings *settings = sit_widget_get_settings (SIT_WIDGET (self));
  int timeout;

  g_object_get (settings, "gtk-cursor-blink-timeout", &timeout, NULL);

  return timeout;
}

typedef struct {
  guint64 start;
  guint64 end;
} BlinkData;

static gboolean blink_cb (SitWidget     *widget,
                          GdkFrameClock *clock,
                          gpointer       user_data);

static void
add_blink_timeout (SitText  *self,
                   gboolean  delay)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  BlinkData *data;
  int blink_time;

  priv->blink_start_time = g_get_monotonic_time ();
  priv->cursor_alpha = 1.0;

  blink_time = get_cursor_time (self);

  data = g_new (BlinkData, 1);
  data->start = priv->blink_start_time;
  if (delay)
    data->start += blink_time * 1000 / 2;
  data->end = data->start + blink_time * 1000;

  priv->blink_tick = sit_widget_add_tick_callback (SIT_WIDGET (self),
                                                   blink_cb,
                                                   data,
                                                   g_free);
}

static void
remove_blink_timeout (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (priv->blink_tick)
    {
      sit_widget_remove_tick_callback (SIT_WIDGET (self), priv->blink_tick);
      priv->blink_tick = 0;
    }
}
/*
 * Blink!
 */

static float
blink_alpha (float phase)
{
  /* keep it simple, and split the blink cycle evenly
   * into visible, fading out, invisible, fading in
   */
  if (phase < 0.25)
    return 1;
  else if (phase < 0.5)
    return 1 - 4 * (phase - 0.25);
  else if (phase < 0.75)
    return 0;
  else
    return 4 * (phase - 0.75);
}

static gboolean
blink_cb (SitWidget     *widget,
          GdkFrameClock *clock,
          gpointer       user_data)
{
  SitText *self = SIT_TEXT (widget);
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  BlinkData *data = user_data;
  int blink_timeout;
  int blink_time;
  guint64 now;
  float phase;
  float alpha;

  if (!sit_widget_has_focus (SIT_WIDGET (self)))
    {
      g_warning ("SitText - did not receive a focus-out event.\n"
                 "If you handle this event, you must return\n"
                 "GDK_EVENT_PROPAGATE so the default handler\n"
                 "gets the event as well");

      sit_text_check_cursor_blink (self);
      return G_SOURCE_REMOVE;
    }

  if (priv->selection_bound != priv->current_pos)
    {
      g_warning ("SitText - unexpected blinking selection. Removing");

      sit_text_check_cursor_blink (self);
      return G_SOURCE_REMOVE;
    }

  blink_timeout = get_cursor_blink_timeout (self);
  blink_time = get_cursor_time (self);

  now = g_get_monotonic_time ();

  if (now > priv->blink_start_time + blink_timeout * 1000000)
    {
      /* we've blinked enough without the user doing anything, stop blinking */
      priv->cursor_alpha = 1.0;
      remove_blink_timeout (self);
      sit_widget_queue_draw (widget);

      return G_SOURCE_REMOVE;
    }

  phase = (now - data->start) / (float) (data->end - data->start);

  if (now >= data->end)
    {
      data->start = data->end;
      data->end = data->start + blink_time * 1000;
    }

  alpha = blink_alpha (phase);

  if (priv->cursor_alpha != alpha)
    {
      priv->cursor_alpha = alpha;
      sit_widget_queue_draw (widget);
    }

  return G_SOURCE_CONTINUE;
}

static void
sit_text_check_cursor_blink (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (cursor_blinks (self))
    {
      if (!priv->blink_tick)
        add_blink_timeout (self, FALSE);
    }
  else
    {
      if (priv->blink_tick)
        remove_blink_timeout (self);
    }
}

static void
sit_text_pend_cursor_blink (SitText *self)
{
  if (cursor_blinks (self))
    {
      remove_blink_timeout (self);
      add_blink_timeout (self, TRUE);
    }
}

static void
sit_text_reset_blink_time (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  priv->blink_start_time = g_get_monotonic_time ();
}

/**
 * sit_text_set_placeholder_text:
 * @self: a text widget
 * @text: (nullable): a string to be displayed when @self
 *   is empty and unfocused
 *
 * Sets the text to be displayed when the text widget is
 * empty and unfocused.
 *
 * This can be used to give a visual hint of the expected
 * contents of the text widget.
 */
void
sit_text_set_placeholder_text (SitText    *self,
                               const char *text)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  g_return_if_fail (SIT_IS_TEXT (self));

  if (priv->placeholder == NULL)
    {
      priv->placeholder = g_object_new (SIT_TYPE_LABEL,
                                        "label", text,
                                        "css-name", "placeholder",
                                        "xalign", priv->xalign,
                                        "ellipsize", PANGO_ELLIPSIZE_END,
                                        "max-width-chars", 3,
                                        NULL);
      sit_label_set_attributes (SIT_LABEL (priv->placeholder), priv->attrs);
      sit_widget_insert_after (priv->placeholder, SIT_WIDGET (self), NULL);
    }
  else
    {
      sit_label_set_text (SIT_LABEL (priv->placeholder), text);
    }

  update_placeholder_visibility (self);

  g_object_notify_by_pspec (G_OBJECT (self), text_props[PROP_PLACEHOLDER_TEXT]);
}

/**
 * sit_text_get_placeholder_text:
 * @self: a text widget
 *
 * Retrieves the text that will be displayed when the text widget
 * is empty and unfocused
 *
 * See [method@Sit.Text.set_placeholder_text].
 *
 * Returns: (nullable) (transfer none): the placeholder text
 */
const char *
sit_text_get_placeholder_text (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  g_return_val_if_fail (SIT_IS_TEXT (self), NULL);

  if (!priv->placeholder)
    return NULL;

  return sit_label_get_text (SIT_LABEL (priv->placeholder));
}

/**
 * sit_text_set_input_purpose:
 * @self: a text widget
 * @purpose: the input purpose
 *
 * Sets the input purpose of the text widget.
 *
 * The input purpose can be used by on-screen keyboards
 * and other input methods to adjust their behaviour.
 */
void
sit_text_set_input_purpose (SitText         *self,
                            SitInputPurpose  purpose)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  g_return_if_fail (SIT_IS_TEXT (self));

  if (sit_text_get_input_purpose (self) != purpose)
    {
      g_object_set (G_OBJECT (priv->im_context),
                    "input-purpose", purpose,
                    NULL);

      g_object_notify_by_pspec (G_OBJECT (self), text_props[PROP_INPUT_PURPOSE]);
    }
}

/**
 * sit_text_get_input_purpose:
 * @self: a text widget
 *
 * Gets the input purpose of the text widget.
 *
 * Returns: the input purpose
 */
SitInputPurpose
sit_text_get_input_purpose (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  SitInputPurpose purpose;

  g_return_val_if_fail (SIT_IS_TEXT (self), SIT_INPUT_PURPOSE_FREE_FORM);

  g_object_get (G_OBJECT (priv->im_context),
                "input-purpose", &purpose,
                NULL);

  return purpose;
}

/**
 * sit_text_set_input_hints:
 * @self: a text widget
 * @hints: input hints
 *
 * Sets hints that allow input methods to fine-tune their behaviour.
 */
void
sit_text_set_input_hints (SitText       *self,
                          SitInputHints  hints)

{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  g_return_if_fail (SIT_IS_TEXT (self));

  if (sit_text_get_input_hints (self) != hints)
    {
      g_object_set (G_OBJECT (priv->im_context),
                    "input-hints", hints,
                    NULL);

      g_object_notify_by_pspec (G_OBJECT (self), text_props[PROP_INPUT_HINTS]);
      sit_text_update_emoji_action (self);
    }
}

/**
 * sit_text_get_input_hints:
 * @self: a text widget
 *
 * Gets the input hints of the text widget.
 *
 * Returns: the input hints
 */
SitInputHints
sit_text_get_input_hints (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);
  SitInputHints hints;

  g_return_val_if_fail (SIT_IS_TEXT (self), SIT_INPUT_HINT_NONE);

  g_object_get (G_OBJECT (priv->im_context),
                "input-hints", &hints,
                NULL);

  return hints;
}

/**
 * sit_text_set_attributes:
 * @self: a text widget
 * @attrs: (nullable): a list of style attributes
 *
 * Apply attributes to the contents of the text widget.
 */
void
sit_text_set_attributes (SitText       *self,
                         PangoAttrList *attrs)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  g_return_if_fail (SIT_IS_TEXT (self));

  if (attrs)
    pango_attr_list_ref (attrs);

  if (priv->attrs)
    pango_attr_list_unref (priv->attrs);
  priv->attrs = attrs;

  if (priv->placeholder)
    sit_label_set_attributes (SIT_LABEL (priv->placeholder), attrs);

  g_object_notify_by_pspec (G_OBJECT (self), text_props[PROP_ATTRIBUTES]);

  sit_text_recompute (self);
  sit_widget_queue_resize (SIT_WIDGET (self));
}

/**
 * sit_text_get_attributes:
 * @self: a text widget
 *
 * Gets the attribute list that was set on the text widget.
 *
 * See [method@Sit.Text.set_attributes].
 *
 * Returns: (transfer none) (nullable): the attribute list
 */
PangoAttrList *
sit_text_get_attributes (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  g_return_val_if_fail (SIT_IS_TEXT (self), NULL);

  return priv->attrs;
}

/**
 * sit_text_set_tabs:
 * @self: a text widget
 * @tabs: (nullable): tab stops
 *
 * Sets tab stops for the text widget.
 */
void
sit_text_set_tabs (SitText       *self,
                   PangoTabArray *tabs)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  g_return_if_fail (SIT_IS_TEXT (self));

  if (priv->tabs)
    pango_tab_array_free(priv->tabs);

  if (tabs)
    priv->tabs = pango_tab_array_copy (tabs);
  else
    priv->tabs = NULL;

  g_object_notify_by_pspec (G_OBJECT (self), text_props[PROP_TABS]);

  sit_text_recompute (self);
  sit_widget_queue_resize (SIT_WIDGET (self));
}

/**
 * sit_text_get_tabs:
 * @self: a text widget
 *
 * Gets the tab stops for the text widget.
 *
 * See [method@Sit.Text.set_tabs].
 *
 * Returns: (nullable) (transfer none): the tab stops
 */
PangoTabArray *
sit_text_get_tabs (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  g_return_val_if_fail (SIT_IS_TEXT (self), NULL);

  return priv->tabs;
}

static void
emoji_picked (SitEmojiChooser *chooser,
              const char      *text,
              SitText         *self)
{
  int pos;

  SitTextPrivate *priv = sit_text_get_instance_private (self);

  begin_change (self);
  if (priv->selection_bound != priv->current_pos)
    sit_text_delete_selection (self);

  pos = priv->current_pos;
  sit_editable_insert_text (SIT_EDITABLE (self), text, -1, &pos);
  sit_accessible_text_update_contents (SIT_ACCESSIBLE_TEXT (self),
                                       SIT_ACCESSIBLE_TEXT_CONTENT_CHANGE_INSERT,
                                       pos, pos + g_utf8_strlen (text, -1));
  sit_text_set_selection_bounds (self, pos, pos);
  end_change (self);
}

static void
sit_text_insert_emoji (SitText *self)
{
  SitWidget *chooser;

  if (sit_widget_get_ancestor (SIT_WIDGET (self), SIT_TYPE_EMOJI_CHOOSER) != NULL)
    return;

  chooser = SIT_WIDGET (g_object_get_data (G_OBJECT (self), "gtk-emoji-chooser"));
  if (!chooser)
    {
      chooser = sit_emoji_chooser_new ();
      g_object_set_data (G_OBJECT (self), "gtk-emoji-chooser", chooser);

      sit_widget_set_parent (chooser, SIT_WIDGET (self));
      g_signal_connect (chooser, "emoji-picked", G_CALLBACK (emoji_picked), self);
    }

  sit_popover_popup (SIT_POPOVER (chooser));
}

static void
set_text_cursor (SitWidget *widget)
{
  sit_widget_set_cursor_from_name (widget, "text");
}

SitEventController *
sit_text_get_key_controller (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  return priv->key_controller;
}

/**
 * sit_text_set_extra_menu:
 * @self: a text widget
 * @model: (nullable): a menu model
 *
 * Sets a menu model to add to the context menu of the text widget.
 */
void
sit_text_set_extra_menu (SitText    *self,
                         GMenuModel *model)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  g_return_if_fail (SIT_IS_TEXT (self));

  if (g_set_object (&priv->extra_menu, model))
    {
      g_clear_pointer (&priv->popup_menu, sit_widget_unparent);

      g_object_notify_by_pspec (G_OBJECT (self), text_props[PROP_EXTRA_MENU]);
    }
}

/**
 * sit_text_get_extra_menu:
 * @self: a text widget
 *
 * Gets the extra menu model of the text widget.
 *
 * See [method@Sit.Text.set_extra_menu].
 *
 * Returns: (transfer none) (nullable): the menu model
 */
GMenuModel *
sit_text_get_extra_menu (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  g_return_val_if_fail (SIT_IS_TEXT (self), NULL);

  return priv->extra_menu;
}

/**
 * sit_text_set_enable_emoji_completion:
 * @self: a text widget
 * @enable_emoji_completion: true to enable Emoji completion
 *
 * Sets whether Emoji completion is enabled.
 *
 * If it is, typing ':', followed by a recognized keyword,
 * will pop up a window with suggested Emojis matching the
 * keyword.
 */
void
sit_text_set_enable_emoji_completion (SitText  *self,
                                      gboolean  enable_emoji_completion)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  g_return_if_fail (SIT_IS_TEXT (self));

  if (priv->enable_emoji_completion == enable_emoji_completion)
    return;

  priv->enable_emoji_completion = enable_emoji_completion;

  if (priv->enable_emoji_completion)
    priv->emoji_completion = sit_emoji_completion_new (self);
  else
    g_clear_pointer (&priv->emoji_completion, sit_widget_unparent);

  g_object_notify_by_pspec (G_OBJECT (self), text_props[PROP_ENABLE_EMOJI_COMPLETION]);
}

/**
 * sit_text_get_enable_emoji_completion:
 * @self: a text widget
 *
 * Returns whether Emoji completion is enabled.
 *
 * Returns: true if Emoji completion is enabled
 */
gboolean
sit_text_get_enable_emoji_completion (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  g_return_val_if_fail (SIT_IS_TEXT (self), FALSE);

  return priv->enable_emoji_completion;
}

/**
 * sit_text_set_propagate_text_width:
 * @self: a text widget
 * @propagate_text_width: true to propagate the text width
 *
 * Sets whether the text widget should grow and shrink with the content.
 */
void
sit_text_set_propagate_text_width (SitText  *self,
                                   gboolean  propagate_text_width)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  g_return_if_fail (SIT_IS_TEXT (self));

  if (priv->propagate_text_width == propagate_text_width)
    return;

  priv->propagate_text_width = propagate_text_width;

  sit_widget_queue_resize (SIT_WIDGET (self));

  g_object_notify_by_pspec (G_OBJECT (self), text_props[PROP_PROPAGATE_TEXT_WIDTH]);
}

/**
 * sit_text_get_propagate_text_width:
 * @self: a text widget
 *
 * Returns whether the text widget will grow and shrink
 * with the content.
 *
 * Returns: true if @self will propagate the text width
 */
gboolean
sit_text_get_propagate_text_width (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  g_return_val_if_fail (SIT_IS_TEXT (self), FALSE);

  return priv->propagate_text_width;
}

/**
 * sit_text_set_truncate_multiline:
 * @self: a text widget
 * @truncate_multiline: true to truncate multi-line text
 *
 * Sets whether pasted text should be truncated to the first line.
 */
void
sit_text_set_truncate_multiline (SitText  *self,
                                 gboolean  truncate_multiline)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  g_return_if_fail (SIT_IS_TEXT (self));

  if (priv->truncate_multiline == truncate_multiline)
    return;

  priv->truncate_multiline = truncate_multiline;

  g_object_notify_by_pspec (G_OBJECT (self), text_props[PROP_TRUNCATE_MULTILINE]);
}

/**
 * sit_text_get_truncate_multiline:
 * @self: a text widget
 *
 * Returns whether pasted text will be truncated to the first line.
 *
 * Returns: true if @self will truncate pasted multi-line text
 */
gboolean
sit_text_get_truncate_multiline (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  g_return_val_if_fail (SIT_IS_TEXT (self), FALSE);

  return priv->truncate_multiline;
}

/**
 * sit_text_compute_cursor_extents:
 * @self: a text widget
 * @position: the character position
 * @strong: (out) (optional): location to store the strong cursor position
 * @weak: (out) (optional): location to store the weak cursor position
 *
 * Determines the positions of the strong and weak cursors for a
 * given character position.
 *
 * The position of each cursor is stored as a zero-width rectangle.
 * The strong cursor location is the location where characters of
 * the directionality equal to the base direction are inserted.
 * The weak cursor location is the location where characters of
 * the directionality opposite to the base direction are inserted.
 *
 * The rectangle positions are in widget coordinates.
 *
 * Since: 4.4
 */
void
sit_text_compute_cursor_extents (SitText         *self,
                                 gsize            position,
                                 graphene_rect_t *strong,
                                 graphene_rect_t *weak)
{
  PangoLayout *layout;
  PangoRectangle pango_strong_pos;
  PangoRectangle pango_weak_pos;
  int offset_x, offset_y, index;
  const char *text;

  g_return_if_fail (SIT_IS_TEXT (self));

  layout = sit_text_ensure_layout (self, TRUE);
  text = pango_layout_get_text (layout);
  position = CLAMP (position, 0, g_utf8_strlen (text, -1));
  index = g_utf8_offset_to_pointer (text, position) - text;

  pango_layout_get_cursor_pos (layout, index,
                               strong ? &pango_strong_pos : NULL,
                               weak ? &pango_weak_pos : NULL);
  sit_text_get_layout_offsets (self, &offset_x, &offset_y);

  if (strong)
    {
      graphene_rect_init (strong,
                          offset_x + pango_strong_pos.x / PANGO_SCALE,
                          offset_y + pango_strong_pos.y / PANGO_SCALE,
                          0,
                          pango_strong_pos.height / PANGO_SCALE);
    }

  if (weak)
    {
      graphene_rect_init (weak,
                          offset_x + pango_weak_pos.x / PANGO_SCALE,
                          offset_y + pango_weak_pos.y / PANGO_SCALE,
                          0,
                          pango_weak_pos.height / PANGO_SCALE);
    }
}

static void
sit_text_real_undo (SitWidget  *widget,
                    const char *action_name,
                    GVariant   *parameters)
{
  SitText *text = SIT_TEXT (widget);
  SitTextPrivate *priv = sit_text_get_instance_private (text);

  sit_text_history_undo (priv->history);
}

static void
sit_text_real_redo (SitWidget  *widget,
                    const char *action_name,
                    GVariant   *parameters)
{
  SitText *text = SIT_TEXT (widget);
  SitTextPrivate *priv = sit_text_get_instance_private (text);

  sit_text_history_redo (priv->history);
}

static void
sit_text_history_change_state_cb (gpointer funcs_data,
                                  gboolean is_modified,
                                  gboolean can_undo,
                                  gboolean can_redo)
{
  /* Do nothing */
}

static void
sit_text_history_insert_cb (gpointer    funcs_data,
                            guint       begin,
                            guint       end,
                            const char *str,
                            guint       len)
{
  SitText *text = funcs_data;
  int location = begin;

  sit_editable_insert_text (SIT_EDITABLE (text), str, len, &location);
  sit_accessible_text_update_contents (SIT_ACCESSIBLE_TEXT (text),
                                       SIT_ACCESSIBLE_TEXT_CONTENT_CHANGE_INSERT,
                                       location, location + g_utf8_strlen (str, len));
}

static void
sit_text_history_delete_cb (gpointer    funcs_data,
                            guint       begin,
                            guint       end,
                            const char *expected_text,
                            guint       len)
{
  SitText *text = funcs_data;

  sit_editable_delete_text (SIT_EDITABLE (text), begin, end);
}

static void
sit_text_history_select_cb (gpointer funcs_data,
                            int      selection_insert,
                            int      selection_bound)
{
  SitText *text = funcs_data;

  sit_editable_select_region (SIT_EDITABLE (text),
                              selection_insert,
                              selection_bound);
}

static void
sit_text_set_enable_undo (SitText  *self,
                          gboolean  enable_undo)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  if (priv->enable_undo == enable_undo)
    return;

  priv->enable_undo = enable_undo;
  sit_text_update_history (self);
  g_object_notify (G_OBJECT (self), "enable-undo");
}

static void
sit_text_update_history (SitText *self)
{
  SitTextPrivate *priv = sit_text_get_instance_private (self);

  sit_text_history_set_enabled (priv->history,
                                priv->enable_undo &&
                                priv->visible &&
                                priv->editable);
}

 /* {{{ SitAccessibleText implementation */

static GBytes *
sit_text_accessible_text_get_contents (SitAccessibleText *self,
                                       unsigned int       start,
                                       unsigned int       end)
{
  char *text = sit_text_get_display_text (SIT_TEXT (self), 0, -1);
  int len = g_utf8_strlen (text, -1);
  char *string;
  gsize size;

  start = CLAMP (start, 0, len);
  end = CLAMP (end, 0, len);

  if (end <= start)
    {
      string = g_strdup ("");
      size = 1;
    }
  else
    {
      const char *p, *q;
      p = g_utf8_offset_to_pointer (text, start);
      q = g_utf8_offset_to_pointer (text, end);
      size = q - p + 1;
      string = g_strndup (p, q - p);
    }

  g_free (text);

  return g_bytes_new_take (string, size);
}

static GBytes *
sit_text_accessible_text_get_contents_at (SitAccessibleText            *self,
                                          unsigned int                  offset,
                                          SitAccessibleTextGranularity  granularity,
                                          unsigned int                 *start,
                                          unsigned int                 *end)
{
  PangoLayout *layout = sit_text_get_layout (SIT_TEXT (self));
  char *string = sit_pango_get_string_at (layout, offset, granularity, start, end);

  return g_bytes_new_take (string, strlen (string));
}

static unsigned int
sit_text_accessible_text_get_caret_position (SitAccessibleText *self)
{
  return sit_editable_get_position (SIT_EDITABLE (self));
}

static gboolean
sit_text_accessible_text_get_selection (SitAccessibleText       *self,
                                        gsize                   *n_ranges,
                                        SitAccessibleTextRange **ranges)
{
  int start, end;

  if (!sit_editable_get_selection_bounds (SIT_EDITABLE (self), &start, &end))
    return FALSE;

  *n_ranges = 1;
  *ranges = g_new (SitAccessibleTextRange, 1);
  (*ranges)[0].start = start;
  (*ranges)[0].length = end - start;

  return TRUE;
}

static gboolean
sit_text_accessible_text_get_attributes (SitAccessibleText        *self,
                                         unsigned int              offset,
                                         gsize                    *n_ranges,
                                         SitAccessibleTextRange  **ranges,
                                         char                   ***attribute_names,
                                         char                   ***attribute_values)
{
  PangoLayout *layout = sit_text_get_layout (SIT_TEXT (self));
  unsigned int start, end;
  char **names, **values;

  sit_pango_get_run_attributes (layout, offset, &names, &values, &start, &end);

  *n_ranges = g_strv_length (names);
  *ranges = g_new (SitAccessibleTextRange, *n_ranges);

  for (unsigned i = 0; i < *n_ranges; i++)
    {
      SitAccessibleTextRange *range = &(*ranges)[i];

      range->start = start;
      range->length = end - start;
    }

  *attribute_names = names;
  *attribute_values = values;

  return TRUE;
}

static void
sit_text_accessible_text_get_default_attributes (SitAccessibleText   *self,
                                                 char              ***attribute_names,
                                                 char              ***attribute_values)
{
  PangoLayout *layout = sit_text_get_layout (SIT_TEXT (self));
  char **names, **values;

  sit_pango_get_default_attributes (layout, &names, &values);

  *attribute_names = names;
  *attribute_values = values;
}

static gboolean
sit_text_accessible_text_get_extents (SitAccessibleText *self,
                                      unsigned int       start,
                                      unsigned int       end,
                                      graphene_rect_t   *extents)
{
  PangoLayout *layout = sit_text_get_layout (SIT_TEXT (self));
  const char *text;
  int lx, ly;
  int range[2];
  cairo_region_t *range_clip;
  cairo_rectangle_int_t clip_rect;

  layout = sit_text_get_layout (SIT_TEXT (self));
  text = sit_entry_buffer_get_text (get_buffer (SIT_TEXT (self)));
  get_layout_position (SIT_TEXT (self), &lx, &ly);

  range[0] = g_utf8_pointer_to_offset (text, text + start);
  range[1] = g_utf8_pointer_to_offset (text, text + end);

  range_clip = gdk_pango_layout_get_clip_region (layout, lx, ly, range, 1);
  cairo_region_get_extents (range_clip, &clip_rect);
  cairo_region_destroy (range_clip);

  extents->origin.x = clip_rect.x;
  extents->origin.y = clip_rect.y;
  extents->size.width = clip_rect.width;
  extents->size.height = clip_rect.height;

  return TRUE;
}

static gboolean
sit_text_accessible_text_get_offset (SitAccessibleText      *self,
                                     const graphene_point_t *point,
                                     unsigned int           *offset)
{
  int lx;
  int index;
  const char *text;

  sit_text_get_layout_offsets (SIT_TEXT (self), &lx, NULL);
  index = sit_text_find_position (SIT_TEXT (self), point->x - lx);
  text = sit_entry_buffer_get_text (get_buffer (SIT_TEXT (self)));

  *offset = (unsigned int) g_utf8_pointer_to_offset (text, text + index);

  return TRUE;
}

static gboolean
sit_text_accessible_text_set_caret_position (SitAccessibleText *self,
                                             unsigned int       offset)
{
  sit_text_set_selection_bounds (SIT_TEXT (self), offset, offset);
  return TRUE;
}

static gboolean
sit_text_accessible_text_set_selection (SitAccessibleText      *self,
                                        gsize                   i,
                                        SitAccessibleTextRange *range)
{
  if (i != 0)
    return FALSE;

  sit_text_set_selection_bounds (SIT_TEXT (self), range->start, range->start + range->length);
  return TRUE;
}

static void
sit_text_accessible_text_init (SitAccessibleTextInterface *iface)
{
  iface->get_contents = sit_text_accessible_text_get_contents;
  iface->get_contents_at = sit_text_accessible_text_get_contents_at;
  iface->get_caret_position = sit_text_accessible_text_get_caret_position;
  iface->get_selection = sit_text_accessible_text_get_selection;
  iface->get_attributes = sit_text_accessible_text_get_attributes;
  iface->get_default_attributes = sit_text_accessible_text_get_default_attributes;
  iface->get_extents = sit_text_accessible_text_get_extents;
  iface->get_offset = sit_text_accessible_text_get_offset;
  iface->set_caret_position = sit_text_accessible_text_set_caret_position;
  iface->set_selection = sit_text_accessible_text_set_selection;
}

/* }}} */

/* vim:set foldmethod=marker: */

GVariant *
sit_text_save_history (SitText *self)
{
  SitTextPrivate *priv;

  g_return_val_if_fail (SIT_IS_TEXT (self), NULL);

  priv = sit_text_get_instance_private (self);
  return sit_text_history_save (priv->history);
}

gboolean
sit_text_restore_history (SitText  *self,
                          GVariant *history)
{
  SitTextPrivate *priv;

  g_return_val_if_fail (SIT_IS_TEXT (self), FALSE);
  g_return_val_if_fail (history != NULL, FALSE);

  priv = sit_text_get_instance_private (self);
  return sit_text_history_restore (priv->history, history);
}
