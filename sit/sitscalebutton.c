/* GTK - The GIMP Toolkit
 * Copyright (C) 2005 Ronald S. Bultje
 * Copyright (C) 2006, 2007 Christian Persch
 * Copyright (C) 2006 Jan Arne Petersen
 * Copyright (C) 2005-2007 Red Hat, Inc.
 * Copyright (C) 2014 Red Hat, Inc.
 *
 * Authors:
 * - Ronald S. Bultje <rbultje@ronald.bitfreak.net>
 * - Bastien Nocera <bnocera@redhat.com>
 * - Jan Arne Petersen <jpetersen@jpetersen.org>
 * - Christian Persch <chpe@svn.gnome.org>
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
 * Modified by the GTK+ Team and others 2007.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

#include "config.h"

#include "sitscalebutton.h"

#include "sitaccessiblerange.h"
#include "sitadjustment.h"
#include "sitbox.h"
#include "sitbuttonprivate.h"
#include "sittogglebutton.h"
#include "siteventcontrollerscroll.h"
#include "sitframe.h"
#include "sitgesture.h"
#include "sitmain.h"
#include "sitmarshalers.h"
#include "sitorientable.h"
#include "sitpopover.h"
#include "sitprivate.h"
#include "sitrangeprivate.h"
#include "sitscale.h"
#include "sittypebuiltins.h"
#include "sitwidgetprivate.h"
#include "sitwindowprivate.h"
#include "sitnative.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/**
 * SitScaleButton:
 *
 * Provides a button which pops up a scale widget.
 *
 * This kind of widget is commonly used for volume controls in multimedia
 * applications, and GTK provides a [class@Sit.VolumeButton] subclass that
 * is tailored for this use case.
 *
 * # Shortcuts and Gestures
 *
 * The following signals have default keybindings:
 *
 * - [signal@Sit.ScaleButton::popup]
 *
 * # CSS nodes
 *
 * ```
 * scalebutton.scale
 * ╰── button.toggle
 *     ╰── <icon>
 * ```
 *
 * `SitScaleButton` has a single CSS node with name scalebutton and `.scale`
 * style class, and contains a `button` node with a `.toggle` style class.
 */


#define SCALE_SIZE 100

enum
{
  VALUE_CHANGED,
  POPUP,
  POPDOWN,

  LAST_SIGNAL
};

enum
{
  PROP_0,

  PROP_ORIENTATION,
  PROP_VALUE,
  PROP_SIZE,
  PROP_ADJUSTMENT,
  PROP_ICONS,
  PROP_ACTIVE,
  PROP_HAS_FRAME
};

typedef struct
{
  SitWidget *button;

  SitWidget *plus_button;
  SitWidget *minus_button;
  SitWidget *dock;
  SitWidget *box;
  SitWidget *scale;
  SitWidget *active_button;

  SitOrientation orientation;
  SitOrientation applied_orientation;

  guint autoscroll_timeout;
  SitScrollType autoscroll_step;
  gboolean autoscrolling;

  char **icon_list;

  SitAdjustment *adjustment; /* needed because it must be settable in init() */
} SitScaleButtonPrivate;

static void     sit_scale_button_constructed    (GObject             *object);
static void	sit_scale_button_dispose	(GObject             *object);
static void     sit_scale_button_finalize       (GObject             *object);
static void	sit_scale_button_set_property	(GObject             *object,
						 guint                prop_id,
						 const GValue        *value,
						 GParamSpec          *pspec);
static void	sit_scale_button_get_property	(GObject             *object,
						 guint                prop_id,
						 GValue              *value,
						 GParamSpec          *pspec);
static void     sit_scale_button_size_allocate  (SitWidget           *widget,
                                                 int                  width,
                                                 int                  height,
                                                 int                  baseline);
static void     sit_scale_button_measure        (SitWidget           *widget,
                                                 SitOrientation       orientation,
                                                 int                  for_size,
                                                 int                 *minimum,
                                                 int                 *natural,
                                                 int                 *minimum_baseline,
                                                 int                 *natural_baseline);
static void sit_scale_button_set_orientation_private (SitScaleButton *button,
                                                      SitOrientation  orientation);
static void     sit_scale_button_popup          (SitWidget           *widget);
static void     sit_scale_button_popdown        (SitWidget           *widget);
static void     cb_button_clicked               (SitWidget           *button,
                                                 gpointer             user_data);
static void     sit_scale_button_update_icon    (SitScaleButton      *button);
static void     cb_scale_value_changed          (SitRange            *range,
                                                 gpointer             user_data);
static void     cb_popup_mapped                 (SitWidget           *popup,
                                                 gpointer             user_data);

static gboolean sit_scale_button_scroll_controller_scroll (SitEventControllerScroll *scroll,
                                                           double                    dx,
                                                           double                    dy,
                                                           SitScaleButton           *button);

static void     sit_scale_button_accessible_range_init    (SitAccessibleRangeInterface *iface);


G_DEFINE_TYPE_WITH_CODE (SitScaleButton, sit_scale_button, SIT_TYPE_WIDGET,
                         G_ADD_PRIVATE (SitScaleButton)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_ACCESSIBLE_RANGE,
                                                sit_scale_button_accessible_range_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_ORIENTABLE, NULL))

static guint signals[LAST_SIGNAL] = { 0, };

static gboolean
accessible_range_set_current_value (SitAccessibleRange *accessible_range,
                                    double              value)
{
  sit_scale_button_set_value (SIT_SCALE_BUTTON (accessible_range), value);

  return TRUE;
}

static void
sit_scale_button_accessible_range_init (SitAccessibleRangeInterface *iface)
{
  iface->set_current_value = accessible_range_set_current_value;
}

static void
sit_scale_button_class_init (SitScaleButtonClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  gobject_class->constructed = sit_scale_button_constructed;
  gobject_class->finalize = sit_scale_button_finalize;
  gobject_class->dispose = sit_scale_button_dispose;
  gobject_class->set_property = sit_scale_button_set_property;
  gobject_class->get_property = sit_scale_button_get_property;

  widget_class->measure = sit_scale_button_measure;
  widget_class->size_allocate = sit_scale_button_size_allocate;
  widget_class->focus = sit_widget_focus_child;
  widget_class->grab_focus = sit_widget_grab_focus_child;


  g_object_class_override_property (gobject_class, PROP_ORIENTATION, "orientation");

  /**
   * SitScaleButton:value:
   *
   * The value of the scale.
   */
  g_object_class_install_property (gobject_class,
				   PROP_VALUE,
				   g_param_spec_double ("value", NULL, NULL,
							-G_MAXDOUBLE,
							G_MAXDOUBLE,
							0,
							SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitScaleButton:adjustment:
   *
   * The `SitAdjustment` that is used as the model.
   */
  g_object_class_install_property (gobject_class,
                                   PROP_ADJUSTMENT,
                                   g_param_spec_object ("adjustment", NULL, NULL,
                                                        SIT_TYPE_ADJUSTMENT,
                                                        SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitScaleButton:icons:
   *
   * The names of the icons to be used by the scale button.
   *
   * The first item in the array will be used in the button
   * when the current value is the lowest value, the second
   * item for the highest value. All the subsequent icons will
   * be used for all the other values, spread evenly over the
   * range of values.
   *
   * If there's only one icon name in the @icons array, it will
   * be used for all the values. If only two icon names are in
   * the @icons array, the first one will be used for the bottom
   * 50% of the scale, and the second one for the top 50%.
   *
   * It is recommended to use at least 3 icons so that the
   * `SitScaleButton` reflects the current value of the scale
   * better for the users.
   */
  g_object_class_install_property (gobject_class,
                                   PROP_ICONS,
                                   g_param_spec_boxed ("icons", NULL, NULL,
                                                       G_TYPE_STRV,
                                                       SIT_PARAM_READWRITE));

  /**
   * SitScaleButton:active:
   *
   * If the scale button should be pressed in.
   *
   * Since: 4.10
   */
  g_object_class_install_property (gobject_class,
                                   PROP_ACTIVE,
                                   g_param_spec_boolean ("active", NULL, NULL,
                                                         FALSE,
                                                         SIT_PARAM_READABLE));

  /**
   * SitScaleButton:has-frame:
   *
   * If the scale button has a frame.
   *
   * Since: 4.14
   */
  g_object_class_install_property (gobject_class,
                                   PROP_HAS_FRAME,
                                   g_param_spec_boolean ("has-frame", NULL, NULL,
                                                         FALSE,
                                                         SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitScaleButton::value-changed:
   * @button: the object which received the signal
   * @value: the new value
   *
   * Emitted when the value field has changed.
   */
  signals[VALUE_CHANGED] =
    g_signal_new (I_("value-changed"),
		  G_TYPE_FROM_CLASS (klass),
		  G_SIGNAL_RUN_LAST,
		  G_STRUCT_OFFSET (SitScaleButtonClass, value_changed),
		  NULL, NULL,
		  NULL,
		  G_TYPE_NONE, 1, G_TYPE_DOUBLE);

  /**
   * SitScaleButton::popup:
   * @button: the object which received the signal
   *
   * Emitted to popup the scale widget.
   *
   * This is a [keybinding signal](class.SignalAction.html).
   *
   * The default bindings for this signal are <kbd>Space</kbd>,
   * <kbd>Enter</kbd> and <kbd>Return</kbd>.
   */
  signals[POPUP] =
    g_signal_new_class_handler (I_("popup"),
                                G_OBJECT_CLASS_TYPE (klass),
                                G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                                G_CALLBACK (sit_scale_button_popup),
                                NULL, NULL,
                                NULL,
                                G_TYPE_NONE, 0);

  /**
   * SitScaleButton::popdown:
   * @button: the object which received the signal
   *
   * Emitted to dismiss the popup.
   *
   * This is a [keybinding signal](class.SignalAction.html).
   *
   * The default binding for this signal is <kbd>Escape</kbd>.
   */
  signals[POPDOWN] =
    g_signal_new_class_handler (I_("popdown"),
                                G_OBJECT_CLASS_TYPE (klass),
                                G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                                G_CALLBACK (sit_scale_button_popdown),
                                NULL, NULL,
                                NULL,
                                G_TYPE_NONE, 0);

  /* Key bindings */
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_space, 0,
				       "popup",
                                       NULL);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_KP_Space, 0,
				       "popup",
                                       NULL);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_Return, 0,
				       "popup",
                                       NULL);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_ISO_Enter, 0,
				       "popup",
                                       NULL);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_KP_Enter, 0,
				       "popup",
                                       NULL);
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_Escape, 0,
				       "popdown",
                                       NULL);

  /* Bind class to template
   */
  sit_widget_class_set_template_from_resource (widget_class,
					       "/org/gtk/libgtk/ui/sitscalebutton.ui");

  sit_widget_class_bind_template_child_private (widget_class, SitScaleButton, button);
  sit_widget_class_bind_template_child_internal_private (widget_class, SitScaleButton, plus_button);
  sit_widget_class_bind_template_child_internal_private (widget_class, SitScaleButton, minus_button);
  sit_widget_class_bind_template_child_private (widget_class, SitScaleButton, dock);
  sit_widget_class_bind_template_child_private (widget_class, SitScaleButton, box);
  sit_widget_class_bind_template_child_private (widget_class, SitScaleButton, scale);

  sit_widget_class_bind_template_callback (widget_class, cb_button_clicked);
  sit_widget_class_bind_template_callback (widget_class, cb_scale_value_changed);
  sit_widget_class_bind_template_callback (widget_class, cb_popup_mapped);

  sit_widget_class_set_css_name (widget_class, I_("scalebutton"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_GROUP);
}

static gboolean
start_autoscroll (gpointer data)
{
  SitScaleButton *button = data;
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);

  sit_range_start_autoscroll (SIT_RANGE (priv->scale), priv->autoscroll_step);

  priv->autoscrolling = TRUE;
  priv->autoscroll_timeout = 0;

  return G_SOURCE_REMOVE;
}

static void
button_pressed_cb (SitGesture     *gesture,
                   int             n_press,
                   double          x,
                   double          y,
                   SitScaleButton *button)
{
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);
  SitWidget *widget;

  widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (gesture));
  if (widget == priv->plus_button)
    priv->autoscroll_step = SIT_SCROLL_PAGE_FORWARD;
  else
    priv->autoscroll_step = SIT_SCROLL_PAGE_BACKWARD;
  priv->autoscroll_timeout = g_timeout_add (200, start_autoscroll, button);
}

static void
sit_scale_button_toggled (SitScaleButton *button)
{
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);
  gboolean active;

  g_object_notify (G_OBJECT (button), "active");

  active = sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (priv->button));

  if (active)
    sit_popover_popup (SIT_POPOVER (priv->dock));
  else
    sit_popover_popdown (SIT_POPOVER (priv->dock));
}

static void
sit_scale_button_closed (SitScaleButton *button)
{
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);

  sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (priv->button), FALSE);
}

static void
sit_scale_button_init (SitScaleButton *button)
{
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);
  SitEventController *controller;

  priv->orientation = SIT_ORIENTATION_VERTICAL;
  priv->applied_orientation = SIT_ORIENTATION_VERTICAL;

  sit_widget_init_template (SIT_WIDGET (button));
  sit_widget_set_parent (priv->dock, SIT_WIDGET (button));

  /* Need a local reference to the adjustment */
  priv->adjustment = sit_adjustment_new (0, 0, 100, 2, 20, 0);
  g_object_ref_sink (priv->adjustment);
  sit_range_set_adjustment (SIT_RANGE (priv->scale), priv->adjustment);

  sit_accessible_update_property (SIT_ACCESSIBLE (button),
                                  SIT_ACCESSIBLE_PROPERTY_VALUE_MAX, sit_adjustment_get_upper (priv->adjustment) -
                                                                     sit_adjustment_get_page_size (priv->adjustment),
                                  SIT_ACCESSIBLE_PROPERTY_VALUE_MIN, sit_adjustment_get_lower (priv->adjustment),
                                  SIT_ACCESSIBLE_PROPERTY_VALUE_NOW, sit_adjustment_get_value (priv->adjustment),
                                  -1);

  sit_widget_add_css_class (SIT_WIDGET (button), "scale");

  controller = sit_event_controller_scroll_new (SIT_EVENT_CONTROLLER_SCROLL_VERTICAL);
  g_signal_connect (controller, "scroll",
                    G_CALLBACK (sit_scale_button_scroll_controller_scroll),
                    button);
  sit_widget_add_controller (SIT_WIDGET (button), controller);

  g_signal_connect_swapped (priv->dock, "closed",
                            G_CALLBACK (sit_scale_button_closed), button);
  g_signal_connect_swapped (priv->button, "toggled",
                            G_CALLBACK (sit_scale_button_toggled), button);

  g_signal_connect (sit_button_get_gesture (SIT_BUTTON (priv->plus_button)),
                    "pressed", G_CALLBACK (button_pressed_cb), button);
  g_signal_connect (sit_button_get_gesture (SIT_BUTTON (priv->minus_button)),
                    "pressed", G_CALLBACK (button_pressed_cb), button);
}

static void
sit_scale_button_constructed (GObject *object)
{
  SitScaleButton *button = SIT_SCALE_BUTTON (object);

  G_OBJECT_CLASS (sit_scale_button_parent_class)->constructed (object);

  /* set button text and size */
  sit_scale_button_update_icon (button);
}

static void
sit_scale_button_set_property (GObject       *object,
			       guint          prop_id,
			       const GValue  *value,
			       GParamSpec    *pspec)
{
  SitScaleButton *button = SIT_SCALE_BUTTON (object);

  switch (prop_id)
    {
    case PROP_ORIENTATION:
      sit_scale_button_set_orientation_private (button, g_value_get_enum (value));
      break;
    case PROP_VALUE:
      sit_scale_button_set_value (button, g_value_get_double (value));
      break;
    case PROP_ADJUSTMENT:
      sit_scale_button_set_adjustment (button, g_value_get_object (value));
      break;
    case PROP_ICONS:
      sit_scale_button_set_icons (button,
                                  (const char **)g_value_get_boxed (value));
      break;
    case PROP_HAS_FRAME:
      sit_scale_button_set_has_frame (button, g_value_get_boolean (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_scale_button_get_property (GObject     *object,
			       guint        prop_id,
			       GValue      *value,
			       GParamSpec  *pspec)
{
  SitScaleButton *button = SIT_SCALE_BUTTON (object);
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);

  switch (prop_id)
    {
    case PROP_ORIENTATION:
      g_value_set_enum (value, priv->orientation);
      break;
    case PROP_VALUE:
      g_value_set_double (value, sit_scale_button_get_value (button));
      break;
    case PROP_ADJUSTMENT:
      g_value_set_object (value, sit_scale_button_get_adjustment (button));
      break;
    case PROP_ICONS:
      g_value_set_boxed (value, priv->icon_list);
      break;
    case PROP_ACTIVE:
      g_value_set_boolean (value, sit_scale_button_get_active (button));
      break;
    case PROP_HAS_FRAME:
      g_value_set_boolean (value, sit_scale_button_get_has_frame (button));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_scale_button_finalize (GObject *object)
{
  SitScaleButton *button = SIT_SCALE_BUTTON (object);
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);

  g_clear_pointer (&priv->icon_list, g_strfreev);
  g_clear_object (&priv->adjustment);
  g_clear_handle_id (&priv->autoscroll_timeout, g_source_remove);

  G_OBJECT_CLASS (sit_scale_button_parent_class)->finalize (object);
}

static void
sit_scale_button_dispose (GObject *object)
{
  SitScaleButton *button = SIT_SCALE_BUTTON (object);
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);

  g_clear_pointer (&priv->dock, sit_widget_unparent);
  g_clear_pointer (&priv->button, sit_widget_unparent);

  G_OBJECT_CLASS (sit_scale_button_parent_class)->dispose (object);
}

/**
 * sit_scale_button_new:
 * @min: the minimum value of the scale (usually 0)
 * @max: the maximum value of the scale (usually 100)
 * @step: the stepping of value when a scroll-wheel event,
 *   or up/down arrow event occurs (usually 2)
 * @icons: (nullable) (array zero-terminated=1): a %NULL-terminated
 *   array of icon names, or %NULL if you want to set the list
 *   later with sit_scale_button_set_icons()
 *
 * Creates a `SitScaleButton`.
 *
 * The new scale button has a range between @min and @max,
 * with a stepping of @step.
 *
 * Returns: a new `SitScaleButton`
 */
SitWidget *
sit_scale_button_new (double        min,
		      double        max,
		      double        step,
		      const char **icons)
{
  SitScaleButton *button;
  SitAdjustment *adjustment;

  adjustment = sit_adjustment_new (min, min, max, step, 10 * step, 0);

  button = g_object_new (SIT_TYPE_SCALE_BUTTON,
                         "adjustment", adjustment,
                         "icons", icons,
                         NULL);

  return SIT_WIDGET (button);
}

/**
 * sit_scale_button_get_value:
 * @button: a `SitScaleButton`
 *
 * Gets the current value of the scale button.
 *
 * Returns: current value of the scale button
 */
double
sit_scale_button_get_value (SitScaleButton * button)
{
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);

  g_return_val_if_fail (SIT_IS_SCALE_BUTTON (button), 0);

  return sit_adjustment_get_value (priv->adjustment);
}

/**
 * sit_scale_button_set_value:
 * @button: a `SitScaleButton`
 * @value: new value of the scale button
 *
 * Sets the current value of the scale.
 *
 * If the value is outside the minimum or maximum range values,
 * it will be clamped to fit inside them.
 *
 * The scale button emits the [signal@Sit.ScaleButton::value-changed]
 * signal if the value changes.
 */
void
sit_scale_button_set_value (SitScaleButton *button,
			    double          value)
{
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);

  g_return_if_fail (SIT_IS_SCALE_BUTTON (button));

  sit_range_set_value (SIT_RANGE (priv->scale), value);
  g_object_notify (G_OBJECT (button), "value");
}

/**
 * sit_scale_button_set_icons:
 * @button: a `SitScaleButton`
 * @icons: (array zero-terminated=1): a %NULL-terminated array of icon names
 *
 * Sets the icons to be used by the scale button.
 */
void
sit_scale_button_set_icons (SitScaleButton  *button,
			    const char     **icons)
{
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);
  char **tmp;

  g_return_if_fail (SIT_IS_SCALE_BUTTON (button));

  tmp = priv->icon_list;
  priv->icon_list = g_strdupv ((char **) icons);
  g_strfreev (tmp);
  sit_scale_button_update_icon (button);

  g_object_notify (G_OBJECT (button), "icons");
}

/**
 * sit_scale_button_get_adjustment:
 * @button: a `SitScaleButton`
 *
 * Gets the `SitAdjustment` associated with the `SitScaleButton`’s scale.
 *
 * See [method@Sit.Range.get_adjustment] for details.
 *
 * Returns: (transfer none): the adjustment associated with the scale
 */
SitAdjustment*
sit_scale_button_get_adjustment	(SitScaleButton *button)
{
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);

  g_return_val_if_fail (SIT_IS_SCALE_BUTTON (button), NULL);

  return priv->adjustment;
}

/**
 * sit_scale_button_set_adjustment:
 * @button: a `SitScaleButton`
 * @adjustment: a `SitAdjustment`
 *
 * Sets the `SitAdjustment` to be used as a model
 * for the `SitScaleButton`’s scale.
 *
 * See [method@Sit.Range.set_adjustment] for details.
 */
void
sit_scale_button_set_adjustment	(SitScaleButton *button,
				 SitAdjustment  *adjustment)
{
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);

  g_return_if_fail (SIT_IS_SCALE_BUTTON (button));

  if (!adjustment)
    adjustment = sit_adjustment_new (0.0, 0.0, 0.0, 0.0, 0.0, 0.0);
  else
    g_return_if_fail (SIT_IS_ADJUSTMENT (adjustment));

  if (priv->adjustment != adjustment)
    {
      if (priv->adjustment)
        g_object_unref (priv->adjustment);
      priv->adjustment = g_object_ref_sink (adjustment);

      if (priv->scale)
        sit_range_set_adjustment (SIT_RANGE (priv->scale), adjustment);

      g_object_notify (G_OBJECT (button), "adjustment");

      sit_accessible_update_property (SIT_ACCESSIBLE (button),
                                      SIT_ACCESSIBLE_PROPERTY_VALUE_MAX, sit_adjustment_get_upper (adjustment) -
                                                                         sit_adjustment_get_page_size (adjustment),
                                      SIT_ACCESSIBLE_PROPERTY_VALUE_MIN, sit_adjustment_get_lower (adjustment),
                                      SIT_ACCESSIBLE_PROPERTY_VALUE_NOW, sit_adjustment_get_value (adjustment),
                                      -1);

    }
}

/**
 * sit_scale_button_get_plus_button:
 * @button: a `SitScaleButton`
 *
 * Retrieves the plus button of the `SitScaleButton.`
 *
 * Returns: (transfer none) (type Sit.Button): the plus button
 *   of the `SitScaleButton`
 */
SitWidget *
sit_scale_button_get_plus_button (SitScaleButton *button)
{
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);

  g_return_val_if_fail (SIT_IS_SCALE_BUTTON (button), NULL);

  return priv->plus_button;
}

/**
 * sit_scale_button_get_minus_button:
 * @button: a `SitScaleButton`
 *
 * Retrieves the minus button of the `SitScaleButton`.
 *
 * Returns: (transfer none) (type Sit.Button): the minus button
 *   of the `SitScaleButton`
 */
SitWidget *
sit_scale_button_get_minus_button (SitScaleButton *button)
{
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);

  g_return_val_if_fail (SIT_IS_SCALE_BUTTON (button), NULL);

  return priv->minus_button;
}

/**
 * sit_scale_button_get_popup:
 * @button: a `SitScaleButton`
 *
 * Retrieves the popup of the `SitScaleButton`.
 *
 * Returns: (transfer none): the popup of the `SitScaleButton`
 */
SitWidget *
sit_scale_button_get_popup (SitScaleButton *button)
{
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);

  g_return_val_if_fail (SIT_IS_SCALE_BUTTON (button), NULL);

  return priv->dock;
}

/**
 * sit_scale_button_get_active:
 * @button: a `SitScaleButton`
 *
 * Queries a `SitScaleButton` and returns its current state.
 *
 * Returns %TRUE if the scale button is pressed in and %FALSE
 * if it is raised.
 *
 * Returns: whether the button is pressed
 *
 * Since: 4.10
 */
gboolean
sit_scale_button_get_active (SitScaleButton *button)
{
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);

  g_return_val_if_fail (SIT_IS_SCALE_BUTTON (button), FALSE);

  return sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (priv->button));
}

/**
 * sit_scale_button_get_has_frame:
 * @button: a `SitScaleButton`
 *
 * Returns whether the button has a frame.
 *
 * Returns: %TRUE if the button has a frame
 *
 * Since: 4.14
 */
gboolean
sit_scale_button_get_has_frame (SitScaleButton *button)
{
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);

  g_return_val_if_fail (SIT_IS_SCALE_BUTTON (button), TRUE);

  return sit_button_get_has_frame (SIT_BUTTON (priv->button));
}

/**
 * sit_scale_button_set_has_frame:
 * @button: a `SitScaleButton`
 * @has_frame: whether the button should have a visible frame
 *
 * Sets the style of the button.
 *
 * Since: 4.14
 */
void
sit_scale_button_set_has_frame (SitScaleButton *button,
                                gboolean        has_frame)
{
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);

  g_return_if_fail (SIT_IS_SCALE_BUTTON (button));

  if (sit_button_get_has_frame (SIT_BUTTON (priv->button)) == has_frame)
    return;

  sit_button_set_has_frame (SIT_BUTTON (priv->button), has_frame);
  g_object_notify (G_OBJECT (button), "has-frame");
}

static void
apply_orientation (SitScaleButton *button,
                   SitOrientation  orientation)
{
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);

  if (priv->applied_orientation != orientation)
    {
      priv->applied_orientation = orientation;

      sit_orientable_set_orientation (SIT_ORIENTABLE (priv->box), orientation);
      sit_orientable_set_orientation (SIT_ORIENTABLE (priv->scale), orientation);

      if (orientation == SIT_ORIENTATION_VERTICAL)
        {
          sit_box_reorder_child_after (SIT_BOX (priv->box), priv->scale,
                                                            priv->plus_button);
          sit_box_reorder_child_after (SIT_BOX (priv->box), priv->minus_button,
                                                            priv->scale);
          sit_widget_set_size_request (SIT_WIDGET (priv->scale), -1, SCALE_SIZE);
          sit_range_set_inverted (SIT_RANGE (priv->scale), TRUE);
        }
      else
        {
          sit_box_reorder_child_after (SIT_BOX (priv->box), priv->scale,
                                                            priv->minus_button);
          sit_box_reorder_child_after (SIT_BOX (priv->box), priv->plus_button,
                                                            priv->scale);
          sit_widget_set_size_request (SIT_WIDGET (priv->scale), SCALE_SIZE, -1);
          sit_range_set_inverted (SIT_RANGE (priv->scale), FALSE);
        }
    }
}

static void
sit_scale_button_set_orientation_private (SitScaleButton *button,
                                          SitOrientation  orientation)
{
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);

  if (priv->orientation != orientation)
    {
      priv->orientation = orientation;

      apply_orientation (button, priv->orientation);

      g_object_notify (G_OBJECT (button), "orientation");
    }
}

static gboolean
sit_scale_button_scroll_controller_scroll (SitEventControllerScroll *scroll,
                                           double                    dx,
                                           double                    dy,
                                           SitScaleButton           *button)
{
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);
  SitAdjustment *adjustment;
  double d;

  adjustment = priv->adjustment;

  d = CLAMP (sit_scale_button_get_value (button) -
             (dy * sit_adjustment_get_step_increment (adjustment)),
             sit_adjustment_get_lower (adjustment),
             sit_adjustment_get_upper (adjustment));

  sit_scale_button_set_value (button, d);

  return GDK_EVENT_STOP;
}

/*
 * button callbacks.
 */

static void
sit_scale_popup (SitWidget *widget)
{
  SitScaleButton *button = SIT_SCALE_BUTTON (widget);
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);

  apply_orientation (button, priv->orientation);

  sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (priv->button), TRUE);
}

static void
sit_scale_button_popdown (SitWidget *widget)
{
  SitScaleButton *button = SIT_SCALE_BUTTON (widget);
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);

  sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (priv->button), FALSE);
}

static void
sit_scale_button_popup (SitWidget *widget)
{
  sit_scale_popup (widget);
}

/*
 * +/- button callbacks.
 */
static gboolean
button_click (SitScaleButton *button,
              SitWidget      *active)
{
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);
  SitAdjustment *adjustment = priv->adjustment;
  gboolean can_continue = TRUE;
  double val;

  val = sit_scale_button_get_value (button);

  if (active == priv->plus_button)
    val += sit_adjustment_get_page_increment (adjustment);
  else
    val -= sit_adjustment_get_page_increment (adjustment);

  if (val <= sit_adjustment_get_lower (adjustment))
    {
      can_continue = FALSE;
      val = sit_adjustment_get_lower (adjustment);
    }
  else if (val > sit_adjustment_get_upper (adjustment))
    {
      can_continue = FALSE;
      val = sit_adjustment_get_upper (adjustment);
    }

  sit_scale_button_set_value (button, val);

  return can_continue;
}

static void
cb_button_clicked (SitWidget *widget,
                   gpointer   user_data)
{
  SitScaleButton *button = SIT_SCALE_BUTTON (user_data);
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);

  if (priv->autoscroll_timeout)
    {
      g_source_remove (priv->autoscroll_timeout);
      priv->autoscroll_timeout = 0;
    }

  if (priv->autoscrolling)
    {
      sit_range_stop_autoscroll (SIT_RANGE (priv->scale));
      priv->autoscrolling = FALSE;
      return;
    }

  button_click (button, widget);
}

static void
sit_scale_button_update_icon (SitScaleButton *button)
{
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);
  SitAdjustment *adjustment;
  double value;
  const char *name;
  guint num_icons;

  if (!priv->icon_list || !priv->icon_list[0] || priv->icon_list[0][0] == '\0')
    {
      sit_button_set_icon_name (SIT_BUTTON (priv->button), "image-missing");
      return;
    }

  num_icons = g_strv_length (priv->icon_list);

  /* The 1-icon special case */
  if (num_icons == 1)
    {
      sit_button_set_icon_name (SIT_BUTTON (priv->button), priv->icon_list[0]);
      return;
    }

  adjustment = priv->adjustment;
  value = sit_scale_button_get_value (button);

  /* The 2-icons special case */
  if (num_icons == 2)
    {
      double limit;

      limit = (sit_adjustment_get_upper (adjustment) - sit_adjustment_get_lower (adjustment)) / 2 + sit_adjustment_get_lower (adjustment);
      if (value < limit)
        name = priv->icon_list[0];
      else
        name = priv->icon_list[1];

      sit_button_set_icon_name (SIT_BUTTON (priv->button), name);
      return;
    }

  /* With 3 or more icons */
  if (value == sit_adjustment_get_lower (adjustment))
    {
      name = priv->icon_list[0];
    }
  else if (value == sit_adjustment_get_upper (adjustment))
    {
      name = priv->icon_list[1];
    }
  else
    {
      double step;
      guint i;

      step = (sit_adjustment_get_upper (adjustment) - sit_adjustment_get_lower (adjustment)) / (num_icons - 2); i = (guint) ((value - sit_adjustment_get_lower (adjustment)) / step) + 2;
      g_assert (i < num_icons);
      name = priv->icon_list[i];
    }

  sit_button_set_icon_name (SIT_BUTTON (priv->button), name);
}

static void
cb_scale_value_changed (SitRange *range,
                        gpointer  user_data)
{
  SitScaleButton *button = user_data;
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);
  double value;
  double upper, lower;

  value = sit_range_get_value (range);
  upper = sit_adjustment_get_upper (priv->adjustment);
  lower = sit_adjustment_get_lower (priv->adjustment);

  sit_scale_button_update_icon (button);

  sit_widget_set_sensitive (priv->plus_button, value < upper);
  sit_widget_set_sensitive (priv->minus_button, lower < value);

  g_signal_emit (button, signals[VALUE_CHANGED], 0, value);
  g_object_notify (G_OBJECT (button), "value");

  sit_accessible_update_property (SIT_ACCESSIBLE (button),
                                  SIT_ACCESSIBLE_PROPERTY_VALUE_NOW, value,
                                  -1);
}

static void
cb_popup_mapped (SitWidget *popup,
                 gpointer   user_data)
{
  SitScaleButton *button = user_data;
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);

  sit_widget_grab_focus (priv->scale);
}

static void
sit_scale_button_measure (SitWidget      *widget,
                          SitOrientation  orientation,
                          int             for_size,
                          int            *minimum,
                          int            *natural,
                          int            *minimum_baseline,
                          int            *natural_baseline)
{
  SitScaleButton *button = SIT_SCALE_BUTTON (widget);
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);

  sit_widget_measure (priv->button,
                      orientation,
                      for_size,
                      minimum, natural,
                      minimum_baseline, natural_baseline);

}

static void
sit_scale_button_size_allocate (SitWidget *widget,
                                int        width,
                                int        height,
                                int        baseline)
{
  SitScaleButton *button = SIT_SCALE_BUTTON (widget);
  SitScaleButtonPrivate *priv = sit_scale_button_get_instance_private (button);

  sit_widget_size_allocate (priv->button,
                            &(SitAllocation) { 0, 0, width, height },
                            baseline);

  sit_popover_present (SIT_POPOVER (priv->dock));
}
