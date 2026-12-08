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

#include "deprecated/sitdialog.h"
#include "deprecated/sitdialogprivate.h"
#include "sitbutton.h"
#include "sitbox.h"
#include "sitprivate.h"
#include "sitsettings.h"

#include "deprecated/sitcolorchooserprivate.h"
#include "deprecated/sitcolorchooserdialog.h"
#include "deprecated/sitcolorchooserwidget.h"

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

/**
 * SitColorChooserDialog:
 *
 * A dialog for choosing a color.
 *
 * <picture>
 *   <source srcset="colorchooser-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitColorChooserDialog" src="colorchooser.png">
 * </picture>
 *
 * `SitColorChooserDialog` implements the [iface@Sit.ColorChooser] interface
 * and does not provide much API of its own.
 *
 * To create a `SitColorChooserDialog`, use [ctor@Sit.ColorChooserDialog.new].
 *
 * To change the initially selected color, use
 * [method@Sit.ColorChooser.set_rgba]. To get the selected color use
 * [method@Sit.ColorChooser.get_rgba].
 *
 * `SitColorChooserDialog` has been deprecated in favor of [class@Sit.ColorDialog].
 *
 * ## CSS nodes
 *
 * `SitColorChooserDialog` has a single CSS node with the name `window` and style
 * class `.colorchooser`.
 *
 * Deprecated: 4.10: Use [class@Sit.ColorDialog] instead
 */

typedef struct _SitColorChooserDialogClass   SitColorChooserDialogClass;

struct _SitColorChooserDialog
{
  SitDialog parent_instance;

  SitWidget *chooser;
  SitWidget *scroller;
};

struct _SitColorChooserDialogClass
{
  SitDialogClass parent_class;
};

enum
{
  PROP_ZERO,
  PROP_RGBA,
  PROP_USE_ALPHA,
  PROP_SHOW_EDITOR
};

static void sit_color_chooser_dialog_iface_init (SitColorChooserInterface *iface);

G_DEFINE_TYPE_WITH_CODE (SitColorChooserDialog, sit_color_chooser_dialog, SIT_TYPE_DIALOG,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_COLOR_CHOOSER,
                                                sit_color_chooser_dialog_iface_init))

static void
propagate_notify (GObject               *o,
                  GParamSpec            *pspec,
                  SitColorChooserDialog *cc)
{
  g_object_notify (G_OBJECT (cc), pspec->name);
}

static void
save_color (SitColorChooserDialog *dialog)
{
  GdkRGBA color;

  /* This causes the color chooser widget to save the
   * selected and custom colors to GSettings.
   */
  sit_color_chooser_get_rgba (SIT_COLOR_CHOOSER (dialog), &color);
  sit_color_chooser_set_rgba (SIT_COLOR_CHOOSER (dialog), &color);
}

static void
color_activated_cb (SitColorChooser *chooser,
                    GdkRGBA         *color,
                    SitDialog       *dialog)
{
  save_color (SIT_COLOR_CHOOSER_DIALOG (dialog));
  sit_dialog_response (dialog, SIT_RESPONSE_OK);
}

static void
sit_color_chooser_dialog_response (SitDialog *dialog,
                                   int        response_id,
                                   gpointer   user_data)
{
  if (response_id == SIT_RESPONSE_OK)
    save_color (SIT_COLOR_CHOOSER_DIALOG (dialog));
}

static void
sit_color_chooser_dialog_init (SitColorChooserDialog *cc)
{
  sit_widget_init_template (SIT_WIDGET (cc));
  sit_dialog_set_use_header_bar_from_setting (SIT_DIALOG (cc));

  g_signal_connect (cc, "response",
                    G_CALLBACK (sit_color_chooser_dialog_response), NULL);
}

static void
sit_color_chooser_dialog_unmap (SitWidget *widget)
{
  SIT_WIDGET_CLASS (sit_color_chooser_dialog_parent_class)->unmap (widget);

  /* We never want the dialog to come up with the editor,
   * even if it was showing the editor the last time it was used.
   */
  g_object_set (widget, "show-editor", FALSE, NULL);
}

static void
sit_color_chooser_dialog_get_property (GObject    *object,
                                       guint       prop_id,
                                       GValue     *value,
                                       GParamSpec *pspec)
{
  SitColorChooserDialog *cc = SIT_COLOR_CHOOSER_DIALOG (object);

  switch (prop_id)
    {
    case PROP_RGBA:
      {
        GdkRGBA color;

        sit_color_chooser_get_rgba (SIT_COLOR_CHOOSER (cc), &color);
        g_value_set_boxed (value, &color);
      }
      break;
    case PROP_USE_ALPHA:
      g_value_set_boolean (value, sit_color_chooser_get_use_alpha (SIT_COLOR_CHOOSER (cc->chooser)));
      break;
    case PROP_SHOW_EDITOR:
      {
        gboolean show_editor;
        g_object_get (cc->chooser, "show-editor", &show_editor, NULL);
        g_value_set_boolean (value, show_editor);
      }
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_color_chooser_dialog_set_property (GObject      *object,
                                       guint         prop_id,
                                       const GValue *value,
                                       GParamSpec   *pspec)
{
  SitColorChooserDialog *cc = SIT_COLOR_CHOOSER_DIALOG (object);

  switch (prop_id)
    {
    case PROP_RGBA:
      sit_color_chooser_set_rgba (SIT_COLOR_CHOOSER (cc), g_value_get_boxed (value));
      break;
    case PROP_USE_ALPHA:
      if (sit_color_chooser_get_use_alpha (SIT_COLOR_CHOOSER (cc->chooser)) != g_value_get_boolean (value))
        {
          sit_color_chooser_set_use_alpha (SIT_COLOR_CHOOSER (cc->chooser), g_value_get_boolean (value));
          g_object_notify_by_pspec (object, pspec);
        }
      break;
    case PROP_SHOW_EDITOR:
      g_object_set (cc->chooser,
                    "show-editor", g_value_get_boolean (value),
                    NULL);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_color_chooser_dialog_dispose (GObject *object)
{
  SitColorChooserDialog *cc = SIT_COLOR_CHOOSER_DIALOG (object);

  g_clear_pointer (&cc->scroller, sit_widget_unparent);

  G_OBJECT_CLASS (sit_color_chooser_dialog_parent_class)->dispose (object);
}

static void
sit_color_chooser_dialog_class_init (SitColorChooserDialogClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);

  object_class->dispose = sit_color_chooser_dialog_dispose;
  object_class->get_property = sit_color_chooser_dialog_get_property;
  object_class->set_property = sit_color_chooser_dialog_set_property;

  widget_class->unmap = sit_color_chooser_dialog_unmap;

  g_object_class_override_property (object_class, PROP_RGBA, "rgba");
  g_object_class_override_property (object_class, PROP_USE_ALPHA, "use-alpha");

  /**
   * SitColorChooserDialog:show-editor:
   *
   * Whether the color chooser dialog is showing the single-color editor.
   *
   * It can be set to switch the color chooser into single-color editing mode.
   */
  g_object_class_install_property (object_class, PROP_SHOW_EDITOR,
      g_param_spec_boolean ("show-editor", NULL, NULL,
                            FALSE, SIT_PARAM_READWRITE));

  /* Bind class to template
   */
  sit_widget_class_set_template_from_resource (widget_class,
					       "/org/gtk/libgtk/ui/sitcolorchooserdialog.ui");
  sit_widget_class_bind_template_child (widget_class, SitColorChooserDialog, chooser);
  sit_widget_class_bind_template_child (widget_class, SitColorChooserDialog, scroller);
  sit_widget_class_bind_template_callback (widget_class, propagate_notify);
  sit_widget_class_bind_template_callback (widget_class, color_activated_cb);
}

static void
sit_color_chooser_dialog_get_rgba (SitColorChooser *chooser,
                                   GdkRGBA         *color)
{
  SitColorChooserDialog *cc = SIT_COLOR_CHOOSER_DIALOG (chooser);

  sit_color_chooser_get_rgba (SIT_COLOR_CHOOSER (cc->chooser), color);
}

static void
sit_color_chooser_dialog_set_rgba (SitColorChooser *chooser,
                                   const GdkRGBA   *color)
{
  SitColorChooserDialog *cc = SIT_COLOR_CHOOSER_DIALOG (chooser);

  sit_color_chooser_set_rgba (SIT_COLOR_CHOOSER (cc->chooser), color);
}

static void
sit_color_chooser_dialog_add_palette (SitColorChooser *chooser,
                                      SitOrientation   orientation,
                                      int              colors_per_line,
                                      int              n_colors,
                                      GdkRGBA         *colors)
{
  SitColorChooserDialog *cc = SIT_COLOR_CHOOSER_DIALOG (chooser);

  sit_color_chooser_add_palette (SIT_COLOR_CHOOSER (cc->chooser),
                                 orientation, colors_per_line, n_colors, colors);
}

static void
sit_color_chooser_dialog_iface_init (SitColorChooserInterface *iface)
{
  iface->get_rgba = sit_color_chooser_dialog_get_rgba;
  iface->set_rgba = sit_color_chooser_dialog_set_rgba;
  iface->add_palette = sit_color_chooser_dialog_add_palette;
}

/**
 * sit_color_chooser_dialog_new:
 * @title: (nullable): Title of the dialog
 * @parent: (nullable): Transient parent of the dialog
 *
 * Creates a new `SitColorChooserDialog`.
 *
 * Returns: a new `SitColorChooserDialog`
 *
 * Deprecated: 4.10: Use [class@Sit.ColorDialog] instead
 */
SitWidget *
sit_color_chooser_dialog_new (const char *title,
                              SitWindow   *parent)
{
  return g_object_new (SIT_TYPE_COLOR_CHOOSER_DIALOG,
                       "title", title,
                       "transient-for", parent,
                       NULL);
}
