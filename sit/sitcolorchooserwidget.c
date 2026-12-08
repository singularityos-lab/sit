/* GTK - The GIMP Toolkit
 *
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

#include "deprecated/sitcolorchooserprivate.h"
#include "deprecated/sitcolorchooserwidget.h"
#include "sitcolorchooserwidgetprivate.h"
#include "sitcoloreditorprivate.h"
#include "sitcolorswatchprivate.h"
#include "sitgrid.h"
#include "sitlabel.h"
#include "sitorientable.h"
#include "sitprivate.h"
#include <glib/gi18n-lib.h>
#include "sitsizegroup.h"
#include "sitboxlayout.h"
#include "sitwidgetprivate.h"
#include "sitrgbaprivate.h"

#include <math.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

/**
 * SitColorChooserWidget:
 *
 * The `SitColorChooserWidget` widget lets the user select a color.
 *
 * By default, the chooser presents a predefined palette of colors,
 * plus a small number of settable custom colors. It is also possible
 * to select a different color with the single-color editor.
 *
 * To enter the single-color editing mode, use the context menu of any
 * color of the palette, or use the '+' button to add a new custom color.
 *
 * The chooser automatically remembers the last selection, as well
 * as custom colors.
 *
 * To create a `SitColorChooserWidget`, use [ctor@Sit.ColorChooserWidget.new].
 *
 * To change the initially selected color, use
 * [method@Sit.ColorChooser.set_rgba]. To get the selected color use
 * [method@Sit.ColorChooser.get_rgba].
 *
 * The `SitColorChooserWidget` is used in the [class@Sit.ColorChooserDialog]
 * to provide a dialog for selecting colors.
 *
 * # Actions
 *
 * `SitColorChooserWidget` defines a set of built-in actions:
 *
 * - `color.customize` activates the color editor for the given color.
 * - `color.select` emits the [signal@Sit.ColorChooser::color-activated] signal
 *   for the given color.
 *
 * # CSS names
 *
 * `SitColorChooserWidget` has a single CSS node with name colorchooser.
 *
 * Deprecated: 4.10: Direct use of `SitColorChooserWidget` is deprecated.
 */

typedef struct _SitColorChooserWidgetClass   SitColorChooserWidgetClass;

struct _SitColorChooserWidget
{
  SitWidget parent_instance;

  SitWidget *palette;
  SitWidget *editor;
  SitSizeGroup *size_group;

  SitWidget *custom_label;
  SitWidget *custom;

  SitWidget *button;
  SitColorSwatch *current;

  gboolean use_alpha;
  gboolean has_default_palette;

  GSettings *settings;

  int max_custom;
};

struct _SitColorChooserWidgetClass
{
  SitWidgetClass parent_class;
};

enum
{
  PROP_ZERO,
  PROP_RGBA,
  PROP_USE_ALPHA,
  PROP_SHOW_EDITOR
};

static void sit_color_chooser_widget_iface_init (SitColorChooserInterface *iface);

G_DEFINE_TYPE_WITH_CODE (SitColorChooserWidget, sit_color_chooser_widget, SIT_TYPE_WIDGET,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_COLOR_CHOOSER,
                                                sit_color_chooser_widget_iface_init))

static void
select_swatch (SitColorChooserWidget *cc,
               SitColorSwatch        *swatch)
{
  SitRGBA color;
  double red, green, blue, alpha;

  if (cc->current == swatch)
    return;

  if (cc->current != NULL)
    sit_widget_unset_state_flags (SIT_WIDGET (cc->current), SIT_STATE_FLAG_SELECTED);

  sit_widget_set_state_flags (SIT_WIDGET (swatch), SIT_STATE_FLAG_SELECTED, FALSE);
  cc->current = swatch;

  sit_color_swatch_get_rgba (swatch, &color);

  red = color.red;
  green = color.green;
  blue = color.blue;
  alpha = color.alpha;
  g_settings_set (cc->settings, "selected-color", "(bdddd)",
                  TRUE, red, green, blue, alpha);

  if (sit_widget_get_visible (SIT_WIDGET (cc->editor)))
    sit_color_chooser_set_rgba (SIT_COLOR_CHOOSER (cc->editor), &color);
  else
    g_object_notify (G_OBJECT (cc), "rgba");
}

static void
swatch_selected (SitColorSwatch        *swatch,
                 SitStateFlags          previous,
                 SitColorChooserWidget *cc)
{
  SitStateFlags flags;

  flags = sit_widget_get_state_flags (SIT_WIDGET (swatch));
  if ((flags & SIT_STATE_FLAG_SELECTED) != (previous & SIT_STATE_FLAG_SELECTED) &&
      (flags & SIT_STATE_FLAG_SELECTED) != 0)
    select_swatch (cc, swatch);
}

static void
connect_swatch_signals (SitWidget *p,
                        gpointer   data)
{
  g_signal_connect (p, "state-flags-changed", G_CALLBACK (swatch_selected), data);
}

static void
connect_button_signals (SitWidget *p,
                        gpointer   data)
{
//  g_signal_connect (p, "activate", G_CALLBACK (button_activate), data);
}

static void
save_custom_colors (SitColorChooserWidget *cc)
{
  GVariantBuilder builder;
  GVariant *variant;
  SitRGBA color;
  SitWidget *child;
  gboolean first;

  g_variant_builder_init (&builder, G_VARIANT_TYPE ("a(dddd)"));

  for (child = sit_widget_get_first_child (cc->custom), first = TRUE;
       child != NULL;
       child = sit_widget_get_next_sibling (child), first = FALSE)
    {
      if (first)
        continue;

      if (sit_color_swatch_get_rgba (SIT_COLOR_SWATCH (child), &color))
        {
          double red, green, blue, alpha;

          red = color.red;
          green = color.green;
          blue = color.blue;
          alpha = color.alpha;
          g_variant_builder_add (&builder, "(dddd)", red, green, blue, alpha);
        }
    }

  variant = g_variant_builder_end (&builder);
  g_settings_set_value (cc->settings, "custom-colors", variant);
}

static void
connect_custom_signals (SitWidget *p,
                        gpointer   data)
{
  connect_swatch_signals (p, data);
  g_signal_connect_swapped (p, "notify::rgba",
                            G_CALLBACK (save_custom_colors), data);
}

static void
sit_color_chooser_widget_set_use_alpha (SitColorChooserWidget *cc,
                                        gboolean               use_alpha)
{
  SitWidget *child;
  SitWidget *grid;

  if (cc->use_alpha == use_alpha)
    return;

  cc->use_alpha = use_alpha;
  sit_color_chooser_set_use_alpha (SIT_COLOR_CHOOSER (cc->editor), use_alpha);

  for (grid = sit_widget_get_first_child (cc->palette);
       grid != NULL;
       grid = sit_widget_get_next_sibling (grid))
    {
      for (child = sit_widget_get_first_child (grid);
           child != NULL;
           child = sit_widget_get_next_sibling (child))
        {
          if (SIT_IS_COLOR_SWATCH (child))
            sit_color_swatch_set_use_alpha (SIT_COLOR_SWATCH (child), use_alpha);
        }
    }

  sit_widget_queue_draw (SIT_WIDGET (cc));
  g_object_notify (G_OBJECT (cc), "use-alpha");
}

static void
sit_color_chooser_widget_set_show_editor (SitColorChooserWidget *cc,
                                          gboolean               show_editor)
{
  if (show_editor)
    {
      SitRGBA color = { 0.75, 0.25, 0.25, 1.0 };

      if (cc->current)
        sit_color_swatch_get_rgba (cc->current, &color);
      sit_color_chooser_set_rgba (SIT_COLOR_CHOOSER (cc->editor), &color);
    }

  sit_widget_set_visible (cc->editor, show_editor);
  sit_widget_set_visible (cc->palette, !show_editor);
  if (show_editor)
    sit_widget_grab_focus (cc->editor);
}

static void
update_from_editor (SitColorEditor        *editor,
                    GParamSpec            *pspec,
                    SitColorChooserWidget *widget)
{
  if (sit_widget_get_visible (SIT_WIDGET (editor)))
    g_object_notify (G_OBJECT (widget), "rgba");
}

/* UI construction {{{1 */

static void
remove_palette (SitColorChooserWidget *cc)
{
  GList *children, *l;
  SitWidget *widget;

  if (cc->current != NULL &&
      sit_widget_get_parent (SIT_WIDGET (cc->current)) != cc->custom)
    cc->current = NULL;

  children = NULL;
  for (widget = sit_widget_get_first_child (cc->palette);
       widget != NULL;
       widget = sit_widget_get_next_sibling (widget))
    children = g_list_prepend (children, widget);

  for (l = children; l; l = l->next)
    {
      widget = l->data;
      if (widget == cc->custom_label || widget == cc->custom)
        continue;
      sit_box_remove (SIT_BOX (cc->palette), widget);
    }
  g_list_free (children);
}

static guint
scale_round (double value,
             double scale)
{
  value = floor (value * scale + 0.5);
  value = MAX (value, 0);
  value = MIN (value, scale);
  return (guint)value;
}

char *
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

static void
add_palette (SitColorChooserWidget  *cc,
             SitOrientation          orientation,
             int                     colors_per_line,
             int                     n_colors,
             SitRGBA                *colors,
             const char            **names)
{
  SitWidget *grid;
  SitWidget *p;
  int line, pos;
  int i;
  int left, right;

  if (colors == NULL)
    {
      remove_palette (cc);
      return;
    }

  grid = sit_grid_new ();
  sit_widget_set_margin_bottom (grid, 12);
  sit_grid_set_row_spacing (SIT_GRID (grid), 2);
  sit_grid_set_column_spacing (SIT_GRID (grid), 4);
  sit_box_append (SIT_BOX (cc->palette), grid);

  left = 0;
  right = colors_per_line - 1;
  if (sit_widget_get_direction (SIT_WIDGET (cc)) == SIT_TEXT_DIR_RTL)
    {
      i = left;
      left = right;
      right = i;
    }

  for (i = 0; i < n_colors; i++)
    {
      p = sit_color_swatch_new ();
      if (names)
        {
          sit_accessible_update_property (SIT_ACCESSIBLE (p),
                                          SIT_ACCESSIBLE_PROPERTY_LABEL,
                                          g_dpgettext2 (GETTEXT_PACKAGE, "Color name", names[i]),
                                          -1);
        }
      else
        {
          char *name;
          char *text;

          name = accessible_color_name (&colors[i]);
          text = g_strdup_printf (_("Color: %s"), name);
          sit_accessible_update_property (SIT_ACCESSIBLE (p),
                                          SIT_ACCESSIBLE_PROPERTY_LABEL, text,
                                          -1);
          g_free (name);
          g_free (text);
        }
      sit_color_swatch_set_rgba (SIT_COLOR_SWATCH (p), &colors[i]);
      connect_swatch_signals (p, cc);

      line = i / colors_per_line;
      pos = i % colors_per_line;

      if (orientation == SIT_ORIENTATION_HORIZONTAL)
        {
          if (pos == left)
            sit_widget_add_css_class (p, "left");
          else if (pos == right)
            sit_widget_add_css_class (p, "right");

          sit_grid_attach (SIT_GRID (grid), p, pos, line, 1, 1);
        }
      else
        {
          if (pos == 0)
            sit_widget_add_css_class (p, "top");
          else if (pos == colors_per_line - 1)
            sit_widget_add_css_class (p, "bottom");

          sit_grid_attach (SIT_GRID (grid), p, line, pos, 1, 1);
       }
    }

  if (orientation == SIT_ORIENTATION_HORIZONTAL)
    cc->max_custom = MAX (cc->max_custom, colors_per_line);
  else
    cc->max_custom = MAX (cc->max_custom, n_colors / colors_per_line);
}

static void
remove_default_palette (SitColorChooserWidget *cc)
{
  if (!cc->has_default_palette)
    return;

  remove_palette (cc);
  cc->has_default_palette = FALSE;
  cc->max_custom = 0;
}

static void
add_default_palette (SitColorChooserWidget *cc)
{
  SitRGBA colors[9*5] = {
    SIT_RGBA("99c1f1"), SIT_RGBA("62a0ea"), SIT_RGBA("3584e4"), SIT_RGBA("1c71d8"), SIT_RGBA("1a5fb4"), /* Blue */
    SIT_RGBA("8ff0a4"), SIT_RGBA("57e389"), SIT_RGBA("33d17a"), SIT_RGBA("2ec27e"), SIT_RGBA("26a269"), /* Green */
    SIT_RGBA("f9f06b"), SIT_RGBA("f8e45c"), SIT_RGBA("f6d32d"), SIT_RGBA("f5c211"), SIT_RGBA("e5a50a"), /* Yellow */
    SIT_RGBA("ffbe6f"), SIT_RGBA("ffa348"), SIT_RGBA("ff7800"), SIT_RGBA("e66100"), SIT_RGBA("c64600"), /* Orange */
    SIT_RGBA("f66151"), SIT_RGBA("ed333b"), SIT_RGBA("e01b24"), SIT_RGBA("c01c28"), SIT_RGBA("a51d2d"), /* Red */
    SIT_RGBA("dc8add"), SIT_RGBA("c061cb"), SIT_RGBA("9141ac"), SIT_RGBA("813d9c"), SIT_RGBA("613583"), /* Purple */
    SIT_RGBA("cdab8f"), SIT_RGBA("b5835a"), SIT_RGBA("986a44"), SIT_RGBA("865e3c"), SIT_RGBA("63452c"), /* Brown */
    SIT_RGBA("ffffff"), SIT_RGBA("f6f5f4"), SIT_RGBA("deddda"), SIT_RGBA("c0bfbc"), SIT_RGBA("9a9996"), /* Light */
    SIT_RGBA("77767b"), SIT_RGBA("5e5c64"), SIT_RGBA("3d3846"), SIT_RGBA("241f31"), SIT_RGBA("000000")  /* Dark */
  };
  const char *color_names[] = {
    NC_("Color name", "Very Light Blue"),
    NC_("Color name", "Light Blue"),
    NC_("Color name", "Blue"),
    NC_("Color name", "Dark Blue"),
    NC_("Color name", "Very Dark Blue"),
    NC_("Color name", "Very Light Green"),
    NC_("Color name", "Light Green"),
    NC_("Color name", "Green"),
    NC_("Color name", "Dark Green"),
    NC_("Color name", "Very Dark Green"),
    NC_("Color name", "Very Light Yellow"),
    NC_("Color name", "Light Yellow"),
    NC_("Color name", "Yellow"),
    NC_("Color name", "Dark Yellow"),
    NC_("Color name", "Very Dark Yellow"),
    NC_("Color name", "Very Light Orange"),
    NC_("Color name", "Light Orange"),
    NC_("Color name", "Orange"),
    NC_("Color name", "Dark Orange"),
    NC_("Color name", "Very Dark Orange"),
    NC_("Color name", "Very Light Red"),
    NC_("Color name", "Light Red"),
    NC_("Color name", "Red"),
    NC_("Color name", "Dark Red"),
    NC_("Color name", "Very Dark Red"),
    NC_("Color name", "Very Light Purple"),
    NC_("Color name", "Light Purple"),
    NC_("Color name", "Purple"),
    NC_("Color name", "Dark Purple"),
    NC_("Color name", "Very Dark Purple"),
    NC_("Color name", "Very Light Brown"),
    NC_("Color name", "Light Brown"),
    NC_("Color name", "Brown"),
    NC_("Color name", "Dark Brown"),
    NC_("Color name", "Very Dark Brown"),
    NC_("Color name", "White"),
    NC_("Color name", "Light Gray 1"),
    NC_("Color name", "Light Gray 2"),
    NC_("Color name", "Light Gray 3"),
    NC_("Color name", "Light Gray 4"),
    NC_("Color name", "Dark Gray 1"),
    NC_("Color name", "Dark Gray 2"),
    NC_("Color name", "Dark Gray 3"),
    NC_("Color name", "Dark Gray 4"),
    NC_("Color name", "Black"),
  };

  add_palette (cc, SIT_ORIENTATION_VERTICAL, 5, 9*5, colors, color_names);

  cc->has_default_palette = TRUE;
}

static void
sit_color_chooser_widget_activate_color_customize (SitWidget  *widget,
                                                   const char *name,
                                                   GVariant   *parameter)
{
  SitColorChooserWidget *cc = SIT_COLOR_CHOOSER_WIDGET (widget);
  double red, green, blue, alpha;
  SitRGBA color;

  g_variant_get (parameter, "(dddd)", &red, &green, &blue, &alpha);
  color.red = red;
  color.green = green;
  color.blue = blue;
  color.alpha = alpha;

  sit_color_chooser_set_rgba (SIT_COLOR_CHOOSER (cc->editor), &color);

  sit_widget_set_visible (cc->palette, FALSE);
  sit_widget_set_visible (cc->editor, TRUE);
  sit_widget_grab_focus (cc->editor);
  g_object_notify (G_OBJECT (cc), "show-editor");
}

static void
sit_color_chooser_widget_activate_color_select (SitWidget  *widget,
                                                const char *name,
                                                GVariant   *parameter)
{
  SitColorChooserWidget *cc = SIT_COLOR_CHOOSER_WIDGET (widget);
  SitRGBA color;
  double red, green, blue, alpha;

  g_variant_get (parameter, "(dddd)", &red, &green, &blue, &alpha);
  color.red = red;
  color.green = green;
  color.blue = blue;
  color.alpha = alpha;

  _sit_color_chooser_color_activated (SIT_COLOR_CHOOSER (cc), &color);
}

static void
sit_color_chooser_widget_init (SitColorChooserWidget *cc)
{
  SitWidget *box;
  SitWidget *p;
  SitWidget *button;
  SitWidget *label;
  int i;
  double color[4];
  SitRGBA rgba;
  GVariant *variant;
  GVariantIter iter;
  gboolean selected;
  char *name;
  char *text;

  cc->use_alpha = TRUE;

  cc->palette = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_widget_set_parent (cc->palette, SIT_WIDGET (cc));

  add_default_palette (cc);

  /* translators: label for the custom section in the color chooser */
  cc->custom_label = label = sit_label_new (_("Custom"));
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_box_append (SIT_BOX (cc->palette), label);

  cc->custom = box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 4);
  g_object_set (box, "margin-top", 12, NULL);
  sit_box_append (SIT_BOX (cc->palette), box);

  cc->button = button = sit_color_swatch_new ();
  sit_widget_set_name (button, "add-color-button");
  connect_button_signals (button, cc);
  sit_color_swatch_set_icon (SIT_COLOR_SWATCH (button), "list-add-symbolic");
  sit_color_swatch_set_selectable (SIT_COLOR_SWATCH (button), FALSE);
  sit_accessible_update_property (SIT_ACCESSIBLE (button),
                                  SIT_ACCESSIBLE_PROPERTY_LABEL, _("Add Color"),
                                  -1);
  sit_box_append (SIT_BOX (box), button);

  cc->settings = g_settings_new ("org.sinty.sit.Settings.ColorChooser");
  variant = g_settings_get_value (cc->settings, I_("custom-colors"));
  g_variant_iter_init (&iter, variant);
  i = 0;
  p = NULL;
  while (g_variant_iter_loop (&iter, "(dddd)", &color[0], &color[1], &color[2], &color[3]))
    {
      i++;
      p = sit_color_swatch_new ();

      rgba.red = color[0];
      rgba.green = color[1];
      rgba.blue = color[2];
      rgba.alpha = color[3];

      sit_color_swatch_set_rgba (SIT_COLOR_SWATCH (p), &rgba);

      name = accessible_color_name (&rgba);
      text = g_strdup_printf (_("Custom color %d: %s"), i, name);
      sit_accessible_update_property (SIT_ACCESSIBLE (p),
                                      SIT_ACCESSIBLE_PROPERTY_LABEL, text,
                                      -1);
      g_free (name);
      g_free (text);

      sit_color_swatch_set_can_drop (SIT_COLOR_SWATCH (p), TRUE);
      connect_custom_signals (p, cc);
      sit_box_append (SIT_BOX (box), p);

      if (i == 8)
        break;
    }
  g_variant_unref (variant);

  cc->editor = sit_color_editor_new ();
  sit_widget_set_halign (cc->editor, SIT_ALIGN_CENTER);
  sit_widget_set_hexpand (cc->editor, TRUE);
  g_signal_connect (cc->editor, "notify::rgba",
                    G_CALLBACK (update_from_editor), cc);

  sit_widget_set_parent (cc->editor, SIT_WIDGET (cc));

  g_settings_get (cc->settings, I_("selected-color"), "(bdddd)",
                  &selected,
                  &color[0], &color[1], &color[2], &color[3]);
  if (selected)
    {
      rgba.red = color[0];
      rgba.green = color[1];
      rgba.blue = color[2];
      rgba.alpha = color[3];
      sit_color_chooser_set_rgba (SIT_COLOR_CHOOSER (cc), &rgba);
    }

  sit_widget_set_visible (SIT_WIDGET (cc->editor), FALSE);
}

/* GObject implementation {{{1 */

static void
sit_color_chooser_widget_get_property (GObject    *object,
                                       guint       prop_id,
                                       GValue     *value,
                                       GParamSpec *pspec)
{
  SitColorChooserWidget *cc = SIT_COLOR_CHOOSER_WIDGET (object);

  switch (prop_id)
    {
    case PROP_RGBA:
      {
        SitRGBA color;

        sit_color_chooser_get_rgba (SIT_COLOR_CHOOSER (cc), &color);
        g_value_set_boxed (value, &color);
      }
      break;
    case PROP_USE_ALPHA:
      g_value_set_boolean (value, cc->use_alpha);
      break;
    case PROP_SHOW_EDITOR:
      g_value_set_boolean (value, sit_widget_get_visible (cc->editor));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_color_chooser_widget_set_property (GObject      *object,
                                       guint         prop_id,
                                       const GValue *value,
                                       GParamSpec   *pspec)
{
  SitColorChooserWidget *cc = SIT_COLOR_CHOOSER_WIDGET (object);

  switch (prop_id)
    {
    case PROP_RGBA:
      sit_color_chooser_set_rgba (SIT_COLOR_CHOOSER (cc),
                                  g_value_get_boxed (value));
      break;
    case PROP_USE_ALPHA:
      sit_color_chooser_widget_set_use_alpha (cc,
                                              g_value_get_boolean (value));
      break;
    case PROP_SHOW_EDITOR:
      sit_color_chooser_widget_set_show_editor (cc,
                                                g_value_get_boolean (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_color_chooser_widget_finalize (GObject *object)
{
  SitColorChooserWidget *cc = SIT_COLOR_CHOOSER_WIDGET (object);

  g_object_unref (cc->settings);

  sit_widget_unparent (cc->editor);
  sit_widget_unparent (cc->palette);

  G_OBJECT_CLASS (sit_color_chooser_widget_parent_class)->finalize (object);
}

static void
sit_color_chooser_widget_class_init (SitColorChooserWidgetClass *class)
{
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);
  GObjectClass *object_class = G_OBJECT_CLASS (class);

  object_class->get_property = sit_color_chooser_widget_get_property;
  object_class->set_property = sit_color_chooser_widget_set_property;
  object_class->finalize = sit_color_chooser_widget_finalize;

  widget_class->grab_focus = sit_widget_grab_focus_child;
  widget_class->focus = sit_widget_focus_child;

  g_object_class_override_property (object_class, PROP_RGBA, "rgba");
  g_object_class_override_property (object_class, PROP_USE_ALPHA, "use-alpha");

  /**
   * SitColorChooserWidget:show-editor:
   *
   * %TRUE when the color chooser is showing the single-color editor.
   *
   * It can be set to switch the color chooser into single-color editing mode.
   */
  g_object_class_install_property (object_class, PROP_SHOW_EDITOR,
      g_param_spec_boolean ("show-editor", NULL, NULL,
                            FALSE, SIT_PARAM_READWRITE));

  sit_widget_class_set_css_name (widget_class, I_("colorchooser"));
  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BOX_LAYOUT);

  /**
   * SitColorChooserWidget|color.select:
   * @red: the red value, between 0 and 1
   * @green: the green value, between 0 and 1
   * @blue: the blue value, between 0 and 1
   * @alpha: the alpha value, between 0 and 1
   *
   * Emits the [signal@Sit.ColorChooser::color-activated] signal for
   * the given color.
   */
  sit_widget_class_install_action (widget_class, "color.select", "(dddd)",
                                   sit_color_chooser_widget_activate_color_select);

  /**
   * SitColorChooserWidget|color.customize:
   * @red: the red value, between 0 and 1
   * @green: the green value, between 0 and 1
   * @blue: the blue value, between 0 and 1
   * @alpha: the alpha value, between 0 and 1
   *
   * Activates the color editor for the given color.
   */
  sit_widget_class_install_action (widget_class, "color.customize", "(dddd)",
                                   sit_color_chooser_widget_activate_color_customize);
}

/* SitColorChooser implementation {{{1 */

static void
sit_color_chooser_widget_get_rgba (SitColorChooser *chooser,
                                   SitRGBA         *color)
{
  SitColorChooserWidget *cc = SIT_COLOR_CHOOSER_WIDGET (chooser);

  if (sit_widget_get_visible (cc->editor))
    sit_color_chooser_get_rgba (SIT_COLOR_CHOOSER (cc->editor), color);
  else if (cc->current)
    sit_color_swatch_get_rgba (cc->current, color);
  else
    {
      color->red = 1.0;
      color->green = 1.0;
      color->blue = 1.0;
      color->alpha = 1.0;
    }

  if (!cc->use_alpha)
    color->alpha = 1.0;
}

static void
add_custom_color (SitColorChooserWidget *cc,
                  const SitRGBA         *color)
{
  SitWidget *widget;
  SitWidget *p;
  int n;

  n = 0;
  for (widget = sit_widget_get_first_child (cc->custom);
       widget != NULL;
       widget = sit_widget_get_next_sibling (widget))
    n++;

  while (n >= cc->max_custom)
    {
      SitWidget *last = sit_widget_get_last_child (cc->custom);

      if (last == (SitWidget *)cc->current)
        cc->current = NULL;

      sit_box_remove (SIT_BOX (cc->custom), last);
      n--;
    }

  p = sit_color_swatch_new ();
  sit_color_swatch_set_rgba (SIT_COLOR_SWATCH (p), color);
  sit_color_swatch_set_can_drop (SIT_COLOR_SWATCH (p), TRUE);
  connect_custom_signals (p, cc);

  sit_box_insert_child_after (SIT_BOX (cc->custom), p, sit_widget_get_first_child (cc->custom));

  select_swatch (cc, SIT_COLOR_SWATCH (p));
  save_custom_colors (cc);
}

static void
sit_color_chooser_widget_set_rgba (SitColorChooser *chooser,
                                   const SitRGBA   *color)
{
  SitColorChooserWidget *cc = SIT_COLOR_CHOOSER_WIDGET (chooser);
  SitWidget *swatch;
  SitWidget *w;

  SitRGBA c;

  for (w = sit_widget_get_first_child (cc->palette);
       w != NULL;
       w = sit_widget_get_next_sibling (w))
    {
      if (!SIT_IS_GRID (w) && !SIT_IS_BOX (w))
        continue;

      for (swatch = sit_widget_get_first_child (w);
           swatch != NULL;
           swatch = sit_widget_get_next_sibling (swatch))
        {
          sit_color_swatch_get_rgba (SIT_COLOR_SWATCH (swatch), &c);
          if (!cc->use_alpha)
            c.alpha = color->alpha;
          if (sit_rgba_equal (color, &c))
            {
              select_swatch (cc, SIT_COLOR_SWATCH (swatch));
              return;
            }
        }
    }

  add_custom_color (cc, color);
}

static void
sit_color_chooser_widget_add_palette (SitColorChooser *chooser,
                                      SitOrientation   orientation,
                                      int              colors_per_line,
                                      int              n_colors,
                                      SitRGBA         *colors)
{
  SitColorChooserWidget *cc = SIT_COLOR_CHOOSER_WIDGET (chooser);

  remove_default_palette (cc);
  add_palette (cc, orientation, colors_per_line, n_colors, colors, NULL);

  sit_box_reorder_child_after (SIT_BOX (cc->palette), cc->custom_label, sit_widget_get_last_child (cc->palette));
  sit_box_reorder_child_after (SIT_BOX (cc->palette), cc->custom, cc->custom_label);
}

static void
sit_color_chooser_widget_iface_init (SitColorChooserInterface *iface)
{
  iface->get_rgba = sit_color_chooser_widget_get_rgba;
  iface->set_rgba = sit_color_chooser_widget_set_rgba;
  iface->add_palette = sit_color_chooser_widget_add_palette;
}
 
 /* Public API {{{1 */

/**
 * sit_color_chooser_widget_new:
 *
 * Creates a new `SitColorChooserWidget`.
 *
 * Returns: a new `SitColorChooserWidget`
 */
SitWidget *
sit_color_chooser_widget_new (void)
{
  return g_object_new (SIT_TYPE_COLOR_CHOOSER_WIDGET, NULL);
}

/* vim:set foldmethod=marker: */
