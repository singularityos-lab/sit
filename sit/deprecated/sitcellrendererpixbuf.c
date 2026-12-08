/* sitcellrendererpixbuf.c
 * Copyright (C) 2000  Red Hat, Inc.,  Jonathan Blandford <jrb@redhat.com>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include "config.h"

#include "sitcellrendererpixbuf.h"

#include "siticonhelperprivate.h"
#include "sitprivate.h"
#include "gsk/gsksnapshot.h"
#include "sitstylecontextprivate.h"
#include "sittypebuiltins.h"

#include <cairo-gobject.h>
#include <stdlib.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

/**
 * SitCellRendererPixbuf:
 *
 * Renders a pixbuf in a cell
 *
 * A `SitCellRendererPixbuf` can be used to render an image in a cell. It allows
 * to render either a given `GdkPixbuf` (set via the
 * `SitCellRendererPixbuf:pixbuf` property) or a named icon (set via the
 * `SitCellRendererPixbuf:icon-name` property).
 *
 * To support the tree view, `SitCellRendererPixbuf` also supports rendering two
 * alternative pixbufs, when the `SitCellRenderer:is-expander` property is %TRUE.
 * If the `SitCellRenderer:is-expanded property` is %TRUE and the
 * `SitCellRendererPixbuf:pixbuf-expander-open` property is set to a pixbuf, it
 * renders that pixbuf, if the `SitCellRenderer:is-expanded` property is %FALSE
 * and the `SitCellRendererPixbuf:pixbuf-expander-closed` property is set to a
 * pixbuf, it renders that one.
 *
 * Deprecated: 4.10: List views use widgets to display their contents. You
 *   should use [class@Sit.Image] for icons, and [class@Sit.Picture] for images
 */


static void sit_cell_renderer_pixbuf_get_property  (GObject                    *object,
						    guint                       param_id,
						    GValue                     *value,
						    GParamSpec                 *pspec);
static void sit_cell_renderer_pixbuf_set_property  (GObject                    *object,
						    guint                       param_id,
						    const GValue               *value,
						    GParamSpec                 *pspec);
static void sit_cell_renderer_pixbuf_get_size   (SitCellRendererPixbuf      *self,
						 SitWidget                  *widget,
						 const GdkRectangle         *rectangle,
						 int                        *x_offset,
						 int                        *y_offset,
						 int                        *width,
						 int                        *height);
static void sit_cell_renderer_pixbuf_snapshot   (SitCellRenderer            *cell,
						 SitSnapshot                *snapshot,
						 SitWidget                  *widget,
						 const GdkRectangle         *background_area,
						 const GdkRectangle         *cell_area,
						 SitCellRendererState        flags);


enum {
  PROP_0,
  PROP_PIXBUF,
  PROP_PIXBUF_EXPANDER_OPEN,
  PROP_PIXBUF_EXPANDER_CLOSED,
  PROP_TEXTURE,
  PROP_ICON_SIZE,
  PROP_ICON_NAME,
  PROP_GICON
};

typedef struct _SitCellRendererPixbufPrivate       SitCellRendererPixbufPrivate;
typedef struct _SitCellRendererPixbufClass         SitCellRendererPixbufClass;

struct _SitCellRendererPixbuf
{
  SitCellRenderer parent;
};

struct _SitCellRendererPixbufClass
{
  SitCellRendererClass parent_class;
};

struct _SitCellRendererPixbufPrivate
{
  SitImageDefinition *image_def;
  SitIconSize         icon_size;

  GdkPixbuf *pixbuf_expander_open;
  GdkPixbuf *pixbuf_expander_closed;
  GdkTexture *texture_expander_open;
  GdkTexture *texture_expander_closed;
};

G_DEFINE_TYPE_WITH_PRIVATE (SitCellRendererPixbuf, sit_cell_renderer_pixbuf, SIT_TYPE_CELL_RENDERER)

static void
sit_cell_renderer_pixbuf_init (SitCellRendererPixbuf *cellpixbuf)
{
  SitCellRendererPixbufPrivate *priv = sit_cell_renderer_pixbuf_get_instance_private (cellpixbuf);

  priv->image_def = sit_image_definition_new_empty ();
}

static void
sit_cell_renderer_pixbuf_finalize (GObject *object)
{
  SitCellRendererPixbuf *cellpixbuf = SIT_CELL_RENDERER_PIXBUF (object);
  SitCellRendererPixbufPrivate *priv = sit_cell_renderer_pixbuf_get_instance_private (cellpixbuf);

  sit_image_definition_unref (priv->image_def);

  g_clear_object (&priv->pixbuf_expander_open);
  g_clear_object (&priv->pixbuf_expander_closed);
  g_clear_object (&priv->texture_expander_open);
  g_clear_object (&priv->texture_expander_closed);

  G_OBJECT_CLASS (sit_cell_renderer_pixbuf_parent_class)->finalize (object);
}

static SitSizeRequestMode
sit_cell_renderer_pixbuf_get_request_mode (SitCellRenderer *cell)
{
  return SIT_SIZE_REQUEST_CONSTANT_SIZE;
}

static void
sit_cell_renderer_pixbuf_get_preferred_width (SitCellRenderer *cell,
                                              SitWidget       *widget,
                                              int             *minimum,
                                              int             *natural)
{
  int size = 0;

  sit_cell_renderer_pixbuf_get_size (SIT_CELL_RENDERER_PIXBUF (cell), widget, NULL,
                                     NULL, NULL, &size, NULL);

  if (minimum != NULL)
    *minimum = size;

  if (natural != NULL)
    *natural = size;
}

static void
sit_cell_renderer_pixbuf_get_preferred_height (SitCellRenderer *cell,
                                               SitWidget       *widget,
                                               int             *minimum,
                                               int             *natural)
{
  int size = 0;

  sit_cell_renderer_pixbuf_get_size (SIT_CELL_RENDERER_PIXBUF (cell), widget, NULL,
                                     NULL, NULL, NULL, &size);

  if (minimum != NULL)
    *minimum = size;

  if (natural != NULL)
    *natural = size;
}

static void
sit_cell_renderer_pixbuf_class_init (SitCellRendererPixbufClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitCellRendererClass *cell_class = SIT_CELL_RENDERER_CLASS (class);

  object_class->finalize = sit_cell_renderer_pixbuf_finalize;

  object_class->get_property = sit_cell_renderer_pixbuf_get_property;
  object_class->set_property = sit_cell_renderer_pixbuf_set_property;

  cell_class->get_request_mode = sit_cell_renderer_pixbuf_get_request_mode;
  cell_class->get_preferred_width = sit_cell_renderer_pixbuf_get_preferred_width;
  cell_class->get_preferred_height = sit_cell_renderer_pixbuf_get_preferred_height;
  cell_class->snapshot = sit_cell_renderer_pixbuf_snapshot;

  g_object_class_install_property (object_class,
				   PROP_PIXBUF,
				   g_param_spec_object ("pixbuf", NULL, NULL,
							GDK_TYPE_PIXBUF,
							SIT_PARAM_WRITABLE));

  g_object_class_install_property (object_class,
				   PROP_PIXBUF_EXPANDER_OPEN,
				   g_param_spec_object ("pixbuf-expander-open", NULL, NULL,
							GDK_TYPE_PIXBUF,
							SIT_PARAM_READWRITE));

  g_object_class_install_property (object_class,
				   PROP_PIXBUF_EXPANDER_CLOSED,
				   g_param_spec_object ("pixbuf-expander-closed", NULL, NULL,
							GDK_TYPE_PIXBUF,
							SIT_PARAM_READWRITE));

  /**
   * SitCellRendererPixbuf:texture:
   */
  g_object_class_install_property (object_class,
				   PROP_TEXTURE,
				   g_param_spec_object ("texture", NULL, NULL,
                                                        GDK_TYPE_TEXTURE,
						        SIT_PARAM_READWRITE));

  /**
   * SitCellRendererPixbuf:icon-size:
   *
   * The `SitIconSize` value that specifies the size of the rendered icon.
   */
  g_object_class_install_property (object_class,
				   PROP_ICON_SIZE,
				   g_param_spec_enum ("icon-size", NULL, NULL,
                                                      SIT_TYPE_ICON_SIZE,
						      SIT_ICON_SIZE_INHERIT,
						      SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitCellRendererPixbuf:icon-name:
   *
   * The name of the themed icon to display.
   * This property only has an effect if not overridden by the "pixbuf" property.
   */
  g_object_class_install_property (object_class,
				   PROP_ICON_NAME,
				   g_param_spec_string ("icon-name", NULL, NULL,
							NULL,
							SIT_PARAM_READWRITE));

  /**
   * SitCellRendererPixbuf:gicon:
   *
   * The GIcon representing the icon to display.
   * If the icon theme is changed, the image will be updated
   * automatically.
   */
  g_object_class_install_property (object_class,
                                   PROP_GICON,
                                   g_param_spec_object ("gicon", NULL, NULL,
                                                        G_TYPE_ICON,
                                                        SIT_PARAM_READWRITE));
}

static void
sit_cell_renderer_pixbuf_get_property (GObject        *object,
				       guint           param_id,
				       GValue         *value,
				       GParamSpec     *pspec)
{
  SitCellRendererPixbuf *cellpixbuf = SIT_CELL_RENDERER_PIXBUF (object);
  SitCellRendererPixbufPrivate *priv = sit_cell_renderer_pixbuf_get_instance_private (cellpixbuf);

  switch (param_id)
    {
    case PROP_PIXBUF_EXPANDER_OPEN:
      g_value_set_object (value, priv->pixbuf_expander_open);
      break;
    case PROP_PIXBUF_EXPANDER_CLOSED:
      g_value_set_object (value, priv->pixbuf_expander_closed);
      break;
    case PROP_TEXTURE:
      g_value_set_object (value, sit_image_definition_get_paintable (priv->image_def));
      break;
    case PROP_ICON_SIZE:
      g_value_set_enum (value, priv->icon_size);
      break;
    case PROP_ICON_NAME:
      g_value_set_string (value, sit_image_definition_get_icon_name (priv->image_def));
      break;
    case PROP_GICON:
      g_value_set_object (value, sit_image_definition_get_gicon (priv->image_def));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, param_id, pspec);
      break;
    }
}

static void
notify_storage_type (SitCellRendererPixbuf *cellpixbuf,
                     SitImageType           storage_type)
{
  switch (storage_type)
    {
    case SIT_IMAGE_PAINTABLE:
      g_object_notify (G_OBJECT (cellpixbuf), "texture");
      break;
    case SIT_IMAGE_ICON_NAME:
      g_object_notify (G_OBJECT (cellpixbuf), "icon-name");
      break;
    case SIT_IMAGE_GICON:
      g_object_notify (G_OBJECT (cellpixbuf), "gicon");
      break;
    default:
      g_assert_not_reached ();
    case SIT_IMAGE_EMPTY:
      break;
    }
}

static void
take_image_definition (SitCellRendererPixbuf *cellpixbuf,
                       SitImageDefinition    *def)
{
  SitCellRendererPixbufPrivate *priv = sit_cell_renderer_pixbuf_get_instance_private (cellpixbuf);
  SitImageType old_storage_type, new_storage_type;

  if (def == NULL)
    def = sit_image_definition_new_empty ();

  old_storage_type = sit_image_definition_get_storage_type (priv->image_def);
  new_storage_type = sit_image_definition_get_storage_type (def);

  if (new_storage_type != old_storage_type)
    notify_storage_type (cellpixbuf, old_storage_type);

  sit_image_definition_unref (priv->image_def);
  priv->image_def = def;
}

static void
sit_cell_renderer_pixbuf_set_icon_size (SitCellRendererPixbuf *cellpixbuf,
                                        SitIconSize            icon_size)
{
  SitCellRendererPixbufPrivate *priv = sit_cell_renderer_pixbuf_get_instance_private (cellpixbuf);

  if (priv->icon_size == icon_size)
    return;

  priv->icon_size = icon_size;
  g_object_notify (G_OBJECT (cellpixbuf), "icon-size");
}

static void
sit_cell_renderer_pixbuf_set_property (GObject      *object,
				       guint         param_id,
				       const GValue *value,
				       GParamSpec   *pspec)
{
  SitCellRendererPixbuf *cellpixbuf = SIT_CELL_RENDERER_PIXBUF (object);
  SitCellRendererPixbufPrivate *priv = sit_cell_renderer_pixbuf_get_instance_private (cellpixbuf);
  GdkTexture *texture;
  GdkPixbuf *pixbuf;

  switch (param_id)
    {
    case PROP_PIXBUF:
      pixbuf = g_value_get_object (value);
      if (pixbuf)
        texture = gdk_texture_new_for_pixbuf (pixbuf);
      else
        texture = NULL;
      take_image_definition (cellpixbuf, sit_image_definition_new_paintable (GDK_PAINTABLE (texture)));
      g_clear_object (&texture);
      break;
    case PROP_PIXBUF_EXPANDER_OPEN:
      g_clear_object (&priv->pixbuf_expander_open);
      g_clear_object (&priv->texture_expander_open);
      priv->pixbuf_expander_open = (GdkPixbuf*) g_value_dup_object (value);
      priv->texture_expander_open = gdk_texture_new_for_pixbuf (priv->pixbuf_expander_open);
      break;
    case PROP_PIXBUF_EXPANDER_CLOSED:
      g_clear_object (&priv->pixbuf_expander_closed);
      g_clear_object (&priv->texture_expander_closed);
      priv->pixbuf_expander_closed = (GdkPixbuf*) g_value_dup_object (value);
      priv->texture_expander_closed = gdk_texture_new_for_pixbuf (priv->pixbuf_expander_open);
      break;
    case PROP_TEXTURE:
      take_image_definition (cellpixbuf, sit_image_definition_new_paintable (g_value_get_object (value)));
      break;
    case PROP_ICON_SIZE:
      sit_cell_renderer_pixbuf_set_icon_size (cellpixbuf, g_value_get_enum (value));
      break;
    case PROP_ICON_NAME:
      take_image_definition (cellpixbuf, sit_image_definition_new_icon_name (g_value_get_string (value)));
      break;
    case PROP_GICON:
      take_image_definition (cellpixbuf, sit_image_definition_new_gicon (g_value_get_object (value)));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, param_id, pspec);
      break;
    }
}

/**
 * sit_cell_renderer_pixbuf_new:
 *
 * Creates a new `SitCellRendererPixbuf`. Adjust rendering
 * parameters using object properties. Object properties can be set
 * globally (with g_object_set()). Also, with `SitTreeViewColumn`, you
 * can bind a property to a value in a `SitTreeModel`. For example, you
 * can bind the “pixbuf” property on the cell renderer to a pixbuf value
 * in the model, thus rendering a different image in each row of the
 * `SitTreeView`.
 *
 * Returns: the new cell renderer
 *
 * Deprecated: 4.10
 **/
SitCellRenderer *
sit_cell_renderer_pixbuf_new (void)
{
  return g_object_new (SIT_TYPE_CELL_RENDERER_PIXBUF, NULL);
}

static SitIconHelper *
create_icon_helper (SitCellRendererPixbuf *cellpixbuf,
                    SitWidget             *widget)
{
  SitCellRendererPixbufPrivate *priv = sit_cell_renderer_pixbuf_get_instance_private (cellpixbuf);
  SitIconHelper *icon_helper;

  icon_helper = sit_icon_helper_new (sit_style_context_get_node (sit_widget_get_style_context (widget)),
                                     widget);
  _sit_icon_helper_set_use_fallback (icon_helper, TRUE);
  _sit_icon_helper_set_definition (icon_helper, priv->image_def);

  return icon_helper;
}

static void
sit_cell_renderer_pixbuf_get_size (SitCellRendererPixbuf *self,
				   SitWidget             *widget,
				   const GdkRectangle    *cell_area,
				   int                   *x_offset,
				   int                   *y_offset,
				   int                   *width,
				   int                   *height)
{
  SitCellRendererPixbufPrivate *priv = sit_cell_renderer_pixbuf_get_instance_private (self);
  SitCellRenderer *cell = SIT_CELL_RENDERER (self);
  int pixbuf_width;
  int pixbuf_height;
  int calc_width;
  int calc_height;
  int xpad, ypad;
  SitStyleContext *context;
  SitIconHelper *icon_helper;

  context = sit_widget_get_style_context (widget);
  sit_style_context_save (context);
  sit_style_context_add_class (context, "image");
  sit_icon_size_set_style_classes (sit_style_context_get_node (context), priv->icon_size);
  icon_helper = create_icon_helper (self, widget);

  if (_sit_icon_helper_get_is_empty (icon_helper))
    pixbuf_width = pixbuf_height = 0;
  else if (sit_image_definition_get_paintable (priv->image_def))
    {
      GdkPaintable *paintable = sit_image_definition_get_paintable (priv->image_def);
      pixbuf_width = gdk_paintable_get_intrinsic_width (paintable);
      pixbuf_height = gdk_paintable_get_intrinsic_height (paintable);
    }
  else
    pixbuf_width = pixbuf_height = sit_icon_helper_get_size (icon_helper);

  g_object_unref (icon_helper);
  sit_style_context_restore (context);

  if (priv->pixbuf_expander_open)
    {
      pixbuf_width  = MAX (pixbuf_width, gdk_pixbuf_get_width (priv->pixbuf_expander_open));
      pixbuf_height = MAX (pixbuf_height, gdk_pixbuf_get_height (priv->pixbuf_expander_open));
    }
  if (priv->pixbuf_expander_closed)
    {
      pixbuf_width  = MAX (pixbuf_width, gdk_pixbuf_get_width (priv->pixbuf_expander_closed));
      pixbuf_height = MAX (pixbuf_height, gdk_pixbuf_get_height (priv->pixbuf_expander_closed));
    }

  sit_cell_renderer_get_padding (cell, &xpad, &ypad);
  calc_width  = (int) xpad * 2 + pixbuf_width;
  calc_height = (int) ypad * 2 + pixbuf_height;

  if (cell_area && pixbuf_width > 0 && pixbuf_height > 0)
    {
      float xalign, yalign;

      sit_cell_renderer_get_alignment (cell, &xalign, &yalign);
      if (x_offset)
	{
	  *x_offset = (((sit_widget_get_direction (widget) == SIT_TEXT_DIR_RTL) ?
                        (1.0 - xalign) : xalign) *
                       (cell_area->width - calc_width));
	  *x_offset = MAX (*x_offset, 0);
	}
      if (y_offset)
	{
	  *y_offset = (yalign *
                       (cell_area->height - calc_height));
          *y_offset = MAX (*y_offset, 0);
	}
    }
  else
    {
      if (x_offset) *x_offset = 0;
      if (y_offset) *y_offset = 0;
    }

  if (width)
    *width = calc_width;

  if (height)
    *height = calc_height;
}

static void
sit_cell_renderer_pixbuf_snapshot (SitCellRenderer      *cell,
                                   SitSnapshot          *snapshot,
                                   SitWidget            *widget,
                                   const GdkRectangle   *background_area,
                                   const GdkRectangle   *cell_area,
                                   SitCellRendererState  flags)

{
  SitCellRendererPixbuf *cellpixbuf = SIT_CELL_RENDERER_PIXBUF (cell);
  SitCellRendererPixbufPrivate *priv = sit_cell_renderer_pixbuf_get_instance_private (cellpixbuf);
  SitStyleContext *context;
  GdkRectangle pix_rect;
  gboolean is_expander;
  int xpad, ypad;
  SitIconHelper *icon_helper;

  sit_cell_renderer_pixbuf_get_size (cellpixbuf, widget,
                                     cell_area,
				     &pix_rect.x,
                                     &pix_rect.y,
                                     &pix_rect.width,
                                     &pix_rect.height);

  sit_cell_renderer_get_padding (cell, &xpad, &ypad);
  pix_rect.x += cell_area->x + xpad;
  pix_rect.y += cell_area->y + ypad;
  pix_rect.width -= xpad * 2;
  pix_rect.height -= ypad * 2;

  if (!gdk_rectangle_intersect (cell_area, &pix_rect, NULL))
    return;

  context = sit_widget_get_style_context (widget);
  sit_style_context_save (context);

  sit_style_context_add_class (context, "image");
  sit_icon_size_set_style_classes (sit_style_context_get_node (context), priv->icon_size);

  is_expander = sit_cell_renderer_get_is_expander (cell);
  if (is_expander)
    {
      gboolean is_expanded = sit_cell_renderer_get_is_expanded (cell);;

      if (is_expanded && priv->pixbuf_expander_open != NULL)
        {
          icon_helper = sit_icon_helper_new (sit_style_context_get_node (context), widget);
          _sit_icon_helper_set_paintable (icon_helper, GDK_PAINTABLE (priv->texture_expander_open));
        }
      else if (!is_expanded && priv->pixbuf_expander_closed != NULL)
        {
          icon_helper = sit_icon_helper_new (sit_style_context_get_node (context), widget);
          _sit_icon_helper_set_paintable (icon_helper, GDK_PAINTABLE (priv->texture_expander_closed));
        }
      else
        {
          icon_helper = create_icon_helper (cellpixbuf, widget);
        }
    }
  else
    {
      icon_helper = create_icon_helper (cellpixbuf, widget);
    }

  sit_snapshot_save (snapshot);
  sit_snapshot_translate (snapshot, &GRAPHENE_POINT_INIT (pix_rect.x, pix_rect.y));
  gdk_paintable_snapshot (GDK_PAINTABLE (icon_helper), snapshot, pix_rect.width, pix_rect.height);
  sit_snapshot_restore (snapshot);

  g_object_unref (icon_helper);
  sit_style_context_restore (context);
}
