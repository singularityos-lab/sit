/* GTK - The GIMP Toolkit
 * Copyright (C) 2011 Red Hat, Inc.
 *
 * Authors: Cosimo Cecchi <cosimoc@gnome.org>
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

#include "siticonhelperprivate.h"

#include <math.h>

#include "sitcssenumvalueprivate.h"
#include "sitcssnumbervalueprivate.h"
#include "sitcssstyleprivate.h"
#include "sitcsstransientnodeprivate.h"
#include "siticonthemeprivate.h"
#include "sitrendericonprivate.h"
#include "sitscalerprivate.h"
#include "sit/render/sitrendersnapshot.h"
#include "sitwidgetprivate.h"
#include "sit/display/sitprofilerprivate.h"
#include "sit/render/sitsymbolicpaintable.h"

struct _SitIconHelper
{
  GObject parent_instance;

  SitImageDefinition *def;

  int pixel_size;

  guint use_fallback : 1;
  guint texture_is_symbolic : 1;

  SitWidget *owner;
  SitCssNode *node;
  SitPaintable *paintable;
};

static SitIconLookupFlags
get_icon_lookup_flags (SitIconHelper *self,
                       SitCssStyle   *style)
{
  SitIconLookupFlags flags;
  SitCssIconStyle icon_style;

  flags = 0;

  icon_style = _sit_css_icon_style_value_get (style->icon->icon_style);

  switch (icon_style)
    {
    case SIT_CSS_ICON_STYLE_REGULAR:
      flags |= SIT_ICON_LOOKUP_FORCE_REGULAR;
      break;
    case SIT_CSS_ICON_STYLE_SYMBOLIC:
      flags |= SIT_ICON_LOOKUP_FORCE_SYMBOLIC;
      break;
    case SIT_CSS_ICON_STYLE_REQUESTED:
      break;
    default:
      g_assert_not_reached ();
      return 0;
    }

  return flags;
}

static SitPaintable *
ensure_paintable_for_gicon (SitIconHelper    *self,
                            SitCssStyle      *style,
                            int               scale,
                            SitTextDirection  dir,
                            gboolean          preload,
                            GIcon            *gicon,
                            gboolean         *symbolic)
{
  SitIconTheme *icon_theme;
  int width, height;
  SitIconPaintable *icon;
  SitIconLookupFlags flags;

  icon_theme = sit_icon_theme_get_for_display (sit_widget_get_display (self->owner));
  flags = get_icon_lookup_flags (self, style);
  if (preload)
    flags |= SIT_ICON_LOOKUP_PRELOAD;

  width = height = sit_icon_helper_get_size (self);

  icon = sit_icon_theme_lookup_by_gicon (icon_theme,
                                         gicon,
                                         MIN (width, height),
                                         scale,
                                         dir,
                                         flags);

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  *symbolic = sit_icon_paintable_is_symbolic (icon);
G_GNUC_END_IGNORE_DEPRECATIONS

  return SIT_PAINTABLE (icon);
}

static SitPaintable *
sit_icon_helper_load_paintable (SitIconHelper   *self,
                                gboolean         preload,
                                gboolean        *out_symbolic)
{
  SitPaintable *paintable;
  GIcon *gicon;
  gboolean symbolic;

  switch (sit_image_definition_get_storage_type (self->def))
    {
    case SIT_IMAGE_PAINTABLE:
      paintable = g_object_ref (sit_image_definition_get_paintable (self->def));
      if (SIT_IS_ICON_PAINTABLE (paintable))
        g_object_set (paintable, "scale", sit_widget_get_scale_factor (self->owner), NULL);
      symbolic = SIT_IS_SYMBOLIC_PAINTABLE (paintable);
      break;

    case SIT_IMAGE_ICON_NAME:
      if (self->use_fallback)
        gicon = g_themed_icon_new_with_default_fallbacks (sit_image_definition_get_icon_name (self->def));
      else
        gicon = g_themed_icon_new (sit_image_definition_get_icon_name (self->def));
      paintable = ensure_paintable_for_gicon (self,
                                              sit_css_node_get_style (self->node),
                                              sit_widget_get_scale_factor (self->owner),
                                              sit_widget_get_direction (self->owner),
                                              preload,
                                              gicon,
                                              &symbolic);
      g_object_unref (gicon);
      break;

    case SIT_IMAGE_GICON:
      paintable = ensure_paintable_for_gicon (self,
                                              sit_css_node_get_style (self->node),
                                              sit_widget_get_scale_factor (self->owner),
                                              sit_widget_get_direction (self->owner),
                                              preload,
                                              sit_image_definition_get_gicon (self->def),
                                              &symbolic);
      break;

    case SIT_IMAGE_EMPTY:
    default:
      paintable = NULL;
      symbolic = FALSE;
      break;
    }

  *out_symbolic = symbolic;

  return paintable;
}

static void
sit_icon_helper_ensure_paintable (SitIconHelper *self, gboolean preload)
{
  gboolean symbolic;

  if (self->paintable)
    return;

  self->paintable = sit_icon_helper_load_paintable (self, preload, &symbolic);
  self->texture_is_symbolic = symbolic;
}

static void
sit_icon_helper_paintable_snapshot (SitPaintable *paintable,
                                    SitSnapshotBase  *snapshot,
                                    double        width,
                                    double        height)
{
  SitIconHelper *self = SIT_ICON_HELPER (paintable);
  SitCssStyle *style;
  double image_ratio, ratio;
  double x, y, w, h;

  style = sit_css_node_get_style (self->node);

  sit_icon_helper_ensure_paintable (self, FALSE);
  if (self->paintable == NULL)
    return;

  image_ratio = (double) width / height;
  ratio = sit_paintable_get_intrinsic_aspect_ratio (self->paintable);
  if (ratio == 0)
    {
      w = MIN (width, sit_icon_helper_get_size (self));
      h = MIN (height, sit_icon_helper_get_size (self));
    }
  else if (ratio > image_ratio)
    {
      w = MIN (width, sit_icon_helper_get_size (self));
      h = w / ratio;
    }
  else
    {
      h = MIN (height, sit_icon_helper_get_size (self));
      w = h * ratio;
    }

  x = floor (width - ceil (w)) / 2;
  y = floor (height - ceil (h)) / 2;

  if (x != 0 || y != 0)
    {
      sit_snapshot_save (snapshot);
      sit_snapshot_translate (snapshot, &GRAPHENE_POINT_INIT (x, y));
      sit_css_style_snapshot_icon_paintable (style,
                                             snapshot,
                                             self->paintable,
                                             w, h);
      sit_snapshot_restore (snapshot);
    }
  else
    {
      sit_css_style_snapshot_icon_paintable (style,
                                             snapshot,
                                             self->paintable,
                                             w, h);
    }
}

static SitPaintable *
sit_icon_helper_paintable_get_current_image (SitPaintable *paintable)
{
  SitIconHelper *self = SIT_ICON_HELPER (paintable);

  sit_icon_helper_ensure_paintable (self, FALSE);
  if (self->paintable == NULL)
    return NULL;

  return sit_paintable_get_current_image (self->paintable);
}

static int
sit_icon_helper_paintable_get_intrinsic_width (SitPaintable *paintable)
{
  SitIconHelper *self = SIT_ICON_HELPER (paintable);

  return sit_icon_helper_get_size (self);
}

static int
sit_icon_helper_paintable_get_intrinsic_height (SitPaintable *paintable)
{
  SitIconHelper *self = SIT_ICON_HELPER (paintable);

  return sit_icon_helper_get_size (self);
}

static double sit_icon_helper_paintable_get_intrinsic_aspect_ratio (SitPaintable *paintable)
{
  return 1.0;
};

static void
sit_icon_helper_paintable_init (SitPaintableInterface *iface)
{
  iface->snapshot = sit_icon_helper_paintable_snapshot;
  iface->get_current_image = sit_icon_helper_paintable_get_current_image;
  iface->get_intrinsic_width = sit_icon_helper_paintable_get_intrinsic_width;
  iface->get_intrinsic_height = sit_icon_helper_paintable_get_intrinsic_height;
  iface->get_intrinsic_aspect_ratio = sit_icon_helper_paintable_get_intrinsic_aspect_ratio;
}

G_DEFINE_TYPE_WITH_CODE (SitIconHelper, sit_icon_helper, G_TYPE_OBJECT,
			 G_IMPLEMENT_INTERFACE (SIT_TYPE_PAINTABLE,
						sit_icon_helper_paintable_init))

void
sit_icon_helper_invalidate (SitIconHelper *self)
{
  g_clear_object (&self->paintable);
  self->texture_is_symbolic = FALSE;

  sit_widget_queue_draw (self->owner);
}

void
sit_icon_helper_invalidate_for_change (SitIconHelper     *self,
                                       SitCssStyleChange *change)
{
  if (change == NULL ||
      sit_css_style_change_affects (change, SIT_CSS_AFFECTS_ICON_TEXTURE |
                                            SIT_CSS_AFFECTS_ICON_SIZE))
    {
      /* Avoid the queue_resize in sit_icon_helper_invalidate */
      g_clear_object (&self->paintable);
      self->texture_is_symbolic = FALSE;
      sit_widget_queue_draw (self->owner);
    }

  if (change == NULL ||
      sit_css_style_change_affects (change, SIT_CSS_AFFECTS_ICON_SIZE))
    {
      sit_widget_queue_resize (self->owner);
    }
  else if (sit_css_style_change_affects (change, SIT_CSS_AFFECTS_ICON_REDRAW) ||
           (self->texture_is_symbolic &&
            sit_css_style_change_affects (change, SIT_CSS_AFFECTS_ICON_REDRAW_SYMBOLIC)))
    {
      sit_widget_queue_draw (self->owner);
    }

  /* The css size is valid now, preload */
  sit_icon_helper_ensure_paintable (self, TRUE);
}

static void
sit_icon_helper_take_definition (SitIconHelper      *self,
                                 SitImageDefinition *def)
{
  _sit_icon_helper_clear (self);

  if (def == NULL)
    return;

  sit_image_definition_unref (self->def);
  self->def = def;

  sit_icon_helper_invalidate (self);
}

void
_sit_icon_helper_clear (SitIconHelper *self)
{
  g_clear_object (&self->paintable);
  self->texture_is_symbolic = FALSE;

  if (sit_image_definition_get_storage_type (self->def) != SIT_IMAGE_EMPTY)
    {
      sit_image_definition_unref (self->def);
      self->def = sit_image_definition_new_empty ();
      sit_icon_helper_invalidate (self);
    }
}

static void
sit_icon_helper_finalize (GObject *object)
{
  SitIconHelper *self = SIT_ICON_HELPER (object);

  _sit_icon_helper_clear (self);
  g_signal_handlers_disconnect_by_func (self->owner, G_CALLBACK (sit_icon_helper_invalidate), self);
  sit_image_definition_unref (self->def);

  G_OBJECT_CLASS (sit_icon_helper_parent_class)->finalize (object);
}

void
sit_icon_helper_class_init (SitIconHelperClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  gobject_class->finalize = sit_icon_helper_finalize;
}

void
sit_icon_helper_init (SitIconHelper *self)
{
  self->def = sit_image_definition_new_empty ();
}

SitIconHelper *
sit_icon_helper_new (SitCssNode *css_node,
                     SitWidget  *owner)
{
  SitIconHelper *self;
  
  self = g_object_new (SIT_TYPE_ICON_HELPER, NULL);

  self->pixel_size = -1;
  self->texture_is_symbolic = FALSE;

  self->node = css_node;
  self->owner = owner;
  g_signal_connect_swapped (owner, "direction-changed", G_CALLBACK (sit_icon_helper_invalidate), self);
  g_signal_connect_swapped (owner, "notify::scale-factor", G_CALLBACK (sit_icon_helper_invalidate), self);

  return self;
}

int
sit_icon_helper_get_size (SitIconHelper *self)
{
  SitCssStyle *style;

  if (self->pixel_size != -1)
    return self->pixel_size;

  style = sit_css_node_get_style (self->node);
  return sit_css_number_value_get (style->icon->icon_size, 100);
}

void
_sit_icon_helper_set_definition (SitIconHelper *self,
                                 SitImageDefinition *def)
{
  if (def)
    sit_icon_helper_take_definition (self, sit_image_definition_ref (def));
  else
    _sit_icon_helper_clear (self);
}

void
_sit_icon_helper_set_gicon (SitIconHelper *self,
                            GIcon         *gicon)
{
  sit_icon_helper_take_definition (self, sit_image_definition_new_gicon (gicon));
}

void
_sit_icon_helper_set_icon_name (SitIconHelper *self,
                                const char    *icon_name)
{
  sit_icon_helper_take_definition (self, sit_image_definition_new_icon_name (icon_name));
}

void
_sit_icon_helper_set_paintable (SitIconHelper *self,
			        SitPaintable  *paintable)
{
  sit_icon_helper_take_definition (self, sit_image_definition_new_paintable (paintable));
}

gboolean
_sit_icon_helper_set_pixel_size (SitIconHelper *self,
                                 int            pixel_size)
{
  if (self->pixel_size != pixel_size)
    {
      self->pixel_size = pixel_size;
      sit_icon_helper_invalidate (self);
      return TRUE;
    }
  return FALSE;
}

gboolean
_sit_icon_helper_set_use_fallback (SitIconHelper *self,
                                   gboolean       use_fallback)
{
  if (self->use_fallback != use_fallback)
    {
      self->use_fallback = use_fallback;
      sit_icon_helper_invalidate (self);
      return TRUE;
    }
  return FALSE;
}

SitImageType
_sit_icon_helper_get_storage_type (SitIconHelper *self)
{
  return sit_image_definition_get_storage_type (self->def);
}

gboolean
_sit_icon_helper_get_use_fallback (SitIconHelper *self)
{
  return self->use_fallback;
}

int
_sit_icon_helper_get_pixel_size (SitIconHelper *self)
{
  return self->pixel_size;
}

SitImageDefinition *
sit_icon_helper_get_definition (SitIconHelper *self)
{
  return self->def;
}

GIcon *
_sit_icon_helper_peek_gicon (SitIconHelper *self)
{
  return sit_image_definition_get_gicon (self->def);
}

SitPaintable *
_sit_icon_helper_peek_paintable (SitIconHelper *self)
{
  return sit_image_definition_get_paintable (self->def);
}

const char *
_sit_icon_helper_get_icon_name (SitIconHelper *self)
{
  return sit_image_definition_get_icon_name (self->def);
}

gboolean
_sit_icon_helper_get_is_empty (SitIconHelper *self)
{
  return sit_image_definition_get_storage_type (self->def) == SIT_IMAGE_EMPTY;
}

void
sit_icon_size_set_style_classes (SitCssNode  *cssnode,
                                 SitIconSize  icon_size)
{
  struct {
    SitIconSize icon_size;
    const char *class_name;
  } class_names[] = {
    { SIT_ICON_SIZE_NORMAL, "normal-icons" },
    { SIT_ICON_SIZE_LARGE, "large-icons" }
  };
  guint i;

  for (i = 0; i < G_N_ELEMENTS (class_names); i++)
    {
      if (icon_size == class_names[i].icon_size)
        sit_css_node_add_class (cssnode, g_quark_from_static_string (class_names[i].class_name));
      else
        sit_css_node_remove_class (cssnode, g_quark_from_static_string (class_names[i].class_name));
    }
}
