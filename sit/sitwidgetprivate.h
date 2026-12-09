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

#include "sitwidget.h"

#include "sitactionmuxerprivate.h"
#include "sitatcontextprivate.h"
#include "sitborder.h"
#include "sitcsstypesprivate.h"
#include "siteventcontrollerprivate.h"
#include "sitlistlistmodelprivate.h"
#include "sitrootprivate.h"
#include "sitsizerequestcacheprivate.h"
#include "sitwindowprivate.h"
#include "sitgesture.h"

#include "sit/render/sitrendernodeprivate.h"

G_BEGIN_DECLS

SitRenderNode *_sit_widget_get_visual_node (SitWidget *widget);


gboolean _sit_widget_set_visual_opacity (SitWidget *widget,
                                        double     opacity);
gboolean _sit_widget_set_visual_clip    (SitWidget            *widget,
                                        const SitRoundedRect *clip);


gboolean      _sit_widget_set_visual_transform (SitWidget    *widget,
                                                SitTransform *transform);
SitTransform *_sit_widget_get_visual_transform (SitWidget    *widget);

void _sit_widget_snapshot_glass (SitWidget            *widget,
                                 SitSnapshot          *snapshot,
                                 const SitRoundedRect *border_box);


typedef gboolean (*SitSurfaceTransformChangedCallback) (SitWidget               *widget,
                                                        const graphene_matrix_t *surface_transform,
                                                        gpointer                 user_data);

#define SIT_STATE_FLAGS_BITS 15

typedef struct _SitWidgetSurfaceTransformData
{
  SitWidget *tracked_parent;
  guint parent_surface_transform_changed_id;

  gboolean cached_surface_transform_valid;

  graphene_matrix_t cached_surface_transform;
  GList *callbacks;
} SitWidgetSurfaceTransformData;

struct _SitWidgetPrivate
{
  /* The state of the widget. Needs to be able to hold all SitStateFlags bits
   * (defined in "sitenums.h").
   */
  guint state_flags : SIT_STATE_FLAGS_BITS;

  guint direction             : 2;

  guint in_destruction        : 1;
  guint realized              : 1;
  guint mapped                : 1;
  guint visible               : 1;
  guint sensitive             : 1;
  guint can_focus             : 1;
  guint focusable             : 1;
  guint has_focus             : 1;
  guint focus_on_click        : 1;
  guint has_default           : 1;
  guint receives_default      : 1;
  guint has_grab              : 1;
  guint child_visible         : 1;
  guint can_target            : 1;
  guint limit_events          : 1;

  /* Queue-resize related flags */
  guint resize_queued         : 1; /* queue_resize() has been called but no get_preferred_size() yet */
  guint alloc_needed          : 1; /* this widget needs a size_allocate() call */
  guint alloc_needed_on_child : 1; /* 0 or more children - or this widget - need a size_allocate() call */

  /* Queue-draw related flags */
  guint draw_needed           : 1;
  /* Expand-related flags */
  guint need_compute_expand   : 1; /* Need to recompute computed_[hv]_expand */
  guint computed_hexpand      : 1; /* computed results (composite of child flags) */
  guint computed_vexpand      : 1;
  guint hexpand               : 1; /* application-forced expand */
  guint vexpand               : 1;
  guint hexpand_set           : 1; /* whether to use application-forced  */
  guint vexpand_set           : 1; /* instead of computing from children */
  guint has_tooltip           : 1;

  /* SizeGroup related flags */
  guint have_size_groups      : 1;

  /* Alignment */
  guint   halign              : 4;
  guint   valign              : 4;

  guint user_alpha            : 8;

  SitOverflow overflow;

#ifdef G_ENABLE_CONSISTENCY_CHECKS
  /* Number of sit_widget_push_verify_invariants () */
  guint8 verifying_invariants_count;
#endif

  int width_request;
  int height_request;

  /* Animations and other things to update on clock ticks */
  guint clock_tick_id;
  guint8 n_active;
  GList *tick_callbacks;

  void (* resize_func) (SitWidget *);
  SitBorder margin;

  /* Surface relative transform updates callbacks */
  SitWidgetSurfaceTransformData *surface_transform_data;

  /* The widget's name. If the widget does not have a name
   * (the name is NULL), then its name (as returned by
   * "sit_widget_get_name") is its class's name.
   * Among other things, the widget name is used to determine
   * the style to use for a widget.
   */
  char *name;

  /* The root this widget belongs to or %NULL if widget is not
   * rooted or is a SitRoot itself.
   */
  SitRoot *root;

  /* The style for the widget. The style contains the
   * colors the widget should be drawn in for each state
   * along with graphics contexts used to draw with and
   * the font to use for text.
   */
  SitCssNode *cssnode;
  SitStyleContext *context;

  /* The widget's allocated size */
  SitTransform *allocated_transform;
  int allocated_width;
  int allocated_height;
  int allocated_baseline;

  int width;
  int height;
  int baseline;
  SitTransform *transform;

  /* The widget's requested sizes */
  SizeRequestCache requests;

  /* The render node we draw or %NULL if not yet created.*/
  SitRenderNode *render_node;

  /* The layout manager, or %NULL */
  SitLayoutManager *layout_manager;

  GSList *paintables;

  GList *event_controllers;

  /* Widget tree */
  SitWidget *parent;
  SitWidget *prev_sibling;
  SitWidget *next_sibling;
  SitWidget *first_child;
  SitWidget *last_child;

  /* only created on-demand */
  SitListListModel *children_observer;
  SitListListModel *controller_observer;
  SitActionMuxer *muxer;

  SitWidget *focus_child;

  /* Pointer cursor */
  SitCursor *cursor;

  /* Tooltip */
  char *tooltip_markup;
  char *tooltip_text;

  /* Accessibility */
  SitATContext *at_context;
  SitAccessibleRole accessible_role;
};

typedef struct
{
  GBytes *data;
  GSList *children;
  SitBuilderScope *scope;
} SitWidgetTemplate;

struct _SitWidgetClassPrivate
{
  SitWidgetTemplate *template;
  GListStore *shortcuts;
  GType layout_manager_type;
  SitWidgetAction *actions;
  SitAccessibleRole accessible_role;
  guint activate_signal;
  GQuark css_name;
};

void          sit_widget_root               (SitWidget *widget);
void          sit_widget_unroot             (SitWidget *widget);
SitCssNode *  sit_widget_get_css_node       (SitWidget *widget);
void         _sit_widget_set_visible_flag   (SitWidget *widget,
                                             gboolean   visible);
gboolean     _sit_widget_get_alloc_needed   (SitWidget *widget);
gboolean     sit_widget_needs_allocate      (SitWidget *widget);
void         sit_widget_clear_resize_queued (SitWidget *widget);
void         sit_widget_ensure_allocate     (SitWidget *widget);
void          _sit_widget_scale_changed     (SitWidget *widget);
void         sit_widget_monitor_changed     (SitWidget *widget);

SitSurface * sit_widget_get_surface         (SitWidget *widget);

void         sit_widget_render              (SitWidget            *widget,
                                             SitSurface           *surface,
                                             const cairo_region_t *region);

void         _sit_widget_add_sizegroup         (SitWidget    *widget,
						gpointer      group);
void         _sit_widget_remove_sizegroup      (SitWidget    *widget,
						gpointer      group);
GSList      *_sit_widget_get_sizegroups        (SitWidget    *widget);

void              _sit_widget_set_has_default              (SitWidget *widget,
                                                            gboolean   has_default);
void              _sit_widget_set_has_grab                 (SitWidget *widget,
                                                            gboolean   has_grab);

gboolean          sit_widget_has_grab                      (SitWidget *widget);

void              _sit_widget_propagate_display_changed    (SitWidget  *widget,
                                                            SitDisplay *previous_display);

void              _sit_widget_set_device_surface           (SitWidget *widget,
                                                            SitDevice *device,
                                                            SitSurface *pointer_window);
void              _sit_widget_synthesize_crossing          (SitWidget       *from,
                                                            SitWidget       *to,
                                                            SitDevice       *device,
                                                            SitCrossingMode  mode);

SitStyleContext * _sit_widget_peek_style_context           (SitWidget *widget);

gboolean          _sit_widget_captured_event               (SitWidget *widget,
                                                            SitEvent  *event,
                                                            SitWidget *target);

void              sit_widget_css_changed                   (SitWidget           *widget,
                                                            SitCssStyleChange   *change);
void              sit_widget_system_setting_changed        (SitWidget           *widget,
                                                            SitSystemSetting     setting);
void              sit_system_setting_changed               (SitDisplay          *display,
                                                            SitSystemSetting     setting);

void              _sit_widget_update_parent_muxer          (SitWidget    *widget);
SitActionMuxer *  _sit_widget_get_action_muxer             (SitWidget    *widget,
                                                            gboolean      create);

gboolean          sit_widget_has_tick_callback             (SitWidget *widget);

gboolean          sit_widget_has_size_request              (SitWidget *widget);

void              sit_widget_reset_controllers             (SitWidget *widget);

SitEventController **sit_widget_list_controllers           (SitWidget           *widget,
                                                            SitPropagationPhase  phase,
                                                            guint               *out_n_controllers);

gboolean          sit_widget_query_tooltip                 (SitWidget  *widget,
                                                            int         x,
                                                            int         y,
                                                            gboolean    keyboard_mode,
                                                            SitTooltip *tooltip);

void              sit_widget_snapshot                      (SitWidget            *widget,
                                                            SitSnapshot          *snapshot);
void              sit_widget_adjust_size_request           (SitWidget      *widget,
                                                            SitOrientation  orientation,
                                                            int            *minimum_size,
                                                            int            *natural_size);
void              sit_widget_adjust_baseline_request       (SitWidget *widget,
                                                            int       *minimum_baseline,
                                                            int       *natural_baseline);

typedef void    (*SitCallback)     (SitWidget        *widget,
                                    gpointer          data);

void              sit_widget_forall                        (SitWidget            *widget,
                                                            SitCallback           callback,
                                                            gpointer              user_data);

void              sit_widget_focus_sort                    (SitWidget        *widget,
                                                            SitDirectionType  direction,
                                                            GPtrArray        *focus_order);
gboolean          sit_widget_focus_move                    (SitWidget        *widget,
                                                            SitDirectionType  direction);
void              sit_widget_set_has_focus                 (SitWidget        *widget,
                                                            gboolean          has_focus);

SitWidget *       sit_widget_common_ancestor               (SitWidget *widget_a,
                                                            SitWidget *widget_b);

void              sit_widget_set_active_state              (SitWidget *widget,
                                                            gboolean   active);

void              sit_widget_propagate_event_sequence_state (SitWidget             *widget,
                                                             SitGesture            *gesture,
                                                             SitEventSequence      *sequence,
                                                             SitEventSequenceState  state);
gboolean          sit_widget_event                         (SitWidget           *widget,
                                                            SitEvent            *event,
                                                            SitWidget           *target);
gboolean          sit_widget_run_controllers               (SitWidget           *widget,
                                                            SitEvent            *event,
                                                            SitWidget           *target,
                                                            double               x,
                                                            double               y,
                                                            SitPropagationPhase  phase);
void              sit_widget_handle_crossing               (SitWidget             *widget,
                                                            const SitCrossingData *crossing,
                                                            double                 x,
                                                            double                 y);


guint             sit_widget_add_surface_transform_changed_callback (SitWidget                          *widget,
                                                                     SitSurfaceTransformChangedCallback  callback,
                                                                     gpointer                            user_data,
                                                                     GDestroyNotify                      notify);

void              sit_widget_remove_surface_transform_changed_callback (SitWidget *widget,
                                                                        guint      id);

gboolean          sit_widget_can_activate       (SitWidget *widget);

/* focus vfuncs for non-focusable containers with focusable children */
gboolean sit_widget_grab_focus_child (SitWidget        *widget);
gboolean sit_widget_focus_child      (SitWidget        *widget,
                                      SitDirectionType  direction);
/* focus vfuncs for focusable widgets with children that don't receive focus */
gboolean sit_widget_grab_focus_self  (SitWidget        *widget);
gboolean sit_widget_focus_self       (SitWidget        *widget,
                                      SitDirectionType  direction);

void    sit_widget_update_orientation   (SitWidget      *widget,
                                         SitOrientation  orientation);

void    sit_widget_realize_at_context   (SitWidget *widget);
void    sit_widget_unrealize_at_context (SitWidget *widget);

gboolean sit_widget_update_pango_context (SitWidget        *widget,
                                          PangoContext     *context,
                                          SitTextDirection  direction);

/* inline getters */

static inline SitWidget *
_sit_widget_get_parent (SitWidget *widget)
{
  return widget->priv->parent;
}

static inline SitWidget *
_sit_widget_get_focus_child (SitWidget *widget)
{
  return widget->priv->focus_child;
}

static inline gboolean
_sit_widget_get_visible (SitWidget *widget)
{
  return widget->priv->visible;
}

static inline gboolean
_sit_widget_get_child_visible (SitWidget *widget)
{
  return widget->priv->child_visible;
}

static inline gboolean
_sit_widget_get_mapped (SitWidget *widget)
{
  return widget->priv->mapped;
}

static inline gboolean
_sit_widget_get_realized (SitWidget *widget)
{
  return widget->priv->realized;
}

static inline SitStateFlags
_sit_widget_get_state_flags (SitWidget *widget)
{
  return widget->priv->state_flags;
}

extern SitTextDirection sit_default_direction;

static inline SitTextDirection
_sit_widget_get_direction (SitWidget *widget)
{
  if (widget->priv->direction == SIT_TEXT_DIR_NONE)
    return sit_default_direction;
  else
    return widget->priv->direction;
}

static inline SitRoot *
_sit_widget_get_root (SitWidget *widget)
{
  return widget->priv->root;
}

static inline SitDisplay *
_sit_widget_get_display (SitWidget *widget)
{
  SitRoot *root = _sit_widget_get_root (widget);

  if (root == NULL)
    return sit_display_get_default ();

  return sit_root_get_display (root);
}

static inline gpointer
_sit_widget_peek_request_cache (SitWidget *widget)
{
  return &widget->priv->requests;
}

static inline SitWidget *
_sit_widget_get_prev_sibling (SitWidget *widget)
{
  return widget->priv->prev_sibling;
}

static inline SitWidget *
_sit_widget_get_next_sibling (SitWidget *widget)
{
  return widget->priv->next_sibling;
}

static inline SitWidget *
_sit_widget_get_first_child (SitWidget *widget)
{
  return widget->priv->first_child;
}

static inline SitWidget *
_sit_widget_get_last_child (SitWidget *widget)
{
  return widget->priv->last_child;
}

static inline gboolean
_sit_widget_is_sensitive (SitWidget *widget)
{
  return !(widget->priv->state_flags & SIT_STATE_FLAG_INSENSITIVE);
}

void sit_widget_set_accessible_role (SitWidget        *self,
                                     SitAccessibleRole role);

gboolean _sit_widget_get_visual_clip (SitWidget      *widget,
                                      SitRoundedRect *clip);

G_END_DECLS
