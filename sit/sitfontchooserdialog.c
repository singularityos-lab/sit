/* GTK - The GIMP Toolkit
 * Copyright (C) 2011 Alberto Ruiz <aruiz@gnome.org>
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

#include <stdlib.h>
#include <glib/gprintf.h>
#include <string.h>

#include "sitfontchooserdialogprivate.h"
#include "deprecated/sitfontchooser.h"
#include "deprecated/sitfontchooserwidget.h"
#include "sitfontchooserwidgetprivate.h"
#include "sitfontchooserutils.h"
#include <glib/gi18n-lib.h>
#include "sitbuildable.h"
#include "sitprivate.h"
#include "sitwidget.h"
#include "sitsettings.h"
#include "deprecated/sitdialogprivate.h"
#include "sittogglebutton.h"
#include "sitheaderbar.h"
#include "sitactionable.h"
#include "siteventcontrollerkey.h"
#include "sitaccessible.h"
#include "sit/render/loaders/svg/sitsvg.h"
#include "sitimage.h"

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

typedef struct _SitFontChooserDialogClass SitFontChooserDialogClass;

struct _SitFontChooserDialog
{
  SitDialog parent_instance;

  SitWidget *fontchooser;
  SitWidget *select_button;
  SitWidget *cancel_button;
  SitWidget *tweak_button;
};

struct _SitFontChooserDialogClass
{
  SitDialogClass parent_class;
};

/**
 * SitFontChooserDialog:
 *
 * The `SitFontChooserDialog` widget is a dialog for selecting a font.
 *
 * <picture>
 *   <source srcset="fontchooser-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitFontChooserDialog" src="fontchooser.png">
 * </picture>
 *
 * `SitFontChooserDialog` implements the [iface@Sit.FontChooser] interface
 * and does not provide much API of its own.
 *
 * To create a `SitFontChooserDialog`, use [ctor@Sit.FontChooserDialog.new].
 *
 * # SitFontChooserDialog as SitBuildable
 *
 * The `SitFontChooserDialog` implementation of the `SitBuildable`
 * interface exposes the buttons with the names “select_button”
 * and “cancel_button”.
 *
 * ## CSS nodes
 *
 * `SitFontChooserDialog` has a single CSS node with the name `window` and style
 * class `.fontchooser`.
 *
 * Deprecated: 4.10: Use [class@Sit.FontDialog] instead
 */

static void     sit_font_chooser_dialog_buildable_interface_init     (SitBuildableIface *iface);
static GObject *sit_font_chooser_dialog_buildable_get_internal_child (SitBuildable *buildable,
                                                                      SitBuilder   *builder,
                                                                      const char   *childname);

G_DEFINE_TYPE_WITH_CODE (SitFontChooserDialog, sit_font_chooser_dialog, SIT_TYPE_DIALOG,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_FONT_CHOOSER,
                                                _sit_font_chooser_delegate_iface_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
                                                sit_font_chooser_dialog_buildable_interface_init))

static SitBuildableIface *parent_buildable_iface;

static void
sit_font_chooser_dialog_set_property (GObject      *object,
                                      guint         prop_id,
                                      const GValue *value,
                                      GParamSpec   *pspec)
{
  SitFontChooserDialog *dialog = SIT_FONT_CHOOSER_DIALOG (object);

  switch (prop_id)
    {
    default:
      g_object_set_property (G_OBJECT (dialog->fontchooser), pspec->name, value);
      break;
    }
}

static void
sit_font_chooser_dialog_get_property (GObject      *object,
                                      guint         prop_id,
                                      GValue       *value,
                                      GParamSpec   *pspec)
{
  SitFontChooserDialog *dialog = SIT_FONT_CHOOSER_DIALOG (object);

  switch (prop_id)
    {
    default:
      g_object_get_property (G_OBJECT (dialog->fontchooser), pspec->name, value);
      break;
    }
}

static void
font_activated_cb (SitFontChooser *fontchooser,
                   const char     *fontname,
                   gpointer        user_data)
{
  SitDialog *dialog = user_data;

  sit_dialog_response (dialog, SIT_RESPONSE_OK);
}

static gboolean
dialog_forward_key (SitEventControllerKey *controller,
                    guint                  keyval,
                    guint                  keycode,
                    SitModifierType        modifiers,
                    SitWidget             *widget)
{
  SitFontChooserDialog *dialog = SIT_FONT_CHOOSER_DIALOG (widget);

  return sit_event_controller_key_forward (controller, dialog->fontchooser);
}

static void
update_tweak_button (SitFontChooserDialog *dialog)
{
  SitFontChooserLevel level;

  if (!dialog->tweak_button)
    return;

  g_object_get (dialog->fontchooser, "level", &level, NULL);
  sit_widget_set_visible (dialog->tweak_button,
                          (level & (SIT_FONT_CHOOSER_LEVEL_FEATURES |
                                    SIT_FONT_CHOOSER_LEVEL_VARIATIONS)) != 0);
}

static void
setup_tweak_button (SitFontChooserDialog *dialog)
{
  gboolean use_header;

  if (dialog->tweak_button)
    return;

  g_object_get (dialog, "use-header-bar", &use_header, NULL);
  if (use_header)
    {
      SitWidget *button;
      SitWidget *header;
      GActionGroup *actions;
      SitWidget *image;
      SitSvg *svg;

      actions = G_ACTION_GROUP (g_simple_action_group_new ());
      g_action_map_add_action (G_ACTION_MAP (actions), sit_font_chooser_widget_get_tweak_action (dialog->fontchooser));
      sit_widget_insert_action_group (SIT_WIDGET (dialog), "font", actions);
      g_object_unref (actions);

      button = sit_toggle_button_new ();
      sit_actionable_set_action_name (SIT_ACTIONABLE (button), "font.tweak");
      sit_widget_set_focus_on_click (button, FALSE);
      sit_widget_set_valign (button, SIT_ALIGN_CENTER);
      svg = sit_svg_new_from_resource ("/org/sinty/sit/icons/sliders.gpa");
      image = sit_image_new_from_paintable (SIT_PAINTABLE (svg));
      g_object_unref (svg);
      sit_button_set_child (SIT_BUTTON (button), image);
      sit_widget_set_tooltip_text (button, _("Change Font Features"));
      sit_accessible_update_property (SIT_ACCESSIBLE (button),
                                      SIT_ACCESSIBLE_PROPERTY_LABEL,
                                      _("Change Font Features"),
                                      -1);

      header = sit_dialog_get_header_bar (SIT_DIALOG (dialog));
      sit_header_bar_pack_end (SIT_HEADER_BAR (header), button);

      dialog->tweak_button = button;

      update_tweak_button (dialog);
    }
}

static void
sit_font_chooser_dialog_map (SitWidget *widget)
{
  SitFontChooserDialog *dialog = SIT_FONT_CHOOSER_DIALOG (widget);

  setup_tweak_button (dialog);

  SIT_WIDGET_CLASS (sit_font_chooser_dialog_parent_class)->map (widget);
}

static void
update_button (SitFontChooserDialog *dialog)
{
  PangoFontDescription *desc;

  desc = sit_font_chooser_get_font_desc (SIT_FONT_CHOOSER (dialog->fontchooser));

  sit_widget_set_sensitive (dialog->select_button, desc != NULL);

  if (desc)
    pango_font_description_free (desc);
}

static void
sit_font_chooser_dialog_dispose (GObject *object)
{
  SitFontChooserDialog *dialog = SIT_FONT_CHOOSER_DIALOG (object);

  if (dialog->fontchooser)
    {
      g_signal_handlers_disconnect_by_func (dialog->fontchooser,
                                            update_button,
                                            dialog);
      g_signal_handlers_disconnect_by_func (dialog->fontchooser,
                                            update_tweak_button,
                                            dialog);
    }

  /* tweak_button is not a template child */
  g_clear_pointer (&dialog->tweak_button, sit_widget_unparent);

  sit_widget_dispose_template (SIT_WIDGET (dialog), SIT_TYPE_FONT_CHOOSER_DIALOG);

  G_OBJECT_CLASS (sit_font_chooser_dialog_parent_class)->dispose (object);
}

static void
sit_font_chooser_dialog_class_init (SitFontChooserDialogClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  gobject_class->dispose = sit_font_chooser_dialog_dispose;
  gobject_class->get_property = sit_font_chooser_dialog_get_property;
  gobject_class->set_property = sit_font_chooser_dialog_set_property;

  widget_class->map = sit_font_chooser_dialog_map;

  _sit_font_chooser_install_properties (gobject_class);

  /* Bind class to template
   */
  sit_widget_class_set_template_from_resource (widget_class,
                                               "/org/sinty/sit/ui/sitfontchooserdialog.ui");

  sit_widget_class_bind_template_child (widget_class, SitFontChooserDialog, fontchooser);
  sit_widget_class_bind_template_child (widget_class, SitFontChooserDialog, select_button);
  sit_widget_class_bind_template_child (widget_class, SitFontChooserDialog, cancel_button);
  sit_widget_class_bind_template_callback (widget_class, font_activated_cb);
  sit_widget_class_bind_template_callback (widget_class, dialog_forward_key);
}

static void
sit_font_chooser_dialog_init (SitFontChooserDialog *dialog)
{
  sit_widget_init_template (SIT_WIDGET (dialog));
  sit_dialog_set_use_header_bar_from_setting (SIT_DIALOG (dialog));

  _sit_font_chooser_set_delegate (SIT_FONT_CHOOSER (dialog),
                                  SIT_FONT_CHOOSER (dialog->fontchooser));

  g_signal_connect_swapped (dialog->fontchooser, "notify::font-desc",
                            G_CALLBACK (update_button), dialog);
  update_button (dialog);
  g_signal_connect_swapped (dialog->fontchooser, "notify::level",
                            G_CALLBACK (update_tweak_button), dialog);
}

/**
 * sit_font_chooser_dialog_new:
 * @title: (nullable): Title of the dialog
 * @parent: (nullable): Transient parent of the dialog
 *
 * Creates a new `SitFontChooserDialog`.
 *
 * Returns: a new `SitFontChooserDialog`
 *
 * Deprecated: 4.10: Use [class@Sit.FontDialog] instead
 */
SitWidget*
sit_font_chooser_dialog_new (const char *title,
                             SitWindow   *parent)
{
  SitFontChooserDialog *dialog;

  dialog = g_object_new (SIT_TYPE_FONT_CHOOSER_DIALOG,
                         "title", title,
                         "transient-for", parent,
                         NULL);

  return SIT_WIDGET (dialog);
}

static void
sit_font_chooser_dialog_buildable_interface_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);
  iface->get_internal_child = sit_font_chooser_dialog_buildable_get_internal_child;
}

static GObject *
sit_font_chooser_dialog_buildable_get_internal_child (SitBuildable *buildable,
                                                      SitBuilder   *builder,
                                                      const char   *childname)
{
  SitFontChooserDialog *dialog = SIT_FONT_CHOOSER_DIALOG (buildable);

  if (g_strcmp0 (childname, "select_button") == 0)
    return G_OBJECT (dialog->select_button);
  else if (g_strcmp0 (childname, "cancel_button") == 0)
    return G_OBJECT (dialog->cancel_button);

  return parent_buildable_iface->get_internal_child (buildable, builder, childname);
}

void
sit_font_chooser_dialog_set_filter (SitFontChooserDialog *dialog,
                                    SitFilter            *filter)
{
  sit_font_chooser_widget_set_filter (SIT_FONT_CHOOSER_WIDGET (dialog->fontchooser), filter);
}
