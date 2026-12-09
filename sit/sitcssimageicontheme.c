/*
 * Copyright © 2012 Red Hat Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#include "config.h"

#include "sitcssimageiconthemeprivate.h"

#include <math.h>

#include "sit/css/sitcssserializerprivate.h"
#include "sitsettingsprivate.h"
#include "sit/render/sitrendersnapshot.h"
#include "sitstyleproviderprivate.h"
#include "sit/render/sitsymbolicpaintable.h"
#include "siticonthemeprivate.h"
#include "sitcsscolorvalueprivate.h"
#include "sitcsspalettevalueprivate.h"

G_DEFINE_TYPE (SitCssImageIconTheme, _sit_css_image_icon_theme, SIT_TYPE_CSS_IMAGE)

static double
sit_css_image_icon_theme_get_aspect_ratio (SitCssImage *image)
{
  /* icon theme icons only take a single size when requesting, so we insist on being square */
  return 1.0;
}

static void
sit_css_image_icon_theme_snapshot (SitCssImage *image,
                                   SitSnapshot *snapshot,
                                   double       width,
                                   double       height)
{
  SitCssImageIconTheme *icon_theme = SIT_CSS_IMAGE_ICON_THEME (image);
  SitIconPaintable *icon;
  double icon_width, icon_height;
  int size;
  double x, y;
  SitRGBA colors[4];

  size = floor (MIN (width, height));
  if (size <= 0)
    return;

  if (size == icon_theme->cached_size &&
      icon_theme->cached_icon != NULL)
    {
      icon = icon_theme->cached_icon;
    }
  else
    {
      icon = sit_icon_theme_lookup_icon (icon_theme->icon_theme,
                                         icon_theme->name,
                                         NULL,
                                         size,
                                         icon_theme->scale,
                                         SIT_TEXT_DIR_NONE,
                                         0);

      g_assert (icon != NULL);

      g_clear_object (&icon_theme->cached_icon);

      icon_theme->cached_size = size;
      icon_theme->cached_icon = icon;
    }

  icon_width = (double) MIN (sit_paintable_get_intrinsic_width (SIT_PAINTABLE (icon)), width);
  icon_height = (double) MIN (sit_paintable_get_intrinsic_height (SIT_PAINTABLE (icon)), height);

  x = (width - icon_width) / 2;
  y = (height - icon_height) / 2;

  if (x != 0 || y != 0)
    {
      sit_snapshot_save (snapshot);
      sit_snapshot_translate (snapshot, &GRAPHENE_POINT_INIT (x, y));
    }

  for (guint i = 0; i < 4; i++)
    colors[i] = *sit_css_color_value_get_rgba (icon_theme->colors[i]);

  sit_symbolic_paintable_snapshot_symbolic (SIT_SYMBOLIC_PAINTABLE (icon),
                                            snapshot,
                                            icon_width,
                                            icon_height,
                                            colors,
                                            G_N_ELEMENTS (icon_theme->colors));
  if (x != 0 || y != 0)
    sit_snapshot_restore (snapshot);
}

static guint
sit_css_image_icon_theme_parse_arg (SitCssParser *parser,
                                    guint         arg,
                                    gpointer      data)
{
  SitCssImageIconTheme *icon_theme = data;

  icon_theme->name = sit_css_parser_consume_string (parser);
  if (icon_theme->name == NULL)
    return 0;

  return 1;
}

static gboolean
sit_css_image_icon_theme_parse (SitCssImage  *image,
                                SitCssParser *parser)
{
  if (!sit_css_parser_has_function (parser, "-sit-icontheme"))
    {
      sit_css_parser_error_syntax (parser, "Expected '-sit-icontheme('");
      return FALSE;
    }

  return sit_css_parser_consume_function (parser, 1, 1, sit_css_image_icon_theme_parse_arg, image);
}

static void
sit_css_image_icon_theme_print (SitCssImage *image,
                                GString     *string)
{
  SitCssImageIconTheme *icon_theme = SIT_CSS_IMAGE_ICON_THEME (image);

  g_string_append (string, "-sit-icontheme(");
  sit_css_print_string (string, icon_theme->name, FALSE);
  g_string_append (string, ")");
}

static SitCssImage *
sit_css_image_icon_theme_compute (SitCssImage          *image,
                                  guint                 property_id,
                                  SitCssComputeContext *context)
{
  SitCssImageIconTheme *icon_theme = SIT_CSS_IMAGE_ICON_THEME (image);
  SitCssImageIconTheme *copy;
  SitSettings *settings;
  SitDisplay *display;
  const char *names[4] = { NULL, "success", "warning", "error" };

  copy = g_object_new (SIT_TYPE_CSS_IMAGE_ICON_THEME, NULL);
  copy->name = g_strdup (icon_theme->name);
  settings = sit_style_provider_get_settings (context->provider);
  display = _sit_settings_get_display (settings);
  copy->icon_theme = sit_icon_theme_get_for_display (display);
  copy->serial = sit_icon_theme_get_serial (copy->icon_theme);
  copy->scale = sit_style_provider_get_scale (context->provider);

  for (guint i = 0; i < 4; i++)
    {
      SitCssValue *color = NULL;

      if (names[i])
        color = sit_css_palette_value_get_color (context->style->core->icon_palette, names[i]);
      if (color)
        copy->colors[i] = sit_css_value_ref (color);
      else
        copy->colors[i] = sit_css_value_ref (context->style->core->color);
    }

  return SIT_CSS_IMAGE (copy);
}

static gboolean
sit_css_image_icon_theme_equal (SitCssImage *image1,
                                SitCssImage *image2)
{
  SitCssImageIconTheme *icon_theme1 = (SitCssImageIconTheme *) image1;
  SitCssImageIconTheme *icon_theme2 = (SitCssImageIconTheme *) image2;

  return icon_theme1->serial == icon_theme2->serial &&
         icon_theme1->icon_theme == icon_theme2->icon_theme &&
         g_str_equal (icon_theme1->name, icon_theme2->name);
}

static void
sit_css_image_icon_theme_dispose (GObject *object)
{
  SitCssImageIconTheme *icon_theme = SIT_CSS_IMAGE_ICON_THEME (object);

  g_free (icon_theme->name);
  icon_theme->name = NULL;

  g_clear_object (&icon_theme->cached_icon);
  g_clear_pointer (&icon_theme->colors[0], sit_css_value_unref);
  g_clear_pointer (&icon_theme->colors[1], sit_css_value_unref);
  g_clear_pointer (&icon_theme->colors[2], sit_css_value_unref);
  g_clear_pointer (&icon_theme->colors[3], sit_css_value_unref);

  G_OBJECT_CLASS (_sit_css_image_icon_theme_parent_class)->dispose (object);
}

static gboolean
sit_css_image_icon_theme_contains_current_color (SitCssImage *image)
{
  SitCssImageIconTheme *icon_theme = SIT_CSS_IMAGE_ICON_THEME (image);

  for (guint i = 0; i < 4; i++)
    {
      if (!icon_theme->colors[i] ||
          sit_css_value_contains_current_color (icon_theme->colors[i]))
        return TRUE;
    }

  return FALSE;
}

static SitCssImage *
sit_css_image_icon_theme_resolve (SitCssImage          *image,
                                  SitCssComputeContext *context,
                                  SitCssValue          *current)
{
  SitCssImageIconTheme *icon_theme = SIT_CSS_IMAGE_ICON_THEME (image);
  SitCssImageIconTheme *copy;

  if (!sit_css_image_icon_theme_contains_current_color (image))
    return g_object_ref (image);

  copy = g_object_new (SIT_TYPE_CSS_IMAGE_ICON_THEME, NULL);
  copy->name = g_strdup (icon_theme->name);
  copy->icon_theme = icon_theme->icon_theme;
  copy->serial = icon_theme->serial;
  copy->scale = icon_theme->scale;

  for (guint i = 0; i < 4; i++)
    copy->colors[i] = sit_css_value_resolve (icon_theme->colors[i], context, current);

  return SIT_CSS_IMAGE (copy);
}

static void
_sit_css_image_icon_theme_class_init (SitCssImageIconThemeClass *klass)
{
  SitCssImageClass *image_class = SIT_CSS_IMAGE_CLASS (klass);
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  image_class->get_aspect_ratio = sit_css_image_icon_theme_get_aspect_ratio;
  image_class->snapshot = sit_css_image_icon_theme_snapshot;
  image_class->parse = sit_css_image_icon_theme_parse;
  image_class->print = sit_css_image_icon_theme_print;
  image_class->compute = sit_css_image_icon_theme_compute;
  image_class->equal = sit_css_image_icon_theme_equal;
  image_class->contains_current_color = sit_css_image_icon_theme_contains_current_color;
  image_class->resolve = sit_css_image_icon_theme_resolve;
  object_class->dispose = sit_css_image_icon_theme_dispose;
}

static void
_sit_css_image_icon_theme_init (SitCssImageIconTheme *icon_theme)
{
  icon_theme->icon_theme = sit_icon_theme_get_for_display (sit_display_get_default ());
  icon_theme->scale = 1;
  icon_theme->cached_size = -1;
  icon_theme->cached_icon = NULL;
}

