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

#include "sitcoloreditorprivate.h"

#include <glib/gi18n-lib.h>

#include "deprecated/sitcolorchooserprivate.h"
#include "sitcolorplaneprivate.h"
#include "sitcolorscaleprivate.h"
#include "sitcolorswatchprivate.h"
#include "sitcolorchooserwidgetprivate.h"
#include "sitcolorutils.h"
#include "sitcolorpickerprivate.h"
#include "sitgrid.h"
#include "sitbutton.h"
#include "sitorientable.h"
#include "sitentry.h"
#include "sitoverlay.h"
#include "sitadjustment.h"
#include "sitlabel.h"
#include "sitspinbutton.h"
#include "siteventcontrollerkey.h"
#include "sitroot.h"

#include <math.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

typedef struct _SitColorEditorClass SitColorEditorClass;

struct _SitColorEditor
{
  SitBox parent_instance;

  SitWidget *overlay;
  SitWidget *grid;
  SitWidget *swatch;
  SitWidget *entry;
  SitWidget *h_slider;
  SitWidget *h_popup;
  SitWidget *h_entry;
  SitWidget *a_slider;
  SitWidget *a_popup;
  SitWidget *a_entry;
  SitWidget *sv_plane;
  SitWidget *sv_popup;
  SitWidget *s_entry;
  SitWidget *v_entry;
  SitWidget *current_popup;
  SitWidget *popdown_focus;

  SitAdjustment *h_adj;
  SitAdjustment *s_adj;
  SitAdjustment *v_adj;
  SitAdjustment *a_adj;

  SitWidget *picker_button;
  SitColorPicker *picker;

  int popup_position;

  guint text_changed : 1;
  guint use_alpha    : 1;
};

struct _SitColorEditorClass
{
  SitBoxClass parent_class;
};

enum
{
  PROP_ZERO,
  PROP_RGBA,
  PROP_USE_ALPHA
};

static void sit_color_editor_iface_init (SitColorChooserInterface *iface);

G_DEFINE_TYPE_WITH_CODE (SitColorEditor, sit_color_editor, SIT_TYPE_BOX,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_COLOR_CHOOSER,
                                                sit_color_editor_iface_init))

static guint
scale_round (double value, double scale)
{
  value = floor (value * scale + 0.5);
  value = MAX (value, 0);
  value = MIN (value, scale);
  return (guint)value;
}

static void
entry_set_rgba (SitColorEditor *editor,
                const GdkRGBA  *color)
{
  char *text;

  text = g_strdup_printf ("#%02X%02X%02X",
                          scale_round (color->red, 255),
                          scale_round (color->green, 255),
                          scale_round (color->blue, 255));
  sit_editable_set_text (SIT_EDITABLE (editor->entry), text);
  editor->text_changed = FALSE;
  g_free (text);
}

static void
entry_apply (SitWidget      *entry,
             SitColorEditor *editor)
{
  GdkRGBA color;
  char *text;

  if (!editor->text_changed)
    return;

  text = sit_editable_get_chars (SIT_EDITABLE (editor->entry), 0, -1);
  if (gdk_rgba_parse (&color, text))
    {
      color.alpha = sit_adjustment_get_value (editor->a_adj);
      sit_color_chooser_set_rgba (SIT_COLOR_CHOOSER (editor), &color);
    }

  editor->text_changed = FALSE;

  g_free (text);
}

static void
entry_focus_changed (SitWidget      *entry,
                     GParamSpec     *pspec,
                     SitColorEditor *editor)
{
  if (!sit_widget_has_focus (entry))
    entry_apply (entry, editor);
}

static void
entry_text_changed (SitWidget      *entry,
                    GParamSpec     *pspec,
                    SitColorEditor *editor)
{
  editor->text_changed = TRUE;
}

static void
update_color (SitColorEditor *editor,
              const GdkRGBA  *color)
{
  char *name;
  char *text;
  name = accessible_color_name (color);
  text = g_strdup_printf (_("Color: %s"), name);
  sit_accessible_update_property (SIT_ACCESSIBLE (editor->swatch),
                                  SIT_ACCESSIBLE_PROPERTY_LABEL, text,
                                  -1);
  g_free (name);
  g_free (text);
  sit_color_swatch_set_rgba (SIT_COLOR_SWATCH (editor->swatch), color);
  sit_color_scale_set_rgba (SIT_COLOR_SCALE (editor->a_slider), color);
  entry_set_rgba (editor, color);
}

static void
hsv_changed (SitColorEditor *editor)
{
  GdkRGBA color;
  double h, s, v, a;

  h = sit_adjustment_get_value (editor->h_adj);
  s = sit_adjustment_get_value (editor->s_adj);
  v = sit_adjustment_get_value (editor->v_adj);
  a = sit_adjustment_get_value (editor->a_adj);

  sit_hsv_to_rgb (h, s, v, &color.red, &color.green, &color.blue);
  color.alpha = a;

  update_color (editor, &color);

  g_object_notify (G_OBJECT (editor), "rgba");
}

static void
dismiss_current_popup (SitColorEditor *editor)
{
  if (editor->current_popup)
    {
      sit_widget_set_visible (editor->current_popup, FALSE);
      editor->current_popup = NULL;
      editor->popup_position = 0;
      if (editor->popdown_focus)
        {
          if (sit_widget_is_visible (editor->popdown_focus))
            sit_widget_grab_focus (editor->popdown_focus);
          g_clear_object (&editor->popdown_focus);
        }
    }
}

static void
popup_edit (SitWidget  *widget,
            const char *action_name,
            GVariant   *parameters)
{
  SitColorEditor *editor = SIT_COLOR_EDITOR (widget);
  SitWidget *popup;
  SitRoot *root;
  SitWidget *focus;
  int position;
  int s, e;
  const char *param;

  param = g_variant_get_string (parameters, NULL);

  if (strcmp (param, "sv") == 0)
    {
      popup = editor->sv_popup;
      focus = editor->s_entry;
      position = 0;
    }
  else if (strcmp (param, "h") == 0)
    {
      popup = editor->h_popup;
      focus = editor->h_entry;
      sit_range_get_slider_range (SIT_RANGE (editor->h_slider), &s, &e);
      position = (s + e) / 2;
    }
  else if (strcmp (param, "a") == 0)
    {
      popup = editor->a_popup;
      focus = editor->a_entry;
      sit_range_get_slider_range (SIT_RANGE (editor->a_slider), &s, &e);
      position = (s + e) / 2;
    }
  else
    {
      g_warning ("unsupported popup_edit parameter %s", param);
      popup = NULL;
      focus = NULL;
      position = 0;
    }

  if (popup == editor->current_popup)
    dismiss_current_popup (editor);
  else if (popup)
    {
      dismiss_current_popup (editor);
      root = sit_widget_get_root (SIT_WIDGET (editor));
      g_set_object (&editor->popdown_focus, sit_root_get_focus (root));
      editor->current_popup = popup;
      editor->popup_position = position;
      sit_widget_set_visible (popup, TRUE);
      sit_widget_grab_focus (focus);
    }
}

static gboolean
popup_key_pressed (SitEventController *controller,
                   guint               keyval,
                   guint               keycode,
                   GdkModifierType     state,
                   SitColorEditor     *editor)
{
  if (keyval == GDK_KEY_Escape)
    {
      dismiss_current_popup (editor);
      return TRUE;
    }

  return FALSE;
}

static gboolean
get_child_position (SitOverlay     *overlay,
                    SitWidget      *widget,
                    SitAllocation  *allocation,
                    SitColorEditor *editor)
{
  SitRequisition req;
  graphene_point_t p;

  sit_widget_get_preferred_size (widget, &req, NULL);

  allocation->x = 0;
  allocation->y = 0;
  allocation->width = req.width;
  allocation->height = req.height;

  if (widget == editor->sv_popup)
    {
      if (!sit_widget_compute_point (editor->sv_plane,
                                     sit_widget_get_parent (editor->grid),
                                     &GRAPHENE_POINT_INIT (0, -6),
                                     &p))
        return FALSE;
      if (sit_widget_get_direction (SIT_WIDGET (overlay)) == SIT_TEXT_DIR_RTL)
        p.x = 0;
      else
        p.x = sit_widget_get_width (SIT_WIDGET (overlay)) - req.width;
    }
  else if (widget == editor->h_popup)
    {
      int slider_width;

      slider_width = sit_widget_get_width (editor->h_slider);

      if (!sit_widget_compute_point (editor->h_slider,
                                     sit_widget_get_parent (editor->grid),
                                     sit_widget_get_direction (SIT_WIDGET (overlay)) == SIT_TEXT_DIR_RTL
                                       ? &GRAPHENE_POINT_INIT (- req.width - 6, editor->popup_position - req.height / 2)
                                       : &GRAPHENE_POINT_INIT (slider_width + 6, editor->popup_position - req.height / 2),
                                     &p))
        return FALSE;
    }
  else if (widget == editor->a_popup)
    {
      if (!sit_widget_compute_point (editor->a_slider,
                                     sit_widget_get_parent (editor->grid),
                                     &GRAPHENE_POINT_INIT (editor->popup_position - req.width / 2, - req.height - 6),
                                     &p))
        return FALSE;
    }
  else
    return FALSE;

  allocation->x = CLAMP (p.x, 0, sit_widget_get_width (SIT_WIDGET (overlay)) - req.width);
  allocation->y = CLAMP (p.y, 0, sit_widget_get_height (SIT_WIDGET (overlay)) - req.height);

  return TRUE;
}

static void
value_changed (SitAdjustment *a,
               SitAdjustment *as)
{
  double scale;

  scale = sit_adjustment_get_upper (as) / sit_adjustment_get_upper (a);
  g_signal_handlers_block_by_func (as, value_changed, a);
  sit_adjustment_set_value (as, sit_adjustment_get_value (a) * scale);
  g_signal_handlers_unblock_by_func (as, value_changed, a);
}

static SitAdjustment *
scaled_adjustment (SitAdjustment *a,
                   double         scale)
{
  SitAdjustment *as;

  as = sit_adjustment_new (sit_adjustment_get_value (a) * scale,
                           sit_adjustment_get_lower (a) * scale,
                           sit_adjustment_get_upper (a) * scale,
                           sit_adjustment_get_step_increment (a) * scale,
                           sit_adjustment_get_page_increment (a) * scale,
                           sit_adjustment_get_page_size (a) * scale);

  g_signal_connect (a, "value-changed", G_CALLBACK (value_changed), as);
  g_signal_connect (as, "value-changed", G_CALLBACK (value_changed), a);

  return as;
}

static void
color_picked (GObject      *source,
              GAsyncResult *res,
              gpointer      data)
{
  SitColorPicker *picker = SIT_COLOR_PICKER (source);
  SitColorEditor *editor = data;
  GError *error = NULL;
  GdkRGBA *color;

  color = sit_color_picker_pick_finish (picker, res, &error);
  if (color == NULL)
    {
      g_error_free (error);
    }
  else
    {
      sit_color_chooser_set_rgba (SIT_COLOR_CHOOSER (editor), color);
      gdk_rgba_free (color);
    }
}

static void
pick_color (SitButton      *button,
            SitColorEditor *editor)
{
  sit_color_picker_pick (editor->picker, color_picked, editor);
}

static void
sit_color_editor_init (SitColorEditor *editor)
{
  SitEventController *controller;

  editor->use_alpha = TRUE;

  g_type_ensure (SIT_TYPE_COLOR_SCALE);
  g_type_ensure (SIT_TYPE_COLOR_PLANE);
  g_type_ensure (SIT_TYPE_COLOR_SWATCH);
  sit_widget_init_template (SIT_WIDGET (editor));

  /* Create the scaled popup adjustments manually here because connecting user data is not
   * supported by template SitBuilder xml (it would be possible to set this up in the xml
   * but require 4 separate callbacks and would be rather ugly).
   */
  sit_spin_button_set_adjustment (SIT_SPIN_BUTTON (editor->h_entry), scaled_adjustment (editor->h_adj, 360));
  sit_spin_button_set_adjustment (SIT_SPIN_BUTTON (editor->s_entry), scaled_adjustment (editor->s_adj, 100));
  sit_spin_button_set_adjustment (SIT_SPIN_BUTTON (editor->v_entry), scaled_adjustment (editor->v_adj, 100));
  sit_spin_button_set_adjustment (SIT_SPIN_BUTTON (editor->a_entry), scaled_adjustment (editor->a_adj, 100));

  /* This can be setup in the .ui file, but requires work in Glade otherwise it cannot be edited there */
  sit_overlay_add_overlay (SIT_OVERLAY (editor->overlay), editor->sv_popup);
  sit_overlay_add_overlay (SIT_OVERLAY (editor->overlay), editor->h_popup);
  sit_overlay_add_overlay (SIT_OVERLAY (editor->overlay), editor->a_popup);

  controller = sit_event_controller_key_new ();
  g_signal_connect (controller, "key-pressed", G_CALLBACK (popup_key_pressed), editor);
  sit_widget_add_controller (editor->h_entry, controller);
  controller = sit_event_controller_key_new ();
  g_signal_connect (controller, "key-pressed", G_CALLBACK (popup_key_pressed), editor);
  sit_widget_add_controller (editor->s_entry, controller);
  controller = sit_event_controller_key_new ();
  g_signal_connect (controller, "key-pressed", G_CALLBACK (popup_key_pressed), editor);
  sit_widget_add_controller (editor->v_entry, controller);
  controller = sit_event_controller_key_new ();
  g_signal_connect (controller, "key-pressed", G_CALLBACK (popup_key_pressed), editor);
  sit_widget_add_controller (editor->a_entry, controller);

  sit_widget_remove_css_class (editor->swatch, "activatable");

  editor->picker = sit_color_picker_new ();
  sit_widget_set_visible (editor->picker_button, editor->picker != NULL);
}

static void
sit_color_editor_dispose (GObject *object)
{
  SitColorEditor *editor = SIT_COLOR_EDITOR (object);

  dismiss_current_popup (editor);
  g_clear_object (&editor->picker);

  G_OBJECT_CLASS (sit_color_editor_parent_class)->dispose (object);
}

static void
sit_color_editor_get_property (GObject    *object,
                               guint       prop_id,
                               GValue     *value,
                               GParamSpec *pspec)
{
  SitColorEditor *ce = SIT_COLOR_EDITOR (object);
  SitColorChooser *cc = SIT_COLOR_CHOOSER (object);

  switch (prop_id)
    {
    case PROP_RGBA:
      {
        GdkRGBA color;
        sit_color_chooser_get_rgba (cc, &color);
        g_value_set_boxed (value, &color);
      }
      break;
    case PROP_USE_ALPHA:
      g_value_set_boolean (value, sit_widget_get_visible (ce->a_slider));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_color_editor_set_use_alpha (SitColorEditor *editor,
                                gboolean        use_alpha)
{
  if (editor->use_alpha != use_alpha)
    {
      editor->use_alpha = use_alpha;
      sit_widget_set_visible (editor->a_slider, use_alpha);
      sit_color_swatch_set_use_alpha (SIT_COLOR_SWATCH (editor->swatch), use_alpha);
    }
}

static void
sit_color_editor_set_property (GObject      *object,
                               guint         prop_id,
                               const GValue *value,
                               GParamSpec   *pspec)
{
  SitColorEditor *ce = SIT_COLOR_EDITOR (object);
  SitColorChooser *cc = SIT_COLOR_CHOOSER (object);

  switch (prop_id)
    {
    case PROP_RGBA:
      sit_color_chooser_set_rgba (cc, g_value_get_boxed (value));
      break;
    case PROP_USE_ALPHA:
      sit_color_editor_set_use_alpha (ce, g_value_get_boolean (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static gboolean
sit_color_editor_grab_focus (SitWidget *widget)
{
  SitColorEditor *ce = SIT_COLOR_EDITOR (widget);

  return sit_widget_grab_focus (ce->entry);
}

static void
sit_color_editor_class_init (SitColorEditorClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);

  object_class->dispose = sit_color_editor_dispose;
  object_class->get_property = sit_color_editor_get_property;
  object_class->set_property = sit_color_editor_set_property;

  widget_class->grab_focus = sit_color_editor_grab_focus;

  g_object_class_override_property (object_class, PROP_RGBA, "rgba");
  g_object_class_override_property (object_class, PROP_USE_ALPHA, "use-alpha");

  /* Bind class to template
   */
  sit_widget_class_set_template_from_resource (widget_class,
					       "/org/gtk/libgtk/ui/sitcoloreditor.ui");

  sit_widget_class_bind_template_child (widget_class, SitColorEditor, overlay);
  sit_widget_class_bind_template_child (widget_class, SitColorEditor, grid);
  sit_widget_class_bind_template_child (widget_class, SitColorEditor, swatch);
  sit_widget_class_bind_template_child (widget_class, SitColorEditor, entry);
  sit_widget_class_bind_template_child (widget_class, SitColorEditor, h_slider);
  sit_widget_class_bind_template_child (widget_class, SitColorEditor, h_popup);
  sit_widget_class_bind_template_child (widget_class, SitColorEditor, h_entry);
  sit_widget_class_bind_template_child (widget_class, SitColorEditor, a_slider);
  sit_widget_class_bind_template_child (widget_class, SitColorEditor, a_popup);
  sit_widget_class_bind_template_child (widget_class, SitColorEditor, a_entry);
  sit_widget_class_bind_template_child (widget_class, SitColorEditor, sv_plane);
  sit_widget_class_bind_template_child (widget_class, SitColorEditor, sv_popup);
  sit_widget_class_bind_template_child (widget_class, SitColorEditor, s_entry);
  sit_widget_class_bind_template_child (widget_class, SitColorEditor, v_entry);
  sit_widget_class_bind_template_child (widget_class, SitColorEditor, h_adj);
  sit_widget_class_bind_template_child (widget_class, SitColorEditor, s_adj);
  sit_widget_class_bind_template_child (widget_class, SitColorEditor, v_adj);
  sit_widget_class_bind_template_child (widget_class, SitColorEditor, a_adj);
  sit_widget_class_bind_template_child (widget_class, SitColorEditor, picker_button);

  sit_widget_class_bind_template_callback (widget_class, hsv_changed);
  sit_widget_class_bind_template_callback (widget_class, dismiss_current_popup);
  sit_widget_class_bind_template_callback (widget_class, get_child_position);
  sit_widget_class_bind_template_callback (widget_class, entry_text_changed);
  sit_widget_class_bind_template_callback (widget_class, entry_apply);
  sit_widget_class_bind_template_callback (widget_class, entry_focus_changed);
  sit_widget_class_bind_template_callback (widget_class, pick_color);

  /**
   * SitColorEditor|color.edit:
   * @component: the component to edit, "h", "sv" or "a"
   *
   * Opens the edit popup for one of the color components.
   */ 
  sit_widget_class_install_action (widget_class, "color.edit", "s", popup_edit);
}

static void
sit_color_editor_get_rgba (SitColorChooser *chooser,
                           GdkRGBA         *color)
{
  SitColorEditor *editor = SIT_COLOR_EDITOR (chooser);
  float h, s, v;

  h = sit_adjustment_get_value (editor->h_adj);
  s = sit_adjustment_get_value (editor->s_adj);
  v = sit_adjustment_get_value (editor->v_adj);
  sit_hsv_to_rgb (h, s, v, &color->red, &color->green, &color->blue);
  color->alpha = sit_adjustment_get_value (editor->a_adj);
}

static void
sit_color_editor_set_rgba (SitColorChooser *chooser,
                           const GdkRGBA   *color)
{
  SitColorEditor *editor = SIT_COLOR_EDITOR (chooser);
  float h, s, v;

  sit_rgb_to_hsv (color->red, color->green, color->blue, &h, &s, &v);

  sit_adjustment_set_value (editor->h_adj, h);
  sit_adjustment_set_value (editor->s_adj, s);
  sit_adjustment_set_value (editor->v_adj, v);
  sit_adjustment_set_value (editor->a_adj, color->alpha);

  update_color (editor, color);

  g_object_notify (G_OBJECT (editor), "rgba");
}

static void
sit_color_editor_iface_init (SitColorChooserInterface *iface)
{
  iface->get_rgba = sit_color_editor_get_rgba;
  iface->set_rgba = sit_color_editor_set_rgba;
}

SitWidget *
sit_color_editor_new (void)
{
  return (SitWidget *) g_object_new (SIT_TYPE_COLOR_EDITOR, NULL);
}
