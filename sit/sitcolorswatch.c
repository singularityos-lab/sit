/* GTK - The GIMP Toolkit
 * Copyright (C) 2012 Red Hat, Inc.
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

#include "sitcolorswatchprivate.h"

#include "sitbox.h"
#include "deprecated/sitcolorchooserprivate.h"
#include "sitdragsource.h"
#include "sitdroptarget.h"
#include "sitgesturelongpress.h"
#include "sitgestureclick.h"
#include "sitgesturesingle.h"
#include "sitimage.h"
#include <glib/gi18n-lib.h>
#include "sitmain.h"
#include "sitmodelbuttonprivate.h"
#include "sitpopovermenu.h"
#include "sitprivate.h"
#include "sit/render/sitrendersnapshot.h"
#include "sitwidgetprivate.h"
#include "siteventcontrollerkey.h"
#include "sitnative.h"

/*
 * SitColorSwatch has two CSS nodes, the main one named colorswatch
 * and a subnode named overlay. The main node gets the .light or .dark
 * style classes added depending on the brightness of the color that
 * the swatch is showing.
 *
 * The color swatch has the .activatable style class by default. It can
 * be removed for non-activatable swatches.
 */

typedef struct _SitColorSwatchClass   SitColorSwatchClass;

struct _SitColorSwatch
{
  SitWidget parent_instance;

  SitRGBA color;
  char *icon;
  guint    has_color        : 1;
  guint    use_alpha        : 1;
  guint    selectable       : 1;
  guint    has_menu         : 1;

  SitWidget *overlay_widget;

  SitWidget *popover;
  SitDropTarget *dest;
  SitDragSource *source;
};

struct _SitColorSwatchClass
{
  SitWidgetClass parent_class;

  void ( * activate)  (SitColorSwatch *swatch);
  void ( * customize) (SitColorSwatch *swatch);
};

enum
{
  PROP_ZERO,
  PROP_RGBA,
  PROP_SELECTABLE,
  PROP_HAS_MENU,
  PROP_CAN_DROP,
  PROP_CAN_DRAG
};

G_DEFINE_TYPE (SitColorSwatch, sit_color_swatch, SIT_TYPE_WIDGET)

#define INTENSITY(r, g, b) ((r) * 0.30 + (g) * 0.59 + (b) * 0.11)
static void
swatch_snapshot (SitWidget   *widget,
                 SitSnapshot *snapshot)
{
  SitColorSwatch *swatch = SIT_COLOR_SWATCH (widget);
  const int width = sit_widget_get_width (widget);
  const int height = sit_widget_get_height (widget);
  const SitRGBA *color;

  color = &swatch->color;
  if (swatch->dest)
    {
      const GValue *value = sit_drop_target_get_value (swatch->dest);

      if (value)
        color = g_value_get_boxed (value);
    }

  if (swatch->has_color)
    {
      if (swatch->use_alpha && !sit_rgba_is_opaque (color))
        {
          _sit_color_chooser_snapshot_checkered_pattern (snapshot, width, height);

          sit_snapshot_append_color (snapshot,
                                     color,
                                     &GRAPHENE_RECT_INIT (0, 0, width, height));
        }
      else
        {
          SitRGBA opaque = *color;

          opaque.alpha = 1.0;

          sit_snapshot_append_color (snapshot,
                                     &opaque,
                                     &GRAPHENE_RECT_INIT (0, 0, width, height));
        }
    }

  sit_widget_snapshot_child (widget, swatch->overlay_widget, snapshot);
}

static gboolean
swatch_drag_drop (SitDropTarget  *dest,
                  const GValue   *value,
                  double          x,
                  double          y,
                  SitColorSwatch *swatch)

{
  sit_color_swatch_set_rgba (swatch, g_value_get_boxed (value));

  return TRUE;
}

void
sit_color_swatch_activate (SitColorSwatch *swatch)
{
  double red, green, blue, alpha;

  red = swatch->color.red;
  green = swatch->color.green;
  blue = swatch->color.blue;
  alpha = swatch->color.alpha;

  sit_widget_activate_action (SIT_WIDGET (swatch),
                              "color.select", "(dddd)", red, green, blue, alpha);
}

void
sit_color_swatch_customize (SitColorSwatch *swatch)
{
  double red, green, blue, alpha;

  red = swatch->color.red;
  green = swatch->color.green;
  blue = swatch->color.blue;
  alpha = swatch->color.alpha;

  sit_widget_activate_action (SIT_WIDGET (swatch),
                              "color.customize", "(dddd)", red, green, blue, alpha);
}

void
sit_color_swatch_select (SitColorSwatch *swatch)
{
  sit_widget_set_state_flags (SIT_WIDGET (swatch), SIT_STATE_FLAG_SELECTED, FALSE);
}

static gboolean
sit_color_swatch_is_selected (SitColorSwatch *swatch)
{
  return (sit_widget_get_state_flags (SIT_WIDGET (swatch)) & SIT_STATE_FLAG_SELECTED) != 0;
}

static gboolean
key_controller_key_pressed (SitEventControllerKey *controller,
                            guint                  keyval,
                            guint                  keycode,
                            SitModifierType        state,
                            SitWidget             *widget)
{
  SitColorSwatch *swatch = SIT_COLOR_SWATCH (widget);

  if (keyval == SIT_KEY_space ||
      keyval == SIT_KEY_Return ||
      keyval == SIT_KEY_ISO_Enter||
      keyval == SIT_KEY_KP_Enter ||
      keyval == SIT_KEY_KP_Space)
    {
      if (swatch->has_color &&
          swatch->selectable &&
          !sit_color_swatch_is_selected (swatch))
        sit_color_swatch_select (swatch);
      else
        sit_color_swatch_customize (swatch);

      return TRUE;
    }

  return FALSE;
}

static GMenuModel *
sit_color_swatch_get_menu_model (SitColorSwatch *swatch)
{
  GMenu *menu, *section;
  GMenuItem *item;
  double red, green, blue, alpha;

  menu = g_menu_new ();

  red = swatch->color.red;
  green = swatch->color.green;
  blue = swatch->color.blue;
  alpha = swatch->color.alpha;

  section = g_menu_new ();
  item = g_menu_item_new (_("Customize"), NULL);
  g_menu_item_set_action_and_target_value (item, "color.customize",
                                           g_variant_new ("(dddd)", red, green, blue, alpha));

  g_menu_append_item (section, item);
  g_menu_append_section (menu, NULL, G_MENU_MODEL (section));
  g_object_unref (item);
  g_object_unref (section);

  return G_MENU_MODEL (menu);
}

static void
do_popup (SitColorSwatch *swatch)
{
  GMenuModel *model;

  g_clear_pointer (&swatch->popover, sit_widget_unparent);

  model = sit_color_swatch_get_menu_model (swatch);
  swatch->popover = sit_popover_menu_new_from_model (model);
  sit_widget_set_parent (swatch->popover, SIT_WIDGET (swatch));
  g_object_unref (model);

  sit_popover_popup (SIT_POPOVER (swatch->popover));
}

static gboolean
swatch_primary_action (SitColorSwatch *swatch)
{
  if (!swatch->has_color)
    {
      sit_color_swatch_customize (swatch);
      return TRUE;
    }
  else if (swatch->selectable &&
           !sit_color_swatch_is_selected (swatch))
    {
      sit_color_swatch_select (swatch);
      return TRUE;
    }

  return FALSE;
}

static void
hold_action (SitGestureLongPress *gesture,
             double               x,
             double               y,
             SitColorSwatch      *swatch)
{
  do_popup (swatch);
  sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_CLAIMED);
}

static void
tap_action (SitGestureClick *gesture,
            int              n_press,
            double           x,
            double           y,
            SitColorSwatch  *swatch)
{
  guint button;

  button = sit_gesture_single_get_current_button (SIT_GESTURE_SINGLE (gesture));

  if (button == SIT_BUTTON_PRIMARY)
    {
      if (n_press == 1)
        swatch_primary_action (swatch);
      else if (n_press > 1)
        sit_color_swatch_activate (swatch);
    }
  else if (button == SIT_BUTTON_SECONDARY)
    {
      if (swatch->has_color && swatch->has_menu)
        do_popup (swatch);
    }
}

static void
swatch_size_allocate (SitWidget *widget,
                      int        width,
                      int        height,
                      int        baseline)
{
  SitColorSwatch *swatch = SIT_COLOR_SWATCH (widget);

  sit_widget_size_allocate (swatch->overlay_widget,
                            &(SitAllocation) {
                              0, 0,
                              width, height
                            }, -1);

  if (swatch->popover)
    sit_popover_present (SIT_POPOVER (swatch->popover));
}

static void
sit_color_swatch_measure (SitWidget *widget,
                          SitOrientation  orientation,
                          int             for_size,
                          int            *minimum,
                          int            *natural,
                          int            *minimum_baseline,
                          int            *natural_baseline)
{
  SitColorSwatch *swatch = SIT_COLOR_SWATCH (widget);
  int w, h, min;

  sit_widget_measure (swatch->overlay_widget,
                      orientation,
                      -1,
                      minimum, natural,
                      NULL, NULL);

  sit_widget_get_size_request (widget, &w, &h);
  if (orientation == SIT_ORIENTATION_HORIZONTAL)
    min = w < 0 ? 48 : w;
  else
    min = h < 0 ? 32 : h;

  *minimum = MAX (*minimum, min);
  *natural = MAX (*natural, min);
}

static void
swatch_popup_menu (SitWidget  *widget,
                   const char *action_name,
                   GVariant   *parameters)
{
  do_popup (SIT_COLOR_SWATCH (widget));
}

static void
update_icon (SitColorSwatch *swatch)
{
  SitImage *image = SIT_IMAGE (swatch->overlay_widget);

  if (swatch->icon)
    sit_image_set_from_icon_name (image, swatch->icon);
  else if (sit_color_swatch_is_selected (swatch))
    sit_image_set_from_icon_name (image, "object-select-symbolic");
  else
    sit_image_clear (image);
}

static void
update_accessible_properties (SitColorSwatch *swatch)
{
  if (swatch->selectable)
    {
      gboolean selected = sit_color_swatch_is_selected (swatch);

      sit_accessible_update_state (SIT_ACCESSIBLE (swatch),
                                   SIT_ACCESSIBLE_STATE_CHECKED, selected,
                                   -1);
    }
  else
    {
      sit_accessible_reset_state (SIT_ACCESSIBLE (swatch),
                                  SIT_ACCESSIBLE_STATE_CHECKED);
    }
}

static void
swatch_state_flags_changed (SitWidget     *widget,
                            SitStateFlags  previous_state)
{
  SitColorSwatch *swatch = SIT_COLOR_SWATCH (widget);

  update_icon (swatch);
  update_accessible_properties (swatch);

  SIT_WIDGET_CLASS (sit_color_swatch_parent_class)->state_flags_changed (widget, previous_state);
}

/* GObject implementation {{{1 */

static void
swatch_get_property (GObject    *object,
                     guint       prop_id,
                     GValue     *value,
                     GParamSpec *pspec)
{
  SitColorSwatch *swatch = SIT_COLOR_SWATCH (object);
  SitRGBA color;

  switch (prop_id)
    {
    case PROP_RGBA:
      sit_color_swatch_get_rgba (swatch, &color);
      g_value_set_boxed (value, &color);
      break;
    case PROP_SELECTABLE:
      g_value_set_boolean (value, sit_color_swatch_get_selectable (swatch));
      break;
    case PROP_HAS_MENU:
      g_value_set_boolean (value, swatch->has_menu);
      break;
    case PROP_CAN_DROP:
      g_value_set_boolean (value, swatch->dest != NULL);
      break;
    case PROP_CAN_DRAG:
      g_value_set_boolean (value, swatch->source != NULL);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
swatch_set_property (GObject      *object,
                     guint         prop_id,
                     const GValue *value,
                     GParamSpec   *pspec)
{
  SitColorSwatch *swatch = SIT_COLOR_SWATCH (object);

  switch (prop_id)
    {
    case PROP_RGBA:
      sit_color_swatch_set_rgba (swatch, g_value_get_boxed (value));
      break;
    case PROP_SELECTABLE:
      sit_color_swatch_set_selectable (swatch, g_value_get_boolean (value));
      break;
    case PROP_HAS_MENU:
      swatch->has_menu = g_value_get_boolean (value);
      break;
    case PROP_CAN_DROP:
      sit_color_swatch_set_can_drop (swatch, g_value_get_boolean (value));
      break;
    case PROP_CAN_DRAG:
      sit_color_swatch_set_can_drag (swatch, g_value_get_boolean (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
swatch_finalize (GObject *object)
{
  SitColorSwatch *swatch = SIT_COLOR_SWATCH (object);

  g_free (swatch->icon);
  sit_widget_unparent (swatch->overlay_widget);

  G_OBJECT_CLASS (sit_color_swatch_parent_class)->finalize (object);
}

static void
swatch_dispose (GObject *object)
{
  SitColorSwatch *swatch = SIT_COLOR_SWATCH (object);

  g_clear_pointer (&swatch->popover, sit_widget_unparent);

  G_OBJECT_CLASS (sit_color_swatch_parent_class)->dispose (object);
}

static void
sit_color_swatch_class_init (SitColorSwatchClass *class)
{
  SitWidgetClass *widget_class = (SitWidgetClass *)class;
  GObjectClass *object_class = (GObjectClass *)class;

  object_class->get_property = swatch_get_property;
  object_class->set_property = swatch_set_property;
  object_class->finalize = swatch_finalize;
  object_class->dispose = swatch_dispose;

  widget_class->measure = sit_color_swatch_measure;
  widget_class->snapshot = swatch_snapshot;
  widget_class->size_allocate = swatch_size_allocate;
  widget_class->state_flags_changed = swatch_state_flags_changed;

  g_object_class_install_property (object_class, PROP_RGBA,
      g_param_spec_boxed ("rgba", NULL, NULL,
                          SIT_TYPE_RGBA, SIT_PARAM_READWRITE));
  g_object_class_install_property (object_class, PROP_SELECTABLE,
      g_param_spec_boolean ("selectable", NULL, NULL,
                            TRUE, SIT_PARAM_READWRITE));
  g_object_class_install_property (object_class, PROP_HAS_MENU,
      g_param_spec_boolean ("has-menu", NULL, NULL,
                            TRUE, SIT_PARAM_READWRITE));
  g_object_class_install_property (object_class, PROP_CAN_DROP,
      g_param_spec_boolean ("can-drop", NULL, NULL,
                            FALSE, SIT_PARAM_READWRITE));
  g_object_class_install_property (object_class, PROP_CAN_DRAG,
      g_param_spec_boolean ("can-drag", NULL, NULL,
                            TRUE, SIT_PARAM_READWRITE));

  /**
   * SitColorSwatch|menu.popup:
   *
   * Opens the context menu.
   */
  sit_widget_class_install_action (widget_class, "menu.popup", NULL, swatch_popup_menu);

  sit_widget_class_add_binding_action (widget_class,
                                       SIT_KEY_F10, SIT_SHIFT_MASK,
                                       "menu.popup",
                                       NULL);
  sit_widget_class_add_binding_action (widget_class,
                                       SIT_KEY_Menu, 0,
                                       "menu.popup",
                                       NULL);

  sit_widget_class_set_css_name (widget_class, I_("colorswatch"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_RADIO);
}

static void
sit_color_swatch_init (SitColorSwatch *swatch)
{
  SitEventController *controller;
  SitGesture *gesture;

  swatch->use_alpha = TRUE;
  swatch->selectable = TRUE;
  swatch->has_menu = TRUE;
  swatch->color.red = 0.75;
  swatch->color.green = 0.25;
  swatch->color.blue = 0.25;
  swatch->color.alpha = 1.0;

  sit_widget_set_focusable (SIT_WIDGET (swatch), TRUE);
  sit_widget_set_overflow (SIT_WIDGET (swatch), SIT_OVERFLOW_HIDDEN);

  gesture = sit_gesture_long_press_new ();
  sit_gesture_single_set_touch_only (SIT_GESTURE_SINGLE (gesture),
                                     TRUE);
  g_signal_connect (gesture, "pressed",
                    G_CALLBACK (hold_action), swatch);
  sit_widget_add_controller (SIT_WIDGET (swatch), SIT_EVENT_CONTROLLER (gesture));

  gesture = sit_gesture_click_new ();
  sit_gesture_single_set_button (SIT_GESTURE_SINGLE (gesture), 0);
  g_signal_connect (gesture, "pressed",
                    G_CALLBACK (tap_action), swatch);
  sit_widget_add_controller (SIT_WIDGET (swatch), SIT_EVENT_CONTROLLER (gesture));

  controller = sit_event_controller_key_new ();
  g_signal_connect (controller, "key-pressed",
                    G_CALLBACK (key_controller_key_pressed), swatch);
  sit_widget_add_controller (SIT_WIDGET (swatch), controller);

  sit_color_swatch_set_can_drag (swatch, TRUE);

  sit_widget_add_css_class (SIT_WIDGET (swatch), "activatable");

  swatch->overlay_widget = g_object_new (SIT_TYPE_IMAGE,
                                         "accessible-role", SIT_ACCESSIBLE_ROLE_NONE,
                                         "css-name", "overlay",
                                         NULL);
  sit_widget_set_parent (swatch->overlay_widget, SIT_WIDGET (swatch));
}

/* Public API {{{1 */

SitWidget *
sit_color_swatch_new (void)
{
  return (SitWidget *) g_object_new (SIT_TYPE_COLOR_SWATCH, NULL);
}

static SitContentProvider *
sit_color_swatch_drag_prepare (SitDragSource  *source,
                               double          x,
                               double          y,
                               SitColorSwatch *swatch)
{
  return sit_content_provider_new_typed (SIT_TYPE_RGBA, &swatch->color);
}

void
sit_color_swatch_set_rgba (SitColorSwatch *swatch,
                           const SitRGBA  *color)
{
  swatch->has_color = TRUE;
  swatch->color = *color;
  if (swatch->source)
    sit_event_controller_set_propagation_phase (SIT_EVENT_CONTROLLER (swatch->source), SIT_PHASE_CAPTURE);

  if (INTENSITY (swatch->color.red, swatch->color.green, swatch->color.blue) > 0.5)
    {
      sit_widget_add_css_class (SIT_WIDGET (swatch), "light");
      sit_widget_remove_css_class (SIT_WIDGET (swatch), "dark");
    }
  else
    {
      sit_widget_add_css_class (SIT_WIDGET (swatch), "dark");
      sit_widget_remove_css_class (SIT_WIDGET (swatch), "light");
    }

  sit_widget_queue_draw (SIT_WIDGET (swatch));
  g_object_notify (G_OBJECT (swatch), "rgba");
}

gboolean
sit_color_swatch_get_rgba (SitColorSwatch *swatch,
                           SitRGBA        *color)
{
  if (swatch->has_color)
    {
      color->red = swatch->color.red;
      color->green = swatch->color.green;
      color->blue = swatch->color.blue;
      color->alpha = swatch->color.alpha;
      return TRUE;
    }
  else
    {
      color->red = 1.0;
      color->green = 1.0;
      color->blue = 1.0;
      color->alpha = 1.0;
      return FALSE;
    }
}

void
sit_color_swatch_set_icon (SitColorSwatch *swatch,
                           const char     *icon)
{
  swatch->icon = g_strdup (icon);
  update_icon (swatch);
  sit_widget_queue_draw (SIT_WIDGET (swatch));
}

void
sit_color_swatch_set_can_drop (SitColorSwatch *swatch,
                               gboolean        can_drop)
{
  if (can_drop == (swatch->dest != NULL))
    return;

  if (can_drop && !swatch->dest)
    {
      swatch->dest = sit_drop_target_new (SIT_TYPE_RGBA, SIT_ACTION_COPY);
      sit_drop_target_set_preload (swatch->dest, TRUE);
      g_signal_connect (swatch->dest, "drop", G_CALLBACK (swatch_drag_drop), swatch);
      g_signal_connect_swapped (swatch->dest, "notify::value", G_CALLBACK (sit_widget_queue_draw), swatch);
      sit_widget_add_controller (SIT_WIDGET (swatch), SIT_EVENT_CONTROLLER (swatch->dest));
    }
  if (!can_drop && swatch->dest)
    {
      sit_widget_remove_controller (SIT_WIDGET (swatch), SIT_EVENT_CONTROLLER (swatch->dest));
      swatch->dest = NULL;
    }

  g_object_notify (G_OBJECT (swatch), "can-drop");
}

void
sit_color_swatch_set_can_drag (SitColorSwatch *swatch,
                               gboolean        can_drag)
{
  if (can_drag == (swatch->source != NULL))
    return;

  if (can_drag && !swatch->source)
    {
      swatch->source = sit_drag_source_new ();
      g_signal_connect (swatch->source, "prepare", G_CALLBACK (sit_color_swatch_drag_prepare), swatch);
      sit_event_controller_set_propagation_phase (SIT_EVENT_CONTROLLER (swatch->source),
                                                  swatch->has_color ? SIT_PHASE_CAPTURE : SIT_PHASE_NONE);
      sit_widget_add_controller (SIT_WIDGET (swatch), SIT_EVENT_CONTROLLER (swatch->source));
    }
  if (!can_drag && swatch->source)
    {
      sit_widget_remove_controller (SIT_WIDGET (swatch), SIT_EVENT_CONTROLLER (swatch->source));
      swatch->source = NULL;
    }

  g_object_notify (G_OBJECT (swatch), "can-drag");
}

void
sit_color_swatch_set_use_alpha (SitColorSwatch *swatch,
                                gboolean        use_alpha)
{
  swatch->use_alpha = use_alpha;
  sit_widget_queue_draw (SIT_WIDGET (swatch));
}

void
sit_color_swatch_set_selectable (SitColorSwatch *swatch,
                                 gboolean selectable)
{
  if (selectable == swatch->selectable)
    return;

  swatch->selectable = selectable;

  update_accessible_properties (swatch);
  g_object_notify (G_OBJECT (swatch), "selectable");
}

gboolean
sit_color_swatch_get_selectable (SitColorSwatch *swatch)
{
  return swatch->selectable;
}

/* vim:set foldmethod=marker: */
