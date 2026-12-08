/* GTK - The GIMP Toolkit
 *
 * Copyright (C) 2009 Matthias Clasen <mclasen@redhat.com>
 * Copyright (C) 2008 Richard Hughes <richard@hughsie.com>
 * Copyright (C) 2009 Bastien Nocera <hadess@hadess.net>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.         See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

/*
 * Modified by the GTK+ Team and others 2007.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * SIT at ftp://ftp.gtk.org/pub/gtk/.
 */

#include "config.h"

#include "sitcellrendererspinner.h"
#include "siticonhelperprivate.h"
#include "sitsettings.h"
#include "sit/render/sitrendersnapshot.h"
#include "sittypebuiltins.h"
#include "sitstylecontextprivate.h"
#include "sitcssnumbervalueprivate.h"

#include <math.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

/**
 * SitCellRendererSpinner:
 *
 * Renders a spinning animation in a cell
 *
 * `SitCellRendererSpinner` renders a spinning animation in a cell, very
 * similar to `SitSpinner`. It can often be used as an alternative
 * to a `SitCellRendererProgress` for displaying indefinite activity,
 * instead of actual progress.
 *
 * To start the animation in a cell, set the `SitCellRendererSpinner:active`
 * property to %TRUE and increment the `SitCellRendererSpinner:pulse` property
 * at regular intervals. The usual way to set the cell renderer properties
 * for each cell is to bind them to columns in your tree model using e.g.
 * sit_tree_view_column_add_attribute().
 *
 * Deprecated: 4.10: List views use widgets to display their contents.
 *   You should use [class@Sit.Spinner] instead
 */


enum {
  PROP_0,
  PROP_ACTIVE,
  PROP_PULSE,
  PROP_SIZE
};

typedef struct _SitCellRendererSpinnerClass   SitCellRendererSpinnerClass;
typedef struct _SitCellRendererSpinnerPrivate SitCellRendererSpinnerPrivate;

struct _SitCellRendererSpinner
{
  SitCellRenderer                parent;
};

struct _SitCellRendererSpinnerClass
{
  SitCellRendererClass parent_class;

  /* Padding for future expansion */
  void (*_sit_reserved1) (void);
  void (*_sit_reserved2) (void);
  void (*_sit_reserved3) (void);
  void (*_sit_reserved4) (void);
};

struct _SitCellRendererSpinnerPrivate
{
  gboolean active;
  guint pulse;
  SitIconSize icon_size;
  int size;
};


static void sit_cell_renderer_spinner_get_property (GObject         *object,
                                                    guint            param_id,
                                                    GValue          *value,
                                                    GParamSpec      *pspec);
static void sit_cell_renderer_spinner_set_property (GObject         *object,
                                                    guint            param_id,
                                                    const GValue    *value,
                                                    GParamSpec      *pspec);
static void sit_cell_renderer_spinner_get_size     (SitCellRendererSpinner *self,
                                                    SitWidget              *widget,
                                                    const SitRectangle     *cell_area,
                                                    int                    *x_offset,
                                                    int                    *y_offset,
                                                    int                    *width,
                                                    int                    *height);
static void sit_cell_renderer_spinner_snapshot     (SitCellRenderer      *cell,
                                                    SitSnapshot          *snapshot,
                                                    SitWidget            *widget,
                                                    const SitRectangle   *background_area,
                                                    const SitRectangle   *cell_area,
                                                    SitCellRendererState  flags);

G_DEFINE_TYPE_WITH_PRIVATE (SitCellRendererSpinner, sit_cell_renderer_spinner, SIT_TYPE_CELL_RENDERER)

static SitSizeRequestMode
sit_cell_renderer_spinner_get_request_mode (SitCellRenderer *cell)
{
  return SIT_SIZE_REQUEST_CONSTANT_SIZE;
}

static void
sit_cell_renderer_spinner_get_preferred_width (SitCellRenderer *cell,
                                               SitWidget       *widget,
                                               int             *minimum,
                                               int             *natural)
{
  int size = 0;

  sit_cell_renderer_spinner_get_size (SIT_CELL_RENDERER_SPINNER (cell), widget,
                                      NULL,
                                      NULL, NULL, &size, NULL);

  if (minimum != NULL)
    *minimum = size;
  if (natural != NULL)
    *natural = size;
}

static void
sit_cell_renderer_spinner_get_preferred_height (SitCellRenderer *cell,
                                                SitWidget       *widget,
                                                int             *minimum,
                                                int             *natural)
{
  int size = 0;

  sit_cell_renderer_spinner_get_size (SIT_CELL_RENDERER_SPINNER (cell), widget,
                                      NULL,
                                      NULL, NULL, NULL, &size);

  if (minimum != NULL)
    *minimum = size;
  if (natural != NULL)
    *natural = size;
}

static void
sit_cell_renderer_spinner_class_init (SitCellRendererSpinnerClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitCellRendererClass *cell_class = SIT_CELL_RENDERER_CLASS (klass);

  object_class->get_property = sit_cell_renderer_spinner_get_property;
  object_class->set_property = sit_cell_renderer_spinner_set_property;

  cell_class->get_request_mode = sit_cell_renderer_spinner_get_request_mode;
  cell_class->get_preferred_width = sit_cell_renderer_spinner_get_preferred_width;
  cell_class->get_preferred_height = sit_cell_renderer_spinner_get_preferred_height;
  cell_class->snapshot = sit_cell_renderer_spinner_snapshot;

  /**
   * SitCellRendererSpinner:active:
   *
   * Whether the spinner is active (ie. shown) in the cell
   */
  g_object_class_install_property (object_class,
                                   PROP_ACTIVE,
                                   g_param_spec_boolean ("active", NULL, NULL,
                                                         FALSE,
                                                         G_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitCellRendererSpinner:pulse:
   *
   * Pulse of the spinner. Increment this value to draw the next frame of the
   * spinner animation. Usually, you would update this value in a timeout.
   *
   * By default, the `SitSpinner` widget draws one full cycle of the animation,
   * consisting of 12 frames, in 750 milliseconds.
   */
  g_object_class_install_property (object_class,
                                   PROP_PULSE,
                                   g_param_spec_uint ("pulse", NULL, NULL,
                                                      0, G_MAXUINT, 0,
                                                      G_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitCellRendererSpinner:size:
   *
   * The `SitIconSize` value that specifies the size of the rendered spinner.
   */
  g_object_class_install_property (object_class,
                                   PROP_SIZE,
                                   g_param_spec_enum ("size", NULL, NULL,
                                                      SIT_TYPE_ICON_SIZE, SIT_ICON_SIZE_INHERIT,
                                                      G_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));

}

static void
sit_cell_renderer_spinner_init (SitCellRendererSpinner *cell)
{
  SitCellRendererSpinnerPrivate *priv = sit_cell_renderer_spinner_get_instance_private (cell);
  priv->pulse = 0;
  priv->icon_size = SIT_ICON_SIZE_INHERIT;
}

/**
 * sit_cell_renderer_spinner_new:
 *
 * Returns a new cell renderer which will show a spinner to indicate
 * activity.
 *
 * Returns: a new `SitCellRenderer`
 *
 * Deprecated: 4.10
 */
SitCellRenderer *
sit_cell_renderer_spinner_new (void)
{
  return g_object_new (SIT_TYPE_CELL_RENDERER_SPINNER, NULL);
}

static void
sit_cell_renderer_spinner_update_size (SitCellRendererSpinner *cell,
                                       SitWidget              *widget)
{
  SitCellRendererSpinnerPrivate *priv = sit_cell_renderer_spinner_get_instance_private (cell);
  SitStyleContext *context;
  SitCssNode *node;
  SitCssStyle *style;

  context = sit_widget_get_style_context (widget);
  sit_style_context_save (context);

  sit_style_context_add_class (context, "spinner");
  node = sit_style_context_get_node (context);
  sit_icon_size_set_style_classes (node, priv->icon_size);
  style = sit_css_node_get_style (node);
  priv->size = sit_css_number_value_get (style->icon->icon_size, 100);

  sit_style_context_restore (context);
}

static void
sit_cell_renderer_spinner_get_property (GObject    *object,
                                        guint       param_id,
                                        GValue     *value,
                                        GParamSpec *pspec)
{
  SitCellRendererSpinner *cell = SIT_CELL_RENDERER_SPINNER (object);
  SitCellRendererSpinnerPrivate *priv = sit_cell_renderer_spinner_get_instance_private (cell);

  switch (param_id)
    {
      case PROP_ACTIVE:
        g_value_set_boolean (value, priv->active);
        break;
      case PROP_PULSE:
        g_value_set_uint (value, priv->pulse);
        break;
      case PROP_SIZE:
        g_value_set_enum (value, priv->icon_size);
        break;
      default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID (object, param_id, pspec);
    }
}

static void
sit_cell_renderer_spinner_set_property (GObject      *object,
                                        guint         param_id,
                                        const GValue *value,
                                        GParamSpec   *pspec)
{
  SitCellRendererSpinner *cell = SIT_CELL_RENDERER_SPINNER (object);
  SitCellRendererSpinnerPrivate *priv = sit_cell_renderer_spinner_get_instance_private (cell);

  switch (param_id)
    {
      case PROP_ACTIVE:
        if (priv->active != g_value_get_boolean (value))
          {
            priv->active = g_value_get_boolean (value);
            g_object_notify (object, "active");
          }
        break;
      case PROP_PULSE:
        if (priv->pulse != g_value_get_uint (value))
          {
            priv->pulse = g_value_get_uint (value);
            g_object_notify (object, "pulse");
          }
        break;
      case PROP_SIZE:
        if (priv->icon_size != g_value_get_enum (value))
          {
            priv->icon_size = g_value_get_enum (value);
            g_object_notify (object, "size");
          }
        break;
      default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID (object, param_id, pspec);
    }
}

static void
sit_cell_renderer_spinner_get_size (SitCellRendererSpinner *self,
                                    SitWidget              *widget,
                                    const SitRectangle     *cell_area,
                                    int                    *x_offset,
                                    int                    *y_offset,
                                    int                    *width,
                                    int                    *height)
{
  SitCellRendererSpinnerPrivate *priv = sit_cell_renderer_spinner_get_instance_private (self);
  double align;
  int w, h;
  int xpad, ypad;
  float xalign, yalign;
  gboolean rtl;

  rtl = sit_widget_get_direction (widget) == SIT_TEXT_DIR_RTL;

  sit_cell_renderer_spinner_update_size (self, widget);

  g_object_get (self,
                "xpad", &xpad,
                "ypad", &ypad,
                "xalign", &xalign,
                "yalign", &yalign,
                NULL);

  w = h = priv->size;

  if (cell_area)
    {
      if (x_offset)
        {
          align = rtl ? 1.0 - xalign : xalign;
          *x_offset = align * (cell_area->width - w);
          *x_offset = MAX (*x_offset, 0);
        }
      if (y_offset)
        {
          align = rtl ? 1.0 - yalign : yalign;
          *y_offset = align * (cell_area->height - h);
          *y_offset = MAX (*y_offset, 0);
        }
    }
  else
    {
      if (x_offset)
        *x_offset = 0;
      if (y_offset)
        *y_offset = 0;
    }

  if (width)
    *width = w;
  if (height)
    *height = h;
}

static void
sit_paint_spinner (SitStyleContext *context,
                   cairo_t         *cr,
                   guint            step,
                   int              x,
                   int              y,
                   int              width,
                   int              height)
{
  SitRGBA color;
  guint num_steps;
  double dx, dy;
  double radius;
  double half;
  int i;
  guint real_step;

  num_steps = 12;
  real_step = step % num_steps;

  /* set a clip region for the expose event */
  cairo_rectangle (cr, x, y, width, height);
  cairo_clip (cr);

  cairo_translate (cr, x, y);

  /* draw clip region */
  cairo_set_operator (cr, CAIRO_OPERATOR_OVER);

  sit_style_context_get_color (context, &color);
  dx = width / 2;
  dy = height / 2;
  radius = MIN (width / 2, height / 2);
  half = num_steps / 2;

  for (i = 0; i < num_steps; i++)
    {
      int inset = 0.7 * radius;

      /* transparency is a function of time and initial value */
      double t = (double) ((i + num_steps - real_step)
                             % num_steps) / num_steps;

      cairo_save (cr);

      cairo_set_source_rgba (cr,
                             color.red / 65535.,
                             color.green / 65535.,
                             color.blue / 65535.,
                             color.alpha * t);

      cairo_set_line_width (cr, 2.0);
      cairo_move_to (cr,
                     dx + (radius - inset) * cos (i * G_PI / half),
                     dy + (radius - inset) * sin (i * G_PI / half));
      cairo_line_to (cr,
                     dx + radius * cos (i * G_PI / half),
                     dy + radius * sin (i * G_PI / half));
      cairo_stroke (cr);

      cairo_restore (cr);
    }
}

static void
sit_cell_renderer_spinner_snapshot (SitCellRenderer      *cell,
                                    SitSnapshot          *snapshot,
                                    SitWidget            *widget,
                                    const SitRectangle   *background_area,
                                    const SitRectangle   *cell_area,
                                    SitCellRendererState  flags)
{
  SitCellRendererSpinner *self = SIT_CELL_RENDERER_SPINNER (cell);
  SitCellRendererSpinnerPrivate *priv = sit_cell_renderer_spinner_get_instance_private (self);
  SitRectangle pix_rect;
  SitRectangle draw_rect;
  int xpad, ypad;
  cairo_t *cr;

  if (!priv->active)
    return;

  sit_cell_renderer_spinner_get_size (self, widget, cell_area,
                                      &pix_rect.x,
                                      &pix_rect.y,
                                      &pix_rect.width,
                                      &pix_rect.height);

  g_object_get (self,
                "xpad", &xpad,
                "ypad", &ypad,
                NULL);

  pix_rect.x += cell_area->x + xpad;
  pix_rect.y += cell_area->y + ypad;
  pix_rect.width -= xpad * 2;
  pix_rect.height -= ypad * 2;

  if (!sit_rectangle_intersect (cell_area, &pix_rect, &draw_rect))
    return;

  cr = sit_snapshot_append_cairo (snapshot,
                                  &GRAPHENE_RECT_INIT (
                                      cell_area->x, cell_area->y,
                                      cell_area->width, cell_area->height
                                  ));

  sit_paint_spinner (sit_widget_get_style_context (widget),
                     cr,
                     priv->pulse,
                     draw_rect.x, draw_rect.y,
                     draw_rect.width, draw_rect.height);

  cairo_destroy (cr);
}
