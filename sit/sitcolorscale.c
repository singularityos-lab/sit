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

#include "sitcolorscaleprivate.h"

#include "deprecated/sitcolorchooserprivate.h"
#include "sitgesturelongpress.h"
#include "sitgestureclick.h"
#include "sitcolorutils.h"
#include "sitorientable.h"
#include "sitrangeprivate.h"
#include "sitprivate.h"
#include "sit/render/sitrendersnapshot.h"
#include "sitshortcutcontroller.h"
#include "sitshortcuttrigger.h"
#include "sitshortcutaction.h"
#include "sitshortcut.h"

#include <math.h>

struct _SitColorScale
{
  SitScale parent_instance;

  SitRGBA color;
  SitColorScaleType type;
  SitTexture *hue_texture;
};

typedef struct
{
  SitScaleClass parent_class;
} SitColorScaleClass;

enum
{
  PROP_ZERO,
  PROP_SCALE_TYPE
};

static void hold_action (SitGestureLongPress *gesture,
                         double               x,
                         double               y,
                         SitWidget           *scale);

static void click_action (SitGestureClick *gesture,
                          guint            n_presses,
                          double           x,
                          double           y,
                          SitWidget       *scale);

G_DEFINE_TYPE (SitColorScale, sit_color_scale, SIT_TYPE_SCALE)

void
sit_color_scale_snapshot_trough (SitColorScale  *scale,
                                 SitSnapshot    *snapshot,
                                 int             width,
                                 int             height)
{
  SitWidget *widget = SIT_WIDGET (scale);

  if (width <= 1 || height <= 1)
    return;

  if (scale->hue_texture  &&
      (width != sit_texture_get_width (scale->hue_texture) ||
       height != sit_texture_get_height (scale->hue_texture)))
    g_clear_object (&scale->hue_texture);

  if (scale->type == SIT_COLOR_SCALE_HUE)
    {
      if (!scale->hue_texture)
        {
          const int stride = width * 3;
          GBytes *bytes;
          guchar *data, *p;
          int hue_x, hue_y;

          data = g_malloc (height * stride);

          for (hue_y = 0; hue_y < height; hue_y++)
            {
              const float h = CLAMP ((float)hue_y / (height - 1), 0.0, 1.0);
              float r, g, b;

              sit_hsv_to_rgb (h, 1, 1, &r, &g, &b);

              p = data + hue_y * stride;
              for (hue_x = 0; hue_x < stride; hue_x += 3)
                {
                  p[hue_x + 0] = r * 255;
                  p[hue_x + 1] = g * 255;
                  p[hue_x + 2] = b * 255;
                }
            }

          bytes = g_bytes_new_take (data, height * stride);
          scale->hue_texture = sit_memory_texture_new (width, height,
                                                       SIT_MEMORY_R8G8B8,
                                                       bytes,
                                                       stride);
          g_bytes_unref (bytes);
        }

      sit_snapshot_append_texture (snapshot,
                                   scale->hue_texture,
                                   &GRAPHENE_RECT_INIT(0, 0, width, height));
    }
  else if (scale->type == SIT_COLOR_SCALE_ALPHA)
    {
      graphene_point_t start, end;
      const SitRGBA *color;

      if (sit_orientable_get_orientation (SIT_ORIENTABLE (widget)) == SIT_ORIENTATION_HORIZONTAL &&
          sit_widget_get_direction (widget) == SIT_TEXT_DIR_RTL)
        {
          graphene_point_init (&start, width, 0);
          graphene_point_init (&end, 0, 0);
        }
      else
        {
          graphene_point_init (&start, 0, 0);
          graphene_point_init (&end, width, 0);
        }

      _sit_color_chooser_snapshot_checkered_pattern (snapshot, width, height);

      color = &scale->color;

      sit_snapshot_append_linear_gradient (snapshot,
                                           &GRAPHENE_RECT_INIT(0, 0, width, height),
                                           &start,
                                           &end,
                                           (SitColorStop[2]) {
                                               { 0, { color->red, color->green, color->blue, 0 } },
                                               { 1, { color->red, color->green, color->blue, 1 } },
                                           },
                                           2);
    }
}

static void
sit_color_scale_init (SitColorScale *scale)
{
  SitGesture *gesture;

  gesture = sit_gesture_long_press_new ();
  g_signal_connect (gesture, "pressed",
                    G_CALLBACK (hold_action), scale);
  sit_event_controller_set_propagation_phase (SIT_EVENT_CONTROLLER (gesture),
                                              SIT_PHASE_TARGET);
  sit_widget_add_controller (SIT_WIDGET (scale), SIT_EVENT_CONTROLLER (gesture));

  gesture = sit_gesture_click_new ();
  sit_gesture_single_set_button (SIT_GESTURE_SINGLE (gesture), SIT_BUTTON_SECONDARY);
  g_signal_connect (gesture, "pressed",
                    G_CALLBACK (click_action), scale);
  sit_widget_add_controller (SIT_WIDGET (scale), SIT_EVENT_CONTROLLER (gesture));

  sit_widget_add_css_class (SIT_WIDGET (scale), "color");
}

static void
scale_constructed (GObject *object)
{
  SitColorScale *scale = SIT_COLOR_SCALE (object);
  SitEventController *controller;
  SitShortcutTrigger *trigger;
  SitShortcutAction *action;
  SitShortcut *shortcut;

  controller = sit_shortcut_controller_new ();
  trigger = sit_alternative_trigger_new (sit_keyval_trigger_new (SIT_KEY_F10, SIT_SHIFT_MASK),
                                         sit_keyval_trigger_new (SIT_KEY_Menu, 0));
  action = sit_named_action_new ("color.edit");
  shortcut = sit_shortcut_new_with_arguments (trigger,
                                              action,
                                              "s",
                                              scale->type == SIT_COLOR_SCALE_ALPHA
                                                ? "a" : "h");
  sit_shortcut_controller_add_shortcut (SIT_SHORTCUT_CONTROLLER (controller), shortcut);
  sit_widget_add_controller (SIT_WIDGET (scale), controller);

  G_OBJECT_CLASS (sit_color_scale_parent_class)->constructed (object);
}

static void
scale_get_property (GObject    *object,
                    guint       prop_id,
                    GValue     *value,
                    GParamSpec *pspec)
{
  SitColorScale *scale = SIT_COLOR_SCALE (object);

  switch (prop_id)
    {
    case PROP_SCALE_TYPE:
      g_value_set_int (value, scale->type);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
scale_set_property (GObject      *object,
                    guint         prop_id,
                    const GValue *value,
                    GParamSpec   *pspec)
{
  SitColorScale *scale = SIT_COLOR_SCALE (object);

  switch (prop_id)
    {
    case PROP_SCALE_TYPE:
      scale->type = (SitColorScaleType) g_value_get_int (value);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
hold_action (SitGestureLongPress *gesture,
             double               x,
             double               y,
             SitWidget           *scale)
{
  sit_widget_activate_action (scale,
                              "color.edit",
                              "s", sit_widget_get_name (scale));
}

static void
click_action (SitGestureClick *gesture,
              guint            n_presses,
              double           x,
              double           y,
              SitWidget       *scale)
{
  sit_widget_activate_action (scale,
                              "color.edit",
                              "s", sit_widget_get_name (scale));
}

static void
scale_finalize (GObject *object)
{
  SitColorScale *scale = SIT_COLOR_SCALE (object);

  g_clear_object (&scale->hue_texture);

  G_OBJECT_CLASS (sit_color_scale_parent_class)->finalize (object);
}

static void
sit_color_scale_class_init (SitColorScaleClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);

  object_class->constructed = scale_constructed;
  object_class->finalize = scale_finalize;
  object_class->get_property = scale_get_property;
  object_class->set_property = scale_set_property;

  g_object_class_install_property (object_class, PROP_SCALE_TYPE,
      g_param_spec_int ("scale-type", NULL, NULL,
                        0, 1, 0,
                        SIT_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY));
}

void
sit_color_scale_set_rgba (SitColorScale *scale,
                          const SitRGBA *color)
{
  scale->color = *color;
  sit_widget_queue_draw (sit_range_get_trough_widget (SIT_RANGE (scale)));
}

SitWidget *
sit_color_scale_new (SitAdjustment     *adjustment,
                     SitColorScaleType  type)
{
  return g_object_new (SIT_TYPE_COLOR_SCALE,
                       "adjustment", adjustment,
                       "draw-value", FALSE,
                       "scale-type", type,
                       NULL);
}
