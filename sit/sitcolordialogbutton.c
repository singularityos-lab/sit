/*
 * GTK - The GIMP Toolkit
 * Copyright (C) 2022 Red Hat, Inc.
 * All rights reserved.
 *
 * This Library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 *
 * This Library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include "config.h"

#include "sitcolordialogbutton.h"

#include "sitbinlayout.h"
#include "sitbutton.h"
#include "sitcolorswatchprivate.h"
#include "sitdragsource.h"
#include "sitdroptarget.h"
#include <glib/gi18n-lib.h>
#include "sitmain.h"
#include "sitmarshalers.h"
#include "sitprivate.h"
#include "sit/render/sitrendersnapshot.h"
#include "sitwidgetprivate.h"
#include "sit/display/sitrgbaprivate.h"


static gboolean drop           (SitDropTarget        *dest,
                                const GValue         *value,
                                double                x,
                                double                y,
                                SitColorDialogButton *self);
static SitContentProvider *
                  drag_prepare (SitDragSource        *source,
                                double                x,
                                double                y,
                                SitColorDialogButton *self);
static void     activated      (SitColorDialogButton *self);
static void     button_clicked (SitColorDialogButton *self);
static void     update_button_sensitivity
                               (SitColorDialogButton *self);

/**
 * SitColorDialogButton:
 *
 * Opens a color chooser dialog to select a color.
 *
 * <picture>
 *   <source srcset="color-button-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitColorDialogButton" src="color-button.png">
 * </picture>
 *
 * It is suitable widget for selecting a color in a preference dialog.
 *
 * # CSS nodes
 *
 * ```
 * colorbutton
 * ╰── button.color
 *     ╰── [content]
 * ```
 *
 * `SitColorDialogButton` has a single CSS node with name colorbutton which
 * contains a button node. To differentiate it from a plain `SitButton`,
 * it gets the .color style class.
 *
 * Since: 4.10
 */

/* {{{ GObject implementation */

struct _SitColorDialogButton
{
  SitWidget parent_instance;

  SitWidget *button;
  SitWidget *swatch;

  SitColorDialog *dialog;
  GCancellable *cancellable;
  SitRGBA color;
};

/* Properties */
enum
{
  PROP_DIALOG = 1,
  PROP_RGBA,
  NUM_PROPERTIES
};

/* Signals */
enum
{
  SIGNAL_ACTIVATE = 1,
  NUM_SIGNALS
};

static GParamSpec *properties[NUM_PROPERTIES];

static unsigned int color_dialog_button_signals[NUM_SIGNALS] = { 0 };

G_DEFINE_TYPE (SitColorDialogButton, sit_color_dialog_button, SIT_TYPE_WIDGET)

static void
sit_color_dialog_button_init (SitColorDialogButton *self)
{
  PangoLayout *layout;
  PangoRectangle rect;
  SitDragSource *source;
  SitDropTarget *dest;

  g_signal_connect_swapped (self, "activate", G_CALLBACK (activated), self);

  self->color = SIT_RGBA ("00000000");

  self->button = sit_button_new ();
  g_signal_connect_swapped (self->button, "clicked", G_CALLBACK (button_clicked), self);
  sit_widget_set_parent (self->button, SIT_WIDGET (self));

  self->swatch = g_object_new (SIT_TYPE_COLOR_SWATCH,
                               "accessible-role", SIT_ACCESSIBLE_ROLE_IMG,
                               "selectable", FALSE,
                               "has-menu", FALSE,
                               "can-drag", FALSE,
                               NULL);
  sit_widget_set_can_focus (self->swatch, FALSE);
  sit_widget_remove_css_class (self->swatch, "activatable");

  layout = sit_widget_create_pango_layout (SIT_WIDGET (self), "Black");
  pango_layout_get_pixel_extents (layout, NULL, &rect);
  g_object_unref (layout);

  sit_widget_set_size_request (self->swatch, rect.width, rect.height);

  sit_button_set_child (SIT_BUTTON (self->button), self->swatch);

  dest = sit_drop_target_new (SIT_TYPE_RGBA, SIT_ACTION_COPY);
  g_signal_connect (dest, "drop", G_CALLBACK (drop), self);
  sit_widget_add_controller (SIT_WIDGET (self->button), SIT_EVENT_CONTROLLER (dest));

  source = sit_drag_source_new ();
  g_signal_connect (source, "prepare", G_CALLBACK (drag_prepare), self);
  sit_event_controller_set_propagation_phase (SIT_EVENT_CONTROLLER (source),
                                              SIT_PHASE_CAPTURE);
  sit_widget_add_controller (self->button, SIT_EVENT_CONTROLLER (source));
  sit_widget_add_css_class (self->button, "color");

  sit_color_dialog_button_set_rgba (self, &(SitRGBA) { 0.75, 0.25, 0.25, 1.0 });

  sit_accessible_update_property (SIT_ACCESSIBLE (self->button),
                                  SIT_ACCESSIBLE_PROPERTY_HAS_POPUP, TRUE,
                                  -1);
}

static void
sit_color_dialog_button_unroot (SitWidget *widget)
{
  SitColorDialogButton *self = SIT_COLOR_DIALOG_BUTTON (widget);

  if (self->cancellable)
    {
      g_cancellable_cancel (self->cancellable);
      g_clear_object (&self->cancellable);
      update_button_sensitivity (self);
    }

  SIT_WIDGET_CLASS (sit_color_dialog_button_parent_class)->unroot (widget);
}

static void
sit_color_dialog_button_set_property (GObject      *object,
                                      unsigned int  param_id,
                                      const GValue *value,
                                      GParamSpec   *pspec)
{
  SitColorDialogButton *self = SIT_COLOR_DIALOG_BUTTON (object);

  switch (param_id)
    {
    case PROP_DIALOG:
      sit_color_dialog_button_set_dialog (self, g_value_get_object (value));
      break;

    case PROP_RGBA:
      sit_color_dialog_button_set_rgba (self, g_value_get_boxed (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, param_id, pspec);
      break;
    }
}

static void
sit_color_dialog_button_get_property (GObject      *object,
                                      unsigned int  param_id,
                                      GValue       *value,
                                      GParamSpec   *pspec)
{
  SitColorDialogButton *self = SIT_COLOR_DIALOG_BUTTON (object);

  switch (param_id)
    {
    case PROP_DIALOG:
      g_value_set_object (value, self->dialog);
      break;

    case PROP_RGBA:
      g_value_set_boxed (value, &self->color);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, param_id, pspec);
      break;
    }
}

static void
sit_color_dialog_button_dispose (GObject *object)
{
  SitColorDialogButton *self = SIT_COLOR_DIALOG_BUTTON (object);

  g_clear_pointer (&self->button, sit_widget_unparent);

  G_OBJECT_CLASS (sit_color_dialog_button_parent_class)->dispose (object);
}

static void
sit_color_dialog_button_finalize (GObject *object)
{
  SitColorDialogButton *self = SIT_COLOR_DIALOG_BUTTON (object);

  g_assert (self->cancellable == NULL);
  g_clear_object (&self->dialog);

  G_OBJECT_CLASS (sit_color_dialog_button_parent_class)->finalize (object);
}

static void
sit_color_dialog_button_class_init (SitColorDialogButtonClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);

  object_class->get_property = sit_color_dialog_button_get_property;
  object_class->set_property = sit_color_dialog_button_set_property;
  object_class->dispose = sit_color_dialog_button_dispose;
  object_class->finalize = sit_color_dialog_button_finalize;

  widget_class->grab_focus = sit_widget_grab_focus_child;
  widget_class->focus = sit_widget_focus_child;
  widget_class->unroot = sit_color_dialog_button_unroot;

  /**
   * SitColorDialogButton:dialog:
   *
   * The `SitColorDialog` that contains parameters for
   * the color chooser dialog.
   *
   * Since: 4.10
   */
  properties[PROP_DIALOG] =
      g_param_spec_object ("dialog", NULL, NULL,
                           SIT_TYPE_COLOR_DIALOG,
                           G_PARAM_READWRITE|G_PARAM_STATIC_STRINGS|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitColorDialogButton:rgba:
   *
   * The selected color.
   *
   * This property can be set to give the button its initial
   * color, and it will be updated to reflect the users choice
   * in the color chooser dialog.
   *
   * Listen to `notify::rgba` to get informed about changes
   * to the buttons color.
   *
   * Since: 4.10
   */
  properties[PROP_RGBA] =
      g_param_spec_boxed ("rgba", NULL, NULL,
                          SIT_TYPE_RGBA,
                          G_PARAM_READWRITE|G_PARAM_STATIC_STRINGS|G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, NUM_PROPERTIES, properties);

  /**
   * SitColorDialogButton::activate:
   * @widget: the object which received the signal
   *
   * Emitted when the color dialog button is activated.
   *
   * The `::activate` signal on `SitColorDialogButton` is an action signal
   * and emitting it causes the button to pop up its dialog.
   *
   * Since: 4.14
   */
  color_dialog_button_signals[SIGNAL_ACTIVATE] =
    g_signal_new (I_ ("activate"),
                  G_TYPE_FROM_CLASS (class),
                  G_SIGNAL_RUN_FIRST | G_SIGNAL_ACTION,
                  0,
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  sit_widget_class_set_activate_signal (widget_class, color_dialog_button_signals[SIGNAL_ACTIVATE]);
  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);
  sit_widget_class_set_css_name (widget_class, "colorbutton");
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_GROUP);
}

/* }}} */
/* {{{ Private API, callbacks */

static guint
scale_round (double value,
             double scale)
{
  value = floor (value * scale + 0.5);
  value = CLAMP (value, 0, scale);
  return (guint)value;
}

static char *
accessible_color_name (const SitRGBA *color)
{
  if (color->alpha < 1.0)
    return g_strdup_printf (_("Red %d%%, Green %d%%, Blue %d%%, Alpha %d%%"),
                            scale_round (color->red, 100),
                            scale_round (color->green, 100),
                            scale_round (color->blue, 100),
                            scale_round (color->alpha, 100));
  else
    return g_strdup_printf (_("Red %d%%, Green %d%%, Blue %d%%"),
                            scale_round (color->red, 100),
                            scale_round (color->green, 100),
                            scale_round (color->blue, 100));
}

static gboolean
drop (SitDropTarget        *dest,
      const GValue         *value,
      double                x,
      double                y,
      SitColorDialogButton *self)
{
  SitRGBA *color = g_value_get_boxed (value);

  sit_color_dialog_button_set_rgba (self, color);

  return TRUE;
}

static SitContentProvider *
drag_prepare (SitDragSource        *source,
              double                x,
              double                y,
              SitColorDialogButton *self)
{
  SitRGBA color;

  sit_color_swatch_get_rgba (SIT_COLOR_SWATCH (self->swatch), &color);

  return sit_content_provider_new_typed (SIT_TYPE_RGBA, &color);
}

static void
update_button_sensitivity (SitColorDialogButton *self)
{
  if (self->button)
    sit_widget_set_sensitive (self->button,
                              self->dialog != NULL && self->cancellable == NULL);
}

static void
color_chosen (GObject      *source,
              GAsyncResult *result,
              gpointer      data)
{
  SitColorDialog *dialog = SIT_COLOR_DIALOG (source);
  SitColorDialogButton *self = data;
  SitRGBA *color;

  color = sit_color_dialog_choose_rgba_finish (dialog, result, NULL);
  if (color)
    {
      sit_color_dialog_button_set_rgba (self, color);
      sit_rgba_free (color);
    }

  g_clear_object (&self->cancellable);
  update_button_sensitivity (self);
}

static void
activated (SitColorDialogButton *self)
{
  sit_widget_activate (self->button);
}

static void
button_clicked (SitColorDialogButton *self)
{
  SitRoot *root = sit_widget_get_root (SIT_WIDGET (self));
  SitWindow *parent = NULL;

  g_assert (self->cancellable == NULL);
  self->cancellable = g_cancellable_new ();

  update_button_sensitivity (self);

  if (SIT_IS_WINDOW (root))
    parent = SIT_WINDOW (root);

  sit_color_dialog_choose_rgba (self->dialog, parent, &self->color,
                                self->cancellable, color_chosen, self);
}

/* }}} */
/* {{{ Constructor */

/**
 * sit_color_dialog_button_new:
 * @dialog: (nullable) (transfer full): the `SitColorDialog` to use
 *
 * Creates a new `SitColorDialogButton` with the
 * given `SitColorDialog`.
 *
 * You can pass `NULL` to this function and set a `SitColorDialog`
 * later. The button will be insensitive until that happens.
 *
 * Returns: the new `SitColorDialogButton`
 *
 * Since: 4.10
 */
SitWidget *
sit_color_dialog_button_new (SitColorDialog *dialog)
{
  SitWidget *self;

  g_return_val_if_fail (dialog == NULL || SIT_IS_COLOR_DIALOG (dialog), NULL);

  self = g_object_new (SIT_TYPE_COLOR_DIALOG_BUTTON,
                       "dialog", dialog,
                       NULL);

  g_clear_object (&dialog);

  return self;
}

/* }}} */
/* {{{ Getters and setters */

/**
 * sit_color_dialog_button_get_dialog:
 * @self: a `SitColorDialogButton`
 *
 * Returns the `SitColorDialog` of @self.
 *
 * Returns: (transfer none) (nullable): the `SitColorDialog`
 *
 * Since: 4.10
 */
SitColorDialog *
sit_color_dialog_button_get_dialog (SitColorDialogButton *self)
{
  g_return_val_if_fail (SIT_IS_COLOR_DIALOG_BUTTON (self), NULL);

  return self->dialog;
}

/**
 * sit_color_dialog_button_set_dialog:
 * @self: a `SitColorDialogButton`
 * @dialog: the new `SitColorDialog`
 *
 * Sets a `SitColorDialog` object to use for
 * creating the color chooser dialog that is
 * presented when the user clicks the button.
 *
 * Since: 4.10
 */
void
sit_color_dialog_button_set_dialog (SitColorDialogButton *self,
                                    SitColorDialog       *dialog)
{
  g_return_if_fail (SIT_IS_COLOR_DIALOG_BUTTON (self));
  g_return_if_fail (dialog == NULL || SIT_IS_COLOR_DIALOG (dialog));

  if (!g_set_object (&self->dialog, dialog))
    return;

  update_button_sensitivity (self);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_DIALOG]);
}

/**
 * sit_color_dialog_button_get_rgba:
 * @self: a `SitColorDialogButton`
 *
 * Returns the color of the button.
 *
 * This function is what should be used to obtain
 * the color that was chosen by the user. To get
 * informed about changes, listen to "notify::rgba".
 *
 * Returns: the color
 *
 * Since: 4.10
 */
const SitRGBA *
sit_color_dialog_button_get_rgba (SitColorDialogButton *self)
{
  g_return_val_if_fail (SIT_IS_COLOR_DIALOG_BUTTON (self), NULL);

  return &self->color;
}

/**
 * sit_color_dialog_button_set_rgba:
 * @self: a `SitColorDialogButton`
 * @color: the new color
 *
 * Sets the color of the button.
 *
 * Since: 4.10
 */
void
sit_color_dialog_button_set_rgba (SitColorDialogButton *self,
                                  const SitRGBA        *color)
{
  char *text;

  g_return_if_fail (SIT_IS_COLOR_DIALOG_BUTTON (self));
  g_return_if_fail (color != NULL);

  if (sit_rgba_equal (&self->color, color))
    return;

  self->color = *color;
  sit_color_swatch_set_rgba (SIT_COLOR_SWATCH (self->swatch), color);

  text = accessible_color_name (color);
  sit_accessible_update_property (SIT_ACCESSIBLE (self->swatch),
                                  SIT_ACCESSIBLE_PROPERTY_LABEL, text,
                                  -1);
  g_free (text);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_RGBA]);
}

/* }}} */

/* vim:set foldmethod=marker: */
