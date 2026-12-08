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
 * SIT at ftp://ftp.gtk.org/pub/gtk/.
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/display.h>
#include <sit/render.h>
#include <sit/sitenums.h>
#include <sit/sitshortcut.h>
#include <sit/sitshortcutaction.h>
#include <sit/sittypes.h>

G_BEGIN_DECLS

/* Macro for casting a pointer to a SitWidget or SitWidgetClass pointer.
 * Macros for testing whether widget or klass are of type SIT_TYPE_WIDGET.
 */
#define SIT_TYPE_WIDGET                   (sit_widget_get_type ())
#define SIT_WIDGET(widget)                (G_TYPE_CHECK_INSTANCE_CAST ((widget), SIT_TYPE_WIDGET, SitWidget))
#define SIT_WIDGET_CLASS(klass)           (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_WIDGET, SitWidgetClass))
#define SIT_IS_WIDGET(widget)             (G_TYPE_CHECK_INSTANCE_TYPE ((widget), SIT_TYPE_WIDGET))
#define SIT_IS_WIDGET_CLASS(klass)        (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_WIDGET))
#define SIT_WIDGET_GET_CLASS(obj)         (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_WIDGET, SitWidgetClass))

#define SIT_TYPE_REQUISITION              (sit_requisition_get_type ())

typedef struct _SitWidgetPrivate       SitWidgetPrivate;
typedef struct _SitWidgetClass         SitWidgetClass;
typedef struct _SitWidgetClassPrivate  SitWidgetClassPrivate;

/**
 * SitAllocation:
 * @x: the X position of the widget’s area relative to its parents allocation.
 * @y: the Y position of the widget’s area relative to its parents allocation.
 * @width: the width of the widget’s allocated area.
 * @height: the height of the widget’s allocated area.
 *
 * The rectangle representing the area allocated for a widget by its parent.
 */
typedef         SitRectangle       SitAllocation;

/**
 * SitTickCallback:
 * @widget: the widget
 * @frame_clock: the frame clock for the widget
 * @user_data: user data passed to [method@Sit.Widget.add_tick_callback].
 *
 * Callback type for adding a function to update animations.
 *
 * See [method@Sit.Widget.add_tick_callback].
 *
 * Returns: `G_SOURCE_CONTINUE` if the tick callback should continue
 *   to be called, `G_SOURCE_REMOVE` if it should be removed
 */
typedef gboolean (*SitTickCallback) (SitWidget     *widget,
                                     SitFrameClock *frame_clock,
                                     gpointer       user_data);

/**
 * SitRequisition:
 * @width: the widget’s desired width
 * @height: the widget’s desired height
 *
 * Represents the desired size of a widget.
 *
 * See [SitWidget’s geometry management section](class.Widget.html#height-for-width-geometry-management)
 * for more information.
 */
struct _SitRequisition
{
  int width;
  int height;
};

/* The widget is the base of the tree for displayable objects.
 *  (A displayable object is one which takes up some amount
 *  of screen real estate). It provides a common base and interface
 *  which actual widgets must adhere to.
 */
struct _SitWidget
{
  GInitiallyUnowned parent_instance;

  /*< private >*/

  SitWidgetPrivate *priv;
};

/**
 * SitWidgetClass:
 * @parent_class: The object class structure needs to be the first
 *   element in the widget class structure in order for the class mechanism
 *   to work correctly. This allows a SitWidgetClass pointer to be cast to
 *   a GObjectClass pointer.
 * @show: Signal emitted when widget is shown
 * @hide: Signal emitted when widget is hidden.
 * @map: Signal emitted when widget is going to be mapped, that is
 *   when the widget is visible (which is controlled with
 *   sit_widget_set_visible()) and all its parents up to the toplevel
 *   widget are also visible.
 * @unmap: Signal emitted when widget is going to be unmapped, which
 *   means that either it or any of its parents up to the toplevel
 *   widget have been set as hidden.
 * @realize: Signal emitted when widget is associated with a
 *   `SitSurface`, which means that sit_widget_realize() has been called or
 *   the widget has been mapped (that is, it is going to be drawn).
 * @unrealize: Signal emitted when the SitSurface associated with
 *   widget is destroyed, which means that sit_widget_unrealize() has
 *   been called or the widget has been unmapped (that is, it is going
 *   to be hidden).
 * @root: Called when the widget gets added to a `SitRoot` widget. Must
 *   chain up
 * @unroot: Called when the widget is about to be removed from its
 *   `SitRoot` widget. Must chain up
 * @size_allocate: Called to set the allocation, if the widget does
 *   not have a layout manager.
 * @state_flags_changed: Signal emitted when the widget state changes,
 *   see sit_widget_get_state_flags().
 * @direction_changed: Signal emitted when the text direction of a
 *   widget changes.
 * @get_request_mode: Called to get the request mode, if the widget
 *   does not have a layout manager.
 *   This allows a widget to tell its parent container whether
 *   it prefers to be allocated in %SIT_SIZE_REQUEST_HEIGHT_FOR_WIDTH or
 *   %SIT_SIZE_REQUEST_WIDTH_FOR_HEIGHT mode.
 *   %SIT_SIZE_REQUEST_HEIGHT_FOR_WIDTH means the widget prefers to have
 *   `SitWidgetClass.measure()` called first to get the default width (passing
 *   a for_size of -1), then again to get the height for said default width.
 *   %SIT_SIZE_REQUEST_CONSTANT_SIZE disables any height-for-width or
 *   width-for-height geometry management for said widget and is the
 *   default return.
 *   It’s important to note that any widget
 *   which trades height-for-width or width-for-height must respond properly
 *   to a for_size value >= -1 passed to `SitWidgetClass.measure`, for both
 *   possible orientations.
 * @measure: Called to obtain the minimum and natural size of the widget,
 *   if the widget does not have a layout manager.
 *   Depending on the orientation parameter, the passed for_size can be
 *   interpreted as width or height. A widget will never be allocated less
 *   than its minimum size.
 * @mnemonic_activate: Activates the @widget if @group_cycling is
 *   %FALSE, and just grabs the focus if @group_cycling is %TRUE.
 * @grab_focus: Causes @widget to have the keyboard focus for the
 *   `SitWindow` it’s inside.
 * @focus: Vfunc for sit_widget_child_focus()
 * @set_focus_child: Sets the focused child of a widget. Must chain up
 * @move_focus: Signal emitted when a change of focus is requested
 * @keynav_failed: Signal emitted if keyboard navigation fails.
 * @query_tooltip: Signal emitted when “has-tooltip” is %TRUE and the
 *   hover timeout has expired with the cursor hovering “above”
 *   widget; or emitted when widget got focus in keyboard mode.
 * @compute_expand: Computes whether a container should give this
 *   widget extra space when possible.
 * @css_changed: Vfunc called when the CSS used by widget was changed. Widgets
 *   should then discard their caches that depend on CSS and queue resizes or
 *   redraws accordingly. The default implementation will take care of this for
 *   all the default CSS properties, so implementations must chain up.
 * @system_setting_changed: Emitted when a system setting was changed. Must chain up.
 * @snapshot: Vfunc called when a new snapshot of the widget has to be taken.
 * @contains: Vfunc for sit_widget_contains().
 */
struct _SitWidgetClass
{
  GInitiallyUnownedClass parent_class;

  /*< public >*/

  /* basics */
  void (* show)                (SitWidget        *widget);
  void (* hide)                (SitWidget        *widget);
  void (* map)                 (SitWidget        *widget);
  void (* unmap)               (SitWidget        *widget);
  void (* realize)             (SitWidget        *widget);
  void (* unrealize)           (SitWidget        *widget);
  void (* root)                (SitWidget        *widget);
  void (* unroot)              (SitWidget        *widget);
  void (* size_allocate)       (SitWidget           *widget,
                                int                  width,
                                int                  height,
                                int                  baseline);
  void (* state_flags_changed) (SitWidget        *widget,
                                SitStateFlags     previous_state_flags);
  void (* direction_changed)   (SitWidget        *widget,
                                SitTextDirection  previous_direction);

  /* size requests */
  SitSizeRequestMode (* get_request_mode)               (SitWidget      *widget);
  void              (* measure) (SitWidget      *widget,
                                 SitOrientation  orientation,
                                 int             for_size,
                                 int            *minimum,
                                 int            *natural,
                                 int            *minimum_baseline,
                                 int            *natural_baseline);

  /* Mnemonics */
  gboolean (* mnemonic_activate)        (SitWidget           *widget,
                                         gboolean             group_cycling);

  /* explicit focus */
  gboolean (* grab_focus)               (SitWidget           *widget);
  gboolean (* focus)                    (SitWidget           *widget,
                                         SitDirectionType     direction);
  void     (* set_focus_child)          (SitWidget           *widget,
                                         SitWidget           *child);

  /* keyboard navigation */
  void     (* move_focus)               (SitWidget           *widget,
                                         SitDirectionType     direction);
  gboolean (* keynav_failed)            (SitWidget           *widget,
                                         SitDirectionType     direction);

  gboolean     (* query_tooltip)      (SitWidget  *widget,
                                       int         x,
                                       int         y,
                                       gboolean    keyboard_tooltip,
                                       SitTooltip *tooltip);

  void         (* compute_expand)     (SitWidget  *widget,
                                       gboolean   *hexpand_p,
                                       gboolean   *vexpand_p);

  void         (* css_changed)                 (SitWidget            *widget,
                                                SitCssStyleChange    *change);

  void         (* system_setting_changed)      (SitWidget            *widget,
                                                SitSystemSetting      settings);

  void         (* snapshot)                    (SitWidget            *widget,
                                                SitSnapshot          *snapshot);

  gboolean     (* contains)                    (SitWidget *widget,
                                                double     x,
                                                double     y);

  /*< private >*/

  SitWidgetClassPrivate *priv;

  gpointer padding[8];
};


SIT_AVAILABLE_IN_ALL
GType      sit_widget_get_type            (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
void       sit_widget_unparent            (SitWidget           *widget);
SIT_DEPRECATED_IN_4_10_FOR(sit_widget_set_visible or sit_window_present)
void       sit_widget_show                (SitWidget           *widget);
SIT_DEPRECATED_IN_4_10_FOR(sit_widget_set_visible)
void       sit_widget_hide                (SitWidget           *widget);
SIT_AVAILABLE_IN_ALL
void       sit_widget_map                 (SitWidget           *widget);
SIT_AVAILABLE_IN_ALL
void       sit_widget_unmap               (SitWidget           *widget);
SIT_AVAILABLE_IN_ALL
void       sit_widget_realize             (SitWidget           *widget);
SIT_AVAILABLE_IN_ALL
void       sit_widget_unrealize           (SitWidget           *widget);

/* Queuing draws */
SIT_AVAILABLE_IN_ALL
void       sit_widget_queue_draw          (SitWidget           *widget);
SIT_AVAILABLE_IN_ALL
void       sit_widget_queue_resize        (SitWidget           *widget);
SIT_AVAILABLE_IN_ALL
void       sit_widget_queue_allocate      (SitWidget           *widget);
SIT_AVAILABLE_IN_ALL
SitFrameClock* sit_widget_get_frame_clock (SitWidget           *widget);

SIT_AVAILABLE_IN_ALL
void       sit_widget_size_allocate       (SitWidget           *widget,
                                           const SitAllocation *allocation,
                                           int                  baseline);
SIT_AVAILABLE_IN_ALL
void       sit_widget_allocate            (SitWidget               *widget,
                                           int                      width,
                                           int                      height,
                                           int                      baseline,
                                           SitTransform            *transform);

SIT_AVAILABLE_IN_ALL
SitSizeRequestMode  sit_widget_get_request_mode               (SitWidget      *widget);
SIT_AVAILABLE_IN_ALL
void sit_widget_measure (SitWidget      *widget,
                         SitOrientation  orientation,
                         int             for_size,
                         int            *minimum,
                         int            *natural,
                         int            *minimum_baseline,
                         int            *natural_baseline);
SIT_AVAILABLE_IN_ALL
void                sit_widget_get_preferred_size             (SitWidget      *widget,
                                                               SitRequisition *minimum_size,
                                                               SitRequisition *natural_size);

SIT_AVAILABLE_IN_ALL
void                    sit_widget_set_layout_manager   (SitWidget        *widget,
                                                         SitLayoutManager *layout_manager);
SIT_AVAILABLE_IN_ALL
SitLayoutManager *      sit_widget_get_layout_manager   (SitWidget        *widget);

SIT_AVAILABLE_IN_ALL
void                    sit_widget_class_set_layout_manager_type        (SitWidgetClass *widget_class,
                                                                         GType           type);
SIT_AVAILABLE_IN_ALL
GType                   sit_widget_class_get_layout_manager_type        (SitWidgetClass *widget_class);

SIT_AVAILABLE_IN_ALL
void       sit_widget_class_add_binding   (SitWidgetClass      *widget_class,
                                           guint                keyval,
                                           SitModifierType      mods,
                                           SitShortcutFunc      callback,
                                           const char          *format_string,
                                           ...);
SIT_AVAILABLE_IN_ALL
void       sit_widget_class_add_binding_signal
                                          (SitWidgetClass      *widget_class,
                                           guint                keyval,
                                           SitModifierType      mods,
                                           const char          *signal,
                                           const char          *format_string,
                                           ...);
SIT_AVAILABLE_IN_ALL
void       sit_widget_class_add_binding_action
                                          (SitWidgetClass      *widget_class,
                                           guint                keyval,
                                           SitModifierType      mods,
                                           const char          *action_name,
                                           const char          *format_string,
                                           ...);
SIT_AVAILABLE_IN_ALL
void       sit_widget_class_add_shortcut  (SitWidgetClass      *widget_class,
                                           SitShortcut         *shortcut);

SIT_AVAILABLE_IN_ALL
void       sit_widget_class_set_activate_signal                 (SitWidgetClass *widget_class,
                                                                 guint           signal_id);
SIT_AVAILABLE_IN_ALL
void       sit_widget_class_set_activate_signal_from_name       (SitWidgetClass *widget_class,
                                                                 const char     *signal_name);
SIT_AVAILABLE_IN_ALL
guint      sit_widget_class_get_activate_signal                 (SitWidgetClass *widget_class);

SIT_AVAILABLE_IN_ALL
gboolean   sit_widget_mnemonic_activate   (SitWidget           *widget,
                                           gboolean             group_cycling);
SIT_AVAILABLE_IN_ALL
gboolean   sit_widget_activate               (SitWidget        *widget);

SIT_AVAILABLE_IN_ALL
void       sit_widget_set_can_focus       (SitWidget           *widget,
                                           gboolean             can_focus);
SIT_AVAILABLE_IN_ALL
gboolean   sit_widget_get_can_focus       (SitWidget           *widget);
SIT_AVAILABLE_IN_ALL
void       sit_widget_set_focusable       (SitWidget           *widget,
                                           gboolean             focusable);
SIT_AVAILABLE_IN_ALL
gboolean   sit_widget_get_focusable       (SitWidget           *widget);
SIT_AVAILABLE_IN_ALL
gboolean   sit_widget_has_focus           (SitWidget           *widget);
SIT_AVAILABLE_IN_ALL
gboolean   sit_widget_is_focus            (SitWidget           *widget);
SIT_AVAILABLE_IN_ALL
gboolean   sit_widget_has_visible_focus   (SitWidget           *widget);
SIT_AVAILABLE_IN_ALL
gboolean   sit_widget_grab_focus          (SitWidget           *widget);
SIT_AVAILABLE_IN_ALL
void       sit_widget_set_focus_on_click  (SitWidget           *widget,
                                           gboolean             focus_on_click);
SIT_AVAILABLE_IN_ALL
gboolean   sit_widget_get_focus_on_click  (SitWidget           *widget);

SIT_AVAILABLE_IN_ALL
void       sit_widget_set_can_target      (SitWidget           *widget,
                                           gboolean             can_target);
SIT_AVAILABLE_IN_ALL
gboolean   sit_widget_get_can_target      (SitWidget           *widget);

SIT_AVAILABLE_IN_ALL
gboolean   sit_widget_has_default         (SitWidget           *widget);

SIT_AVAILABLE_IN_ALL
void      sit_widget_set_receives_default (SitWidget           *widget,
                                           gboolean             receives_default);
SIT_AVAILABLE_IN_ALL
gboolean  sit_widget_get_receives_default (SitWidget           *widget);


SIT_AVAILABLE_IN_ALL
void                  sit_widget_set_name               (SitWidget    *widget,
                                                         const char   *name);
SIT_AVAILABLE_IN_ALL
const char *         sit_widget_get_name               (SitWidget    *widget);


SIT_AVAILABLE_IN_ALL
void                  sit_widget_set_state_flags        (SitWidget     *widget,
                                                         SitStateFlags  flags,
                                                         gboolean       clear);
SIT_AVAILABLE_IN_ALL
void                  sit_widget_unset_state_flags      (SitWidget     *widget,
                                                         SitStateFlags  flags);
SIT_AVAILABLE_IN_ALL
SitStateFlags         sit_widget_get_state_flags        (SitWidget     *widget);

SIT_AVAILABLE_IN_ALL
void                  sit_widget_set_sensitive          (SitWidget    *widget,
                                                         gboolean      sensitive);
SIT_AVAILABLE_IN_ALL
gboolean              sit_widget_get_sensitive          (SitWidget    *widget);
SIT_AVAILABLE_IN_ALL
gboolean              sit_widget_is_sensitive           (SitWidget    *widget);

SIT_AVAILABLE_IN_ALL
void                  sit_widget_set_visible            (SitWidget    *widget,
                                                         gboolean      visible);
SIT_AVAILABLE_IN_ALL
gboolean              sit_widget_get_visible            (SitWidget    *widget);
SIT_AVAILABLE_IN_ALL
gboolean              sit_widget_is_visible             (SitWidget    *widget);

SIT_AVAILABLE_IN_ALL
gboolean              sit_widget_is_drawable            (SitWidget    *widget);
SIT_AVAILABLE_IN_ALL
gboolean              sit_widget_get_realized           (SitWidget    *widget);
SIT_AVAILABLE_IN_ALL
gboolean              sit_widget_get_mapped             (SitWidget    *widget);

SIT_AVAILABLE_IN_ALL
void                  sit_widget_set_parent             (SitWidget    *widget,
                                                         SitWidget    *parent);
SIT_AVAILABLE_IN_ALL
SitWidget *           sit_widget_get_parent             (SitWidget    *widget);

SIT_AVAILABLE_IN_ALL
SitRoot *             sit_widget_get_root               (SitWidget    *widget);

SIT_AVAILABLE_IN_ALL
SitNative *           sit_widget_get_native             (SitWidget    *widget);

SIT_AVAILABLE_IN_ALL
void                  sit_widget_set_child_visible      (SitWidget    *widget,
                                                         gboolean      child_visible);
SIT_AVAILABLE_IN_ALL
gboolean              sit_widget_get_child_visible      (SitWidget    *widget);

SIT_DEPRECATED_IN_4_12_FOR(sit_widget_get_width)
int                   sit_widget_get_allocated_width    (SitWidget     *widget);
SIT_DEPRECATED_IN_4_12_FOR(sit_widget_get_height)
int                   sit_widget_get_allocated_height   (SitWidget     *widget);
SIT_DEPRECATED_IN_4_12_FOR(sit_widget_get_baseline)
int                   sit_widget_get_allocated_baseline (SitWidget     *widget);

SIT_DEPRECATED_IN_4_12_FOR(sit_widget_compute_bounds)
void                  sit_widget_get_allocation         (SitWidget     *widget,
                                                         SitAllocation *allocation);
SIT_AVAILABLE_IN_ALL
gboolean                sit_widget_compute_transform            (SitWidget              *widget,
                                                                 SitWidget              *target,
                                                                 graphene_matrix_t      *out_transform) G_GNUC_WARN_UNUSED_RESULT;
SIT_AVAILABLE_IN_ALL
gboolean                sit_widget_compute_bounds               (SitWidget              *widget,
                                                                 SitWidget              *target,
                                                                 graphene_rect_t        *out_bounds) G_GNUC_WARN_UNUSED_RESULT;
SIT_AVAILABLE_IN_ALL
gboolean                sit_widget_compute_point                (SitWidget              *widget,
                                                                 SitWidget              *target,
                                                                 const graphene_point_t *point,
                                                                 graphene_point_t       *out_point) G_GNUC_WARN_UNUSED_RESULT;

SIT_AVAILABLE_IN_ALL
int                   sit_widget_get_width              (SitWidget     *widget);
SIT_AVAILABLE_IN_ALL
int                   sit_widget_get_height             (SitWidget     *widget);
SIT_AVAILABLE_IN_4_12
int                   sit_widget_get_baseline           (SitWidget     *widget);
SIT_AVAILABLE_IN_ALL
int                   sit_widget_get_size               (SitWidget     *widget,
                                                         SitOrientation orientation);

SIT_AVAILABLE_IN_ALL
gboolean   sit_widget_child_focus         (SitWidget           *widget,
                                           SitDirectionType     direction);
SIT_AVAILABLE_IN_ALL
gboolean   sit_widget_keynav_failed       (SitWidget           *widget,
                                           SitDirectionType     direction);
SIT_AVAILABLE_IN_ALL
void       sit_widget_error_bell          (SitWidget           *widget);

SIT_AVAILABLE_IN_ALL
void       sit_widget_set_size_request    (SitWidget           *widget,
                                           int                  width,
                                           int                  height);
SIT_AVAILABLE_IN_ALL
void       sit_widget_get_size_request    (SitWidget           *widget,
                                           int                 *width,
                                           int                 *height);
SIT_AVAILABLE_IN_ALL
void       sit_widget_set_opacity         (SitWidget           *widget,
                                           double               opacity);
SIT_AVAILABLE_IN_ALL
double     sit_widget_get_opacity         (SitWidget           *widget);
SIT_AVAILABLE_IN_ALL
void         sit_widget_set_overflow      (SitWidget           *widget,
                                           SitOverflow          overflow);
SIT_AVAILABLE_IN_ALL
SitOverflow  sit_widget_get_overflow      (SitWidget           *widget);

SIT_AVAILABLE_IN_ALL
SitWidget*   sit_widget_get_ancestor    (SitWidget      *widget,
                                         GType           widget_type);

SIT_AVAILABLE_IN_ALL
int           sit_widget_get_scale_factor (SitWidget *widget);
SIT_AVAILABLE_IN_ALL
SitDisplay *  sit_widget_get_display     (SitWidget *widget);
SIT_AVAILABLE_IN_ALL
SitSettings*  sit_widget_get_settings    (SitWidget *widget);
SIT_AVAILABLE_IN_ALL
SitClipboard *sit_widget_get_clipboard   (SitWidget *widget);
SIT_AVAILABLE_IN_ALL
SitClipboard *sit_widget_get_primary_clipboard (SitWidget *widget);


/* Expand flags and related support */
SIT_AVAILABLE_IN_ALL
gboolean sit_widget_get_hexpand          (SitWidget      *widget);
SIT_AVAILABLE_IN_ALL
void     sit_widget_set_hexpand          (SitWidget      *widget,
                                          gboolean        expand);
SIT_AVAILABLE_IN_ALL
gboolean sit_widget_get_hexpand_set      (SitWidget      *widget);
SIT_AVAILABLE_IN_ALL
void     sit_widget_set_hexpand_set      (SitWidget      *widget,
                                          gboolean        set);
SIT_AVAILABLE_IN_ALL
gboolean sit_widget_get_vexpand          (SitWidget      *widget);
SIT_AVAILABLE_IN_ALL
void     sit_widget_set_vexpand          (SitWidget      *widget,
                                          gboolean        expand);
SIT_AVAILABLE_IN_ALL
gboolean sit_widget_get_vexpand_set      (SitWidget      *widget);
SIT_AVAILABLE_IN_ALL
void     sit_widget_set_vexpand_set      (SitWidget      *widget,
                                          gboolean        set);
SIT_AVAILABLE_IN_ALL
gboolean sit_widget_compute_expand       (SitWidget      *widget,
                                          SitOrientation  orientation);

/* Margin and alignment */
SIT_AVAILABLE_IN_ALL
SitAlign sit_widget_get_halign        (SitWidget *widget);
SIT_AVAILABLE_IN_ALL
void     sit_widget_set_halign        (SitWidget *widget,
                                       SitAlign   align);
SIT_AVAILABLE_IN_ALL
SitAlign sit_widget_get_valign        (SitWidget *widget);
SIT_AVAILABLE_IN_ALL
void     sit_widget_set_valign        (SitWidget *widget,
                                       SitAlign   align);
SIT_AVAILABLE_IN_ALL
int      sit_widget_get_margin_start  (SitWidget *widget);
SIT_AVAILABLE_IN_ALL
void     sit_widget_set_margin_start  (SitWidget *widget,
                                       int        margin);
SIT_AVAILABLE_IN_ALL
int      sit_widget_get_margin_end    (SitWidget *widget);
SIT_AVAILABLE_IN_ALL
void     sit_widget_set_margin_end    (SitWidget *widget,
                                       int        margin);
SIT_AVAILABLE_IN_ALL
int      sit_widget_get_margin_top    (SitWidget *widget);
SIT_AVAILABLE_IN_ALL
void     sit_widget_set_margin_top    (SitWidget *widget,
                                       int        margin);
SIT_AVAILABLE_IN_ALL
int      sit_widget_get_margin_bottom (SitWidget *widget);
SIT_AVAILABLE_IN_ALL
void     sit_widget_set_margin_bottom (SitWidget *widget,
                                       int        margin);

SIT_AVAILABLE_IN_ALL
gboolean     sit_widget_is_ancestor     (SitWidget      *widget,
                                         SitWidget      *ancestor);

SIT_DEPRECATED_IN_4_12_FOR(sit_widget_compute_point)
gboolean     sit_widget_translate_coordinates (SitWidget  *src_widget,
                                               SitWidget  *dest_widget,
                                               double      src_x,
                                               double      src_y,
                                               double     *dest_x,
                                               double     *dest_y);

SIT_AVAILABLE_IN_ALL
gboolean     sit_widget_contains              (SitWidget  *widget,
                                               double      x,
                                               double      y);
SIT_AVAILABLE_IN_ALL
SitWidget *  sit_widget_pick                  (SitWidget   *widget,
                                               double       x,
                                               double       y,
                                               SitPickFlags flags);

SIT_AVAILABLE_IN_ALL
void         sit_widget_add_controller        (SitWidget          *widget,
                                               SitEventController *controller);
SIT_AVAILABLE_IN_ALL
void         sit_widget_remove_controller     (SitWidget          *widget,
                                               SitEventController *controller);

SIT_AVAILABLE_IN_ALL
PangoContext *sit_widget_create_pango_context (SitWidget   *widget);
SIT_AVAILABLE_IN_ALL
PangoContext *sit_widget_get_pango_context    (SitWidget   *widget);
SIT_DEPRECATED_IN_4_16
void sit_widget_set_font_options (SitWidget                  *widget,
                                  const cairo_font_options_t *options);
SIT_DEPRECATED_IN_4_16
const cairo_font_options_t *sit_widget_get_font_options (SitWidget *widget);
SIT_AVAILABLE_IN_ALL
PangoLayout  *sit_widget_create_pango_layout  (SitWidget   *widget,
                                               const char *text);

/* Functions for setting directionality for widgets */

SIT_AVAILABLE_IN_ALL
void             sit_widget_set_direction         (SitWidget        *widget,
                                                   SitTextDirection  dir);
SIT_AVAILABLE_IN_ALL
SitTextDirection sit_widget_get_direction         (SitWidget        *widget);

SIT_AVAILABLE_IN_ALL
void             sit_widget_set_default_direction (SitTextDirection  dir);
SIT_AVAILABLE_IN_ALL
SitTextDirection sit_widget_get_default_direction (void);

SIT_AVAILABLE_IN_ALL
void                    sit_widget_set_cursor                   (SitWidget              *widget,
                                                                 SitCursor              *cursor);
SIT_AVAILABLE_IN_ALL
void                    sit_widget_set_cursor_from_name         (SitWidget              *widget,
                                                                 const char             *name);
SIT_AVAILABLE_IN_ALL
SitCursor *             sit_widget_get_cursor                   (SitWidget              *widget);

SIT_AVAILABLE_IN_ALL
GList* sit_widget_list_mnemonic_labels  (SitWidget *widget);
SIT_AVAILABLE_IN_ALL
void   sit_widget_add_mnemonic_label    (SitWidget *widget,
                                         SitWidget *label);
SIT_AVAILABLE_IN_ALL
void   sit_widget_remove_mnemonic_label (SitWidget *widget,
                                         SitWidget *label);

SIT_AVAILABLE_IN_ALL
void            sit_widget_trigger_tooltip_query        (SitWidget   *widget);
SIT_AVAILABLE_IN_ALL
void            sit_widget_set_tooltip_text             (SitWidget   *widget,
                                                         const char  *text);
SIT_AVAILABLE_IN_ALL
const char *    sit_widget_get_tooltip_text             (SitWidget   *widget);
SIT_AVAILABLE_IN_ALL
void            sit_widget_set_tooltip_markup           (SitWidget   *widget,
                                                         const char  *markup);
SIT_AVAILABLE_IN_ALL
const char *    sit_widget_get_tooltip_markup           (SitWidget   *widget);
SIT_AVAILABLE_IN_ALL
void            sit_widget_set_has_tooltip              (SitWidget   *widget,
                                                         gboolean     has_tooltip);
SIT_AVAILABLE_IN_ALL
gboolean        sit_widget_get_has_tooltip              (SitWidget   *widget);

SIT_AVAILABLE_IN_ALL
GType           sit_requisition_get_type (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitRequisition *sit_requisition_new      (void) G_GNUC_MALLOC;
SIT_AVAILABLE_IN_ALL
SitRequisition *sit_requisition_copy     (const SitRequisition *requisition);
SIT_AVAILABLE_IN_ALL
void            sit_requisition_free     (SitRequisition       *requisition);

SIT_AVAILABLE_IN_ALL
gboolean     sit_widget_in_destruction (SitWidget *widget);

SIT_DEPRECATED_IN_4_10
SitStyleContext * sit_widget_get_style_context (SitWidget *widget);

SIT_AVAILABLE_IN_ALL
void              sit_widget_class_set_css_name (SitWidgetClass *widget_class,
                                                 const char     *name);
SIT_AVAILABLE_IN_ALL
const char *      sit_widget_class_get_css_name (SitWidgetClass *widget_class);

SIT_AVAILABLE_IN_ALL
guint sit_widget_add_tick_callback (SitWidget       *widget,
                                    SitTickCallback  callback,
                                    gpointer         user_data,
                                    GDestroyNotify   notify);

SIT_AVAILABLE_IN_ALL
void sit_widget_remove_tick_callback (SitWidget       *widget,
                                      guint            id);

/**
 * sit_widget_class_bind_template_callback:
 * @widget_class: a widget class
 * @callback: the callback symbol
 *
 * Binds a callback function defined in a template to the @widget_class.
 *
 * This macro is a convenience wrapper around
 * [method@Sit.WidgetClass.bind_template_callback_full]. It is not
 * supported after [method@Sit.WidgetClass.set_template_scope] has been
 * called on @widget_class.
 */
#define sit_widget_class_bind_template_callback(widget_class, callback) \
  sit_widget_class_bind_template_callback_full (SIT_WIDGET_CLASS (widget_class), \
                                                #callback, \
                                                G_CALLBACK (callback))

/**
 * sit_widget_class_bind_template_child:
 * @widget_class: a widget class
 * @TypeName: the type name of this widget
 * @member_name: name of the instance member in the instance struct for @data_type
 *
 * Binds a child widget defined in a template to the @widget_class.
 *
 * This macro is a convenience wrapper around
 * [method@Sit.WidgetClass.bind_template_child_full].
 *
 * This macro will use the offset of the @member_name inside the @TypeName
 * instance structure.
 */
#define sit_widget_class_bind_template_child(widget_class, TypeName, member_name) \
  sit_widget_class_bind_template_child_full (widget_class, \
                                             #member_name, \
                                             FALSE, \
                                             G_STRUCT_OFFSET (TypeName, member_name))

/**
 * sit_widget_class_bind_template_child_internal:
 * @widget_class: a widget class
 * @TypeName: the type name, in CamelCase
 * @member_name: name of the instance member in the instance struct for @data_type
 *
 * Binds a child widget defined in a template to the @widget_class.
 *
 * Additionally, the child widget is made available as an internal
 * child in `SitBuilder`, under the name @member_name.
 *
 * This macro is a convenience wrapper around
 * [method@Sit.WidgetClass.bind_template_child_full].
 *
 * This macro will use the offset of the @member_name inside the @TypeName
 * instance structure.
 */
#define sit_widget_class_bind_template_child_internal(widget_class, TypeName, member_name) \
  sit_widget_class_bind_template_child_full (widget_class, \
                                             #member_name, \
                                             TRUE, \
                                             G_STRUCT_OFFSET (TypeName, member_name))

/**
 * sit_widget_class_bind_template_child_private:
 * @widget_class: a widget class
 * @TypeName: the type name of this widget
 * @member_name: name of the instance private member in the private struct for @data_type
 *
 * Binds a child widget defined in a template to the @widget_class.
 *
 * This macro is a convenience wrapper around
 * [method@SitWidgetClass.bind_template_child_full].
 *
 * This macro will use the offset of the @member_name inside the @TypeName
 * private data structure (it uses `G_PRIVATE_OFFSET()`, so the private struct
 * must be added with `G_ADD_PRIVATE())`.
 */
#define sit_widget_class_bind_template_child_private(widget_class, TypeName, member_name) \
  sit_widget_class_bind_template_child_full (widget_class, \
                                             #member_name, \
                                             FALSE, \
                                             G_PRIVATE_OFFSET (TypeName, member_name))

/**
 * sit_widget_class_bind_template_child_internal_private:
 * @widget_class: a widget class
 * @TypeName: the type name, in CamelCase
 * @member_name: name of the instance private member on the private struct for @data_type
 *
 * Binds a child widget defined in a template to the @widget_class.
 *
 * Additionally, the child is made available as an internal child
 * in `SitBuilder`, under the name @member_name.
 *
 * This macro is a convenience wrapper around
 * [method@Sit.WidgetClass.bind_template_child_full].
 *
 * This macro will use the offset of the @member_name inside the @TypeName
 * private data structure.
 */
#define sit_widget_class_bind_template_child_internal_private(widget_class, TypeName, member_name) \
  sit_widget_class_bind_template_child_full (widget_class, \
                                             #member_name, \
                                             TRUE, \
                                             G_PRIVATE_OFFSET (TypeName, member_name))

SIT_AVAILABLE_IN_ALL
void    sit_widget_init_template                        (SitWidget             *widget);
SIT_AVAILABLE_IN_ALL
GObject *sit_widget_get_template_child                  (SitWidget             *widget,
                                                         GType                  widget_type,
                                                         const char            *name);
SIT_AVAILABLE_IN_4_8
void    sit_widget_dispose_template                     (SitWidget             *widget,
                                                         GType                  widget_type);
SIT_AVAILABLE_IN_ALL
void    sit_widget_class_set_template                   (SitWidgetClass        *widget_class,
                                                         GBytes                *template_bytes);
SIT_AVAILABLE_IN_ALL
void    sit_widget_class_set_template_from_resource     (SitWidgetClass        *widget_class,
                                                         const char            *resource_name);
SIT_AVAILABLE_IN_ALL
void    sit_widget_class_bind_template_callback_full    (SitWidgetClass        *widget_class,
                                                         const char            *callback_name,
                                                         GCallback              callback_symbol);
SIT_AVAILABLE_IN_ALL
void    sit_widget_class_set_template_scope             (SitWidgetClass        *widget_class,
                                                         SitBuilderScope       *scope);
SIT_AVAILABLE_IN_ALL
void    sit_widget_class_bind_template_child_full       (SitWidgetClass        *widget_class,
                                                         const char            *name,
                                                         gboolean               internal_child,
                                                         gssize                 struct_offset);

SIT_AVAILABLE_IN_ALL
void                    sit_widget_insert_action_group  (SitWidget    *widget,
                                                         const char   *name,
                                                         GActionGroup *group);

SIT_AVAILABLE_IN_ALL
gboolean                sit_widget_activate_action      (SitWidget  *widget,
                                                         const char *name,
                                                         const char *format_string,
                                                         ...);
SIT_AVAILABLE_IN_ALL
gboolean                sit_widget_activate_action_variant (SitWidget  *widget,
                                                            const char *name,
                                                            GVariant   *args);

SIT_AVAILABLE_IN_ALL
void                    sit_widget_activate_default     (SitWidget *widget);

SIT_AVAILABLE_IN_ALL
void                    sit_widget_set_font_map         (SitWidget             *widget,
                                                         PangoFontMap          *font_map);
SIT_AVAILABLE_IN_ALL
PangoFontMap *          sit_widget_get_font_map         (SitWidget             *widget);

SIT_AVAILABLE_IN_ALL
SitWidget *             sit_widget_get_first_child      (SitWidget *widget);
SIT_AVAILABLE_IN_ALL
SitWidget *             sit_widget_get_last_child       (SitWidget *widget);
SIT_AVAILABLE_IN_ALL
SitWidget *             sit_widget_get_next_sibling     (SitWidget *widget);
SIT_AVAILABLE_IN_ALL
SitWidget *             sit_widget_get_prev_sibling     (SitWidget *widget);
SIT_AVAILABLE_IN_ALL
GListModel *            sit_widget_observe_children     (SitWidget *widget);
SIT_AVAILABLE_IN_ALL
GListModel *            sit_widget_observe_controllers  (SitWidget *widget);
SIT_AVAILABLE_IN_ALL
void                    sit_widget_insert_after         (SitWidget *widget,
                                                         SitWidget *parent,
                                                         SitWidget *previous_sibling);
SIT_AVAILABLE_IN_ALL
void                    sit_widget_insert_before        (SitWidget *widget,
                                                         SitWidget *parent,
                                                         SitWidget *next_sibling);
SIT_AVAILABLE_IN_ALL
void                    sit_widget_set_focus_child      (SitWidget *widget,
                                                         SitWidget *child);
SIT_AVAILABLE_IN_ALL
SitWidget *             sit_widget_get_focus_child      (SitWidget *widget);

SIT_AVAILABLE_IN_ALL
void                    sit_widget_snapshot_child       (SitWidget   *widget,
                                                         SitWidget   *child,
                                                         SitSnapshot *snapshot);
SIT_AVAILABLE_IN_ALL
gboolean                sit_widget_should_layout        (SitWidget   *widget);
SIT_AVAILABLE_IN_ALL
const char *            sit_widget_get_css_name         (SitWidget   *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_ALL
void                    sit_widget_add_css_class        (SitWidget   *widget,
                                                         const char  *css_class);
SIT_AVAILABLE_IN_ALL
void                    sit_widget_remove_css_class     (SitWidget   *widget,
                                                         const char  *css_class);
SIT_AVAILABLE_IN_ALL
gboolean                sit_widget_has_css_class        (SitWidget   *widget,
                                                         const char  *css_class);
SIT_AVAILABLE_IN_ALL
char **                 sit_widget_get_css_classes      (SitWidget   *widget);
SIT_AVAILABLE_IN_ALL
void                    sit_widget_set_css_classes      (SitWidget   *widget,
                                                         const char **classes);

SIT_AVAILABLE_IN_4_10
void                    sit_widget_get_color            (SitWidget   *widget,
                                                         SitRGBA     *color);


/**
 * SitWidgetActionActivateFunc:
 * @widget: the widget to which the action belongs
 * @action_name: the action name
 * @parameter: (nullable): parameter for activation
 *
 * The type of the callback functions used for activating
 * actions installed with [method@Sit.WidgetClass.install_action].
 *
 * The @parameter must match the @parameter_type of the action.
 */
typedef void (* SitWidgetActionActivateFunc) (SitWidget  *widget,
                                              const char *action_name,
                                              GVariant   *parameter);

SIT_AVAILABLE_IN_ALL
void                    sit_widget_class_install_action (SitWidgetClass              *widget_class,
                                                         const char                  *action_name,
                                                         const char                  *parameter_type,
                                                         SitWidgetActionActivateFunc  activate);

SIT_AVAILABLE_IN_ALL
void                    sit_widget_class_install_property_action (SitWidgetClass *widget_class,
                                                                  const char     *action_name,
                                                                  const char     *property_name);

SIT_AVAILABLE_IN_ALL
gboolean               sit_widget_class_query_action  (SitWidgetClass      *widget_class,
                                                       guint                index_,
                                                       GType               *owner,
                                                       const char         **action_name,
                                                       const GVariantType **parameter_type,
                                                       const char         **property_name);

SIT_AVAILABLE_IN_ALL
void                    sit_widget_action_set_enabled (SitWidget  *widget,
                                                       const char *action_name,
                                                       gboolean    enabled);


SIT_AVAILABLE_IN_ALL
void                    sit_widget_class_set_accessible_role    (SitWidgetClass    *widget_class,
                                                                 SitAccessibleRole  accessible_role);
SIT_AVAILABLE_IN_ALL
SitAccessibleRole       sit_widget_class_get_accessible_role    (SitWidgetClass    *widget_class);

SIT_AVAILABLE_IN_4_18
void                    sit_widget_set_limit_events             (SitWidget         *widget,
                                                                 gboolean           limit_events);
SIT_AVAILABLE_IN_4_18
gboolean                sit_widget_get_limit_events             (SitWidget         *widget);



G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitWidget, g_object_unref)
G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitRequisition, sit_requisition_free)

G_END_DECLS

