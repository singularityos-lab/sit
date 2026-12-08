/* GTK - The GIMP Toolkit
 *
 * Copyright (C) 2012, Red Hat, Inc.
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

#include "sitcolorchooser.h"
#include "sitcolorchooserprivate.h"
#include "sittypebuiltins.h"
#include "sitprivate.h"
#include "sit/render/sitrendersnapshot.h"
#include "sit/display/sitrgbaprivate.h"

/**
 * SitColorChooser:
 *
 * `SitColorChooser` is an interface that is implemented by widgets
 * for choosing colors.
 *
 * Depending on the situation, colors may be allowed to have alpha (translucency).
 *
 * In SIT, the main widgets that implement this interface are
 * [class@Sit.ColorChooserWidget], [class@Sit.ColorChooserDialog] and
 * [class@Sit.ColorButton].
 *
 * Deprecated: 4.10: Use [class@Sit.ColorDialog] and [class@Sit.ColorDialogButton]
 *   instead of widgets implementing `SitColorChooser`
 */

enum
{
  COLOR_ACTIVATED,
  LAST_SIGNAL
};

static guint signals[LAST_SIGNAL];

G_DEFINE_INTERFACE (SitColorChooser, sit_color_chooser, G_TYPE_OBJECT);

static void
sit_color_chooser_default_init (SitColorChooserInterface *iface)
{
  /**
   * SitColorChooser:rgba:
   *
   * The currently selected color, as a `SitRGBA` struct.
   *
   * The property can be set to change the current selection
   * programmatically.
   *
   * Deprecated: 4.10: Use [class@Sit.ColorDialog] and [class@Sit.ColorDialogButton]
   *   instead of widgets implementing `SitColorChooser`
   */
  g_object_interface_install_property (iface,
      g_param_spec_boxed ("rgba", NULL, NULL,
                          SIT_TYPE_RGBA,
                          SIT_PARAM_READWRITE));

  /**
   * SitColorChooser:use-alpha:
   *
   * Whether colors may have alpha (translucency).
   *
   * When ::use-alpha is %FALSE, the `SitRGBA` struct obtained
   * via the [property@Sit.ColorChooser:rgba] property will be
   * forced to have alpha == 1.
   *
   * Implementations are expected to show alpha by rendering the color
   * over a non-uniform background (like a checkerboard pattern).
   *
   * Deprecated: 4.10: Use [class@Sit.ColorDialog] and [class@Sit.ColorDialogButton]
   *   instead of widgets implementing `SitColorChooser`
   */
  g_object_interface_install_property (iface,
      g_param_spec_boolean ("use-alpha", NULL, NULL,
                            TRUE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitColorChooser::color-activated:
   * @chooser: the object which received the signal
   * @color: the color
   *
   * Emitted when a color is activated from the color chooser.
   *
   * This usually happens when the user clicks a color swatch,
   * or a color is selected and the user presses one of the keys
   * Space, Shift+Space, Return or Enter.
   *
   * Deprecated: 4.10: Use [class@Sit.ColorDialog] and [class@Sit.ColorDialogButton]
   *   instead of widgets implementing `SitColorChooser`
   */
  signals[COLOR_ACTIVATED] =
    g_signal_new (I_("color-activated"),
                  SIT_TYPE_COLOR_CHOOSER,
                  G_SIGNAL_RUN_FIRST,
                  G_STRUCT_OFFSET (SitColorChooserInterface, color_activated),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE,
                  1, SIT_TYPE_RGBA);
}

void
_sit_color_chooser_color_activated (SitColorChooser *chooser,
                                    const SitRGBA   *color)
{
  g_signal_emit (chooser, signals[COLOR_ACTIVATED], 0, color);
}

/**
 * sit_color_chooser_get_rgba:
 * @chooser: a `SitColorChooser`
 * @color: (out): a `SitRGBA` to fill in with the current color
 *
 * Gets the currently-selected color.
 *
 * Deprecated: 4.10: Use [class@Sit.ColorDialog] instead
 */
void
sit_color_chooser_get_rgba (SitColorChooser *chooser,
                            SitRGBA         *color)
{
  g_return_if_fail (SIT_IS_COLOR_CHOOSER (chooser));

  SIT_COLOR_CHOOSER_GET_IFACE (chooser)->get_rgba (chooser, color);
}

/**
 * sit_color_chooser_set_rgba:
 * @chooser: a `SitColorChooser`
 * @color: the new color
 *
 * Sets the color.
 *
 * Deprecated: 4.10: Use [class@Sit.ColorDialog] instead
 */
void
sit_color_chooser_set_rgba (SitColorChooser *chooser,
                            const SitRGBA   *color)
{
  g_return_if_fail (SIT_IS_COLOR_CHOOSER (chooser));
  g_return_if_fail (color != NULL);

  SIT_COLOR_CHOOSER_GET_IFACE (chooser)->set_rgba (chooser, color);
}

/**
 * sit_color_chooser_get_use_alpha:
 * @chooser: a `SitColorChooser`
 *
 * Returns whether the color chooser shows the alpha channel.
 *
 * Returns: %TRUE if the color chooser uses the alpha channel,
 *   %FALSE if not
 *
 * Deprecated: 4.10: Use [class@Sit.ColorDialog] instead
 */
gboolean
sit_color_chooser_get_use_alpha (SitColorChooser *chooser)
{
  gboolean use_alpha;

  g_return_val_if_fail (SIT_IS_COLOR_CHOOSER (chooser), TRUE);

  g_object_get (chooser, "use-alpha", &use_alpha, NULL);

  return use_alpha;
}

/**
 * sit_color_chooser_set_use_alpha:
 * @chooser: a `SitColorChooser`
 * @use_alpha: %TRUE if color chooser should use alpha channel, %FALSE if not
 *
 * Sets whether or not the color chooser should use the alpha channel.
 *
 * Deprecated: 4.10: Use [class@Sit.ColorDialog] instead
 */
void
sit_color_chooser_set_use_alpha (SitColorChooser *chooser,
                                 gboolean         use_alpha)
{

  g_return_if_fail (SIT_IS_COLOR_CHOOSER (chooser));

  g_object_set (chooser, "use-alpha", use_alpha, NULL);
}

/**
 * sit_color_chooser_add_palette:
 * @chooser: a `SitColorChooser`
 * @orientation: %SIT_ORIENTATION_HORIZONTAL if the palette should
 *   be displayed in rows, %SIT_ORIENTATION_VERTICAL for columns
 * @colors_per_line: the number of colors to show in each row/column
 * @n_colors: the total number of elements in @colors
 * @colors: (nullable) (array length=n_colors): the colors of the palette
 *
 * Adds a palette to the color chooser.
 *
 * If @orientation is horizontal, the colors are grouped in rows,
 * with @colors_per_line colors in each row. If @horizontal is %FALSE,
 * the colors are grouped in columns instead.
 *
 * The default color palette of [class@Sit.ColorChooserWidget] has
 * 45 colors, organized in columns of 5 colors (this includes some
 * grays).
 *
 * The layout of the color chooser widget works best when the
 * palettes have 9-10 columns.
 *
 * Calling this function for the first time has the side effect
 * of removing the default color palette from the color chooser.
 *
 * If @colors is %NULL, removes all previously added palettes.
 *
 * Deprecated: 4.10: Use [class@Sit.ColorDialog] instead
 */
void
sit_color_chooser_add_palette (SitColorChooser *chooser,
                               SitOrientation   orientation,
                               int              colors_per_line,
                               int              n_colors,
                               SitRGBA         *colors)
{
  g_return_if_fail (SIT_IS_COLOR_CHOOSER (chooser));

  if (SIT_COLOR_CHOOSER_GET_IFACE (chooser)->add_palette)
    SIT_COLOR_CHOOSER_GET_IFACE (chooser)->add_palette (chooser, orientation, colors_per_line, n_colors, colors);
}

void
_sit_color_chooser_snapshot_checkered_pattern (SitSnapshot *snapshot,
                                               int          width,
                                               int          height)
{
  const SitRGBA color1 = SIT_RGBA("A8A8A8");
  const SitRGBA color2 = SIT_RGBA("545454");

  sit_snapshot_push_repeat (snapshot, &GRAPHENE_RECT_INIT (0, 0, width, height), NULL);
  sit_snapshot_append_color (snapshot, &color1, &GRAPHENE_RECT_INIT (0,  0,  10, 10));
  sit_snapshot_append_color (snapshot, &color2, &GRAPHENE_RECT_INIT (10, 0,  10, 10));
  sit_snapshot_append_color (snapshot, &color2, &GRAPHENE_RECT_INIT (0,  10, 10, 10));
  sit_snapshot_append_color (snapshot, &color1, &GRAPHENE_RECT_INIT (10, 10, 10, 10));
  sit_snapshot_pop (snapshot);
}
