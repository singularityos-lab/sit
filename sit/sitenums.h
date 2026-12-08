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

#include <glib-object.h>
#include <gdk/version/gdkversionmacros.h>


G_BEGIN_DECLS

/**
 * SitAlign:
 * @SIT_ALIGN_FILL: stretch to fill all space if possible, center if
 *   no meaningful way to stretch
 * @SIT_ALIGN_START: snap to left or top side, leaving space on right or bottom
 * @SIT_ALIGN_END: snap to right or bottom side, leaving space on left or top
 * @SIT_ALIGN_CENTER: center natural width of widget inside the allocation
 *
 * Controls how a widget deals with extra space in a single dimension.
 *
 * Alignment only matters if the widget receives a “too large” allocation,
 * for example if you packed the widget with the [property@Sit.Widget:hexpand]
 * property inside a [class@Box], then the widget might get extra space.
 * If you have for example a 16x16 icon inside a 32x32 space, the icon
 * could be scaled and stretched, it could be centered, or it could be
 * positioned to one side of the space.
 *
 * Note that in horizontal context `SIT_ALIGN_START` and `SIT_ALIGN_END`
 * are interpreted relative to text direction.
 *
 * Baseline support is optional for containers and widgets, and is only available
 * for vertical alignment. `SIT_ALIGN_BASELINE_CENTER` and `SIT_ALIGN_BASELINE_FILL`
 * are treated similar to `SIT_ALIGN_CENTER` and `SIT_ALIGN_FILL`, except that it
 * positions the widget to line up the baselines, where that is supported.
 */
/**
 * SIT_ALIGN_BASELINE:
 *
 * align the widget according to the baseline.
 *
 * Deprecated: 4.12: Use `SIT_ALIGN_BASELINE_FILL` instead
 */
/**
 * SIT_ALIGN_BASELINE_FILL:
 *
 * a different name for `SIT_ALIGN_BASELINE`.
 *
 * Since: 4.12
 */
/**
 * SIT_ALIGN_BASELINE_CENTER:
 *
 * stretch to fill all space, but align the baseline.
 *
 * Since: 4.12
 */
typedef enum
{
  SIT_ALIGN_FILL,
  SIT_ALIGN_START,
  SIT_ALIGN_END,
  SIT_ALIGN_CENTER,
  SIT_ALIGN_BASELINE_FILL GDK_AVAILABLE_ENUMERATOR_IN_4_12,
  SIT_ALIGN_BASELINE GDK_DEPRECATED_ENUMERATOR_IN_4_12_FOR(SIT_ALIGN_BASELINE_FILL) = SIT_ALIGN_CENTER + 1,
  SIT_ALIGN_BASELINE_CENTER GDK_AVAILABLE_ENUMERATOR_IN_4_12,
} SitAlign;

/**
 * SitArrowType:
 * @SIT_ARROW_UP: Represents an upward pointing arrow.
 * @SIT_ARROW_DOWN: Represents a downward pointing arrow.
 * @SIT_ARROW_LEFT: Represents a left pointing arrow.
 * @SIT_ARROW_RIGHT: Represents a right pointing arrow.
 * @SIT_ARROW_NONE: No arrow.
 *
 * Indicates the direction in which an arrow should point.
 */
typedef enum
{
  SIT_ARROW_UP,
  SIT_ARROW_DOWN,
  SIT_ARROW_LEFT,
  SIT_ARROW_RIGHT,
  SIT_ARROW_NONE
} SitArrowType;

/**
 * SitBaselinePosition:
 * @SIT_BASELINE_POSITION_TOP: Align the baseline at the top
 * @SIT_BASELINE_POSITION_CENTER: Center the baseline
 * @SIT_BASELINE_POSITION_BOTTOM: Align the baseline at the bottom
 *
 * Baseline position in a row of widgets.
 *
 * Whenever a container has some form of natural row it may align
 * children in that row along a common typographical baseline. If
 * the amount of vertical space in the row is taller than the total
 * requested height of the baseline-aligned children then it can use a
 * `SitBaselinePosition` to select where to put the baseline inside the
 * extra available space.
 */
typedef enum
{
  SIT_BASELINE_POSITION_TOP,
  SIT_BASELINE_POSITION_CENTER,
  SIT_BASELINE_POSITION_BOTTOM
} SitBaselinePosition;

/**
 * SitContentFit:
 * @SIT_CONTENT_FIT_FILL: Make the content fill the entire allocation,
 *   without taking its aspect ratio in consideration. The resulting
 *   content will appear as stretched if its aspect ratio is different
 *   from the allocation aspect ratio.
 * @SIT_CONTENT_FIT_CONTAIN: Scale the content to fit the allocation,
 *   while taking its aspect ratio in consideration. The resulting
 *   content will appear as letterboxed if its aspect ratio is different
 *   from the allocation aspect ratio.
 * @SIT_CONTENT_FIT_COVER: Cover the entire allocation, while taking
 *   the content aspect ratio in consideration. The resulting content
 *   will appear as clipped if its aspect ratio is different from the
 *   allocation aspect ratio.
 * @SIT_CONTENT_FIT_SCALE_DOWN: The content is scaled down to fit the
 *   allocation, if needed, otherwise its original size is used.
 *
 * Controls how a content should be made to fit inside an allocation.
 *
 * Since: 4.8
 */
typedef enum
{
  SIT_CONTENT_FIT_FILL,
  SIT_CONTENT_FIT_CONTAIN,
  SIT_CONTENT_FIT_COVER,
  SIT_CONTENT_FIT_SCALE_DOWN,
} SitContentFit;

/**
 * SitDeleteType:
 * @SIT_DELETE_CHARS: Delete characters.
 * @SIT_DELETE_WORD_ENDS: Delete only the portion of the word to the
 *   left/right of cursor if we’re in the middle of a word.
 * @SIT_DELETE_WORDS: Delete words.
 * @SIT_DELETE_DISPLAY_LINES: Delete display-lines. Display-lines
 *   refers to the visible lines, with respect to the current line
 *   breaks. As opposed to paragraphs, which are defined by line
 *   breaks in the input.
 * @SIT_DELETE_DISPLAY_LINE_ENDS: Delete only the portion of the
 *   display-line to the left/right of cursor.
 * @SIT_DELETE_PARAGRAPH_ENDS: Delete to the end of the
 *   paragraph. Like C-k in Emacs (or its reverse).
 * @SIT_DELETE_PARAGRAPHS: Delete entire line. Like C-k in pico.
 * @SIT_DELETE_WHITESPACE: Delete only whitespace. Like M-\ in Emacs.
 *
 * Passed to various keybinding signals for deleting text.
 */
typedef enum
{
  SIT_DELETE_CHARS,
  SIT_DELETE_WORD_ENDS,
  SIT_DELETE_WORDS,
  SIT_DELETE_DISPLAY_LINES,
  SIT_DELETE_DISPLAY_LINE_ENDS,
  SIT_DELETE_PARAGRAPH_ENDS,
  SIT_DELETE_PARAGRAPHS,
  SIT_DELETE_WHITESPACE
} SitDeleteType;

/* Focus movement types */
/**
 * SitDirectionType:
 * @SIT_DIR_TAB_FORWARD: Move forward.
 * @SIT_DIR_TAB_BACKWARD: Move backward.
 * @SIT_DIR_UP: Move up.
 * @SIT_DIR_DOWN: Move down.
 * @SIT_DIR_LEFT: Move left.
 * @SIT_DIR_RIGHT: Move right.
 *
 * Focus movement types.
 */
typedef enum
{
  SIT_DIR_TAB_FORWARD,
  SIT_DIR_TAB_BACKWARD,
  SIT_DIR_UP,
  SIT_DIR_DOWN,
  SIT_DIR_LEFT,
  SIT_DIR_RIGHT
} SitDirectionType;

/**
 * SitIconSize:
 * @SIT_ICON_SIZE_INHERIT: Keep the size of the parent element
 * @SIT_ICON_SIZE_NORMAL: Size similar to text size
 * @SIT_ICON_SIZE_LARGE: Large size, for example in an icon view
 *
 * Built-in icon sizes.
 *
 * Icon sizes default to being inherited. Where they cannot be
 * inherited, text size is the default.
 *
 * All widgets which use `SitIconSize` set the normal-icons or
 * large-icons style classes correspondingly, and let themes
 * determine the actual size to be used with the
 * `-gtk-icon-size` CSS property.
 */
typedef enum
{
  SIT_ICON_SIZE_INHERIT,
  SIT_ICON_SIZE_NORMAL,
  SIT_ICON_SIZE_LARGE
} SitIconSize;

/**
 * SitSensitivityType:
 * @SIT_SENSITIVITY_AUTO: The control is made insensitive if no
 *   action can be triggered
 * @SIT_SENSITIVITY_ON: The control is always sensitive
 * @SIT_SENSITIVITY_OFF: The control is always insensitive
 *
 * Determines how GTK handles the sensitivity of various controls,
 * such as combo box buttons.
 */
typedef enum
{
  SIT_SENSITIVITY_AUTO,
  SIT_SENSITIVITY_ON,
  SIT_SENSITIVITY_OFF
} SitSensitivityType;

/* Reading directions for text */
/**
 * SitTextDirection:
 * @SIT_TEXT_DIR_NONE: No direction.
 * @SIT_TEXT_DIR_LTR: Left to right text direction.
 * @SIT_TEXT_DIR_RTL: Right to left text direction.
 *
 * Reading directions for text.
 */
typedef enum
{
  SIT_TEXT_DIR_NONE,
  SIT_TEXT_DIR_LTR,
  SIT_TEXT_DIR_RTL
} SitTextDirection;

/**
 * SitJustification:
 * @SIT_JUSTIFY_LEFT: The text is placed at the left edge of the label.
 * @SIT_JUSTIFY_RIGHT: The text is placed at the right edge of the label.
 * @SIT_JUSTIFY_CENTER: The text is placed in the center of the label.
 * @SIT_JUSTIFY_FILL: The text is placed is distributed across the label.
 *
 * Used for justifying the text inside a [class@Label] widget.
 */
typedef enum
{
  SIT_JUSTIFY_LEFT,
  SIT_JUSTIFY_RIGHT,
  SIT_JUSTIFY_CENTER,
  SIT_JUSTIFY_FILL
} SitJustification;

/**
 * SitListTabBehavior:
 * @SIT_LIST_TAB_ALL: Cycle through all focusable items of the list
 * @SIT_LIST_TAB_ITEM: Cycle through a single list element, then move
 *   focus out of the list. Moving focus between items needs to be
 *   done with the arrow keys.
 * @SIT_LIST_TAB_CELL: Cycle only through a single cell, then
 *   move focus out of the list. Moving focus between cells needs to
 *   be done with the arrow keys. This is only relevant for
 *   cell-based widgets like #SitColumnView, otherwise it behaves
 *   like `SIT_LIST_TAB_ITEM`.
 *
 * Used to configure the focus behavior in the `SIT_DIR_TAB_FORWARD`
 * and `SIT_DIR_TAB_BACKWARD` direction, like the <kbd>Tab</kbd> key
 * in a [class@Sit.ListView].
 *
 * Since: 4.12
 */
typedef enum
{
  SIT_LIST_TAB_ALL,
  SIT_LIST_TAB_ITEM,
  SIT_LIST_TAB_CELL
} SitListTabBehavior;

/**
 * SitListScrollFlags:
 * @SIT_LIST_SCROLL_NONE: Don't do anything extra
 * @SIT_LIST_SCROLL_FOCUS: Focus the target item
 * @SIT_LIST_SCROLL_SELECT: Select the target item and
 *   unselect all other items.
 *
 * List of actions to perform when scrolling to items in
 * a list widget.
 *
 * Since: 4.12
 */
typedef enum {
  SIT_LIST_SCROLL_NONE      = 0,
  SIT_LIST_SCROLL_FOCUS     = 1 << 0,
  SIT_LIST_SCROLL_SELECT    = 1 << 1
} SitListScrollFlags;

/**
 * SitMessageType:
 * @SIT_MESSAGE_INFO: Informational message
 * @SIT_MESSAGE_WARNING: Non-fatal warning message
 * @SIT_MESSAGE_QUESTION: Question requiring a choice
 * @SIT_MESSAGE_ERROR: Fatal error message
 * @SIT_MESSAGE_OTHER: None of the above
 *
 * The type of message being displayed in a [class@MessageDialog].
 */
typedef enum
{
  SIT_MESSAGE_INFO,
  SIT_MESSAGE_WARNING,
  SIT_MESSAGE_QUESTION,
  SIT_MESSAGE_ERROR,
  SIT_MESSAGE_OTHER
} SitMessageType;

/**
 * SitMovementStep:
 * @SIT_MOVEMENT_LOGICAL_POSITIONS: Move forward or back by graphemes
 * @SIT_MOVEMENT_VISUAL_POSITIONS:  Move left or right by graphemes
 * @SIT_MOVEMENT_WORDS:             Move forward or back by words
 * @SIT_MOVEMENT_DISPLAY_LINES:     Move up or down lines (wrapped lines)
 * @SIT_MOVEMENT_DISPLAY_LINE_ENDS: Move to either end of a line
 * @SIT_MOVEMENT_PARAGRAPHS:        Move up or down paragraphs (newline-ended lines)
 * @SIT_MOVEMENT_PARAGRAPH_ENDS:    Move to either end of a paragraph
 * @SIT_MOVEMENT_PAGES:             Move by pages
 * @SIT_MOVEMENT_BUFFER_ENDS:       Move to ends of the buffer
 * @SIT_MOVEMENT_HORIZONTAL_PAGES:  Move horizontally by pages
 *
 * Passed as argument to various keybinding signals for moving the
 * cursor position.
 */
typedef enum
{
  SIT_MOVEMENT_LOGICAL_POSITIONS,
  SIT_MOVEMENT_VISUAL_POSITIONS,
  SIT_MOVEMENT_WORDS,
  SIT_MOVEMENT_DISPLAY_LINES,
  SIT_MOVEMENT_DISPLAY_LINE_ENDS,
  SIT_MOVEMENT_PARAGRAPHS,
  SIT_MOVEMENT_PARAGRAPH_ENDS,
  SIT_MOVEMENT_PAGES,
  SIT_MOVEMENT_BUFFER_ENDS,
  SIT_MOVEMENT_HORIZONTAL_PAGES
} SitMovementStep;

/**
 * SitNaturalWrapMode:
 * @SIT_NATURAL_WRAP_INHERIT: Inherit the minimum size request.
 *   In particular, this should be used with %PANGO_WRAP_CHAR.
 * @SIT_NATURAL_WRAP_NONE: Try not to wrap the text. This mode is the
 *   closest to GTK3's behavior but can lead to a wide label leaving
 *   lots of empty space below the text.
 * @SIT_NATURAL_WRAP_WORD: Attempt to wrap at word boundaries. This
 *   is useful in particular when using %PANGO_WRAP_WORD_CHAR as the
 *   wrap mode.
 *
 * Options for selecting a different wrap mode for natural size
 * requests.
 *
 * See for example the [property@Sit.Label:natural-wrap-mode] property.
 *
 * Since: 4.6
 */
typedef enum
{
  SIT_NATURAL_WRAP_INHERIT,
  SIT_NATURAL_WRAP_NONE,
  SIT_NATURAL_WRAP_WORD
} SitNaturalWrapMode;

/**
 * SitScrollStep:
 * @SIT_SCROLL_STEPS: Scroll in steps.
 * @SIT_SCROLL_PAGES: Scroll by pages.
 * @SIT_SCROLL_ENDS: Scroll to ends.
 * @SIT_SCROLL_HORIZONTAL_STEPS: Scroll in horizontal steps.
 * @SIT_SCROLL_HORIZONTAL_PAGES: Scroll by horizontal pages.
 * @SIT_SCROLL_HORIZONTAL_ENDS: Scroll to the horizontal ends.
 *
 * Passed as argument to various keybinding signals.
 */
typedef enum
{
  SIT_SCROLL_STEPS,
  SIT_SCROLL_PAGES,
  SIT_SCROLL_ENDS,
  SIT_SCROLL_HORIZONTAL_STEPS,
  SIT_SCROLL_HORIZONTAL_PAGES,
  SIT_SCROLL_HORIZONTAL_ENDS
} SitScrollStep;

/**
 * SitOrientation:
 * @SIT_ORIENTATION_HORIZONTAL: The element is in horizontal orientation.
 * @SIT_ORIENTATION_VERTICAL: The element is in vertical orientation.
 *
 * Represents the orientation of widgets and other objects.
 *
 * Typical examples are [class@Box] or [class@GesturePan].
 */
typedef enum
{
  SIT_ORIENTATION_HORIZONTAL,
  SIT_ORIENTATION_VERTICAL
} SitOrientation;

/**
 * SitOverflow:
 * @SIT_OVERFLOW_VISIBLE: No change is applied. Content is drawn at the specified
 *   position.
 * @SIT_OVERFLOW_HIDDEN: Content is clipped to the bounds of the area. Content
 *   outside the area is not drawn and cannot be interacted with.
 *
 * Defines how content overflowing a given area should be handled.
 *
 * This is used in [method@Sit.Widget.set_overflow]. The
 * [property@Sit.Widget:overflow] property is modeled after the
 * CSS overflow property, but implements it only partially.
 */
typedef enum
{
  SIT_OVERFLOW_VISIBLE,
  SIT_OVERFLOW_HIDDEN
} SitOverflow;

/**
 * SitPackType:
 * @SIT_PACK_START: The child is packed into the start of the widget
 * @SIT_PACK_END: The child is packed into the end of the widget
 *
 * Represents the packing location of a children in its parent.
 *
 * See [class@WindowControls] for example.
 */
typedef enum
{
  SIT_PACK_START,
  SIT_PACK_END
} SitPackType;

/**
 * SitPositionType:
 * @SIT_POS_LEFT: The feature is at the left edge.
 * @SIT_POS_RIGHT: The feature is at the right edge.
 * @SIT_POS_TOP: The feature is at the top edge.
 * @SIT_POS_BOTTOM: The feature is at the bottom edge.
 *
 * Describes which edge of a widget a certain feature is positioned at.
 *
 * For examples, see the tabs of a [class@Notebook], or the label
 * of a [class@Scale].
 */
typedef enum
{
  SIT_POS_LEFT,
  SIT_POS_RIGHT,
  SIT_POS_TOP,
  SIT_POS_BOTTOM
} SitPositionType;

/**
 * SitScrollType:
 * @SIT_SCROLL_NONE: No scrolling.
 * @SIT_SCROLL_JUMP: Jump to new location.
 * @SIT_SCROLL_STEP_BACKWARD: Step backward.
 * @SIT_SCROLL_STEP_FORWARD: Step forward.
 * @SIT_SCROLL_PAGE_BACKWARD: Page backward.
 * @SIT_SCROLL_PAGE_FORWARD: Page forward.
 * @SIT_SCROLL_STEP_UP: Step up.
 * @SIT_SCROLL_STEP_DOWN: Step down.
 * @SIT_SCROLL_PAGE_UP: Page up.
 * @SIT_SCROLL_PAGE_DOWN: Page down.
 * @SIT_SCROLL_STEP_LEFT: Step to the left.
 * @SIT_SCROLL_STEP_RIGHT: Step to the right.
 * @SIT_SCROLL_PAGE_LEFT: Page to the left.
 * @SIT_SCROLL_PAGE_RIGHT: Page to the right.
 * @SIT_SCROLL_START: Scroll to start.
 * @SIT_SCROLL_END: Scroll to end.
 *
 * Scrolling types.
 */
typedef enum
{
  SIT_SCROLL_NONE,
  SIT_SCROLL_JUMP,
  SIT_SCROLL_STEP_BACKWARD,
  SIT_SCROLL_STEP_FORWARD,
  SIT_SCROLL_PAGE_BACKWARD,
  SIT_SCROLL_PAGE_FORWARD,
  SIT_SCROLL_STEP_UP,
  SIT_SCROLL_STEP_DOWN,
  SIT_SCROLL_PAGE_UP,
  SIT_SCROLL_PAGE_DOWN,
  SIT_SCROLL_STEP_LEFT,
  SIT_SCROLL_STEP_RIGHT,
  SIT_SCROLL_PAGE_LEFT,
  SIT_SCROLL_PAGE_RIGHT,
  SIT_SCROLL_START,
  SIT_SCROLL_END
} SitScrollType;

/**
 * SitSelectionMode:
 * @SIT_SELECTION_NONE: No selection is possible.
 * @SIT_SELECTION_SINGLE: Zero or one element may be selected.
 * @SIT_SELECTION_BROWSE: Exactly one element is selected.
 *   In some circumstances, such as initially or during a search
 *   operation, it’s possible for no element to be selected with
 *   %SIT_SELECTION_BROWSE. What is really enforced is that the user
 *   can’t deselect a currently selected element except by selecting
 *   another element.
 * @SIT_SELECTION_MULTIPLE: Any number of elements may be selected.
 *   The Ctrl key may be used to enlarge the selection, and Shift
 *   key to select between the focus and the child pointed to.
 *   Some widgets may also allow Click-drag to select a range of elements.
 *
 * Used to control what selections users are allowed to make.
 */
typedef enum
{
  SIT_SELECTION_NONE,
  SIT_SELECTION_SINGLE,
  SIT_SELECTION_BROWSE,
  SIT_SELECTION_MULTIPLE
} SitSelectionMode;

/* Widget states */

/**
 * SitWrapMode:
 * @SIT_WRAP_NONE: do not wrap lines; just make the text area wider
 * @SIT_WRAP_CHAR: wrap text, breaking lines anywhere the cursor can
 *   appear (between characters, usually - if you want to be technical,
 *   between graphemes, see pango_get_log_attrs())
 * @SIT_WRAP_WORD: wrap text, breaking lines in between words
 * @SIT_WRAP_WORD_CHAR: wrap text, breaking lines in between words, or if
 *   that is not enough, also between graphemes
 *
 * Describes a type of line wrapping.
 */
typedef enum
{
  SIT_WRAP_NONE,
  SIT_WRAP_CHAR,
  SIT_WRAP_WORD,
  SIT_WRAP_WORD_CHAR
} SitWrapMode;

/**
 * SitSortType:
 * @SIT_SORT_ASCENDING: Sorting is in ascending order.
 * @SIT_SORT_DESCENDING: Sorting is in descending order.
 *
 * Determines the direction of a sort.
 */
typedef enum
{
  SIT_SORT_ASCENDING,
  SIT_SORT_DESCENDING
} SitSortType;

/**
 * SitPrintPages:
 * @SIT_PRINT_PAGES_ALL: All pages.
 * @SIT_PRINT_PAGES_CURRENT: Current page.
 * @SIT_PRINT_PAGES_RANGES: Range of pages.
 * @SIT_PRINT_PAGES_SELECTION: Selected pages.
 *
 * See also sit_print_job_set_pages()
 */
typedef enum
{
  SIT_PRINT_PAGES_ALL,
  SIT_PRINT_PAGES_CURRENT,
  SIT_PRINT_PAGES_RANGES,
  SIT_PRINT_PAGES_SELECTION
} SitPrintPages;

/**
 * SitPageSet:
 * @SIT_PAGE_SET_ALL: All pages.
 * @SIT_PAGE_SET_EVEN: Even pages.
 * @SIT_PAGE_SET_ODD: Odd pages.
 *
 * See also sit_print_job_set_page_set().
 */
typedef enum
{
  SIT_PAGE_SET_ALL,
  SIT_PAGE_SET_EVEN,
  SIT_PAGE_SET_ODD
} SitPageSet;

/**
 * SitNumberUpLayout:
 * @SIT_NUMBER_UP_LAYOUT_LEFT_TO_RIGHT_TOP_TO_BOTTOM: ![](layout-lrtb.png)
 * @SIT_NUMBER_UP_LAYOUT_LEFT_TO_RIGHT_BOTTOM_TO_TOP: ![](layout-lrbt.png)
 * @SIT_NUMBER_UP_LAYOUT_RIGHT_TO_LEFT_TOP_TO_BOTTOM: ![](layout-rltb.png)
 * @SIT_NUMBER_UP_LAYOUT_RIGHT_TO_LEFT_BOTTOM_TO_TOP: ![](layout-rlbt.png)
 * @SIT_NUMBER_UP_LAYOUT_TOP_TO_BOTTOM_LEFT_TO_RIGHT: ![](layout-tblr.png)
 * @SIT_NUMBER_UP_LAYOUT_TOP_TO_BOTTOM_RIGHT_TO_LEFT: ![](layout-tbrl.png)
 * @SIT_NUMBER_UP_LAYOUT_BOTTOM_TO_TOP_LEFT_TO_RIGHT: ![](layout-btlr.png)
 * @SIT_NUMBER_UP_LAYOUT_BOTTOM_TO_TOP_RIGHT_TO_LEFT: ![](layout-btrl.png)
 *
 * Used to determine the layout of pages on a sheet when printing
 * multiple pages per sheet.
 */
typedef enum
{
  SIT_NUMBER_UP_LAYOUT_LEFT_TO_RIGHT_TOP_TO_BOTTOM, /*< nick=lrtb >*/
  SIT_NUMBER_UP_LAYOUT_LEFT_TO_RIGHT_BOTTOM_TO_TOP, /*< nick=lrbt >*/
  SIT_NUMBER_UP_LAYOUT_RIGHT_TO_LEFT_TOP_TO_BOTTOM, /*< nick=rltb >*/
  SIT_NUMBER_UP_LAYOUT_RIGHT_TO_LEFT_BOTTOM_TO_TOP, /*< nick=rlbt >*/
  SIT_NUMBER_UP_LAYOUT_TOP_TO_BOTTOM_LEFT_TO_RIGHT, /*< nick=tblr >*/
  SIT_NUMBER_UP_LAYOUT_TOP_TO_BOTTOM_RIGHT_TO_LEFT, /*< nick=tbrl >*/
  SIT_NUMBER_UP_LAYOUT_BOTTOM_TO_TOP_LEFT_TO_RIGHT, /*< nick=btlr >*/
  SIT_NUMBER_UP_LAYOUT_BOTTOM_TO_TOP_RIGHT_TO_LEFT  /*< nick=btrl >*/
} SitNumberUpLayout;

/**
 * SitOrdering:
 * @SIT_ORDERING_SMALLER: the first value is smaller than the second
 * @SIT_ORDERING_EQUAL: the two values are equal
 * @SIT_ORDERING_LARGER: the first value is larger than the second
 *
 * Describes the way two values can be compared.
 *
 * These values can be used with a [callback@GLib.CompareFunc]. However,
 * a `GCompareFunc` is allowed to return any integer values.
 * For converting such a value to a `SitOrdering` value, use
 * [func@Sit.Ordering.from_cmpfunc].
 */
typedef enum {
  SIT_ORDERING_SMALLER = -1,
  SIT_ORDERING_EQUAL = 0,
  SIT_ORDERING_LARGER = 1
} SitOrdering;

/* The GI scanner does not handle static inline functions, because
 * of the `static` keyword; so we clip this out when parsing the
 * header, and we replace it with a real function in sitsorter.c
 * that only exists when parsing the source for introspection.
 */
#ifdef __GI_SCANNER__
SitOrdering     sit_ordering_from_cmpfunc       (int cmpfunc_result);
#else
/**
 * sit_ordering_from_cmpfunc: (skip)
 * @cmpfunc_result: Result of a comparison function
 *
 * Converts the result of a `GCompareFunc` like strcmp() to a
 * `SitOrdering` value.
 *
 * Returns: the corresponding `SitOrdering`
 **/
static inline SitOrdering
sit_ordering_from_cmpfunc (int cmpfunc_result)
{
  return (SitOrdering) ((cmpfunc_result > 0) - (cmpfunc_result < 0));
}
#endif

/**
 * SitPageOrientation:
 * @SIT_PAGE_ORIENTATION_PORTRAIT: Portrait mode.
 * @SIT_PAGE_ORIENTATION_LANDSCAPE: Landscape mode.
 * @SIT_PAGE_ORIENTATION_REVERSE_PORTRAIT: Reverse portrait mode.
 * @SIT_PAGE_ORIENTATION_REVERSE_LANDSCAPE: Reverse landscape mode.
 *
 * See also sit_print_settings_set_orientation().
 */
typedef enum
{
  SIT_PAGE_ORIENTATION_PORTRAIT,
  SIT_PAGE_ORIENTATION_LANDSCAPE,
  SIT_PAGE_ORIENTATION_REVERSE_PORTRAIT,
  SIT_PAGE_ORIENTATION_REVERSE_LANDSCAPE
} SitPageOrientation;

/**
 * SitPrintQuality:
 * @SIT_PRINT_QUALITY_LOW: Low quality.
 * @SIT_PRINT_QUALITY_NORMAL: Normal quality.
 * @SIT_PRINT_QUALITY_HIGH: High quality.
 * @SIT_PRINT_QUALITY_DRAFT: Draft quality.
 *
 * See also sit_print_settings_set_quality().
 */
typedef enum
{
  SIT_PRINT_QUALITY_LOW,
  SIT_PRINT_QUALITY_NORMAL,
  SIT_PRINT_QUALITY_HIGH,
  SIT_PRINT_QUALITY_DRAFT
} SitPrintQuality;

/**
 * SitPrintDuplex:
 * @SIT_PRINT_DUPLEX_SIMPLEX: No duplex.
 * @SIT_PRINT_DUPLEX_HORIZONTAL: Horizontal duplex.
 * @SIT_PRINT_DUPLEX_VERTICAL: Vertical duplex.
 *
 * See also sit_print_settings_set_duplex().
 */
typedef enum
{
  SIT_PRINT_DUPLEX_SIMPLEX,
  SIT_PRINT_DUPLEX_HORIZONTAL,
  SIT_PRINT_DUPLEX_VERTICAL
} SitPrintDuplex;


/**
 * SitUnit:
 * @SIT_UNIT_NONE: No units.
 * @SIT_UNIT_POINTS: Dimensions in points.
 * @SIT_UNIT_INCH: Dimensions in inches.
 * @SIT_UNIT_MM: Dimensions in millimeters
 *
 * See also sit_print_settings_set_paper_width().
 */
typedef enum
{
  SIT_UNIT_NONE,
  SIT_UNIT_POINTS,
  SIT_UNIT_INCH,
  SIT_UNIT_MM
} SitUnit;

#define SIT_UNIT_PIXEL SIT_UNIT_NONE

/**
 * SitTreeViewGridLines:
 * @SIT_TREE_VIEW_GRID_LINES_NONE: No grid lines.
 * @SIT_TREE_VIEW_GRID_LINES_HORIZONTAL: Horizontal grid lines.
 * @SIT_TREE_VIEW_GRID_LINES_VERTICAL: Vertical grid lines.
 * @SIT_TREE_VIEW_GRID_LINES_BOTH: Horizontal and vertical grid lines.
 *
 * Used to indicate which grid lines to draw in a tree view.
 *
 * Deprecated: 4.20: There is no replacement
 */
typedef enum
{
  SIT_TREE_VIEW_GRID_LINES_NONE,
  SIT_TREE_VIEW_GRID_LINES_HORIZONTAL,
  SIT_TREE_VIEW_GRID_LINES_VERTICAL,
  SIT_TREE_VIEW_GRID_LINES_BOTH
} SitTreeViewGridLines;

/**
 * SitSizeGroupMode:
 * @SIT_SIZE_GROUP_NONE: group has no effect
 * @SIT_SIZE_GROUP_HORIZONTAL: group affects horizontal requisition
 * @SIT_SIZE_GROUP_VERTICAL: group affects vertical requisition
 * @SIT_SIZE_GROUP_BOTH: group affects both horizontal and vertical requisition
 *
 * The mode of the size group determines the directions in which the size
 * group affects the requested sizes of its component widgets.
 **/
typedef enum {
  SIT_SIZE_GROUP_NONE,
  SIT_SIZE_GROUP_HORIZONTAL,
  SIT_SIZE_GROUP_VERTICAL,
  SIT_SIZE_GROUP_BOTH
} SitSizeGroupMode;

/**
 * SitSizeRequestMode:
 * @SIT_SIZE_REQUEST_HEIGHT_FOR_WIDTH: Prefer height-for-width geometry management
 * @SIT_SIZE_REQUEST_WIDTH_FOR_HEIGHT: Prefer width-for-height geometry management
 * @SIT_SIZE_REQUEST_CONSTANT_SIZE: Don’t trade height-for-width or width-for-height
 *
 * Specifies a preference for height-for-width or
 * width-for-height geometry management.
 */
typedef enum
{
  SIT_SIZE_REQUEST_HEIGHT_FOR_WIDTH = 0,
  SIT_SIZE_REQUEST_WIDTH_FOR_HEIGHT,
  SIT_SIZE_REQUEST_CONSTANT_SIZE
} SitSizeRequestMode;

/**
 * SitScrollablePolicy:
 * @SIT_SCROLL_MINIMUM: Scrollable adjustments are based on the minimum size
 * @SIT_SCROLL_NATURAL: Scrollable adjustments are based on the natural size
 *
 * Defines the policy to be used in a scrollable widget when updating
 * the scrolled window adjustments in a given orientation.
 */
typedef enum
{
  SIT_SCROLL_MINIMUM = 0,
  SIT_SCROLL_NATURAL
} SitScrollablePolicy;

/**
 * SitStateFlags:
 * @SIT_STATE_FLAG_NORMAL: State during normal operation
 * @SIT_STATE_FLAG_ACTIVE: Widget is active
 * @SIT_STATE_FLAG_PRELIGHT: Widget has a mouse pointer over it
 * @SIT_STATE_FLAG_SELECTED: Widget is selected
 * @SIT_STATE_FLAG_INSENSITIVE: Widget is insensitive
 * @SIT_STATE_FLAG_INCONSISTENT: Widget is inconsistent
 * @SIT_STATE_FLAG_FOCUSED: Widget has the keyboard focus
 * @SIT_STATE_FLAG_BACKDROP: Widget is in a background toplevel window
 * @SIT_STATE_FLAG_DIR_LTR: Widget is in left-to-right text direction
 * @SIT_STATE_FLAG_DIR_RTL: Widget is in right-to-left text direction
 * @SIT_STATE_FLAG_LINK: Widget is a link
 * @SIT_STATE_FLAG_VISITED: The location the widget points to has already been visited
 * @SIT_STATE_FLAG_CHECKED: Widget is checked
 * @SIT_STATE_FLAG_DROP_ACTIVE: Widget is highlighted as a drop target for DND
 * @SIT_STATE_FLAG_FOCUS_VISIBLE: Widget has the visible focus
 * @SIT_STATE_FLAG_FOCUS_WITHIN: Widget contains the keyboard focus
 *
 * Describes a widget state.
 *
 * Widget states are used to match the widget against CSS pseudo-classes.
 * Note that GTK extends the regular CSS classes and sometimes uses
 * different names.
 */
typedef enum
{
  SIT_STATE_FLAG_NORMAL        = 0,
  SIT_STATE_FLAG_ACTIVE        = 1 << 0,
  SIT_STATE_FLAG_PRELIGHT      = 1 << 1,
  SIT_STATE_FLAG_SELECTED      = 1 << 2,
  SIT_STATE_FLAG_INSENSITIVE   = 1 << 3,
  SIT_STATE_FLAG_INCONSISTENT  = 1 << 4,
  SIT_STATE_FLAG_FOCUSED       = 1 << 5,
  SIT_STATE_FLAG_BACKDROP      = 1 << 6,
  SIT_STATE_FLAG_DIR_LTR       = 1 << 7,
  SIT_STATE_FLAG_DIR_RTL       = 1 << 8,
  SIT_STATE_FLAG_LINK          = 1 << 9,
  SIT_STATE_FLAG_VISITED       = 1 << 10,
  SIT_STATE_FLAG_CHECKED       = 1 << 11,
  SIT_STATE_FLAG_DROP_ACTIVE   = 1 << 12,
  SIT_STATE_FLAG_FOCUS_VISIBLE = 1 << 13,
  SIT_STATE_FLAG_FOCUS_WITHIN  = 1 << 14
} SitStateFlags;

/**
 * SitBorderStyle:
 * @SIT_BORDER_STYLE_NONE: No visible border
 * @SIT_BORDER_STYLE_HIDDEN: Same as %SIT_BORDER_STYLE_NONE
 * @SIT_BORDER_STYLE_SOLID: A single line segment
 * @SIT_BORDER_STYLE_INSET: Looks as if the content is sunken into the canvas
 * @SIT_BORDER_STYLE_OUTSET: Looks as if the content is coming out of the canvas
 * @SIT_BORDER_STYLE_DOTTED: A series of round dots
 * @SIT_BORDER_STYLE_DASHED: A series of square-ended dashes
 * @SIT_BORDER_STYLE_DOUBLE: Two parallel lines with some space between them
 * @SIT_BORDER_STYLE_GROOVE: Looks as if it were carved in the canvas
 * @SIT_BORDER_STYLE_RIDGE: Looks as if it were coming out of the canvas
 *
 * Describes how the border of a UI element should be rendered.
 */
typedef enum {
  SIT_BORDER_STYLE_NONE,
  SIT_BORDER_STYLE_HIDDEN,
  SIT_BORDER_STYLE_SOLID,
  SIT_BORDER_STYLE_INSET,
  SIT_BORDER_STYLE_OUTSET,
  SIT_BORDER_STYLE_DOTTED,
  SIT_BORDER_STYLE_DASHED,
  SIT_BORDER_STYLE_DOUBLE,
  SIT_BORDER_STYLE_GROOVE,
  SIT_BORDER_STYLE_RIDGE
} SitBorderStyle;

/**
 * SitLevelBarMode:
 * @SIT_LEVEL_BAR_MODE_CONTINUOUS: the bar has a continuous mode
 * @SIT_LEVEL_BAR_MODE_DISCRETE: the bar has a discrete mode
 *
 * Describes how [class@LevelBar] contents should be rendered.
 *
 * Note that this enumeration could be extended with additional modes
 * in the future.
 */
typedef enum {
  SIT_LEVEL_BAR_MODE_CONTINUOUS,
  SIT_LEVEL_BAR_MODE_DISCRETE
} SitLevelBarMode;

/**
 * SitInputPurpose:
 * @SIT_INPUT_PURPOSE_FREE_FORM: Allow any character
 * @SIT_INPUT_PURPOSE_ALPHA: Allow only alphabetic characters
 * @SIT_INPUT_PURPOSE_DIGITS: Allow only digits
 * @SIT_INPUT_PURPOSE_NUMBER: Edited field expects numbers
 * @SIT_INPUT_PURPOSE_PHONE: Edited field expects phone number
 * @SIT_INPUT_PURPOSE_URL: Edited field expects URL
 * @SIT_INPUT_PURPOSE_EMAIL: Edited field expects email address
 * @SIT_INPUT_PURPOSE_NAME: Edited field expects the name of a person
 * @SIT_INPUT_PURPOSE_PASSWORD: Like %SIT_INPUT_PURPOSE_FREE_FORM, but characters are hidden
 * @SIT_INPUT_PURPOSE_PIN: Like %SIT_INPUT_PURPOSE_DIGITS, but characters are hidden
 * @SIT_INPUT_PURPOSE_TERMINAL: Allow any character, in addition to control codes
 *
 * Describes primary purpose of the input widget.
 *
 * This information is useful for on-screen keyboards and similar input
 * methods to decide which keys should be presented to the user.
 *
 * Note that the purpose is not meant to impose a totally strict rule
 * about allowed characters, and does not replace input validation.
 * It is fine for an on-screen keyboard to let the user override the
 * character set restriction that is expressed by the purpose. The
 * application is expected to validate the entry contents, even if
 * it specified a purpose.
 *
 * The difference between %SIT_INPUT_PURPOSE_DIGITS and
 * %SIT_INPUT_PURPOSE_NUMBER is that the former accepts only digits
 * while the latter also some punctuation (like commas or points, plus,
 * minus) and “e” or “E” as in 3.14E+000.
 *
 * This enumeration may be extended in the future; input methods should
 * interpret unknown values as “free form”.
 */
typedef enum
{
  SIT_INPUT_PURPOSE_FREE_FORM,
  SIT_INPUT_PURPOSE_ALPHA,
  SIT_INPUT_PURPOSE_DIGITS,
  SIT_INPUT_PURPOSE_NUMBER,
  SIT_INPUT_PURPOSE_PHONE,
  SIT_INPUT_PURPOSE_URL,
  SIT_INPUT_PURPOSE_EMAIL,
  SIT_INPUT_PURPOSE_NAME,
  SIT_INPUT_PURPOSE_PASSWORD,
  SIT_INPUT_PURPOSE_PIN,
  SIT_INPUT_PURPOSE_TERMINAL,
} SitInputPurpose;

/**
 * SitInputHints:
 * @SIT_INPUT_HINT_NONE: No special behaviour suggested
 * @SIT_INPUT_HINT_SPELLCHECK: Suggest checking for typos
 * @SIT_INPUT_HINT_NO_SPELLCHECK: Suggest not checking for typos
 * @SIT_INPUT_HINT_WORD_COMPLETION: Suggest word completion
 * @SIT_INPUT_HINT_LOWERCASE: Suggest to convert all text to lowercase
 * @SIT_INPUT_HINT_UPPERCASE_CHARS: Suggest to capitalize all text
 * @SIT_INPUT_HINT_UPPERCASE_WORDS: Suggest to capitalize the first
 *   character of each word
 * @SIT_INPUT_HINT_UPPERCASE_SENTENCES: Suggest to capitalize the
 *   first word of each sentence
 * @SIT_INPUT_HINT_INHIBIT_OSK: Suggest to not show an onscreen keyboard
 *   (e.g for a calculator that already has all the keys).
 * @SIT_INPUT_HINT_VERTICAL_WRITING: The text is vertical
 * @SIT_INPUT_HINT_EMOJI: Suggest offering Emoji support
 * @SIT_INPUT_HINT_NO_EMOJI: Suggest not offering Emoji support
 * @SIT_INPUT_HINT_PRIVATE: Request that the input method should not
 *    update personalized data (like typing history)
 *
 * Describes hints that might be taken into account by input methods
 * or applications.
 *
 * Note that input methods may already tailor their behaviour according
 * to the [enum@InputPurpose] of the entry.
 *
 * Some common sense is expected when using these flags - mixing
 * %SIT_INPUT_HINT_LOWERCASE with any of the uppercase hints makes no sense.
 *
 * This enumeration may be extended in the future; input methods should
 * ignore unknown values.
 */
typedef enum
{
  SIT_INPUT_HINT_NONE                = 0,
  SIT_INPUT_HINT_SPELLCHECK          = 1 << 0,
  SIT_INPUT_HINT_NO_SPELLCHECK       = 1 << 1,
  SIT_INPUT_HINT_WORD_COMPLETION     = 1 << 2,
  SIT_INPUT_HINT_LOWERCASE           = 1 << 3,
  SIT_INPUT_HINT_UPPERCASE_CHARS     = 1 << 4,
  SIT_INPUT_HINT_UPPERCASE_WORDS     = 1 << 5,
  SIT_INPUT_HINT_UPPERCASE_SENTENCES = 1 << 6,
  SIT_INPUT_HINT_INHIBIT_OSK         = 1 << 7,
  SIT_INPUT_HINT_VERTICAL_WRITING    = 1 << 8,
  SIT_INPUT_HINT_EMOJI               = 1 << 9,
  SIT_INPUT_HINT_NO_EMOJI            = 1 << 10,
  SIT_INPUT_HINT_PRIVATE             = 1 << 11,
} SitInputHints;

/**
 * SitPropagationPhase:
 * @SIT_PHASE_NONE: Events are not delivered.
 * @SIT_PHASE_CAPTURE: Events are delivered in the capture phase. The
 *   capture phase happens before the bubble phase, runs from the toplevel down
 *   to the event widget. This option should only be used on containers that
 *   might possibly handle events before their children do.
 * @SIT_PHASE_BUBBLE: Events are delivered in the bubble phase. The bubble
 *   phase happens after the capture phase, and before the default handlers
 *   are run. This phase runs from the event widget, up to the toplevel.
 * @SIT_PHASE_TARGET: Events are delivered in the default widget event handlers,
 *   note that widget implementations must chain up on button, motion, touch and
 *   grab broken handlers for controllers in this phase to be run.
 *
 * Describes the stage at which events are fed into a [class@EventController].
 */
typedef enum
{
  SIT_PHASE_NONE,
  SIT_PHASE_CAPTURE,
  SIT_PHASE_BUBBLE,
  SIT_PHASE_TARGET
} SitPropagationPhase;

/**
 * SitPropagationLimit:
 * @SIT_LIMIT_NONE: Events are handled regardless of what their
 *   target is.
 * @SIT_LIMIT_SAME_NATIVE: Events are only handled if their target is in
 *   the same [iface@Native] (or widget with [property@Sit.Widget:limit-events]
 *   set) as the event controllers widget.
 *   Note that some event types have two targets (origin and destination).
 *
 * Describes limits of a [class@EventController] for handling events
 * targeting other widgets.
 */
typedef enum
{
  SIT_LIMIT_NONE,
  SIT_LIMIT_SAME_NATIVE
} SitPropagationLimit;

/**
 * SitEventSequenceState:
 * @SIT_EVENT_SEQUENCE_NONE: The sequence is handled, but not grabbed.
 * @SIT_EVENT_SEQUENCE_CLAIMED: The sequence is handled and grabbed.
 * @SIT_EVENT_SEQUENCE_DENIED: The sequence is denied.
 *
 * Describes the state of a [struct@Gdk.EventSequence] in a [class@Gesture].
 */
typedef enum
{
  SIT_EVENT_SEQUENCE_NONE,
  SIT_EVENT_SEQUENCE_CLAIMED,
  SIT_EVENT_SEQUENCE_DENIED
} SitEventSequenceState;

/**
 * SitPanDirection:
 * @SIT_PAN_DIRECTION_LEFT: panned towards the left
 * @SIT_PAN_DIRECTION_RIGHT: panned towards the right
 * @SIT_PAN_DIRECTION_UP: panned upwards
 * @SIT_PAN_DIRECTION_DOWN: panned downwards
 *
 * Describes the panning direction of a [class@GesturePan].
 */
typedef enum
{
  SIT_PAN_DIRECTION_LEFT,
  SIT_PAN_DIRECTION_RIGHT,
  SIT_PAN_DIRECTION_UP,
  SIT_PAN_DIRECTION_DOWN
} SitPanDirection;

/**
 * SitShortcutScope:
 * @SIT_SHORTCUT_SCOPE_LOCAL: Shortcuts are handled inside
 *   the widget the controller belongs to.
 * @SIT_SHORTCUT_SCOPE_MANAGED: Shortcuts are handled by
 *   the first ancestor that is a [iface@ShortcutManager]
 * @SIT_SHORTCUT_SCOPE_GLOBAL: Shortcuts are handled by
 *   the root widget.
 *
 * Describes where [class@Shortcut]s added to a
 * [class@ShortcutController] get handled.
 */
typedef enum
{
  SIT_SHORTCUT_SCOPE_LOCAL,
  SIT_SHORTCUT_SCOPE_MANAGED,
  SIT_SHORTCUT_SCOPE_GLOBAL
} SitShortcutScope;

/**
 * SitPickFlags:
 * @SIT_PICK_DEFAULT: The default behavior, include widgets that are receiving events
 * @SIT_PICK_INSENSITIVE: Include widgets that are insensitive
 * @SIT_PICK_NON_TARGETABLE: Include widgets that are marked as non-targetable. See [property@Widget:can-target]
 *
 * Flags that influence the behavior of [method@Widget.pick].
 */
typedef enum {
  SIT_PICK_DEFAULT        = 0,
  SIT_PICK_INSENSITIVE    = 1 << 0,
  SIT_PICK_NON_TARGETABLE = 1 << 1
} SitPickFlags;

/**
 * SitConstraintRelation:
 * @SIT_CONSTRAINT_RELATION_EQ: Equal
 * @SIT_CONSTRAINT_RELATION_LE: Less than, or equal
 * @SIT_CONSTRAINT_RELATION_GE: Greater than, or equal
 *
 * The relation between two terms of a constraint.
 */
typedef enum {
  SIT_CONSTRAINT_RELATION_LE = -1,
  SIT_CONSTRAINT_RELATION_EQ = 0,
  SIT_CONSTRAINT_RELATION_GE = 1
} SitConstraintRelation;

/**
 * SitConstraintStrength:
 * @SIT_CONSTRAINT_STRENGTH_REQUIRED: The constraint is required towards solving the layout
 * @SIT_CONSTRAINT_STRENGTH_STRONG: A strong constraint
 * @SIT_CONSTRAINT_STRENGTH_MEDIUM: A medium constraint
 * @SIT_CONSTRAINT_STRENGTH_WEAK: A weak constraint
 *
 * The strength of a constraint, expressed as a symbolic constant.
 *
 * The strength of a [class@Constraint] can be expressed with any positive
 * integer; the values of this enumeration can be used for readability.
 */
typedef enum {
  SIT_CONSTRAINT_STRENGTH_REQUIRED = 1001001000,
  SIT_CONSTRAINT_STRENGTH_STRONG   = 1000000000,
  SIT_CONSTRAINT_STRENGTH_MEDIUM   = 1000,
  SIT_CONSTRAINT_STRENGTH_WEAK     = 1
} SitConstraintStrength;

/**
 * SitConstraintAttribute:
 * @SIT_CONSTRAINT_ATTRIBUTE_NONE: No attribute, used for constant
 *   relations
 * @SIT_CONSTRAINT_ATTRIBUTE_LEFT: The left edge of a widget, regardless of
 *   text direction
 * @SIT_CONSTRAINT_ATTRIBUTE_RIGHT: The right edge of a widget, regardless
 *   of text direction
 * @SIT_CONSTRAINT_ATTRIBUTE_TOP: The top edge of a widget
 * @SIT_CONSTRAINT_ATTRIBUTE_BOTTOM: The bottom edge of a widget
 * @SIT_CONSTRAINT_ATTRIBUTE_START: The leading edge of a widget, depending
 *   on text direction; equivalent to %SIT_CONSTRAINT_ATTRIBUTE_LEFT for LTR
 *   languages, and %SIT_CONSTRAINT_ATTRIBUTE_RIGHT for RTL ones
 * @SIT_CONSTRAINT_ATTRIBUTE_END: The trailing edge of a widget, depending
 *   on text direction; equivalent to %SIT_CONSTRAINT_ATTRIBUTE_RIGHT for LTR
 *   languages, and %SIT_CONSTRAINT_ATTRIBUTE_LEFT for RTL ones
 * @SIT_CONSTRAINT_ATTRIBUTE_WIDTH: The width of a widget
 * @SIT_CONSTRAINT_ATTRIBUTE_HEIGHT: The height of a widget
 * @SIT_CONSTRAINT_ATTRIBUTE_CENTER_X: The center of a widget, on the
 *   horizontal axis
 * @SIT_CONSTRAINT_ATTRIBUTE_CENTER_Y: The center of a widget, on the
 *   vertical axis
 * @SIT_CONSTRAINT_ATTRIBUTE_BASELINE: The baseline of a widget
 *
 * The widget attributes that can be used when creating a [class@Constraint].
 */
typedef enum {
  SIT_CONSTRAINT_ATTRIBUTE_NONE,
  SIT_CONSTRAINT_ATTRIBUTE_LEFT,
  SIT_CONSTRAINT_ATTRIBUTE_RIGHT,
  SIT_CONSTRAINT_ATTRIBUTE_TOP,
  SIT_CONSTRAINT_ATTRIBUTE_BOTTOM,
  SIT_CONSTRAINT_ATTRIBUTE_START,
  SIT_CONSTRAINT_ATTRIBUTE_END,
  SIT_CONSTRAINT_ATTRIBUTE_WIDTH,
  SIT_CONSTRAINT_ATTRIBUTE_HEIGHT,
  SIT_CONSTRAINT_ATTRIBUTE_CENTER_X,
  SIT_CONSTRAINT_ATTRIBUTE_CENTER_Y,
  SIT_CONSTRAINT_ATTRIBUTE_BASELINE
} SitConstraintAttribute;

/**
 * SitConstraintVflParserError:
 * @SIT_CONSTRAINT_VFL_PARSER_ERROR_INVALID_SYMBOL: Invalid or unknown symbol
 * @SIT_CONSTRAINT_VFL_PARSER_ERROR_INVALID_ATTRIBUTE: Invalid or unknown attribute
 * @SIT_CONSTRAINT_VFL_PARSER_ERROR_INVALID_VIEW: Invalid or unknown view
 * @SIT_CONSTRAINT_VFL_PARSER_ERROR_INVALID_METRIC: Invalid or unknown metric
 * @SIT_CONSTRAINT_VFL_PARSER_ERROR_INVALID_PRIORITY: Invalid or unknown priority
 * @SIT_CONSTRAINT_VFL_PARSER_ERROR_INVALID_RELATION: Invalid or unknown relation
 *
 * Domain for VFL parsing errors.
 */
typedef enum { /*< prefix=SIT_CONSTRAINT_VFL_PARSER_ERROR >*/
  SIT_CONSTRAINT_VFL_PARSER_ERROR_INVALID_SYMBOL,
  SIT_CONSTRAINT_VFL_PARSER_ERROR_INVALID_ATTRIBUTE,
  SIT_CONSTRAINT_VFL_PARSER_ERROR_INVALID_VIEW,
  SIT_CONSTRAINT_VFL_PARSER_ERROR_INVALID_METRIC,
  SIT_CONSTRAINT_VFL_PARSER_ERROR_INVALID_PRIORITY,
  SIT_CONSTRAINT_VFL_PARSER_ERROR_INVALID_RELATION
} SitConstraintVflParserError;

/**
 * SitSystemSetting:
 * @SIT_SYSTEM_SETTING_DPI: the [property@Sit.Settings:gtk-xft-dpi] setting has changed
 * @SIT_SYSTEM_SETTING_FONT_NAME: The [property@Sit.Settings:gtk-font-name] setting has changed
 * @SIT_SYSTEM_SETTING_FONT_CONFIG: The font configuration has changed in a way that
 *   requires text to be redrawn. This can be any of the
 *   [property@Sit.Settings:gtk-xft-antialias],
 *   [property@Sit.Settings:gtk-xft-hinting],
 *   [property@Sit.Settings:gtk-xft-hintstyle],
 *   [property@Sit.Settings:gtk-xft-rgba] or
 *   [property@Sit.Settings:gtk-fontconfig-timestamp] settings
 * @SIT_SYSTEM_SETTING_DISPLAY: The display has changed
 * @SIT_SYSTEM_SETTING_ICON_THEME: The icon theme has changed in a way that requires
 *   icons to be looked up again
 *
 * Values that can be passed to the [vfunc@Sit.Widget.system_setting_changed]
 * vfunc.
 *
 * The values indicate which system setting has changed.
 * Widgets may need to drop caches, or react otherwise.
 *
 * Most of the values correspond to [class@Settings] properties.
 *
 * More values may be added over time.
 */
typedef enum {
  SIT_SYSTEM_SETTING_DPI,
  SIT_SYSTEM_SETTING_FONT_NAME,
  SIT_SYSTEM_SETTING_FONT_CONFIG,
  SIT_SYSTEM_SETTING_DISPLAY,
  SIT_SYSTEM_SETTING_ICON_THEME
} SitSystemSetting;

/**
 * SitSymbolicColor:
 * @SIT_SYMBOLIC_COLOR_FOREGROUND: The default foreground color
 * @SIT_SYMBOLIC_COLOR_ERROR: Indication color for errors
 * @SIT_SYMBOLIC_COLOR_WARNING: Indication color for warnings
 * @SIT_SYMBOLIC_COLOR_SUCCESS: Indication color for success
 *
 * The indexes of colors passed to symbolic color rendering, such as
 * [vfunc@Sit.SymbolicPaintable.snapshot_symbolic].
 *
 * More values may be added over time.
 *
 * Since: 4.6
 */
/**
 * SIT_SYMBOLIC_COLOR_ACCENT:
 *
 * The system accent color.
 *
 * Since: 4.22
 */
typedef enum {
  SIT_SYMBOLIC_COLOR_FOREGROUND,
  SIT_SYMBOLIC_COLOR_ERROR,
  SIT_SYMBOLIC_COLOR_WARNING,
  SIT_SYMBOLIC_COLOR_SUCCESS,
  SIT_SYMBOLIC_COLOR_ACCENT,
} SitSymbolicColor;

/**
 * SitAccessibleRole:
 * @SIT_ACCESSIBLE_ROLE_ALERT: An element with important, and usually
 *   time-sensitive, information
 * @SIT_ACCESSIBLE_ROLE_ALERT_DIALOG: A type of dialog that contains an
 *   alert message
 * @SIT_ACCESSIBLE_ROLE_BANNER: Unused
 * @SIT_ACCESSIBLE_ROLE_BUTTON: An input element that allows for
 *   user-triggered actions when clicked or pressed
 * @SIT_ACCESSIBLE_ROLE_CAPTION: Unused
 * @SIT_ACCESSIBLE_ROLE_CELL: Unused
 * @SIT_ACCESSIBLE_ROLE_CHECKBOX: A checkable input element that has
 *   three possible values: `true`, `false`, or `mixed`
 * @SIT_ACCESSIBLE_ROLE_COLUMN_HEADER: A header in a columned list.
 * @SIT_ACCESSIBLE_ROLE_COMBO_BOX: An input that controls another element,
 *   such as a list or a grid, that can dynamically pop up to help the user
 *   set the value of the input
 * @SIT_ACCESSIBLE_ROLE_COMMAND: Abstract role.
 * @SIT_ACCESSIBLE_ROLE_COMPOSITE: Abstract role.
 * @SIT_ACCESSIBLE_ROLE_DIALOG: A dialog is a window that is designed to interrupt
 *   the current processing of an application in order to prompt the user to enter
 *   information or require a response.
 * @SIT_ACCESSIBLE_ROLE_DOCUMENT: Content that assistive technology users may want to
 *   browse in a reading mode.
 * @SIT_ACCESSIBLE_ROLE_FEED: Unused
 * @SIT_ACCESSIBLE_ROLE_FORM: Unused
 * @SIT_ACCESSIBLE_ROLE_GENERIC: A nameless container that has no semantic meaning
 *   of its own. This is the role that GTK uses by default for widgets.
 * @SIT_ACCESSIBLE_ROLE_GRID: A grid of items.
 * @SIT_ACCESSIBLE_ROLE_GRID_CELL: An item in a grid or tree grid.
 * @SIT_ACCESSIBLE_ROLE_GROUP: An element that groups multiple related widgets. GTK uses
 *   this role for various containers, like [class@Sit.HeaderBar] or [class@Sit.Notebook].
 * @SIT_ACCESSIBLE_ROLE_HEADING: Unused
 * @SIT_ACCESSIBLE_ROLE_IMG: An image.
 * @SIT_ACCESSIBLE_ROLE_INPUT: Abstract role.
 * @SIT_ACCESSIBLE_ROLE_LABEL: A visible name or caption for a user interface component.
 * @SIT_ACCESSIBLE_ROLE_LANDMARK: Abstract role.
 * @SIT_ACCESSIBLE_ROLE_LEGEND: Unused
 * @SIT_ACCESSIBLE_ROLE_LINK: A clickable link.
 * @SIT_ACCESSIBLE_ROLE_LIST: A list of items.
 * @SIT_ACCESSIBLE_ROLE_LIST_BOX: Unused.
 * @SIT_ACCESSIBLE_ROLE_LIST_ITEM: An item in a list.
 * @SIT_ACCESSIBLE_ROLE_LOG: Unused
 * @SIT_ACCESSIBLE_ROLE_MAIN: Unused
 * @SIT_ACCESSIBLE_ROLE_MARQUEE: Unused
 * @SIT_ACCESSIBLE_ROLE_MATH: Unused
 * @SIT_ACCESSIBLE_ROLE_METER: An element that represents a value within a known range.
 * @SIT_ACCESSIBLE_ROLE_MENU: A menu.
 * @SIT_ACCESSIBLE_ROLE_MENU_BAR: A menubar.
 * @SIT_ACCESSIBLE_ROLE_MENU_ITEM: An item in a menu.
 * @SIT_ACCESSIBLE_ROLE_MENU_ITEM_CHECKBOX: A check item in a menu.
 * @SIT_ACCESSIBLE_ROLE_MENU_ITEM_RADIO: A radio item in a menu.
 * @SIT_ACCESSIBLE_ROLE_NAVIGATION: Unused
 * @SIT_ACCESSIBLE_ROLE_NONE: An element that is not represented to accessibility technologies.
 *   This role is synonymous to @SIT_ACCESSIBLE_ROLE_PRESENTATION.
 * @SIT_ACCESSIBLE_ROLE_NOTE: Unused
 * @SIT_ACCESSIBLE_ROLE_OPTION: Unused
 * @SIT_ACCESSIBLE_ROLE_PRESENTATION: An element that is not represented to accessibility technologies.
 *   This role is synonymous to @SIT_ACCESSIBLE_ROLE_NONE.
 * @SIT_ACCESSIBLE_ROLE_PROGRESS_BAR: An element that displays the progress
 *   status for tasks that take a long time.
 * @SIT_ACCESSIBLE_ROLE_RADIO: A checkable input in a group of radio roles,
 *   only one of which can be checked at a time.
 * @SIT_ACCESSIBLE_ROLE_RADIO_GROUP: Unused
 * @SIT_ACCESSIBLE_ROLE_RANGE: Abstract role.
 * @SIT_ACCESSIBLE_ROLE_REGION: Unused
 * @SIT_ACCESSIBLE_ROLE_ROW: A row in a columned list.
 * @SIT_ACCESSIBLE_ROLE_ROW_GROUP: Unused
 * @SIT_ACCESSIBLE_ROLE_ROW_HEADER: Unused
 * @SIT_ACCESSIBLE_ROLE_SCROLLBAR: A graphical object that controls the scrolling
 *   of content within a viewing area, regardless of whether the content is fully
 *   displayed within the viewing area.
 * @SIT_ACCESSIBLE_ROLE_SEARCH: Unused
 * @SIT_ACCESSIBLE_ROLE_SEARCH_BOX: A type of textbox intended for specifying
 *   search criteria.
 * @SIT_ACCESSIBLE_ROLE_SECTION: Abstract role.
 * @SIT_ACCESSIBLE_ROLE_SECTION_HEAD: Abstract role.
 * @SIT_ACCESSIBLE_ROLE_SELECT: Abstract role.
 * @SIT_ACCESSIBLE_ROLE_SEPARATOR: A divider that separates and distinguishes
 *   sections of content or groups of menuitems.
 * @SIT_ACCESSIBLE_ROLE_SLIDER: A user input where the user selects a value
 *   from within a given range.
 * @SIT_ACCESSIBLE_ROLE_SPIN_BUTTON: A form of range that expects the user to
 *   select from among discrete choices.
 * @SIT_ACCESSIBLE_ROLE_STATUS: Unused
 * @SIT_ACCESSIBLE_ROLE_STRUCTURE: Abstract role.
 * @SIT_ACCESSIBLE_ROLE_SWITCH: A type of checkbox that represents on/off values,
 *   as opposed to checked/unchecked values.
 * @SIT_ACCESSIBLE_ROLE_TAB: An item in a list of tab used for switching pages.
 * @SIT_ACCESSIBLE_ROLE_TABLE: Unused
 * @SIT_ACCESSIBLE_ROLE_TAB_LIST: A list of tabs for switching pages.
 * @SIT_ACCESSIBLE_ROLE_TAB_PANEL: A page in a notebook or stack.
 * @SIT_ACCESSIBLE_ROLE_TEXT_BOX: A type of input that allows free-form text
 *   as its value.
 * @SIT_ACCESSIBLE_ROLE_TIME: Unused
 * @SIT_ACCESSIBLE_ROLE_TIMER: Unused
 * @SIT_ACCESSIBLE_ROLE_TOOLBAR: Unused
 * @SIT_ACCESSIBLE_ROLE_TOOLTIP: Unused
 * @SIT_ACCESSIBLE_ROLE_TREE: Unused
 * @SIT_ACCESSIBLE_ROLE_TREE_GRID: A treeview-like, columned list.
 * @SIT_ACCESSIBLE_ROLE_TREE_ITEM: Unused
 * @SIT_ACCESSIBLE_ROLE_WIDGET: Abstract role for interactive components of a
 *   graphical user interface
 * @SIT_ACCESSIBLE_ROLE_WINDOW: Abstract role for windows.
 *
 * The accessible role for a [iface@Accessible] implementation.
 *
 * Abstract roles are only used as part of the ontology; application
 * developers must not use abstract roles in their code.
 */

/**
 * SIT_ACCESSIBLE_ROLE_TOGGLE_BUTTON:
 *
 * A type of push button which stays pressed until depressed by a second
 * activation.
 *
 * Since: 4.10
 */

/**
 * SIT_ACCESSIBLE_ROLE_APPLICATION:
 *
 * A toplevel element of a graphical user interface.
 *
 * This is the role that GTK uses by default for windows.
 *
 * Since: 4.12
 */

/**
 * SIT_ACCESSIBLE_ROLE_PARAGRAPH:
 *
 * A paragraph of content.
 *
 * Since: 4.14
 */

/**
 * SIT_ACCESSIBLE_ROLE_BLOCK_QUOTE:
 *
 * A section of content that is quoted from another source.
 *
 * Since: 4.14
 */

/**
 * SIT_ACCESSIBLE_ROLE_ARTICLE:
 *
 * A section of a page that consists of a composition that forms an independent
 * part of a document, page, or site.
 *
 * Since: 4.14
 */

/**
 * SIT_ACCESSIBLE_ROLE_COMMENT:
 *
 * A comment contains content expressing reaction to other content.
 *
 * Since: 4.14
 */

/**
 * SIT_ACCESSIBLE_ROLE_TERMINAL:
 *
 * A virtual terminal.
 *
 * Since: 4.14
 */
typedef enum {
  SIT_ACCESSIBLE_ROLE_ALERT,
  SIT_ACCESSIBLE_ROLE_ALERT_DIALOG,
  SIT_ACCESSIBLE_ROLE_BANNER,
  SIT_ACCESSIBLE_ROLE_BUTTON,
  SIT_ACCESSIBLE_ROLE_CAPTION,
  SIT_ACCESSIBLE_ROLE_CELL,
  SIT_ACCESSIBLE_ROLE_CHECKBOX,
  SIT_ACCESSIBLE_ROLE_COLUMN_HEADER,
  SIT_ACCESSIBLE_ROLE_COMBO_BOX,
  SIT_ACCESSIBLE_ROLE_COMMAND,
  SIT_ACCESSIBLE_ROLE_COMPOSITE,
  SIT_ACCESSIBLE_ROLE_DIALOG,
  SIT_ACCESSIBLE_ROLE_DOCUMENT,
  SIT_ACCESSIBLE_ROLE_FEED,
  SIT_ACCESSIBLE_ROLE_FORM,
  SIT_ACCESSIBLE_ROLE_GENERIC,
  SIT_ACCESSIBLE_ROLE_GRID,
  SIT_ACCESSIBLE_ROLE_GRID_CELL,
  SIT_ACCESSIBLE_ROLE_GROUP,
  SIT_ACCESSIBLE_ROLE_HEADING,
  SIT_ACCESSIBLE_ROLE_IMG,
  SIT_ACCESSIBLE_ROLE_INPUT,
  SIT_ACCESSIBLE_ROLE_LABEL,
  SIT_ACCESSIBLE_ROLE_LANDMARK,
  SIT_ACCESSIBLE_ROLE_LEGEND,
  SIT_ACCESSIBLE_ROLE_LINK,
  SIT_ACCESSIBLE_ROLE_LIST,
  SIT_ACCESSIBLE_ROLE_LIST_BOX,
  SIT_ACCESSIBLE_ROLE_LIST_ITEM,
  SIT_ACCESSIBLE_ROLE_LOG,
  SIT_ACCESSIBLE_ROLE_MAIN,
  SIT_ACCESSIBLE_ROLE_MARQUEE,
  SIT_ACCESSIBLE_ROLE_MATH,
  SIT_ACCESSIBLE_ROLE_METER,
  SIT_ACCESSIBLE_ROLE_MENU,
  SIT_ACCESSIBLE_ROLE_MENU_BAR,
  SIT_ACCESSIBLE_ROLE_MENU_ITEM,
  SIT_ACCESSIBLE_ROLE_MENU_ITEM_CHECKBOX,
  SIT_ACCESSIBLE_ROLE_MENU_ITEM_RADIO,
  SIT_ACCESSIBLE_ROLE_NAVIGATION,
  SIT_ACCESSIBLE_ROLE_NONE,
  SIT_ACCESSIBLE_ROLE_NOTE,
  SIT_ACCESSIBLE_ROLE_OPTION,
  SIT_ACCESSIBLE_ROLE_PRESENTATION,
  SIT_ACCESSIBLE_ROLE_PROGRESS_BAR,
  SIT_ACCESSIBLE_ROLE_RADIO,
  SIT_ACCESSIBLE_ROLE_RADIO_GROUP,
  SIT_ACCESSIBLE_ROLE_RANGE,
  SIT_ACCESSIBLE_ROLE_REGION,
  SIT_ACCESSIBLE_ROLE_ROW,
  SIT_ACCESSIBLE_ROLE_ROW_GROUP,
  SIT_ACCESSIBLE_ROLE_ROW_HEADER,
  SIT_ACCESSIBLE_ROLE_SCROLLBAR,
  SIT_ACCESSIBLE_ROLE_SEARCH,
  SIT_ACCESSIBLE_ROLE_SEARCH_BOX,
  SIT_ACCESSIBLE_ROLE_SECTION,
  SIT_ACCESSIBLE_ROLE_SECTION_HEAD,
  SIT_ACCESSIBLE_ROLE_SELECT,
  SIT_ACCESSIBLE_ROLE_SEPARATOR,
  SIT_ACCESSIBLE_ROLE_SLIDER,
  SIT_ACCESSIBLE_ROLE_SPIN_BUTTON,
  SIT_ACCESSIBLE_ROLE_STATUS,
  SIT_ACCESSIBLE_ROLE_STRUCTURE,
  SIT_ACCESSIBLE_ROLE_SWITCH,
  SIT_ACCESSIBLE_ROLE_TAB,
  SIT_ACCESSIBLE_ROLE_TABLE,
  SIT_ACCESSIBLE_ROLE_TAB_LIST,
  SIT_ACCESSIBLE_ROLE_TAB_PANEL,
  SIT_ACCESSIBLE_ROLE_TEXT_BOX,
  SIT_ACCESSIBLE_ROLE_TIME,
  SIT_ACCESSIBLE_ROLE_TIMER,
  SIT_ACCESSIBLE_ROLE_TOOLBAR,
  SIT_ACCESSIBLE_ROLE_TOOLTIP,
  SIT_ACCESSIBLE_ROLE_TREE,
  SIT_ACCESSIBLE_ROLE_TREE_GRID,
  SIT_ACCESSIBLE_ROLE_TREE_ITEM,
  SIT_ACCESSIBLE_ROLE_WIDGET,
  SIT_ACCESSIBLE_ROLE_WINDOW,
  SIT_ACCESSIBLE_ROLE_TOGGLE_BUTTON GDK_AVAILABLE_ENUMERATOR_IN_4_10,
  SIT_ACCESSIBLE_ROLE_APPLICATION GDK_AVAILABLE_ENUMERATOR_IN_4_12,
  SIT_ACCESSIBLE_ROLE_PARAGRAPH GDK_AVAILABLE_ENUMERATOR_IN_4_14,
  SIT_ACCESSIBLE_ROLE_BLOCK_QUOTE GDK_AVAILABLE_ENUMERATOR_IN_4_14,
  SIT_ACCESSIBLE_ROLE_ARTICLE GDK_AVAILABLE_ENUMERATOR_IN_4_14,
  SIT_ACCESSIBLE_ROLE_COMMENT GDK_AVAILABLE_ENUMERATOR_IN_4_14,
  SIT_ACCESSIBLE_ROLE_TERMINAL GDK_AVAILABLE_ENUMERATOR_IN_4_14
} SitAccessibleRole;

/**
 * SitAccessibleState:
 * @SIT_ACCESSIBLE_STATE_BUSY: A “busy” state. This state has boolean values
 * @SIT_ACCESSIBLE_STATE_CHECKED: A “checked” state; indicates the current
 *   state of a [class@CheckButton]. Value type: [enum@AccessibleTristate]
 * @SIT_ACCESSIBLE_STATE_DISABLED: A “disabled” state; corresponds to the
 *   [property@Widget:sensitive] property. It indicates a UI element
 *   that is perceivable, but not editable or operable. Value type: boolean
 * @SIT_ACCESSIBLE_STATE_EXPANDED: An “expanded” state; corresponds to the
 *   [property@Expander:expanded] property. Value type: boolean
 *   or undefined
 * @SIT_ACCESSIBLE_STATE_HIDDEN: A “hidden” state; corresponds to the
 *   [property@Widget:visible] property. You can use this state
 *   explicitly on UI elements that should not be exposed to an assistive
 *   technology. Value type: boolean
 *   See also: %SIT_ACCESSIBLE_STATE_DISABLED
 * @SIT_ACCESSIBLE_STATE_INVALID: An “invalid” state; set when a widget
 *   is showing an error. Value type: [enum@AccessibleInvalidState]
 * @SIT_ACCESSIBLE_STATE_PRESSED: A “pressed” state; indicates the current
 *   state of a [class@ToggleButton]. Value type: [enum@AccessibleTristate]
 *   enumeration
 * @SIT_ACCESSIBLE_STATE_SELECTED: A “selected” state; set when a widget
 *   is selected. Value type: boolean or undefined
 *
 * The possible accessible states of a [iface@Accessible].
 */
/**
  * SIT_ACCESSIBLE_STATE_VISITED:
  *
  * Indicates that a widget with the SIT_ACCESSIBLE_ROLE_LINK has been visited.
  * Value type: boolean.
  *
  * Since: 4.12
  */
typedef enum {
  SIT_ACCESSIBLE_STATE_BUSY,
  SIT_ACCESSIBLE_STATE_CHECKED,
  SIT_ACCESSIBLE_STATE_DISABLED,
  SIT_ACCESSIBLE_STATE_EXPANDED,
  SIT_ACCESSIBLE_STATE_HIDDEN,
  SIT_ACCESSIBLE_STATE_INVALID,
  SIT_ACCESSIBLE_STATE_PRESSED,
  SIT_ACCESSIBLE_STATE_SELECTED,
  SIT_ACCESSIBLE_STATE_VISITED GDK_AVAILABLE_ENUMERATOR_IN_4_12
} SitAccessibleState;

/**
 * SIT_ACCESSIBLE_VALUE_UNDEFINED:
 *
 * An undefined value. The accessible attribute is either unset, or its
 * value is undefined.
 */
#define SIT_ACCESSIBLE_VALUE_UNDEFINED  (-1)

/**
 * SitAccessibleProperty:
 * @SIT_ACCESSIBLE_PROPERTY_AUTOCOMPLETE: Indicates whether inputting text
 *    could trigger display of one or more predictions of the user's intended
 *    value for a combobox, searchbox, or textbox and specifies how predictions
 *    would be presented if they were made. Value type: [enum@AccessibleAutocomplete]
 * @SIT_ACCESSIBLE_PROPERTY_DESCRIPTION: Defines a string value that describes
 *    or annotates the current element. Value type: string
 * @SIT_ACCESSIBLE_PROPERTY_HAS_POPUP: Indicates the availability of interactive
 *    popup element, such as menu or popover, that can be triggered by an
 *    element. Contrary to “aria-haspopup”, it doesn't indicate the type of the
 *    element, as such it cannot be used to indicate the availability of more
 *    complex elements such as dialog. Value type: boolean
 * @SIT_ACCESSIBLE_PROPERTY_KEY_SHORTCUTS: Indicates keyboard shortcuts that an
 *    author has implemented to activate or give focus to an element. Value type:
 *    string. The format of the value is a space-separated list of shortcuts, with
 *    each shortcut consisting of one or more modifiers (`Control`, `Alt` or `Shift`),
 *    followed by a non-modifier key, all separated by `+`. The
 *    [WAI-ARIA](https://www.w3.org/TR/wai-aria/#aria-keyshortcuts) reference
 *    specifies how to build keyboard shortcuts strings, with specific values
 *    for each key which are the same regardless of the language, so these
 *    strings can't be built from localized key names. You can convert an
 *    accelerator into the matching key shortcuts label with
 *    [func@Sit.accelerator_get_accessible_label].
 *    Examples: `F2`, `Alt+F`, `Control+Shift+N`
 * @SIT_ACCESSIBLE_PROPERTY_LABEL: Defines a string value that labels the current
 *    element. Value type: string
 * @SIT_ACCESSIBLE_PROPERTY_LEVEL: Defines the hierarchical level of an element
 *    within a structure. Value type: integer
 * @SIT_ACCESSIBLE_PROPERTY_MODAL: Indicates whether an element is modal when
 *    displayed. Value type: boolean
 * @SIT_ACCESSIBLE_PROPERTY_MULTI_LINE: Indicates whether a text box accepts
 *    multiple lines of input or only a single line. Value type: boolean
 * @SIT_ACCESSIBLE_PROPERTY_MULTI_SELECTABLE: Indicates that the user may select
 *    more than one item from the current selectable descendants. Value type:
 *    boolean
 * @SIT_ACCESSIBLE_PROPERTY_ORIENTATION: Indicates whether the element's
 *    orientation is horizontal, vertical, or unknown/ambiguous. Value type:
 *    [enum@Orientation]
 * @SIT_ACCESSIBLE_PROPERTY_PLACEHOLDER: Defines a short hint (a word or short
 *    phrase) intended to aid the user with data entry when the control has no
 *    value. A hint could be a sample value or a brief description of the expected
 *    format. Value type: string
 * @SIT_ACCESSIBLE_PROPERTY_READ_ONLY: Indicates that the element is not editable,
 *    but is otherwise operable. Value type: boolean
 * @SIT_ACCESSIBLE_PROPERTY_REQUIRED: Indicates that user input is required on
 *    the element before a form may be submitted. Value type: boolean
 * @SIT_ACCESSIBLE_PROPERTY_ROLE_DESCRIPTION: Defines a human-readable,
 *    author-localized description for the role of an element. Value type: string
 * @SIT_ACCESSIBLE_PROPERTY_SORT: Indicates if items in a table or grid are
 *    sorted in ascending or descending order. Value type: [enum@AccessibleSort]
 * @SIT_ACCESSIBLE_PROPERTY_VALUE_MAX: Defines the maximum allowed value for a
 *    range widget. Value type: double
 * @SIT_ACCESSIBLE_PROPERTY_VALUE_MIN: Defines the minimum allowed value for a
 *    range widget. Value type: double
 * @SIT_ACCESSIBLE_PROPERTY_VALUE_NOW: Defines the current value for a range widget.
 *    Value type: double
 * @SIT_ACCESSIBLE_PROPERTY_VALUE_TEXT: Defines the human readable text alternative
 *    of [enum@Sit.AccessibleProperty.VALUE_NOW] for a range widget. Value type: string
 *
 * The possible accessible properties of a [iface@Accessible].
 */

/**
 * SIT_ACCESSIBLE_PROPERTY_HELP_TEXT:
 *
 * Defines a string value that provides a description of non-standard keyboard
 * interactions of the current element. Value type: string
 *
 * Since: 4.16
 */
typedef enum {
  SIT_ACCESSIBLE_PROPERTY_AUTOCOMPLETE,
  SIT_ACCESSIBLE_PROPERTY_DESCRIPTION,
  SIT_ACCESSIBLE_PROPERTY_HAS_POPUP,
  SIT_ACCESSIBLE_PROPERTY_KEY_SHORTCUTS,
  SIT_ACCESSIBLE_PROPERTY_LABEL,
  SIT_ACCESSIBLE_PROPERTY_LEVEL,
  SIT_ACCESSIBLE_PROPERTY_MODAL,
  SIT_ACCESSIBLE_PROPERTY_MULTI_LINE,
  SIT_ACCESSIBLE_PROPERTY_MULTI_SELECTABLE,
  SIT_ACCESSIBLE_PROPERTY_ORIENTATION,
  SIT_ACCESSIBLE_PROPERTY_PLACEHOLDER,
  SIT_ACCESSIBLE_PROPERTY_READ_ONLY,
  SIT_ACCESSIBLE_PROPERTY_REQUIRED,
  SIT_ACCESSIBLE_PROPERTY_ROLE_DESCRIPTION,
  SIT_ACCESSIBLE_PROPERTY_SORT,
  SIT_ACCESSIBLE_PROPERTY_VALUE_MAX,
  SIT_ACCESSIBLE_PROPERTY_VALUE_MIN,
  SIT_ACCESSIBLE_PROPERTY_VALUE_NOW,
  SIT_ACCESSIBLE_PROPERTY_VALUE_TEXT,
  SIT_ACCESSIBLE_PROPERTY_HELP_TEXT
} SitAccessibleProperty;

/**
 * SitAccessibleRelation:
 * @SIT_ACCESSIBLE_RELATION_ACTIVE_DESCENDANT: Identifies the currently active
 *    element when focus is on a composite widget, combobox, textbox, group,
 *    or application. Value type: reference
 * @SIT_ACCESSIBLE_RELATION_COL_COUNT: Defines the total number of columns
 *    in a table, grid, or treegrid. Value type: integer
 * @SIT_ACCESSIBLE_RELATION_COL_INDEX: Defines an element's column index or
 *    position with respect to the total number of columns within a table,
 *    grid, or treegrid. Value type: integer
 * @SIT_ACCESSIBLE_RELATION_COL_INDEX_TEXT: Defines a human readable text
 *   alternative of %SIT_ACCESSIBLE_RELATION_COL_INDEX. Value type: string
 * @SIT_ACCESSIBLE_RELATION_COL_SPAN: Defines the number of columns spanned
 *   by a cell or gridcell within a table, grid, or treegrid. Value type: integer
 * @SIT_ACCESSIBLE_RELATION_CONTROLS: Identifies the element (or elements) whose
 *    contents or presence are controlled by the current element. Value type: reference
 * @SIT_ACCESSIBLE_RELATION_DESCRIBED_BY: Identifies the element (or elements)
 *    that describes the object. Value type: reference
 * @SIT_ACCESSIBLE_RELATION_DETAILS: Identifies the element (or elements) that
 *    provide additional information related to the object. Value type: reference
 * @SIT_ACCESSIBLE_RELATION_ERROR_MESSAGE: Identifies the element (or elements) that
 *    provide an error message for an object. Value type: reference
 * @SIT_ACCESSIBLE_RELATION_FLOW_TO: Identifies the next element (or elements)
 *    in an alternate reading order of content which, at the user's discretion,
 *    allows assistive technology to override the general default of reading in
 *    document source order. Value type: reference
 * @SIT_ACCESSIBLE_RELATION_LABELLED_BY: Identifies the element (or elements)
 *    that labels the current element. Value type: reference
 * @SIT_ACCESSIBLE_RELATION_OWNS: Identifies an element (or elements) in order
 *    to define a visual, functional, or contextual parent/child relationship
 *    between elements where the widget hierarchy cannot be used to represent
 *    the relationship. Value type: reference
 * @SIT_ACCESSIBLE_RELATION_POS_IN_SET: Defines an element's number or position
 *    in the current set of listitems or treeitems. Value type: integer
 * @SIT_ACCESSIBLE_RELATION_ROW_COUNT: Defines the total number of rows in a table,
 *    grid, or treegrid. Value type: integer
 * @SIT_ACCESSIBLE_RELATION_ROW_INDEX: Defines an element's row index or position
 *    with respect to the total number of rows within a table, grid, or treegrid.
 *    Value type: integer
 * @SIT_ACCESSIBLE_RELATION_ROW_INDEX_TEXT: Defines a human readable text
 *    alternative of [enum@Sit.AccessibleRelation.ROW_INDEX]. Value type: string
 * @SIT_ACCESSIBLE_RELATION_ROW_SPAN: Defines the number of rows spanned by a
 *    cell or gridcell within a table, grid, or treegrid. Value type: integer
 * @SIT_ACCESSIBLE_RELATION_SET_SIZE: Defines the number of items in the current
 *    set of listitems or treeitems. Value type: integer
 *
 * The possible accessible relations of a [iface@Accessible].
 *
 * Accessible relations can be references to other widgets,
 * integers or strings.
 */

/**
 * SIT_ACCESSIBLE_RELATION_LABEL_FOR:
 *
 * Identifies the element (or elements) that are labeled by the
 * current element. Value type: reference
 *
 * This relation is managed by GTK and should not be set from application code.
 *
 * Since: 4.18
 */
/**
 * SIT_ACCESSIBLE_RELATION_DESCRIPTION_FOR:
 *
 * Identifies the element (or elements) that are described by
 * the current element. Value type: reference
 *
 * This relation is managed by GTK and should not be set from application code.
 *
 * Since: 4.18
 */
/**
 * SIT_ACCESSIBLE_RELATION_CONTROLLED_BY:
 *
 * Identifies the element (or elements) that the current
 * element is controlled by. Value type: reference
 *
 * This relation is managed by GTK and should not be set from application code.
 *
 * Since: 4.18
 */
/**
 * SIT_ACCESSIBLE_RELATION_DETAILS_FOR:
 *
 * Identifies the element (or elements) for which the current
 * element provides additional information. Value type: reference
 *
 * This relation is managed by GTK and should not be set from application code.
 *
 * Since: 4.18
 */
/**
 * SIT_ACCESSIBLE_RELATION_ERROR_MESSAGE_FOR:
 *
 * Identifies the element (or elements) for which the current
 * element provides an error message. Value type: reference
 *
 * This relation is managed by GTK and should not be set from application code.
 *
 * Since: 4.18
 */
/**
 * SIT_ACCESSIBLE_RELATION_FLOW_FROM:
 *
 * Identifies the previous element (or elements) in an alternate
 * reading order of content which, at the user's discretion, allows
 * assistive technology to override the general default of reading in
 * document source order. Value type: reference
 *
 * This relation is managed by GTK and should not be set from application code.
 *
 * Since: 4.18
 */
typedef enum {
  SIT_ACCESSIBLE_RELATION_ACTIVE_DESCENDANT,
  SIT_ACCESSIBLE_RELATION_COL_COUNT,
  SIT_ACCESSIBLE_RELATION_COL_INDEX,
  SIT_ACCESSIBLE_RELATION_COL_INDEX_TEXT,
  SIT_ACCESSIBLE_RELATION_COL_SPAN,
  SIT_ACCESSIBLE_RELATION_CONTROLS,
  SIT_ACCESSIBLE_RELATION_DESCRIBED_BY,
  SIT_ACCESSIBLE_RELATION_DETAILS,
  SIT_ACCESSIBLE_RELATION_ERROR_MESSAGE,
  SIT_ACCESSIBLE_RELATION_FLOW_TO,
  SIT_ACCESSIBLE_RELATION_LABELLED_BY,
  SIT_ACCESSIBLE_RELATION_OWNS,
  SIT_ACCESSIBLE_RELATION_POS_IN_SET,
  SIT_ACCESSIBLE_RELATION_ROW_COUNT,
  SIT_ACCESSIBLE_RELATION_ROW_INDEX,
  SIT_ACCESSIBLE_RELATION_ROW_INDEX_TEXT,
  SIT_ACCESSIBLE_RELATION_ROW_SPAN,
  SIT_ACCESSIBLE_RELATION_SET_SIZE,
  SIT_ACCESSIBLE_RELATION_LABEL_FOR,
  SIT_ACCESSIBLE_RELATION_DESCRIPTION_FOR,
  SIT_ACCESSIBLE_RELATION_CONTROLLED_BY,
  SIT_ACCESSIBLE_RELATION_DETAILS_FOR,
  SIT_ACCESSIBLE_RELATION_ERROR_MESSAGE_FOR,
  SIT_ACCESSIBLE_RELATION_FLOW_FROM
} SitAccessibleRelation;

/**
 * SitAccessibleTristate:
 * @SIT_ACCESSIBLE_TRISTATE_FALSE: The state is `false`
 * @SIT_ACCESSIBLE_TRISTATE_TRUE: The state is `true`
 * @SIT_ACCESSIBLE_TRISTATE_MIXED: The state is `mixed`
 *
 * The possible values for the %SIT_ACCESSIBLE_STATE_PRESSED
 * accessible state.
 *
 * Note that the %SIT_ACCESSIBLE_TRISTATE_FALSE and
 * %SIT_ACCESSIBLE_TRISTATE_TRUE have the same values
 * as %FALSE and %TRUE.
 */
typedef enum {
  SIT_ACCESSIBLE_TRISTATE_FALSE,
  SIT_ACCESSIBLE_TRISTATE_TRUE,
  SIT_ACCESSIBLE_TRISTATE_MIXED
} SitAccessibleTristate;

/**
 * SitAccessibleInvalidState:
 * @SIT_ACCESSIBLE_INVALID_FALSE: There are no detected errors in the value
 * @SIT_ACCESSIBLE_INVALID_TRUE: The value entered by the user has failed validation
 * @SIT_ACCESSIBLE_INVALID_GRAMMAR: A grammatical error was detected
 * @SIT_ACCESSIBLE_INVALID_SPELLING: A spelling error was detected
 *
 * The possible values for the %SIT_ACCESSIBLE_STATE_INVALID
 * accessible state.
 *
 * Note that the %SIT_ACCESSIBLE_INVALID_FALSE and
 * %SIT_ACCESSIBLE_INVALID_TRUE have the same values
 * as %FALSE and %TRUE.
 */
typedef enum { /*< prefix=SIT_ACCESSIBLE_INVALID >*/
  SIT_ACCESSIBLE_INVALID_FALSE,
  SIT_ACCESSIBLE_INVALID_TRUE,
  SIT_ACCESSIBLE_INVALID_GRAMMAR,
  SIT_ACCESSIBLE_INVALID_SPELLING,
} SitAccessibleInvalidState;

/**
 * SitAccessibleAutocomplete:
 * @SIT_ACCESSIBLE_AUTOCOMPLETE_NONE: Automatic suggestions are not displayed.
 * @SIT_ACCESSIBLE_AUTOCOMPLETE_INLINE: When a user is providing input, text
 *    suggesting one way to complete the provided input may be dynamically
 *    inserted after the caret.
 * @SIT_ACCESSIBLE_AUTOCOMPLETE_LIST: When a user is providing input, an element
 *    containing a collection of values that could complete the provided input
 *    may be displayed.
 * @SIT_ACCESSIBLE_AUTOCOMPLETE_BOTH: When a user is providing input, an element
 *    containing a collection of values that could complete the provided input
 *    may be displayed. If displayed, one value in the collection is automatically
 *    selected, and the text needed to complete the automatically selected value
 *    appears after the caret in the input.
 *
 * The possible values for the %SIT_ACCESSIBLE_PROPERTY_AUTOCOMPLETE
 * accessible property.
 */
typedef enum { /*< prefix=SIT_ACCESSIBLE_AUTOCOMPLETE >*/
  SIT_ACCESSIBLE_AUTOCOMPLETE_NONE,
  SIT_ACCESSIBLE_AUTOCOMPLETE_INLINE,
  SIT_ACCESSIBLE_AUTOCOMPLETE_LIST,
  SIT_ACCESSIBLE_AUTOCOMPLETE_BOTH
} SitAccessibleAutocomplete;

/**
 * SitAccessibleSort:
 * @SIT_ACCESSIBLE_SORT_NONE: There is no defined sort applied to the column.
 * @SIT_ACCESSIBLE_SORT_ASCENDING: Items are sorted in ascending order by this column.
 * @SIT_ACCESSIBLE_SORT_DESCENDING: Items are sorted in descending order by this column.
 * @SIT_ACCESSIBLE_SORT_OTHER: A sort algorithm other than ascending or
 *    descending has been applied.
 *
 * The possible values for the %SIT_ACCESSIBLE_PROPERTY_SORT
 * accessible property.
 */
typedef enum { /*< prefix=SIT_ACCESSIBLE_SORT >*/
  SIT_ACCESSIBLE_SORT_NONE,
  SIT_ACCESSIBLE_SORT_ASCENDING,
  SIT_ACCESSIBLE_SORT_DESCENDING,
  SIT_ACCESSIBLE_SORT_OTHER
} SitAccessibleSort;

/**
 * SitAccessibleAnnouncementPriority:
 * @SIT_ACCESSIBLE_ANNOUNCEMENT_PRIORITY_LOW: The announcement is low priority,
 *   and might be read only on the user's request.
 * @SIT_ACCESSIBLE_ANNOUNCEMENT_PRIORITY_MEDIUM: The announcement is of medium
 *   priority, and is usually spoken at the next opportunity, such as at the
 *   end of speaking the current sentence or when the user pauses typing.
 * @SIT_ACCESSIBLE_ANNOUNCEMENT_PRIORITY_HIGH: The announcement is of high
 *   priority, and is usually spoken immediately. Because an interruption
 *   might disorient users or cause them to not complete their current task,
 *   authors SHOULD NOT use high priority announcements unless the
 *   interruption is imperative. An example would be a notification about a
 *   critical battery power level.
 *
 * The priority of an accessibility announcement.
 *
 * Since: 4.14
 */
typedef enum {
  SIT_ACCESSIBLE_ANNOUNCEMENT_PRIORITY_LOW,
  SIT_ACCESSIBLE_ANNOUNCEMENT_PRIORITY_MEDIUM,
  SIT_ACCESSIBLE_ANNOUNCEMENT_PRIORITY_HIGH
} SitAccessibleAnnouncementPriority;

/**
 * SitPopoverMenuFlags:
 * @SIT_POPOVER_MENU_NESTED: Submenus are presented as traditional, nested
 *   popovers.
 *
 * Flags that affect how [class@Sit.PopoverMenu] widgets built from
 * a [class@Gio.MenuModel] are created and displayed.
 */
/**
 * SIT_POPOVER_MENU_SLIDING:
 *
 * Submenus are presented as sliding submenus that replace the main menu.
 *
 * Since: 4.14
 */
typedef enum { /*< prefix=SIT_POPOVER_MENU >*/
  SIT_POPOVER_MENU_SLIDING = 0,
  SIT_POPOVER_MENU_NESTED = 1 << 0
} SitPopoverMenuFlags;

/**
 * SitFontRendering:
 * @SIT_FONT_RENDERING_AUTOMATIC: Set up font rendering automatically,
 *   taking factors like screen resolution and scale into account
 * @SIT_FONT_RENDERING_MANUAL: Follow low-level font-related settings
 *   when configuring font rendering
 *
 * Values for the [property@Sit.Settings:gtk-font-rendering] setting
 * that influence how GTK renders fonts.
 *
 * Since: 4.16
 */
typedef enum {
  SIT_FONT_RENDERING_AUTOMATIC,
  SIT_FONT_RENDERING_MANUAL,
} SitFontRendering;

/**
 * SitTextBufferNotifyFlags:
 * @SIT_TEXT_BUFFER_NOTIFY_BEFORE_INSERT: Be notified before text
 *   is inserted into the underlying buffer.
 * @SIT_TEXT_BUFFER_NOTIFY_AFTER_INSERT: Be notified after text
 *   has been inserted into the underlying buffer.
 * @SIT_TEXT_BUFFER_NOTIFY_BEFORE_DELETE: Be notified before text
 *   is deleted from the underlying buffer.
 * @SIT_TEXT_BUFFER_NOTIFY_AFTER_DELETE: Be notified after text
 *   has been deleted from the underlying buffer.
 *
 * Values for [callback@Sit.TextBufferCommitNotify] to denote the
 * point of the notification.
 *
 * Since: 4.16
 */
typedef enum {
  SIT_TEXT_BUFFER_NOTIFY_BEFORE_INSERT = 1 << 0,
  SIT_TEXT_BUFFER_NOTIFY_AFTER_INSERT  = 1 << 1,
  SIT_TEXT_BUFFER_NOTIFY_BEFORE_DELETE = 1 << 2,
  SIT_TEXT_BUFFER_NOTIFY_AFTER_DELETE  = 1 << 3,
} SitTextBufferNotifyFlags;

/**
 * SitInterfaceColorScheme:
 * @SIT_INTERFACE_COLOR_SCHEME_UNSUPPORTED: The system doesn't support color schemes
 * @SIT_INTERFACE_COLOR_SCHEME_DEFAULT: The default color scheme is used
 * @SIT_INTERFACE_COLOR_SCHEME_DARK: A dark color scheme is used
 * @SIT_INTERFACE_COLOR_SCHEME_LIGHT: A light color scheme is used
 *
 * Values for the [property@Sit.Settings:gtk-interface-color-scheme]
 * and [property@Sit.CssProvider:prefers-color-scheme] properties
 * that indicates what color scheme is used.
 *
 * This information can be used inside CSS via media queries.
 *
 * More values may be added to this enumeration. Unknown values
 * should be treated the same as `SIT_INTERFACE_COLOR_SCHEME_DEFAULT`.
 *
 * Since: 4.20
 */
typedef enum {
  SIT_INTERFACE_COLOR_SCHEME_UNSUPPORTED,
  SIT_INTERFACE_COLOR_SCHEME_DEFAULT,
  SIT_INTERFACE_COLOR_SCHEME_DARK,
  SIT_INTERFACE_COLOR_SCHEME_LIGHT,
} SitInterfaceColorScheme;

/**
 * SitInterfaceContrast
 * @SIT_INTERFACE_CONTRAST_UNSUPPORTED: The system doesn't support contrast levels
 * @SIT_INTERFACE_CONTRAST_NO_PREFERENCE: No particular preference for contrast
 * @SIT_INTERFACE_CONTRAST_MORE: More contrast is preferred
 * @SIT_INTERFACE_CONTRAST_LESS: Less contrast is preferred
 *
 * Values for the [property@Sit.Settings:gtk-interface-contrast]
 * and [property@Sit.CssProvider:prefers-contrast] properties
 * that indicates the preferred level of contrast.
 *
 * This information can be used inside CSS via media queries.
 *
 * More values may be added to this enumeration. Unknown values
 * should be treated the same as `SIT_INTERFACE_CONTRAST_NO_PREFERENCE`.
 *
 * Since: 4.20
 */
typedef enum {
  SIT_INTERFACE_CONTRAST_UNSUPPORTED,
  SIT_INTERFACE_CONTRAST_NO_PREFERENCE,
  SIT_INTERFACE_CONTRAST_MORE,
  SIT_INTERFACE_CONTRAST_LESS,
} SitInterfaceContrast;

/**
 * SitReducedMotion:
 * @SIT_REDUCED_MOTION_NO_PREFERENCE: The user has made no preference known to the system
 * @SIT_REDUCED_MOTION_REDUCE: The user has notified the system that they
 *   prefer an interface that removes or replaces the types of motion-based
 *   animation that either trigger discomfort for those with vestibular
 *   motion sensitivity, or distraction for those with attention deficits
 *
 * Values for the [property@Sit.Settings:gtk-interface-reduced-motion]
 * and [property@Sit.CssProvider:prefers-reduced-motion] properties
 * that indicates the preferred level of motion animations.
 *
 * This information can be used inside CSS via media queries.
 *
 * Since: 4.22
 */
typedef enum {
  SIT_REDUCED_MOTION_NO_PREFERENCE,
  SIT_REDUCED_MOTION_REDUCE,
} SitReducedMotion;

G_END_DECLS
