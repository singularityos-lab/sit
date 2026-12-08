/*
 * Copyright © 2018 Benjamin Otte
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

#include "sitpicture.h"

#include "sitcssnodeprivate.h"
#include "sitcssnumbervalueprivate.h"
#include "sitcssstyleprivate.h"
#include "sitprivate.h"
#include "gsk/gsksnapshot.h"
#include "sittypebuiltins.h"
#include "sitwidgetprivate.h"
#include "gdktextureutilsprivate.h"
#include "gsk/gsksymbolicpaintable.h"
#include "sitrendericonprivate.h"

/**
 * SitPicture:
 *
 * Displays a `GdkPaintable`.
 *
 * <picture>
 *   <source srcset="picture-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitPicture" src="picture.png">
 * </picture>
 *
 * Many convenience functions are provided to make pictures simple to use.
 * For example, if you want to load an image from a file, and then display
 * it, there’s a convenience function to do this:
 *
 * ```c
 * SitWidget *widget = sit_picture_new_for_filename ("myfile.png");
 * ```
 *
 * If the file isn’t loaded successfully, the picture will contain a
 * “broken image” icon similar to that used in many web browsers.
 * If you want to handle errors in loading the file yourself,
 * for example by displaying an error message, then load the image with
 * and image loading framework such as libglycin, then create the `SitPicture`
 * with [ctor@Sit.Picture.new_for_paintable].
 *
 * Sometimes an application will want to avoid depending on external data
 * files, such as image files. See the documentation of `GResource` for details.
 * In this case, [ctor@Sit.Picture.new_for_resource] and
 * [method@Sit.Picture.set_resource] should be used.
 *
 * `SitPicture` displays an image at its natural size. See [class@Sit.Image]
 * if you want to display a fixed-size image, such as an icon.
 *
 * ## Sizing the paintable
 *
 * You can influence how the paintable is displayed inside the `SitPicture`
 * by changing [property@Sit.Picture:content-fit]. See [enum@Sit.ContentFit]
 * for details. [property@Sit.Picture:can-shrink] can be unset to make sure
 * that paintables are never made smaller than their ideal size - but
 * be careful if you do not know the size of the paintable in use (like
 * when displaying user-loaded images). This can easily cause the picture to
 * grow larger than the screen. And [property@Sit.Widget:halign] and
 * [property@Sit.Widget:valign] can be used to make sure the paintable doesn't
 * fill all available space but is instead displayed at its original size.
 *
 * ## CSS nodes
 *
 * `SitPicture` has a single CSS node with the name `picture`.
 *
 * ## Accessibility
 *
 * `SitPicture` uses the [enum@Sit.AccessibleRole.img] role.
 */

enum
{
  PROP_0,
  PROP_PAINTABLE,
  PROP_FILE,
  PROP_ALTERNATIVE_TEXT,
  PROP_KEEP_ASPECT_RATIO,
  PROP_CAN_SHRINK,
  PROP_CONTENT_FIT,
  PROP_ISOLATE_CONTENTS,
  NUM_PROPERTIES
};

struct _SitPicture
{
  SitWidget parent_instance;

  GdkPaintable *paintable;
  GFile *file;

  char *alternative_text;
  SitContentFit content_fit;
  guint can_shrink : 1;
  guint isolate_contents : 1;
};

struct _SitPictureClass
{
  SitWidgetClass parent_class;
};

static GParamSpec *properties[NUM_PROPERTIES] = { NULL, };

G_DEFINE_TYPE (SitPicture, sit_picture, SIT_TYPE_WIDGET)

static void
sit_picture_snapshot (SitWidget   *widget,
                      SitSnapshot *snapshot)
{
  SitPicture *self = SIT_PICTURE (widget);
  SitCssStyle *style;
  double ratio;
  int x, y, width, height;
  double w, h;

  if (self->paintable == NULL)
    return;

  style = sit_css_node_get_style (sit_widget_get_css_node (widget));

  width = sit_widget_get_width (widget);
  height = sit_widget_get_height (widget);
  ratio = gdk_paintable_get_intrinsic_aspect_ratio (self->paintable);

  if (self->isolate_contents)
    sit_snapshot_push_isolation (snapshot, GSK_ISOLATION_ALL);

  if (self->content_fit == SIT_CONTENT_FIT_FILL || ratio == 0)
    {
      if (SIT_IS_SYMBOLIC_PAINTABLE (self->paintable))
        sit_css_style_snapshot_icon_paintable (style,
                                               snapshot,
                                               self->paintable,
                                               width, height);
      else
        gdk_paintable_snapshot (self->paintable, snapshot, width, height);
    }
  else
    {
      double picture_ratio = (double) width / height;
      int paintable_width = gdk_paintable_get_intrinsic_width (self->paintable);
      int paintable_height = gdk_paintable_get_intrinsic_height (self->paintable);

      if (self->content_fit == SIT_CONTENT_FIT_SCALE_DOWN &&
          width >= paintable_width && height >= paintable_height)
        {
          w = paintable_width;
          h = paintable_height;
        }
      else if (ratio > picture_ratio)
        {
          if (self->content_fit == SIT_CONTENT_FIT_COVER)
            {
              w = height * ratio;
              h = height;
            }
          else
            {
              w = width;
              h = width / ratio;
            }
        }
      else
        {
          if (self->content_fit == SIT_CONTENT_FIT_COVER)
            {
              w = width;
              h = width / ratio;
            }
          else
            {
              w = height * ratio;
              h = height;
            }
        }

      w = ceil (w);
      h = ceil (h);

      x = (width - w) / 2;
      y = floor(height - h) / 2;

      sit_snapshot_save (snapshot);
      sit_snapshot_translate (snapshot, &GRAPHENE_POINT_INIT (x, y));
      if (SIT_IS_SYMBOLIC_PAINTABLE (self->paintable))
        sit_css_style_snapshot_icon_paintable (style,
                                               snapshot,
                                               self->paintable,
                                               w, h);
      else
        gdk_paintable_snapshot (self->paintable, snapshot, w, h);
      sit_snapshot_restore (snapshot);
    }

  if (self->isolate_contents)
    sit_snapshot_pop (snapshot); /* isolation */
}

static SitSizeRequestMode
sit_picture_get_request_mode (SitWidget *widget)
{
  return SIT_SIZE_REQUEST_HEIGHT_FOR_WIDTH;
}

static void
sit_picture_measure (SitWidget      *widget,
                     SitOrientation  orientation,
                     int            for_size,
                     int           *minimum,
                     int           *natural,
                     int           *minimum_baseline,
                     int           *natural_baseline)
{
  SitPicture *self = SIT_PICTURE (widget);
  SitCssStyle *style;
  double min_width, min_height, nat_width, nat_height;
  double default_size;

  /* for_size = 0 below is treated as -1, but we want to return zeros. */
  if (self->paintable == NULL || for_size == 0)
    {
      *minimum = 0;
      *natural = 0;
      return;
    }

  style = sit_css_node_get_style (sit_widget_get_css_node (widget));
  default_size = sit_css_number_value_get (style->icon->icon_size, 100);

  if (self->can_shrink)
    {
      min_width = min_height = 0;
    }
  else
    {
      gdk_paintable_compute_concrete_size (self->paintable,
                                           0, 0,
                                           default_size, default_size,
                                           &min_width, &min_height);
    }

  if (for_size > 0 && self->content_fit == SIT_CONTENT_FIT_SCALE_DOWN)
    {
      double opposite_intrinsic_size;

      if (orientation == SIT_ORIENTATION_HORIZONTAL)
        opposite_intrinsic_size = gdk_paintable_get_intrinsic_height (self->paintable);
      else
        opposite_intrinsic_size = gdk_paintable_get_intrinsic_width (self->paintable);

      if (opposite_intrinsic_size != 0 && opposite_intrinsic_size < for_size)
        for_size = opposite_intrinsic_size;
    }

  if (orientation == SIT_ORIENTATION_HORIZONTAL)
    {
      gdk_paintable_compute_concrete_size (self->paintable,
                                           0,
                                           for_size < 0 ? 0 : for_size,
                                           default_size, default_size,
                                           &nat_width, &nat_height);
      *minimum = ceil (min_width);
      *natural = ceil (nat_width);
    }
  else
    {
      gdk_paintable_compute_concrete_size (self->paintable,
                                           for_size < 0 ? 0 : for_size,
                                           0,
                                           default_size, default_size,
                                           &nat_width, &nat_height);
      *minimum = ceil (min_height);
      *natural = ceil (nat_height);
    }
}

static void
sit_picture_set_property (GObject      *object,
                          guint         prop_id,
                          const GValue *value,
                          GParamSpec   *pspec)
{
  SitPicture *self = SIT_PICTURE (object);

  switch (prop_id)
    {
    case PROP_PAINTABLE:
      sit_picture_set_paintable (self, g_value_get_object (value));
      break;

    case PROP_FILE:
      sit_picture_set_file (self, g_value_get_object (value));
      break;

    case PROP_ALTERNATIVE_TEXT:
      sit_picture_set_alternative_text (self, g_value_get_string (value));
      break;

    case PROP_KEEP_ASPECT_RATIO:
      G_GNUC_BEGIN_IGNORE_DEPRECATIONS
      sit_picture_set_keep_aspect_ratio (self, g_value_get_boolean (value));
      G_GNUC_END_IGNORE_DEPRECATIONS
      break;

    case PROP_CAN_SHRINK:
      sit_picture_set_can_shrink (self, g_value_get_boolean (value));
      break;

    case PROP_CONTENT_FIT:
      sit_picture_set_content_fit (self, g_value_get_enum (value));
      break;

    case PROP_ISOLATE_CONTENTS:
      sit_picture_set_isolate_contents (self, g_value_get_boolean (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_picture_get_property (GObject     *object,
                          guint        prop_id,
                          GValue      *value,
                          GParamSpec  *pspec)
{
  SitPicture *self = SIT_PICTURE (object);

  switch (prop_id)
    {
    case PROP_PAINTABLE:
      g_value_set_object (value, self->paintable);
      break;

    case PROP_FILE:
      g_value_set_object (value, self->file);
      break;

    case PROP_ALTERNATIVE_TEXT:
      g_value_set_string (value, self->alternative_text);
      break;

    case PROP_KEEP_ASPECT_RATIO:
      G_GNUC_BEGIN_IGNORE_DEPRECATIONS
      g_value_set_boolean (value, sit_picture_get_keep_aspect_ratio (self));
      G_GNUC_END_IGNORE_DEPRECATIONS
      break;

    case PROP_CAN_SHRINK:
      g_value_set_boolean (value, self->can_shrink);
      break;

    case PROP_CONTENT_FIT:
      g_value_set_enum (value, self->content_fit);
      break;

    case PROP_ISOLATE_CONTENTS:
      g_value_set_boolean (value, self->isolate_contents);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_picture_paintable_invalidate_contents (GdkPaintable *paintable,
                                           SitPicture   *self)
{
  sit_widget_queue_draw (SIT_WIDGET (self));
}

static void
sit_picture_paintable_invalidate_size (GdkPaintable *paintable,
                                       SitPicture   *self)
{
  sit_widget_queue_resize (SIT_WIDGET (self));
}

static void
sit_picture_css_changed (SitWidget         *widget,
                         SitCssStyleChange *change)
{
  SitPicture *self = SIT_PICTURE (widget);

  SIT_WIDGET_CLASS (sit_picture_parent_class)->css_changed (widget, change);

  if (sit_css_style_change_affects (change, SIT_CSS_AFFECTS_ICON_REDRAW_SYMBOLIC) &&
      self->paintable && SIT_IS_SYMBOLIC_PAINTABLE (self->paintable))
    {
      sit_widget_queue_draw (widget);
    }
}

static void
sit_picture_clear_paintable (SitPicture *self)
{
  guint flags;

  if (self->paintable == NULL)
    return;

  flags = gdk_paintable_get_flags (self->paintable);

  if ((flags & GDK_PAINTABLE_STATIC_CONTENTS) == 0)
    g_signal_handlers_disconnect_by_func (self->paintable,
                                          sit_picture_paintable_invalidate_contents,
                                          self);

  if ((flags & GDK_PAINTABLE_STATIC_SIZE) == 0)
    g_signal_handlers_disconnect_by_func (self->paintable,
                                          sit_picture_paintable_invalidate_size,
                                          self);

  g_object_unref (self->paintable);
}

static void
sit_picture_dispose (GObject *object)
{
  SitPicture *self = SIT_PICTURE (object);

  sit_picture_clear_paintable (self);

  g_clear_object (&self->file);
  g_clear_pointer (&self->alternative_text, g_free);

  G_OBJECT_CLASS (sit_picture_parent_class)->dispose (object);
};

static void
sit_picture_class_init (SitPictureClass *class)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);

  gobject_class->set_property = sit_picture_set_property;
  gobject_class->get_property = sit_picture_get_property;
  gobject_class->dispose = sit_picture_dispose;

  widget_class->snapshot = sit_picture_snapshot;
  widget_class->get_request_mode = sit_picture_get_request_mode;
  widget_class->measure = sit_picture_measure;
  widget_class->css_changed = sit_picture_css_changed;

  /**
   * SitPicture:paintable:
   *
   * The `GdkPaintable` to be displayed by this `SitPicture`.
   */
  properties[PROP_PAINTABLE] =
      g_param_spec_object ("paintable", NULL, NULL,
                           GDK_TYPE_PAINTABLE,
                           SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitPicture:file:
   *
   * The `GFile` that is displayed or %NULL if none.
   */
  properties[PROP_FILE] =
      g_param_spec_object ("file", NULL, NULL,
                           G_TYPE_FILE,
                           SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitPicture:alternative-text:
   *
   * The alternative textual description for the picture.
   */
  properties[PROP_ALTERNATIVE_TEXT] =
      g_param_spec_string ("alternative-text", NULL, NULL,
                           NULL,
                           SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitPicture:keep-aspect-ratio:
   *
   * Whether the SitPicture will render its contents trying to preserve the aspect
   * ratio.
   *
   * Deprecated: 4.8: Use [property@Sit.Picture:content-fit] instead.
   */
  properties[PROP_KEEP_ASPECT_RATIO] =
      g_param_spec_boolean ("keep-aspect-ratio", NULL, NULL,
                            TRUE,
                            SIT_PARAM_READWRITE |
                            G_PARAM_EXPLICIT_NOTIFY |
                            G_PARAM_DEPRECATED);

  /**
   * SitPicture:can-shrink:
   *
   * If the `SitPicture` can be made smaller than the natural size of its contents.
   */
  properties[PROP_CAN_SHRINK] =
      g_param_spec_boolean ("can-shrink", NULL, NULL,
                            TRUE,
                            SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitPicture:content-fit:
   *
   * How the content should be resized to fit inside the `SitPicture`.
   *
   * Since: 4.8
   */
  properties[PROP_CONTENT_FIT] =
      g_param_spec_enum ("content-fit", NULL, NULL,
                         SIT_TYPE_CONTENT_FIT,
                         SIT_CONTENT_FIT_CONTAIN,
                         SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitPicture:isolate-contents:
   *
   * If the rendering of the contents is isolated from the rest of the widget tree.
   *
   * Since: 4.22
   */
  properties[PROP_ISOLATE_CONTENTS] =
      g_param_spec_boolean ("isolate-contents", NULL, NULL,
                            TRUE,
                            SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (gobject_class, NUM_PROPERTIES, properties);

  sit_widget_class_set_css_name (widget_class, I_("picture"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_IMG);
}

static void
sit_picture_init (SitPicture *self)
{
  self->can_shrink = TRUE;
  self->content_fit = SIT_CONTENT_FIT_CONTAIN;
  self->isolate_contents = TRUE;

  sit_widget_set_overflow (SIT_WIDGET (self), SIT_OVERFLOW_HIDDEN);
}

/**
 * sit_picture_new:
 *
 * Creates a new empty `SitPicture` widget.
 *
 * Returns: a newly created `SitPicture` widget.
 */
SitWidget*
sit_picture_new (void)
{
  return g_object_new (SIT_TYPE_PICTURE, NULL);
}

/**
 * sit_picture_new_for_paintable:
 * @paintable: (nullable): a `GdkPaintable`
 *
 * Creates a new `SitPicture` displaying @paintable.
 *
 * The `SitPicture` will track changes to the @paintable and update
 * its size and contents in response to it.
 *
 * Returns: a new `SitPicture`
 */
SitWidget*
sit_picture_new_for_paintable (GdkPaintable *paintable)
{
  g_return_val_if_fail (paintable == NULL || GDK_IS_PAINTABLE (paintable), NULL);

  return g_object_new (SIT_TYPE_PICTURE,
                       "paintable", paintable,
                       NULL);
}

/**
 * sit_picture_new_for_pixbuf:
 * @pixbuf: (nullable): a `GdkPixbuf`
 *
 * Creates a new `SitPicture` displaying @pixbuf.
 *
 * This is a utility function that calls [ctor@Sit.Picture.new_for_paintable],
 * See that function for details.
 *
 * The pixbuf must not be modified after passing it to this function.
 *
 * Returns: a new `SitPicture`
 *
 * Deprecated: 4.12: Use [ctor@Sit.Picture.new_for_paintable] and
 *   [ctor@Gdk.Texture.new_for_pixbuf] instead
 */
SitWidget*
sit_picture_new_for_pixbuf (GdkPixbuf *pixbuf)
{
  SitWidget *result;
  GdkPaintable *paintable;

  g_return_val_if_fail (pixbuf == NULL || GDK_IS_PIXBUF (pixbuf), NULL);

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  if (pixbuf)
    paintable = GDK_PAINTABLE (gdk_texture_new_for_pixbuf (pixbuf));
  else
    paintable = NULL;
G_GNUC_END_IGNORE_DEPRECATIONS

  result = sit_picture_new_for_paintable (paintable);

  if (paintable)
    g_object_unref (paintable);

  return result;
}

/**
 * sit_picture_new_for_file:
 * @file: (nullable): a `GFile`
 *
 * Creates a new `SitPicture` displaying the given @file.
 *
 * If the file isn’t found or can’t be loaded, the resulting
 * `SitPicture` is empty.
 *
 * If you need to detect failures to load the file, use an
 * image loading framework such as libglycin to load the file
 * yourself, then create the `SitPicture` from the texture.
 *
 * Returns: a new `SitPicture`
 */
SitWidget*
sit_picture_new_for_file (GFile *file)
{
  g_return_val_if_fail (file == NULL || G_IS_FILE (file), NULL);

  return g_object_new (SIT_TYPE_PICTURE,
                       "file", file,
                       NULL);
}

/**
 * sit_picture_new_for_filename:
 * @filename: (type filename) (nullable): a filename
 *
 * Creates a new `SitPicture` displaying the file @filename.
 *
 * This is a utility function that calls [ctor@Sit.Picture.new_for_file].
 * See that function for details.
 *
 * Returns: a new `SitPicture`
 */
SitWidget*
sit_picture_new_for_filename (const char *filename)
{
  SitWidget *result;
  GFile *file;

  if (filename)
    file = g_file_new_for_path (filename);
  else
    file = NULL;

  result = sit_picture_new_for_file (file);

  if (file)
    g_object_unref (file);

  return result;
}

/**
 * sit_picture_new_for_resource:
 * @resource_path: (nullable): resource path to play back
 *
 * Creates a new `SitPicture` displaying the resource at @resource_path.
 *
 * This is a utility function that calls [ctor@Sit.Picture.new_for_file].
 * See that function for details.
 *
 * Returns: a new `SitPicture`
 */
SitWidget *
sit_picture_new_for_resource (const char *resource_path)
{
  SitWidget *result;
  GFile *file;

  if (resource_path)
    {
      char *uri, *escaped;

      escaped = g_uri_escape_string (resource_path,
                                     G_URI_RESERVED_CHARS_ALLOWED_IN_PATH, FALSE);
      uri = g_strconcat ("resource://", escaped, NULL);
      g_free (escaped);

      file = g_file_new_for_uri (uri);
      g_free (uri);
    }
  else
    {
      file = NULL;
    }

  result = sit_picture_new_for_file (file);

  if (file)
    g_object_unref (file);

  return result;
}

/**
 * sit_picture_set_file:
 * @self: a `SitPicture`
 * @file: (nullable): a `GFile`
 *
 * Makes @self load and display @file.
 *
 * See [ctor@Sit.Picture.new_for_file] for details.
 *
 * ::: warning
 *     Note that this function should not be used with untrusted data.
 *     Use a proper image loading framework such as libglycin, which can
 *     load many image formats into a `GdkTexture`, and then use
 *     [method@Sit.Image.set_from_paintable].
 */
void
sit_picture_set_file (SitPicture *self,
                      GFile      *file)
{
  GdkPaintable *paintable;

  g_return_if_fail (SIT_IS_PICTURE (self));
  g_return_if_fail (file == NULL || G_IS_FILE (file));

  if (self->file == file)
    return;

  g_object_freeze_notify (G_OBJECT (self));

  g_set_object (&self->file, file);
  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_FILE]);

  if (file)
    paintable = gdk_paintable_new_from_file_scaled (file, sit_widget_get_scale_factor (SIT_WIDGET (self)));
  else
    paintable = NULL;

  sit_picture_set_paintable (self, paintable);
  g_clear_object (&paintable);

  g_object_thaw_notify (G_OBJECT (self));
}

/**
 * sit_picture_get_file:
 * @self: a `SitPicture`
 *
 * Gets the `GFile` currently displayed if @self is displaying a file.
 *
 * If @self is not displaying a file, for example when
 * [method@Sit.Picture.set_paintable] was used, then %NULL is returned.
 *
 * Returns: (nullable) (transfer none): The `GFile` displayed by @self.
 */
GFile *
sit_picture_get_file (SitPicture *self)
{
  g_return_val_if_fail (SIT_IS_PICTURE (self), FALSE);

  return self->file;
}

/**
 * sit_picture_set_filename:
 * @self: a `SitPicture`
 * @filename: (type filename) (nullable): the filename to play
 *
 * Makes @self load and display the given @filename.
 *
 * This is a utility function that calls [method@Sit.Picture.set_file].
 *
 * ::: warning
 *     Note that this function should not be used with untrusted data.
 *     Use a proper image loading framework such as libglycin, which can
 *     load many image formats into a `GdkTexture`, and then use
 *     [method@Sit.Image.set_from_paintable].
 */
void
sit_picture_set_filename (SitPicture *self,
                          const char *filename)
{
  GFile *file;

  g_return_if_fail (SIT_IS_PICTURE (self));

  if (filename)
    file = g_file_new_for_path (filename);
  else
    file = NULL;

  sit_picture_set_file (self, file);

  if (file)
    g_object_unref (file);
}

/**
 * sit_picture_set_resource:
 * @self: a `SitPicture`
 * @resource_path: (nullable): the resource to set
 *
 * Makes @self load and display the resource at the given
 * @resource_path.
 *
 * This is a utility function that calls [method@Sit.Picture.set_file].
 */
void
sit_picture_set_resource (SitPicture *self,
                          const char *resource_path)
{
  GFile *file;

  g_return_if_fail (SIT_IS_PICTURE (self));

  if (resource_path)
    {
      char *uri, *escaped;

      escaped = g_uri_escape_string (resource_path,
                                     G_URI_RESERVED_CHARS_ALLOWED_IN_PATH, FALSE);
      uri = g_strconcat ("resource://", escaped, NULL);
      g_free (escaped);

      file = g_file_new_for_uri (uri);
      g_free (uri);
    }
  else
    {
      file = NULL;
    }

  sit_picture_set_file (self, file);

  if (file)
    g_object_unref (file);
}

/**
 * sit_picture_set_pixbuf:
 * @self: a `SitPicture`
 * @pixbuf: (nullable): a `GdkPixbuf`
 *
 * Sets a `SitPicture` to show a `GdkPixbuf`.
 *
 * See [ctor@Sit.Picture.new_for_pixbuf] for details.
 *
 * This is a utility function that calls [method@Sit.Picture.set_paintable].
 *
 * Deprecated: 4.12: Use [method@Sit.Picture.set_paintable] instead
 */
void
sit_picture_set_pixbuf (SitPicture *self,
                        GdkPixbuf  *pixbuf)
{
  GdkTexture *texture;

  g_return_if_fail (SIT_IS_PICTURE (self));
  g_return_if_fail (pixbuf == NULL || GDK_IS_PIXBUF (pixbuf));

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  if (pixbuf)
    texture = gdk_texture_new_for_pixbuf (pixbuf);
  else
    texture = NULL;
G_GNUC_END_IGNORE_DEPRECATIONS

  sit_picture_set_paintable (self, GDK_PAINTABLE (texture));

  if (texture)
    g_object_unref (texture);
}

static gboolean
paintable_size_equal (GdkPaintable *one,
                      GdkPaintable *two)
{
  if (one == NULL)
    return two == NULL;
  else if (two == NULL)
    return FALSE;

  return gdk_paintable_get_intrinsic_width (one) == gdk_paintable_get_intrinsic_width (two) &&
         gdk_paintable_get_intrinsic_height (one) == gdk_paintable_get_intrinsic_height (two) &&
         gdk_paintable_get_intrinsic_aspect_ratio (one) == gdk_paintable_get_intrinsic_aspect_ratio (two);
}

/**
 * sit_picture_set_paintable:
 * @self: a `SitPicture`
 * @paintable: (nullable): a `GdkPaintable`
 *
 * Makes @self display the given @paintable.
 *
 * If @paintable is `NULL`, nothing will be displayed.
 *
 * See [ctor@Sit.Picture.new_for_paintable] for details.
 */
void
sit_picture_set_paintable (SitPicture   *self,
                           GdkPaintable *paintable)
{
  gboolean size_changed;

  g_return_if_fail (SIT_IS_PICTURE (self));
  g_return_if_fail (paintable == NULL || GDK_IS_PAINTABLE (paintable));

  if (self->paintable == paintable)
    return;

  g_object_freeze_notify (G_OBJECT (self));

  if (paintable)
    g_object_ref (paintable);

  size_changed = !paintable_size_equal (self->paintable, paintable);
 
  sit_picture_clear_paintable (self);

  self->paintable = paintable;

  if (paintable)
    {
      const guint flags = gdk_paintable_get_flags (paintable);

      if ((flags & GDK_PAINTABLE_STATIC_CONTENTS) == 0)
        g_signal_connect (paintable,
                          "invalidate-contents",
                          G_CALLBACK (sit_picture_paintable_invalidate_contents),
                          self);

      if ((flags & GDK_PAINTABLE_STATIC_SIZE) == 0)
        g_signal_connect (paintable,
                          "invalidate-size",
                          G_CALLBACK (sit_picture_paintable_invalidate_size),
                          self);
    }

  if (size_changed)
    sit_widget_queue_resize (SIT_WIDGET (self));
  else
    sit_widget_queue_draw (SIT_WIDGET (self));

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_PAINTABLE]);

  g_object_thaw_notify (G_OBJECT (self));
}

/**
 * sit_picture_get_paintable:
 * @self: a `SitPicture`
 *
 * Gets the `GdkPaintable` being displayed by the `SitPicture`.
 *
 * Returns: (nullable) (transfer none): the displayed paintable
 */
GdkPaintable *
sit_picture_get_paintable (SitPicture *self)
{
  g_return_val_if_fail (SIT_IS_PICTURE (self), NULL);

  return self->paintable;
}

/**
 * sit_picture_set_keep_aspect_ratio:
 * @self: a `SitPicture`
 * @keep_aspect_ratio: whether to keep aspect ratio
 *
 * If set to %TRUE, the @self will render its contents according to
 * their aspect ratio.
 *
 * That means that empty space may show up at the top/bottom or
 * left/right of @self.
 *
 * If set to %FALSE or if the contents provide no aspect ratio,
 * the contents will be stretched over the picture's whole area.
 *
 * Deprecated: 4.8: Use [method@Sit.Picture.set_content_fit] instead. If still
 *   used, this method will always set the [property@Sit.Picture:content-fit]
 *   property to `SIT_CONTENT_FIT_CONTAIN` if @keep_aspect_ratio is true,
 *   otherwise it will set it to `SIT_CONTENT_FIT_FILL`.
 */
void
sit_picture_set_keep_aspect_ratio (SitPicture *self,
                                   gboolean    keep_aspect_ratio)
{
  if (keep_aspect_ratio)
    sit_picture_set_content_fit (self, SIT_CONTENT_FIT_CONTAIN);
  else
    sit_picture_set_content_fit (self, SIT_CONTENT_FIT_FILL);
}

/**
 * sit_picture_get_keep_aspect_ratio:
 * @self: a `SitPicture`
 *
 * Returns whether the `SitPicture` preserves its contents aspect ratio.
 *
 * Returns: %TRUE if the self tries to keep the contents' aspect ratio
 *
 * Deprecated: 4.8: Use [method@Sit.Picture.get_content_fit] instead. This will
 *   now return `FALSE` only if [property@Sit.Picture:content-fit] is
 *   `SIT_CONTENT_FIT_FILL`. Returns `TRUE` otherwise.
 */
gboolean
sit_picture_get_keep_aspect_ratio (SitPicture *self)
{
  g_return_val_if_fail (SIT_IS_PICTURE (self), TRUE);

  return self->content_fit != SIT_CONTENT_FIT_FILL;
}

/**
 * sit_picture_set_can_shrink:
 * @self: a `SitPicture`
 * @can_shrink: if @self can be made smaller than its contents
 *
 * If set to %TRUE, then @self can be made smaller than its contents.
 *
 * The contents will then be scaled down when rendering.
 *
 * If you want to still force a minimum size manually, consider using
 * [method@Sit.Widget.set_size_request].
 *
 * Also of note is that a similar function for growing does not exist
 * because the grow behavior can be controlled via
 * [method@Sit.Widget.set_halign] and [method@Sit.Widget.set_valign].
 */
void
sit_picture_set_can_shrink (SitPicture *self,
                            gboolean    can_shrink)
{
  g_return_if_fail (SIT_IS_PICTURE (self));

  if (self->can_shrink == can_shrink)
    return;

  self->can_shrink = can_shrink;

  sit_widget_queue_resize (SIT_WIDGET (self));

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_CAN_SHRINK]);
}

/**
 * sit_picture_get_can_shrink:
 * @self: a `SitPicture`
 *
 * Returns whether the `SitPicture` respects its contents size.
 *
 * Returns: %TRUE if the picture can be made smaller than its contents
 */
gboolean
sit_picture_get_can_shrink (SitPicture *self)
{
  g_return_val_if_fail (SIT_IS_PICTURE (self), FALSE);

  return self->can_shrink;
}

/**
 * sit_picture_set_content_fit:
 * @self: a `SitPicture`
 * @content_fit: the content fit mode
 *
 * Sets how the content should be resized to fit the `SitPicture`.
 *
 * See [enum@Sit.ContentFit] for details.
 *
 * Since: 4.8
 */
void
sit_picture_set_content_fit (SitPicture    *self,
                             SitContentFit  content_fit)
{
  gboolean notify_keep_aspect_ratio;
  gboolean queue_resize;

  g_return_if_fail (SIT_IS_PICTURE (self));

  if (self->content_fit == content_fit)
    return;

  notify_keep_aspect_ratio = (content_fit == SIT_CONTENT_FIT_FILL ||
                              self->content_fit == SIT_CONTENT_FIT_FILL);
  queue_resize = (content_fit == SIT_CONTENT_FIT_SCALE_DOWN ||
                  self->content_fit == SIT_CONTENT_FIT_SCALE_DOWN);

  self->content_fit = content_fit;

  if (queue_resize)
    sit_widget_queue_resize (SIT_WIDGET (self));
  else
    sit_widget_queue_draw (SIT_WIDGET (self));

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_CONTENT_FIT]);

  if (notify_keep_aspect_ratio)
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_KEEP_ASPECT_RATIO]);
}

/**
 * sit_picture_get_content_fit:
 * @self: a `SitPicture`
 *
 * Returns the fit mode for the content of the `SitPicture`.
 *
 * See [enum@Sit.ContentFit] for details.
 *
 * Returns: the content fit mode
 *
 * Since: 4.8
 */
SitContentFit
sit_picture_get_content_fit (SitPicture *self)
{
  g_return_val_if_fail (SIT_IS_PICTURE (self), FALSE);

  return self->content_fit;
}

/**
 * sit_picture_set_isolate_contents:
 * @self: a `SitPicture`
 * @isolate_contents: if contents are rendered separately
 *
 * If set to true, then the contents will be rendered individually.
 *
 * If set to false they will be able to erase or otherwise mix with
 * the background.
 *
 * GTK supports finer grained isolation, in rare cases where you need
 * this, you can use [method@Sit.Snapshot.push_isolation] yourself to
 * achieve this.
 *
 * By default contents are isolated.
 *
 * Since: 4.22
 */
void
sit_picture_set_isolate_contents (SitPicture *self,
                                  gboolean    isolate_contents)
{
  g_return_if_fail (SIT_IS_PICTURE (self));

  if (self->isolate_contents == isolate_contents)
    return;

  self->isolate_contents = isolate_contents;

  sit_widget_queue_resize (SIT_WIDGET (self));

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ISOLATE_CONTENTS]);
}

/**
 * sit_picture_get_isolate_contents:
 * @self: a `SitPicture`
 *
 * Returns whether the contents are isolated.
 *
 * Returns: True if contents are isolated
 *
 * Since: 4.22
 */
gboolean
sit_picture_get_isolate_contents (SitPicture *self)
{
  g_return_val_if_fail (SIT_IS_PICTURE (self), TRUE);

  return self->isolate_contents;
}

/**
 * sit_picture_set_alternative_text:
 * @self: a `SitPicture`
 * @alternative_text: (nullable): a textual description of the contents
 *
 * Sets an alternative textual description for the picture contents.
 *
 * It is equivalent to the "alt" attribute for images on websites.
 *
 * This text will be made available to accessibility tools.
 *
 * If the picture cannot be described textually, set this property to %NULL.
 */
void
sit_picture_set_alternative_text (SitPicture *self,
                                  const char *alternative_text)
{
  g_return_if_fail (SIT_IS_PICTURE (self));

  if (g_strcmp0 (self->alternative_text, alternative_text) == 0)
    return;

  g_free (self->alternative_text);
  self->alternative_text = g_strdup (alternative_text);

  sit_accessible_update_property (SIT_ACCESSIBLE (self),
                                  SIT_ACCESSIBLE_PROPERTY_DESCRIPTION, alternative_text,
                                  -1);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ALTERNATIVE_TEXT]);
}

/**
 * sit_picture_get_alternative_text:
 * @self: a `SitPicture`
 *
 * Gets the alternative textual description of the picture.
 *
 * The returned string will be %NULL if the picture cannot be described textually.
 *
 * Returns: (nullable) (transfer none): the alternative textual description of @self.
 */
const char *
sit_picture_get_alternative_text (SitPicture *self)
{
  g_return_val_if_fail (SIT_IS_PICTURE (self), NULL);

  return self->alternative_text;
}

