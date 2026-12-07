/* GTK - The GIMP Toolkit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
 * Copyright (C) 2001 Red Hat, Inc.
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

/*
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

#include "config.h"

#include "sitscale.h"

#include "sitadjustment.h"
#include "sitbuildable.h"
#include "sitbuilderprivate.h"
#include "sitgizmoprivate.h"
#include "sitlabel.h"
#include "sitmarshalers.h"
#include "sitorientable.h"
#include "sitprivate.h"
#include "sitrangeprivate.h"
#include "sittypebuiltins.h"
#include "sitwidgetprivate.h"

#include <math.h>
#include <stdlib.h>


/**
 * SitScale:
 *
 * Allows to select a numeric value with a slider control.
 *
 * <picture>
 *   <source srcset="scales-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitScale" src="scales.png">
 * </picture>
 *
 * To use it, you’ll probably want to investigate the methods on its base
 * class, [class@Sit.Range], in addition to the methods for `SitScale` itself.
 * To set the value of a scale, you would normally use [method@Sit.Range.set_value].
 * To detect changes to the value, you would normally use the
 * [signal@Sit.Range::value-changed] signal.
 *
 * Note that using the same upper and lower bounds for the `SitScale` (through
 * the `SitRange` methods) will hide the slider itself. This is useful for
 * applications that want to show an undeterminate value on the scale, without
 * changing the layout of the application (such as movie or music players).
 *
 * # SitScale as SitBuildable
 *
 * `SitScale` supports a custom `<marks>` element, which can contain multiple
 * `<mark\>` elements. The “value” and “position” attributes have the same
 * meaning as [method@Sit.Scale.add_mark] parameters of the same name. If
 * the element is not empty, its content is taken as the markup to show at
 * the mark. It can be translated with the usual ”translatable” and
 * “context” attributes.
 *
 * # Shortcuts and Gestures
 *
 * `SitPopoverMenu` supports the following keyboard shortcuts:
 *
 * - Arrow keys, <kbd>+</kbd> and <kbd>-</kbd> will increment or decrement
 *   by step, or by page when combined with <kbd>Ctrl</kbd>.
 * - <kbd>PgUp</kbd> and <kbd>PgDn</kbd> will increment or decrement by page.
 * - <kbd>Home</kbd> and <kbd>End</kbd> will set the minimum or maximum value.
 *
 * # CSS nodes
 *
 * ```
 * scale[.fine-tune][.marks-before][.marks-after]
 * ├── [value][.top][.right][.bottom][.left]
 * ├── marks.top
 * │   ├── mark
 * │   ┊    ├── [label]
 * │   ┊    ╰── indicator
 * ┊   ┊
 * │   ╰── mark
 * ├── marks.bottom
 * │   ├── mark
 * │   ┊    ├── indicator
 * │   ┊    ╰── [label]
 * ┊   ┊
 * │   ╰── mark
 * ╰── trough
 *     ├── [fill]
 *     ├── [highlight]
 *     ╰── slider
 * ```
 *
 * `SitScale` has a main CSS node with name scale and a subnode for its contents,
 * with subnodes named trough and slider.
 *
 * The main node gets the style class .fine-tune added when the scale is in
 * 'fine-tuning' mode.
 *
 * If the scale has an origin (see [method@Sit.Scale.set_has_origin]), there is
 * a subnode with name highlight below the trough node that is used for rendering
 * the highlighted part of the trough.
 *
 * If the scale is showing a fill level (see [method@Sit.Range.set_show_fill_level]),
 * there is a subnode with name fill below the trough node that is used for
 * rendering the filled in part of the trough.
 *
 * If marks are present, there is a marks subnode before or after the trough
 * node, below which each mark gets a node with name mark. The marks nodes get
 * either the .top or .bottom style class.
 *
 * The mark node has a subnode named indicator. If the mark has text, it also
 * has a subnode named label. When the mark is either above or left of the
 * scale, the label subnode is the first when present. Otherwise, the indicator
 * subnode is the first.
 *
 * The main CSS node gets the 'marks-before' and/or 'marks-after' style classes
 * added depending on what marks are present.
 *
 * If the scale is displaying the value (see [property@Sit.Scale:draw-value]),
 * there is subnode with name value. This node will get the .top or .bottom style
 * classes similar to the marks node.
 *
 * # Accessibility
 *
 * `SitScale` uses the [enum@Sit.AccessibleRole.slider] role.
 */


#define	MAX_DIGITS	(64)	/* don't change this,
				 * a) you don't need to and
				 * b) you might cause buffer overflows in
				 *    unrelated code portions otherwise
				 */

typedef struct _SitScaleMark SitScaleMark;

typedef struct _SitScalePrivate       SitScalePrivate;
struct _SitScalePrivate
{
  GSList       *marks;

  SitWidget    *value_widget;
  SitWidget    *top_marks_widget;
  SitWidget    *bottom_marks_widget;

  int           digits;

  guint         draw_value : 1;
  guint         value_pos  : 2;

  SitScaleFormatValueFunc format_value_func;
  gpointer format_value_func_user_data;
  GDestroyNotify format_value_func_destroy_notify;
};

struct _SitScaleMark
{
  double           value;
  int              stop_position;
  SitPositionType  position; /* always SIT_POS_TOP or SIT_POS_BOTTOM */
  char            *markup;
  SitWidget       *label_widget;
  SitWidget       *indicator_widget;
  SitWidget       *widget;
};

enum {
  PROP_0,
  PROP_DIGITS,
  PROP_DRAW_VALUE,
  PROP_HAS_ORIGIN,
  PROP_VALUE_POS,
  LAST_PROP
};


static GParamSpec *properties[LAST_PROP];

static void     sit_scale_set_property            (GObject        *object,
                                                   guint           prop_id,
                                                   const GValue   *value,
                                                   GParamSpec     *pspec);
static void     sit_scale_get_property            (GObject        *object,
                                                   guint           prop_id,
                                                   GValue         *value,
                                                   GParamSpec     *pspec);
static void     sit_scale_measure (SitWidget      *widget,
                                   SitOrientation  orientation,
                                   int             for_size,
                                   int            *minimum,
                                   int            *natural,
                                   int            *minimum_baseline,
                                   int            *natural_baseline);
static void     sit_scale_get_range_border        (SitRange       *range,
                                                   SitBorder      *border);
static void     sit_scale_finalize                (GObject        *object);
static void     sit_scale_real_get_layout_offsets (SitScale       *scale,
                                                   int            *x,
                                                   int            *y);
static void     sit_scale_buildable_interface_init   (SitBuildableIface  *iface);
static gboolean sit_scale_buildable_custom_tag_start (SitBuildable       *buildable,
                                                      SitBuilder         *builder,
                                                      GObject            *child,
                                                      const char         *tagname,
                                                      SitBuildableParser *parser,
                                                      gpointer           *data);
static void     sit_scale_buildable_custom_finished  (SitBuildable       *buildable,
                                                      SitBuilder         *builder,
                                                      GObject            *child,
                                                      const char         *tagname,
                                                      gpointer            user_data);
static char   * sit_scale_format_value               (SitScale           *scale,
                                                      double              value);


G_DEFINE_TYPE_WITH_CODE (SitScale, sit_scale, SIT_TYPE_RANGE,
                         G_ADD_PRIVATE (SitScale)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
                                                sit_scale_buildable_interface_init))

static int
compare_marks (gconstpointer a, gconstpointer b, gpointer data)
{
  gboolean inverted = GPOINTER_TO_INT (data);
  int val;
  const SitScaleMark *ma, *mb;

  val = inverted ? -1 : 1;

  ma = a; mb = b;

  return (ma->value > mb->value) ? val : ((ma->value < mb->value) ? -val : 0);
}

static void
update_label_request (SitScale *scale)
{
  SitScalePrivate *priv = sit_scale_get_instance_private (scale);
  SitAdjustment *adjustment = sit_range_get_adjustment (SIT_RANGE (scale));
  double lowest_value, highest_value;
  char *text;
  int size = 0;
  int min;

  g_assert (priv->value_widget != NULL);

  lowest_value = sit_adjustment_get_lower (adjustment);
  highest_value = sit_adjustment_get_upper (adjustment);

  sit_widget_set_size_request (priv->value_widget, -1, -1);

  text = sit_scale_format_value (scale, lowest_value);
  sit_label_set_label (SIT_LABEL (priv->value_widget), text);

  sit_widget_measure (priv->value_widget, SIT_ORIENTATION_HORIZONTAL, -1,
                      &min, NULL, NULL, NULL);
  size = MAX (size, min);
  g_free (text);

  text = sit_scale_format_value (scale, highest_value);
  sit_label_set_label (SIT_LABEL (priv->value_widget), text);

  sit_widget_measure (priv->value_widget, SIT_ORIENTATION_HORIZONTAL, -1,
                      &min, NULL, NULL, NULL);
  size = MAX (size, min);
  g_free (text);

  text = sit_scale_format_value (scale, sit_adjustment_get_value (adjustment));
  sit_widget_set_size_request (priv->value_widget, size, -1);
  sit_label_set_label (SIT_LABEL (priv->value_widget), text);
  g_free (text);
}

static void
sit_scale_notify (GObject    *object,
                  GParamSpec *pspec)
{
  SitScale *scale = SIT_SCALE (object);
  SitScalePrivate *priv = sit_scale_get_instance_private (scale);

  if (strcmp (pspec->name, "inverted") == 0)
    {
      SitScaleMark *mark;
      GSList *m;
      int i, n;
      double *values;

      priv->marks = g_slist_sort_with_data (priv->marks,
                                            compare_marks,
                                            GINT_TO_POINTER (sit_range_get_inverted (SIT_RANGE (scale))));

      n = g_slist_length (priv->marks);
      values = g_new (double, n);
      for (m = priv->marks, i = 0; m; m = m->next, i++)
        {
          mark = m->data;
          values[i] = mark->value;
        }

      _sit_range_set_stop_values (SIT_RANGE (scale), values, n);

      if (priv->top_marks_widget)
        sit_widget_queue_resize (priv->top_marks_widget);

      if (priv->bottom_marks_widget)
        sit_widget_queue_resize (priv->bottom_marks_widget);

      g_free (values);
    }
  else if (strcmp (pspec->name, "adjustment") == 0)
    {
      if (priv->value_widget)
        update_label_request (scale);
    }

  if (G_OBJECT_CLASS (sit_scale_parent_class)->notify)
    G_OBJECT_CLASS (sit_scale_parent_class)->notify (object, pspec);
}

static void
sit_scale_allocate_value (SitScale *scale)
{
  SitScalePrivate *priv = sit_scale_get_instance_private (scale);
  SitWidget *widget = SIT_WIDGET (scale);
  SitRange *range = SIT_RANGE (widget);
  SitWidget *slider_widget;
  SitAllocation value_alloc;
  int range_width, range_height;
  graphene_rect_t slider_bounds;
  GdkRectangle trough_rect;
  int slider_center_x, slider_center_y, trough_center_x, trough_center_y;

  range_width = sit_widget_get_width (widget);
  range_height = sit_widget_get_height (widget);

  slider_widget = sit_range_get_slider_widget (range);
  if (!sit_widget_compute_bounds (slider_widget, widget, &slider_bounds))
    graphene_rect_init (&slider_bounds, 0, 0, sit_widget_get_width (widget), sit_widget_get_height (widget));

  slider_center_x = slider_bounds.origin.x + slider_bounds.size.width / 2;
  slider_center_y = slider_bounds.origin.y + slider_bounds.size.height / 2;

  sit_range_get_range_rect (range, &trough_rect);

  trough_center_x = trough_rect.x + trough_rect.width / 2;
  trough_center_y = trough_rect.y + trough_rect.height / 2;

  sit_widget_measure (priv->value_widget,
                      SIT_ORIENTATION_HORIZONTAL, -1,
                      &value_alloc.width, NULL,
                      NULL, NULL);
  sit_widget_measure (priv->value_widget,
                      SIT_ORIENTATION_VERTICAL, -1,
                      &value_alloc.height, NULL,
                      NULL, NULL);

  if (sit_orientable_get_orientation (SIT_ORIENTABLE (range)) == SIT_ORIENTATION_HORIZONTAL)
    {
      switch (priv->value_pos)
        {
        case SIT_POS_LEFT:
          value_alloc.x = 0;
          value_alloc.y = trough_center_y - value_alloc.height / 2;
          break;

        case SIT_POS_RIGHT:
          value_alloc.x = range_width - value_alloc.width;
          value_alloc.y = trough_center_y - value_alloc.height / 2;
          break;

        case SIT_POS_TOP:
          value_alloc.x = slider_center_x - value_alloc.width / 2;
          value_alloc.y = 0;
          break;

        case SIT_POS_BOTTOM:
          value_alloc.x = slider_center_x - value_alloc.width / 2;
          value_alloc.y = range_height - value_alloc.height;
          break;

        default:
          g_return_if_reached ();
          break;
        }
    }
  else /* VERTICAL */
    {
      switch (priv->value_pos)
        {
        case SIT_POS_LEFT:
          value_alloc.x = 0;
          value_alloc.y = slider_center_y - value_alloc.height / 2;
          break;

        case SIT_POS_RIGHT:
          value_alloc.x = range_width - value_alloc.width;
          value_alloc.y = slider_center_y - value_alloc.height / 2;
          break;

        case SIT_POS_TOP:
          value_alloc.x = trough_center_x - value_alloc.width / 2;
          value_alloc.y = 0;
          break;

        case SIT_POS_BOTTOM:
          value_alloc.x = trough_center_x - value_alloc.width / 2;
          value_alloc.y = range_height - value_alloc.height;
          break;

        default:
          g_return_if_reached ();
        }
    }

  sit_widget_size_allocate (priv->value_widget, &value_alloc, -1);
}

static void
sit_scale_allocate_mark (SitGizmo *gizmo,
                         int       width,
                         int       height,
                         int       baseline)
{
  SitWidget *widget = SIT_WIDGET (gizmo);
  SitScale *scale = SIT_SCALE (sit_widget_get_parent (sit_widget_get_parent (widget)));
  SitScaleMark *mark = g_object_get_data (G_OBJECT (gizmo), "mark");
  int indicator_width, indicator_height;
  SitAllocation indicator_alloc;
  SitOrientation orientation;

  orientation = sit_orientable_get_orientation (SIT_ORIENTABLE (scale));
  sit_widget_measure (mark->indicator_widget,
                      SIT_ORIENTATION_HORIZONTAL, -1,
                      &indicator_width, NULL,
                      NULL, NULL);
  sit_widget_measure (mark->indicator_widget,
                      SIT_ORIENTATION_VERTICAL, -1,
                      &indicator_height, NULL,
                      NULL, NULL);

  if (orientation == SIT_ORIENTATION_HORIZONTAL)
    {
      indicator_alloc.x = (width - indicator_width) / 2;
      if (mark->position == SIT_POS_TOP)
        indicator_alloc.y =  height - indicator_height;
      else
        indicator_alloc.y = 0;

      indicator_alloc.width = indicator_width;
      indicator_alloc.height = indicator_height;
    }
  else
    {
      if (mark->position == SIT_POS_TOP)
        indicator_alloc.x = width - indicator_width;
      else
        indicator_alloc.x = 0;
      indicator_alloc.y = (height - indicator_height) / 2;
      indicator_alloc.width = indicator_width;
      indicator_alloc.height = indicator_height;
    }

  sit_widget_size_allocate (mark->indicator_widget, &indicator_alloc, baseline);

  if (mark->label_widget)
    {
      SitAllocation label_alloc;

      label_alloc = (SitAllocation) {0, 0, width, height};

      if (orientation == SIT_ORIENTATION_HORIZONTAL)
        {
          label_alloc.height = height - indicator_alloc.height;
          if (mark->position == SIT_POS_BOTTOM)
            label_alloc.y = indicator_alloc.y + indicator_alloc.height;
        }
      else
        {
          label_alloc.width = width - indicator_alloc.width;
          if (mark->position == SIT_POS_BOTTOM)
            label_alloc.x = indicator_alloc.x + indicator_alloc.width;
        }

      sit_widget_size_allocate (mark->label_widget, &label_alloc, baseline);
    }
}

static void
sit_scale_allocate_marks (SitGizmo *gizmo,
                          int       width,
                          int       height,
                          int       baseline)
{
  SitWidget *widget = SIT_WIDGET (gizmo);
  SitScale *scale = SIT_SCALE (sit_widget_get_parent (widget));
  SitScalePrivate *priv = sit_scale_get_instance_private (scale);
  SitOrientation orientation;
  int *marks;
  int i;
  GSList *m;

  orientation = sit_orientable_get_orientation (SIT_ORIENTABLE (scale));
  _sit_range_get_stop_positions (SIT_RANGE (scale), &marks);

  for (m = priv->marks, i = 0; m; m = m->next, i++)
    {
      SitScaleMark *mark = m->data;
      SitAllocation mark_alloc;
      int mark_size;

      if ((mark->position == SIT_POS_TOP && widget == priv->bottom_marks_widget) ||
          (mark->position == SIT_POS_BOTTOM && widget == priv->top_marks_widget))
        continue;

      sit_widget_measure (mark->widget,
                          orientation, -1,
                          &mark_size, NULL,
                          NULL, NULL);
      mark->stop_position = marks[i];

      if (orientation == SIT_ORIENTATION_HORIZONTAL)
        {
          mark_alloc.x = mark->stop_position;
          mark_alloc.y = 0;
          mark_alloc.width = mark_size;
          mark_alloc.height = height;

          mark_alloc.x -= mark_size / 2;
        }
      else
        {
          mark_alloc.x = 0;
          mark_alloc.y = mark->stop_position;
          mark_alloc.width = width;
          mark_alloc.height = mark_size;

          mark_alloc.y -= mark_size / 2;
        }

      sit_widget_size_allocate (mark->widget, &mark_alloc, baseline);
    }

  g_free (marks);
}

static void
sit_scale_size_allocate (SitWidget *widget,
                         int        width,
                         int        height,
                         int        baseline)
{
  SitScale *scale = SIT_SCALE (widget);
  SitScalePrivate *priv = sit_scale_get_instance_private (scale);
  SitAllocation range_rect, marks_rect;
  SitOrientation orientation;

  SIT_WIDGET_CLASS (sit_scale_parent_class)->size_allocate (widget, width, height, baseline);

  orientation = sit_orientable_get_orientation (SIT_ORIENTABLE (widget));
  sit_range_get_range_rect (SIT_RANGE (scale), &range_rect);

  if (orientation == SIT_ORIENTATION_HORIZONTAL)
    {
      int marks_height = 0;

      if (priv->top_marks_widget)
        {
          sit_widget_measure (priv->top_marks_widget,
                              SIT_ORIENTATION_VERTICAL, -1,
                              &marks_height, NULL,
                              NULL, NULL);
          marks_rect.x = 0;
          marks_rect.y = range_rect.y - marks_height;
          marks_rect.width = range_rect.width;
          marks_rect.height = marks_height;
          sit_widget_size_allocate (priv->top_marks_widget, &marks_rect, -1);
        }

      if (priv->bottom_marks_widget)
        {
          sit_widget_measure (priv->bottom_marks_widget,
                              SIT_ORIENTATION_VERTICAL, -1,
                              &marks_height, NULL,
                              NULL, NULL);
          marks_rect.x = 0;
          marks_rect.y = range_rect.y + range_rect.height;
          marks_rect.width = range_rect.width;
          marks_rect.height = marks_height;
          sit_widget_size_allocate (priv->bottom_marks_widget, &marks_rect, -1);
        }
    }
  else
    {
      int marks_width = 0;

      if (priv->top_marks_widget)
        {
          sit_widget_measure (priv->top_marks_widget,
                              SIT_ORIENTATION_HORIZONTAL, -1,
                              &marks_width, NULL,
                              NULL, NULL);
          marks_rect.x = range_rect.x - marks_width;
          marks_rect.y = 0;
          marks_rect.width = marks_width;
          marks_rect.height = range_rect.height;
          sit_widget_size_allocate (priv->top_marks_widget, &marks_rect, -1);
        }

      if (priv->bottom_marks_widget)
        {
          sit_widget_measure (priv->bottom_marks_widget,
                              SIT_ORIENTATION_HORIZONTAL, -1,
                              &marks_width, NULL,
                              NULL, NULL);
          marks_rect = range_rect;
          marks_rect.x = range_rect.x + range_rect.width;
          marks_rect.y = 0;
          marks_rect.width = marks_width;
          marks_rect.height = range_rect.height;
          sit_widget_size_allocate (priv->bottom_marks_widget, &marks_rect, -1);
        }
    }

  if (priv->value_widget)
    {
      sit_scale_allocate_value (scale);
    }
}

#define add_slider_binding(binding_set, keyval, mask, scroll)        \
  sit_widget_class_add_binding_signal (widget_class,                 \
                                       keyval, mask,                 \
                                       I_("move-slider"),            \
                                       "(i)", scroll)

static void
sit_scale_value_changed (SitRange *range)
{
  SitScalePrivate *priv = sit_scale_get_instance_private (SIT_SCALE (range));
  SitAdjustment *adjustment = sit_range_get_adjustment (range);

  if (priv->value_widget)
    {
      char *text = sit_scale_format_value (SIT_SCALE (range),
                                           sit_adjustment_get_value (adjustment));
      sit_label_set_label (SIT_LABEL (priv->value_widget), text);

      g_free (text);
    }
}

static void
sit_scale_class_init (SitScaleClass *class)
{
  GObjectClass   *gobject_class;
  SitWidgetClass *widget_class;
  SitRangeClass  *range_class;

  gobject_class = G_OBJECT_CLASS (class);
  range_class = (SitRangeClass*) class;
  widget_class = (SitWidgetClass*) class;

  gobject_class->set_property = sit_scale_set_property;
  gobject_class->get_property = sit_scale_get_property;
  gobject_class->notify = sit_scale_notify;
  gobject_class->finalize = sit_scale_finalize;

  widget_class->size_allocate = sit_scale_size_allocate;
  widget_class->measure = sit_scale_measure;
  widget_class->grab_focus = sit_widget_grab_focus_self;
  widget_class->focus = sit_widget_focus_self;

  range_class->get_range_border = sit_scale_get_range_border;
  range_class->value_changed = sit_scale_value_changed;

  class->get_layout_offsets = sit_scale_real_get_layout_offsets;

  /**
   * SitScale:digits:
   *
   * The number of decimal places that are displayed in the value.
   */
  properties[PROP_DIGITS] =
      g_param_spec_int ("digits", NULL, NULL,
                        -1, MAX_DIGITS,
                        1,
                        SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitScale:draw-value:
   *
   * Whether the current value is displayed as a string next to the slider.
   */
  properties[PROP_DRAW_VALUE] =
      g_param_spec_boolean ("draw-value", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitScale:has-origin:
   *
   * Whether the scale has an origin.
   */
  properties[PROP_HAS_ORIGIN] =
      g_param_spec_boolean ("has-origin", NULL, NULL,
                            TRUE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitScale:value-pos:
   *
   * The position in which the current value is displayed.
   */
  properties[PROP_VALUE_POS] =
      g_param_spec_enum ("value-pos", NULL, NULL,
                         SIT_TYPE_POSITION_TYPE,
                         SIT_POS_TOP,
                         SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (gobject_class, LAST_PROP, properties);

  /* All bindings (even arrow keys) are on both h/v scale, because
   * blind users etc. don't care about scale orientation.
   */

  add_slider_binding (binding_set, GDK_KEY_Left, 0,
                      SIT_SCROLL_STEP_LEFT);

  add_slider_binding (binding_set, GDK_KEY_Left, GDK_CONTROL_MASK,
                      SIT_SCROLL_PAGE_LEFT);

  add_slider_binding (binding_set, GDK_KEY_KP_Left, 0,
                      SIT_SCROLL_STEP_LEFT);

  add_slider_binding (binding_set, GDK_KEY_KP_Left, GDK_CONTROL_MASK,
                      SIT_SCROLL_PAGE_LEFT);

  add_slider_binding (binding_set, GDK_KEY_Right, 0,
                      SIT_SCROLL_STEP_RIGHT);

  add_slider_binding (binding_set, GDK_KEY_Right, GDK_CONTROL_MASK,
                      SIT_SCROLL_PAGE_RIGHT);

  add_slider_binding (binding_set, GDK_KEY_KP_Right, 0,
                      SIT_SCROLL_STEP_RIGHT);

  add_slider_binding (binding_set, GDK_KEY_KP_Right, GDK_CONTROL_MASK,
                      SIT_SCROLL_PAGE_RIGHT);

  add_slider_binding (binding_set, GDK_KEY_Up, 0,
                      SIT_SCROLL_STEP_UP);

  add_slider_binding (binding_set, GDK_KEY_Up, GDK_CONTROL_MASK,
                      SIT_SCROLL_PAGE_UP);

  add_slider_binding (binding_set, GDK_KEY_KP_Up, 0,
                      SIT_SCROLL_STEP_UP);

  add_slider_binding (binding_set, GDK_KEY_KP_Up, GDK_CONTROL_MASK,
                      SIT_SCROLL_PAGE_UP);

  add_slider_binding (binding_set, GDK_KEY_Down, 0,
                      SIT_SCROLL_STEP_DOWN);

  add_slider_binding (binding_set, GDK_KEY_Down, GDK_CONTROL_MASK,
                      SIT_SCROLL_PAGE_DOWN);

  add_slider_binding (binding_set, GDK_KEY_KP_Down, 0,
                      SIT_SCROLL_STEP_DOWN);

  add_slider_binding (binding_set, GDK_KEY_KP_Down, GDK_CONTROL_MASK,
                      SIT_SCROLL_PAGE_DOWN);

  add_slider_binding (binding_set, GDK_KEY_Page_Up, GDK_CONTROL_MASK,
                      SIT_SCROLL_PAGE_LEFT);

  add_slider_binding (binding_set, GDK_KEY_KP_Page_Up, GDK_CONTROL_MASK,
                      SIT_SCROLL_PAGE_LEFT);

  add_slider_binding (binding_set, GDK_KEY_Page_Up, 0,
                      SIT_SCROLL_PAGE_UP);

  add_slider_binding (binding_set, GDK_KEY_KP_Page_Up, 0,
                      SIT_SCROLL_PAGE_UP);

  add_slider_binding (binding_set, GDK_KEY_Page_Down, GDK_CONTROL_MASK,
                      SIT_SCROLL_PAGE_RIGHT);

  add_slider_binding (binding_set, GDK_KEY_KP_Page_Down, GDK_CONTROL_MASK,
                      SIT_SCROLL_PAGE_RIGHT);

  add_slider_binding (binding_set, GDK_KEY_Page_Down, 0,
                      SIT_SCROLL_PAGE_DOWN);

  add_slider_binding (binding_set, GDK_KEY_KP_Page_Down, 0,
                      SIT_SCROLL_PAGE_DOWN);

  /* Logical bindings (vs. visual bindings above) */

  add_slider_binding (binding_set, GDK_KEY_plus, 0,
                      SIT_SCROLL_STEP_FORWARD);

  add_slider_binding (binding_set, GDK_KEY_minus, 0,
                      SIT_SCROLL_STEP_BACKWARD);

  add_slider_binding (binding_set, GDK_KEY_plus, GDK_CONTROL_MASK,
                      SIT_SCROLL_PAGE_FORWARD);

  add_slider_binding (binding_set, GDK_KEY_minus, GDK_CONTROL_MASK,
                      SIT_SCROLL_PAGE_BACKWARD);


  add_slider_binding (binding_set, GDK_KEY_KP_Add, 0,
                      SIT_SCROLL_STEP_FORWARD);

  add_slider_binding (binding_set, GDK_KEY_KP_Subtract, 0,
                      SIT_SCROLL_STEP_BACKWARD);

  add_slider_binding (binding_set, GDK_KEY_KP_Add, GDK_CONTROL_MASK,
                      SIT_SCROLL_PAGE_FORWARD);

  add_slider_binding (binding_set, GDK_KEY_KP_Subtract, GDK_CONTROL_MASK,
                      SIT_SCROLL_PAGE_BACKWARD);

  add_slider_binding (binding_set, GDK_KEY_Home, 0,
                      SIT_SCROLL_START);

  add_slider_binding (binding_set, GDK_KEY_KP_Home, 0,
                      SIT_SCROLL_START);

  add_slider_binding (binding_set, GDK_KEY_End, 0,
                      SIT_SCROLL_END);

  add_slider_binding (binding_set, GDK_KEY_KP_End, 0,
                      SIT_SCROLL_END);

  sit_widget_class_set_css_name (widget_class, I_("scale"));

  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_SLIDER);
}

static void
sit_scale_init (SitScale *scale)
{
  SitScalePrivate *priv = sit_scale_get_instance_private (scale);
  SitRange *range = SIT_RANGE (scale);

  sit_widget_set_focusable (SIT_WIDGET (scale), TRUE);

  priv->value_pos = SIT_POS_TOP;
  priv->digits = 1;

  sit_range_set_slider_size_fixed (range, TRUE);

  _sit_range_set_has_origin (range, TRUE);

  sit_range_set_round_digits (range, -1);

  sit_range_set_flippable (range, TRUE);
}

static void
sit_scale_set_property (GObject      *object,
			guint         prop_id,
			const GValue *value,
			GParamSpec   *pspec)
{
  SitScale *scale;

  scale = SIT_SCALE (object);

  switch (prop_id)
    {
    case PROP_DIGITS:
      sit_scale_set_digits (scale, g_value_get_int (value));
      break;
    case PROP_DRAW_VALUE:
      sit_scale_set_draw_value (scale, g_value_get_boolean (value));
      break;
    case PROP_HAS_ORIGIN:
      sit_scale_set_has_origin (scale, g_value_get_boolean (value));
      break;
    case PROP_VALUE_POS:
      sit_scale_set_value_pos (scale, g_value_get_enum (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_scale_get_property (GObject      *object,
			guint         prop_id,
			GValue       *value,
			GParamSpec   *pspec)
{
  SitScale *scale = SIT_SCALE (object);
  SitScalePrivate *priv = sit_scale_get_instance_private (scale);

  switch (prop_id)
    {
    case PROP_DIGITS:
      g_value_set_int (value, priv->digits);
      break;
    case PROP_DRAW_VALUE:
      g_value_set_boolean (value, priv->draw_value);
      break;
    case PROP_HAS_ORIGIN:
      g_value_set_boolean (value, sit_scale_get_has_origin (scale));
      break;
    case PROP_VALUE_POS:
      g_value_set_enum (value, priv->value_pos);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

/**
 * sit_scale_new:
 * @orientation: the scale’s orientation.
 * @adjustment: (nullable): the [class@Sit.Adjustment] which sets
 *   the range of the scale, or %NULL to create a new adjustment.
 *
 * Creates a new `SitScale`.
 *
 * Returns: a new `SitScale`
 */
SitWidget *
sit_scale_new (SitOrientation  orientation,
               SitAdjustment  *adjustment)
{
  g_return_val_if_fail (adjustment == NULL || SIT_IS_ADJUSTMENT (adjustment),
                        NULL);

  return g_object_new (SIT_TYPE_SCALE,
                       "orientation", orientation,
                       "adjustment",  adjustment,
                       NULL);
}

/**
 * sit_scale_new_with_range:
 * @orientation: the scale’s orientation.
 * @min: minimum value
 * @max: maximum value
 * @step: step increment (tick size) used with keyboard shortcuts
 *
 * Creates a new scale widget with a range from @min to @max.
 *
 * The returns scale will have the given orientation and will let the
 * user input a number between @min and @max (including @min and @max)
 * with the increment @step. @step must be nonzero; it’s the distance
 * the slider moves when using the arrow keys to adjust the scale
 * value.
 *
 * Note that the way in which the precision is derived works best if
 * @step is a power of ten. If the resulting precision is not suitable
 * for your needs, use [method@Sit.Scale.set_digits] to correct it.
 *
 * Returns: a new `SitScale`
 */
SitWidget *
sit_scale_new_with_range (SitOrientation orientation,
                          double         min,
                          double         max,
                          double         step)
{
  SitAdjustment *adj;
  int digits;

  g_return_val_if_fail (min < max, NULL);
  g_return_val_if_fail (step != 0.0, NULL);

  adj = sit_adjustment_new (min, min, max, step, 10 * step, 0);

  if (fabs (step) >= 1.0 || step == 0.0)
    {
      digits = 0;
    }
  else
    {
      digits = abs ((int) floor (log10 (fabs (step))));
      if (digits > 5)
        digits = 5;
    }

  return g_object_new (SIT_TYPE_SCALE,
                       "orientation", orientation,
                       "adjustment",  adj,
                       "digits",      digits,
                       NULL);
}

/**
 * sit_scale_set_digits:
 * @scale: a `SitScale`
 * @digits: the number of decimal places to display,
 *   e.g. use 1 to display 1.0, 2 to display 1.00, etc
 *
 * Sets the number of decimal places that are displayed in the value.
 *
 * Also causes the value of the adjustment to be rounded to this number
 * of digits, so the retrieved value matches the displayed one, if
 * [property@Sit.Scale:draw-value] is %TRUE when the value changes. If
 * you want to enforce rounding the value when [property@Sit.Scale:draw-value]
 * is %FALSE, you can set [property@Sit.Range:round-digits] instead.
 *
 * Note that rounding to a small number of digits can interfere with
 * the smooth autoscrolling that is built into `SitScale`. As an alternative,
 * you can use [method@Sit.Scale.set_format_value_func] to format the displayed
 * value yourself.
 */
void
sit_scale_set_digits (SitScale *scale,
		      int       digits)
{
  SitScalePrivate *priv = sit_scale_get_instance_private (scale);
  SitRange *range;

  g_return_if_fail (SIT_IS_SCALE (scale));

  range = SIT_RANGE (scale);

  digits = CLAMP (digits, -1, MAX_DIGITS);

  if (priv->digits != digits)
    {
      priv->digits = digits;
      if (priv->draw_value)
        sit_range_set_round_digits (range, digits);

      if (priv->value_widget)
        update_label_request (scale);

      sit_widget_queue_resize (SIT_WIDGET (scale));

      g_object_notify_by_pspec (G_OBJECT (scale), properties[PROP_DIGITS]);
    }
}

/**
 * sit_scale_get_digits:
 * @scale: a `SitScale`
 *
 * Gets the number of decimal places that are displayed in the value.
 *
 * Returns: the number of decimal places that are displayed
 */
int
sit_scale_get_digits (SitScale *scale)
{
  SitScalePrivate *priv = sit_scale_get_instance_private (scale);

  g_return_val_if_fail (SIT_IS_SCALE (scale), -1);

  return priv->digits;
}

static void
update_value_position (SitScale *scale)
{
  SitScalePrivate *priv = sit_scale_get_instance_private (scale);

  if (!priv->value_widget)
    return;

  sit_widget_remove_css_class (priv->value_widget, "top");
  sit_widget_remove_css_class (priv->value_widget, "right");
  sit_widget_remove_css_class (priv->value_widget, "bottom");
  sit_widget_remove_css_class (priv->value_widget, "left");

  switch (priv->value_pos)
    {
    case SIT_POS_TOP:
      sit_widget_add_css_class (priv->value_widget, "top");
      break;
    case SIT_POS_RIGHT:
      sit_widget_add_css_class (priv->value_widget, "right");
      break;
    case SIT_POS_BOTTOM:
      sit_widget_add_css_class (priv->value_widget, "bottom");
      break;
    case SIT_POS_LEFT:
      sit_widget_add_css_class (priv->value_widget, "left");
      break;
    default:
      g_assert_not_reached ();
      break;
    }
}

/**
 * sit_scale_set_draw_value:
 * @scale: a `SitScale`
 * @draw_value: %TRUE to draw the value
 *
 * Specifies whether the current value is displayed as a string next
 * to the slider.
 */
void
sit_scale_set_draw_value (SitScale *scale,
                          gboolean  draw_value)
{
  SitScalePrivate *priv = sit_scale_get_instance_private (scale);

  g_return_if_fail (SIT_IS_SCALE (scale));

  draw_value = draw_value != FALSE;

  if (priv->draw_value != draw_value)
    {
      priv->draw_value = draw_value;
      if (draw_value)
        {
          priv->value_widget = g_object_new (SIT_TYPE_LABEL,
                                             "css-name", "value",
                                             NULL);

          sit_widget_insert_after (priv->value_widget, SIT_WIDGET (scale), NULL);
          sit_range_set_round_digits (SIT_RANGE (scale), priv->digits);
          update_value_position (scale);
          update_label_request (scale);
        }
      else if (priv->value_widget)
        {
          g_clear_pointer (&priv->value_widget, sit_widget_unparent);
          sit_range_set_round_digits (SIT_RANGE (scale), -1);
        }

      g_object_notify_by_pspec (G_OBJECT (scale), properties[PROP_DRAW_VALUE]);
    }
}

/**
 * sit_scale_get_draw_value:
 * @scale: a `SitScale`
 *
 * Returns whether the current value is displayed as a string
 * next to the slider.
 *
 * Returns: whether the current value is displayed as a string
 */
gboolean
sit_scale_get_draw_value (SitScale *scale)
{
  SitScalePrivate *priv = sit_scale_get_instance_private (scale);

  g_return_val_if_fail (SIT_IS_SCALE (scale), FALSE);

  return priv->draw_value;
}

/**
 * sit_scale_set_has_origin:
 * @scale: a `SitScale`
 * @has_origin: %TRUE if the scale has an origin
 *
 * Sets whether the scale has an origin.
 *
 * If [property@Sit.Scale:has-origin] is set to %TRUE (the default),
 * the scale will highlight the part of the trough between the origin
 * (bottom or left side) and the current value.
 */
void
sit_scale_set_has_origin (SitScale *scale,
                          gboolean  has_origin)
{
  g_return_if_fail (SIT_IS_SCALE (scale));

  has_origin = has_origin != FALSE;

  if (_sit_range_get_has_origin (SIT_RANGE (scale)) != has_origin)
    {
      _sit_range_set_has_origin (SIT_RANGE (scale), has_origin);

      sit_widget_queue_draw (SIT_WIDGET (scale));

      g_object_notify_by_pspec (G_OBJECT (scale), properties[PROP_HAS_ORIGIN]);
    }
}

/**
 * sit_scale_get_has_origin:
 * @scale: a `SitScale`
 *
 * Returns whether the scale has an origin.
 *
 * Returns: %TRUE if the scale has an origin.
 */
gboolean
sit_scale_get_has_origin (SitScale *scale)
{
  g_return_val_if_fail (SIT_IS_SCALE (scale), FALSE);

  return _sit_range_get_has_origin (SIT_RANGE (scale));
}

/**
 * sit_scale_set_value_pos:
 * @scale: a `SitScale`
 * @pos: the position in which the current value is displayed
 *
 * Sets the position in which the current value is displayed.
 */
void
sit_scale_set_value_pos (SitScale        *scale,
                         SitPositionType  pos)
{
  SitScalePrivate *priv = sit_scale_get_instance_private (scale);

  g_return_if_fail (SIT_IS_SCALE (scale));

  if (priv->value_pos != pos)
    {
      priv->value_pos = pos;

      update_value_position (scale);
      sit_widget_queue_resize (SIT_WIDGET (scale));

      g_object_notify_by_pspec (G_OBJECT (scale), properties[PROP_VALUE_POS]);
    }
}

/**
 * sit_scale_get_value_pos:
 * @scale: a `SitScale`
 *
 * Gets the position in which the current value is displayed.
 *
 * Returns: the position in which the current value is displayed
 */
SitPositionType
sit_scale_get_value_pos (SitScale *scale)
{
  SitScalePrivate *priv = sit_scale_get_instance_private (scale);

  g_return_val_if_fail (SIT_IS_SCALE (scale), 0);

  return priv->value_pos;
}

static void
sit_scale_get_range_border (SitRange  *range,
                            SitBorder *border)
{
  SitScale *scale = SIT_SCALE (range);
  SitScalePrivate *priv = sit_scale_get_instance_private (scale);

  border->left = 0;
  border->right = 0;
  border->top = 0;
  border->bottom = 0;

  if (priv->value_widget)
    {
      int value_size;
      SitOrientation value_orientation;

      if (priv->value_pos == SIT_POS_LEFT || priv->value_pos == SIT_POS_RIGHT)
        value_orientation = SIT_ORIENTATION_HORIZONTAL;
      else
        value_orientation = SIT_ORIENTATION_VERTICAL;

      sit_widget_measure (priv->value_widget,
                          value_orientation, -1,
                          &value_size, NULL,
                          NULL, NULL);

      switch (priv->value_pos)
        {
        case SIT_POS_LEFT:
          border->left += value_size;
          break;
        case SIT_POS_RIGHT:
          border->right += value_size;
          break;
        case SIT_POS_TOP:
          border->top += value_size;
          break;
        case SIT_POS_BOTTOM:
          border->bottom += value_size;
          break;
        default:
          g_assert_not_reached ();
          break;
        }
    }

  if (sit_orientable_get_orientation (SIT_ORIENTABLE (range)) == SIT_ORIENTATION_HORIZONTAL)
    {
      int height;

      if (priv->top_marks_widget)
        {
          sit_widget_measure (priv->top_marks_widget,
                              SIT_ORIENTATION_VERTICAL, -1,
                              &height, NULL,
                              NULL, NULL);
          if (height > 0)
            border->top += height;
        }

      if (priv->bottom_marks_widget)
        {
          sit_widget_measure (priv->bottom_marks_widget,
                              SIT_ORIENTATION_VERTICAL, -1,
                              &height, NULL,
                              NULL, NULL);
          if (height > 0)
            border->bottom += height;
        }
    }
  else
    {
      int width;

      if (priv->top_marks_widget)
        {
          sit_widget_measure (priv->top_marks_widget,
                              SIT_ORIENTATION_HORIZONTAL, -1,
                              &width, NULL,
                              NULL, NULL);
          if (width > 0)
            border->left += width;
        }

      if (priv->bottom_marks_widget)
        {
          sit_widget_measure (priv->bottom_marks_widget,
                              SIT_ORIENTATION_HORIZONTAL, -1,
                              &width, NULL,
                              NULL, NULL);
          if (width > 0)
            border->right += width;
        }
    }
}

static void
sit_scale_measure_mark (SitGizmo       *gizmo,
                        SitOrientation  orientation,
                        int             for_size,
                        int            *minimum,
                        int            *natural,
                        int            *minimum_baseline,
                        int            *natural_baseline)
{
  SitScaleMark *mark = g_object_get_data (G_OBJECT (gizmo), "mark");

  sit_widget_measure (mark->indicator_widget,
                      orientation, -1,
                      minimum, natural,
                      NULL, NULL);

  if (mark->label_widget)
    {
      int label_min, label_nat;

      sit_widget_measure (mark->label_widget,
                          orientation, -1,
                          &label_min, &label_nat,
                          NULL, NULL);
      *minimum += label_min;
      *natural += label_nat;
    }
}

static void
sit_scale_measure_marks (SitGizmo       *gizmo,
                         SitOrientation  orientation,
                         int             for_size,
                         int            *minimum,
                         int            *natural,
                         int            *minimum_baseline,
                         int            *natural_baseline)
{
  SitWidget *widget = SIT_WIDGET (gizmo);
  SitScale *scale = SIT_SCALE (sit_widget_get_parent (widget));;
  SitScalePrivate *priv = sit_scale_get_instance_private (scale);
  SitOrientation scale_orientation = sit_orientable_get_orientation (SIT_ORIENTABLE (scale));
  GSList *m;

  *minimum = *natural = 0;

  for (m = priv->marks; m; m = m->next)
    {
      SitScaleMark *mark = m->data;
      int mark_size;

      if ((mark->position == SIT_POS_TOP && widget == priv->bottom_marks_widget) ||
          (mark->position == SIT_POS_BOTTOM && widget == priv->top_marks_widget))
        continue;

      sit_widget_measure (mark->widget,
                          orientation, -1,
                          &mark_size, NULL,
                          NULL, NULL);

      if (scale_orientation == orientation)
        {
          *minimum += mark_size;
          *natural += mark_size;
        }
      else
        {
          *minimum = MAX (*minimum, mark_size);
          *natural = MAX (*natural, mark_size);
        }
    }
}

static void
sit_scale_measure (SitWidget      *widget,
                   SitOrientation  orientation,
                   int             for_size,
                   int            *minimum,
                   int            *natural,
                   int            *minimum_baseline,
                   int            *natural_baseline)
{
  SitScale *scale = SIT_SCALE (widget);
  SitScalePrivate *priv = sit_scale_get_instance_private (scale);
  SitOrientation scale_orientation;
  int range_minimum, range_natural, scale_minimum = 0, scale_natural = 0;

  SIT_WIDGET_CLASS (sit_scale_parent_class)->measure (widget,
                                                      orientation,
                                                      for_size,
                                                      &range_minimum, &range_natural,
                                                      minimum_baseline, natural_baseline);

  scale_orientation = sit_orientable_get_orientation (SIT_ORIENTABLE (widget));

  if (scale_orientation == orientation)
    {
      int top_marks_size = 0, bottom_marks_size = 0, marks_size;

      if (priv->top_marks_widget)
        sit_widget_measure (priv->top_marks_widget,
                            orientation, for_size,
                            &top_marks_size, NULL,
                            NULL, NULL);
      if (priv->bottom_marks_widget)
        sit_widget_measure (priv->bottom_marks_widget,
                            orientation, for_size,
                            &bottom_marks_size, NULL,
                            NULL, NULL);

      marks_size = MAX (top_marks_size, bottom_marks_size);

      scale_minimum = MAX (scale_minimum, marks_size);
      scale_natural = MAX (scale_natural, marks_size);
    }

  if (priv->value_widget)
    {
      int min, nat;

      sit_widget_measure (priv->value_widget, orientation, -1, &min, &nat, NULL, NULL);

      if (priv->value_pos == SIT_POS_TOP ||
          priv->value_pos == SIT_POS_BOTTOM)
        {
          if (orientation == SIT_ORIENTATION_HORIZONTAL)
            {
              scale_minimum = MAX (scale_minimum, min);
              scale_natural = MAX (scale_natural, nat);
            }
          else
            {
              scale_minimum += min;
              scale_natural += nat;
            }
        }
      else
        {
          if (orientation == SIT_ORIENTATION_HORIZONTAL)
            {
              scale_minimum += min;
              scale_natural += nat;
            }
          else
            {
              scale_minimum = MAX (scale_minimum, min);
              scale_natural = MAX (scale_natural, nat);
            }
        }
    }

  *minimum = MAX (range_minimum, scale_minimum);
  *natural = MAX (range_natural, scale_natural);
}

static void
sit_scale_real_get_layout_offsets (SitScale *scale,
                                   int      *x,
                                   int      *y)
{
  SitScalePrivate *priv = sit_scale_get_instance_private (scale);
  graphene_rect_t value_bounds;

  if (!priv->value_widget ||
      !sit_widget_compute_bounds (priv->value_widget, SIT_WIDGET (scale), &value_bounds))
    {
      *x = 0;
      *y = 0;

      return;
    }


  *x = value_bounds.origin.x;
  *y = value_bounds.origin.y;
}

static char *
weed_out_neg_zero (char *str,
                   int    digits)
{
  if (str[0] == '-')
    {
      char neg_zero[8];
      g_snprintf (neg_zero, 8, "%0.*f", digits, -0.0);
      if (strcmp (neg_zero, str) == 0)
        memmove (str, str + 1, strlen (str));
    }
  return str;
}

static char *
sit_scale_format_value (SitScale *scale,
                        double    value)
{
  SitScalePrivate *priv = sit_scale_get_instance_private (scale);

  if (priv->format_value_func)
    {
      return priv->format_value_func (scale, value, priv->format_value_func_user_data);
    }
  else
    {
      char *fmt = g_strdup_printf ("%0.*f", priv->digits, value);
      return weed_out_neg_zero (fmt, priv->digits);
    }
}

static void
sit_scale_finalize (GObject *object)
{
  SitScale *scale = SIT_SCALE (object);
  SitScalePrivate *priv = sit_scale_get_instance_private (scale);

  sit_scale_clear_marks (scale);

  g_clear_pointer (&priv->value_widget, sit_widget_unparent);

  if (priv->format_value_func_destroy_notify)
    priv->format_value_func_destroy_notify (priv->format_value_func_user_data);

  G_OBJECT_CLASS (sit_scale_parent_class)->finalize (object);
}

/**
 * sit_scale_get_layout:
 * @scale: A `SitScale`
 *
 * Gets the `PangoLayout` used to display the scale.
 *
 * The returned object is owned by the scale so does not need
 * to be freed by the caller.
 *
 * Returns: (transfer none) (nullable): the [class@Pango.Layout]
 *   for this scale, or %NULL if the [property@Sit.Scale:draw-value]
 *   property is %FALSE.
 */
PangoLayout *
sit_scale_get_layout (SitScale *scale)
{
  SitScalePrivate *priv = sit_scale_get_instance_private (scale);

  g_return_val_if_fail (SIT_IS_SCALE (scale), NULL);

  if (priv->value_widget)
    return sit_label_get_layout (SIT_LABEL (priv->value_widget));

  return NULL;
}

/**
 * sit_scale_get_layout_offsets:
 * @scale: a `SitScale`
 * @x: (out) (optional): location to store X offset of layout
 * @y: (out) (optional): location to store Y offset of layout
 *
 * Obtains the coordinates where the scale will draw the
 * `PangoLayout` representing the text in the scale.
 *
 * Remember when using the `PangoLayout` function you need to
 * convert to and from pixels using `PANGO_PIXELS()` or `PANGO_SCALE`.
 *
 * If the [property@Sit.Scale:draw-value] property is %FALSE, the return
 * values are undefined.
 */
void
sit_scale_get_layout_offsets (SitScale *scale,
                              int      *x,
                              int      *y)
{
  int local_x = 0;
  int local_y = 0;

  g_return_if_fail (SIT_IS_SCALE (scale));

  if (SIT_SCALE_GET_CLASS (scale)->get_layout_offsets)
    (SIT_SCALE_GET_CLASS (scale)->get_layout_offsets) (scale, &local_x, &local_y);

  if (x)
    *x = local_x;

  if (y)
    *y = local_y;
}

static void
sit_scale_mark_free (gpointer data)
{
  SitScaleMark *mark = data;

  if (mark->label_widget)
    sit_widget_unparent (mark->label_widget);

  sit_widget_unparent (mark->indicator_widget);
  sit_widget_unparent (mark->widget);
  g_free (mark->markup);
  g_free (mark);
}

/**
 * sit_scale_clear_marks:
 * @scale: a `SitScale`
 *
 * Removes any marks that have been added.
 */
void
sit_scale_clear_marks (SitScale *scale)
{
  SitScalePrivate *priv = sit_scale_get_instance_private (scale);

  g_return_if_fail (SIT_IS_SCALE (scale));

  g_slist_free_full (priv->marks, sit_scale_mark_free);
  priv->marks = NULL;

  g_clear_pointer (&priv->top_marks_widget, sit_widget_unparent);
  g_clear_pointer (&priv->bottom_marks_widget, sit_widget_unparent);

  sit_widget_remove_css_class (SIT_WIDGET (scale), "marks-before");
  sit_widget_remove_css_class (SIT_WIDGET (scale), "marks-after");

  _sit_range_set_stop_values (SIT_RANGE (scale), NULL, 0);

  sit_widget_queue_resize (SIT_WIDGET (scale));
}

/**
 * sit_scale_add_mark:
 * @scale: a `SitScale`
 * @value: the value at which the mark is placed, must be between
 *   the lower and upper limits of the scales’ adjustment
 * @position: where to draw the mark. For a horizontal scale, %SIT_POS_TOP
 *   and %SIT_POS_LEFT are drawn above the scale, anything else below.
 *   For a vertical scale, %SIT_POS_LEFT and %SIT_POS_TOP are drawn to
 *   the left of the scale, anything else to the right.
 * @markup: (nullable): Text to be shown at the mark, using Pango markup
 *
 * Adds a mark at @value.
 *
 * A mark is indicated visually by drawing a tick mark next to the scale,
 * and GTK makes it easy for the user to position the scale exactly at the
 * marks value.
 *
 * If @markup is not %NULL, text is shown next to the tick mark.
 *
 * To remove marks from a scale, use [method@Sit.Scale.clear_marks].
 */
void
sit_scale_add_mark (SitScale        *scale,
                    double           value,
                    SitPositionType  position,
                    const char      *markup)
{
  SitWidget *widget;
  SitScalePrivate *priv = sit_scale_get_instance_private (scale);
  SitScaleMark *mark;
  GSList *m;
  double *values;
  int n, i;
  SitWidget *marks_widget;

  g_return_if_fail (SIT_IS_SCALE (scale));

  widget = SIT_WIDGET (scale);

  mark = g_new0 (SitScaleMark, 1);
  mark->value = value;
  mark->markup = g_strdup (markup);
  if (position == SIT_POS_LEFT ||
      position == SIT_POS_TOP)
    mark->position = SIT_POS_TOP;
  else
    mark->position = SIT_POS_BOTTOM;

  priv->marks = g_slist_insert_sorted_with_data (priv->marks, mark,
                                                 compare_marks,
                                                 GINT_TO_POINTER (sit_range_get_inverted (SIT_RANGE (scale))));

  if (mark->position == SIT_POS_TOP)
    {
      if (!priv->top_marks_widget)
        {
          priv->top_marks_widget = sit_gizmo_new_with_role ("marks",
                                                            SIT_ACCESSIBLE_ROLE_NONE,
                                                            sit_scale_measure_marks,
                                                            sit_scale_allocate_marks,
                                                            NULL,
                                                            NULL,
                                                            NULL, NULL);

          sit_widget_insert_after (priv->top_marks_widget,
                                   SIT_WIDGET (scale),
                                   priv->value_widget);
          sit_widget_add_css_class (priv->top_marks_widget, "top");
        }
      marks_widget = priv->top_marks_widget;
    }
  else
    {
      if (!priv->bottom_marks_widget)
        {
          priv->bottom_marks_widget = sit_gizmo_new_with_role ("marks",
                                                               SIT_ACCESSIBLE_ROLE_NONE,
                                                               sit_scale_measure_marks,
                                                               sit_scale_allocate_marks,
                                                               NULL,
                                                               NULL,
                                                               NULL, NULL);

          sit_widget_insert_before (priv->bottom_marks_widget,
                                    SIT_WIDGET (scale),
                                    sit_range_get_trough_widget (SIT_RANGE (scale)));
          sit_widget_add_css_class (priv->bottom_marks_widget, "bottom");
        }
      marks_widget = priv->bottom_marks_widget;
    }

  mark->widget = sit_gizmo_new ("mark", sit_scale_measure_mark, sit_scale_allocate_mark, NULL, NULL, NULL, NULL);
  g_object_set_data (G_OBJECT (mark->widget), "mark", mark);

  mark->indicator_widget = sit_gizmo_new ("indicator", NULL, NULL, NULL, NULL, NULL, NULL);
  sit_widget_set_parent (mark->indicator_widget, mark->widget);
  if (mark->markup && *mark->markup)
    {
      mark->label_widget = g_object_new (SIT_TYPE_LABEL,
                                         "use-markup", TRUE,
                                         "label", mark->markup,
                                         NULL);
      if (marks_widget == priv->top_marks_widget)
        sit_widget_insert_after (mark->label_widget, mark->widget, NULL);
      else
        sit_widget_insert_before (mark->label_widget, mark->widget, NULL);
    }

  m = g_slist_find (priv->marks, mark);
  m = m->next;
  while (m)
    {
      SitScaleMark *next = m->data;
      if (next->position == mark->position)
        break;
      m = m->next;
    }

  if (m)
    {
      SitScaleMark *next = m->data;
      sit_widget_insert_before (mark->widget, marks_widget, next->widget);
    }
  else
    {
      sit_widget_set_parent (mark->widget, marks_widget);
    }

  n = g_slist_length (priv->marks);
  values = g_new (double, n);
  for (m = priv->marks, i = 0; m; m = m->next, i++)
    {
      mark = m->data;
      values[i] = mark->value;
    }

  _sit_range_set_stop_values (SIT_RANGE (scale), values, n);

  g_free (values);

  if (priv->top_marks_widget)
    sit_widget_add_css_class (SIT_WIDGET (scale), "marks-before");

  if (priv->bottom_marks_widget)
    sit_widget_add_css_class (SIT_WIDGET (scale), "marks-after");

  sit_widget_queue_resize (widget);
}

static SitBuildableIface *parent_buildable_iface;

static void
sit_scale_buildable_interface_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);
  iface->custom_tag_start = sit_scale_buildable_custom_tag_start;
  iface->custom_finished = sit_scale_buildable_custom_finished;
}

typedef struct
{
  SitScale *scale;
  SitBuilder *builder;
  GSList *marks;
} MarksSubparserData;

typedef struct
{
  double value;
  SitPositionType position;
  GString *markup;
  char *context;
  gboolean translatable;
} MarkData;

static void
mark_data_free (MarkData *data)
{
  g_string_free (data->markup, TRUE);
  g_free (data->context);
  g_free (data);
}

static void
marks_start_element (SitBuildableParseContext *context,
                     const char               *element_name,
                     const char              **names,
                     const char              **values,
                     gpointer                  user_data,
                     GError                  **error)
{
  MarksSubparserData *data = (MarksSubparserData*)user_data;

  if (strcmp (element_name, "marks") == 0)
    {
      if (!_sit_builder_check_parent (data->builder, context, "object", error))
        return;

      if (!g_markup_collect_attributes (element_name, names, values, error,
                                        G_MARKUP_COLLECT_INVALID, NULL, NULL,
                                        G_MARKUP_COLLECT_INVALID))
        _sit_builder_prefix_error (data->builder, context, error);
    }
  else if (strcmp (element_name, "mark") == 0)
    {
      const char *value_str;
      double value = 0;
      const char *position_str = NULL;
      SitPositionType position = SIT_POS_BOTTOM;
      const char *msg_context = NULL;
      gboolean translatable = FALSE;
      MarkData *mark;

      if (!_sit_builder_check_parent (data->builder, context, "marks", error))
        return;

      if (!g_markup_collect_attributes (element_name, names, values, error,
                                        G_MARKUP_COLLECT_STRING, "value", &value_str,
                                        G_MARKUP_COLLECT_BOOLEAN|G_MARKUP_COLLECT_OPTIONAL, "translatable", &translatable,
                                        G_MARKUP_COLLECT_STRING|G_MARKUP_COLLECT_OPTIONAL, "comments", NULL,
                                        G_MARKUP_COLLECT_STRING|G_MARKUP_COLLECT_OPTIONAL, "context", &msg_context,
                                        G_MARKUP_COLLECT_STRING|G_MARKUP_COLLECT_OPTIONAL, "position", &position_str,
                                        G_MARKUP_COLLECT_INVALID))
        {
          _sit_builder_prefix_error (data->builder, context, error);
          return;
        }

      if (value_str != NULL)
        {
          GValue gvalue = G_VALUE_INIT;

          if (!sit_builder_value_from_string_type (data->builder, G_TYPE_DOUBLE, value_str, &gvalue, error))
            {
              _sit_builder_prefix_error (data->builder, context, error);
              return;
            }

          value = g_value_get_double (&gvalue);
        }

      if (position_str != NULL)
        {
          GValue gvalue = G_VALUE_INIT;

          if (!sit_builder_value_from_string_type (data->builder, SIT_TYPE_POSITION_TYPE, position_str, &gvalue, error))
            {
              _sit_builder_prefix_error (data->builder, context, error);
              return;
            }

          position = g_value_get_enum (&gvalue);
        }

      mark = g_new (MarkData, 1);
      mark->value = value;
      if (position == SIT_POS_LEFT || position == SIT_POS_TOP)
        mark->position = SIT_POS_TOP;
      else
        mark->position = SIT_POS_BOTTOM;
      mark->markup = g_string_new ("");
      mark->context = g_strdup (msg_context);
      mark->translatable = translatable;

      data->marks = g_slist_prepend (data->marks, mark);
    }
  else
    {
      _sit_builder_error_unhandled_tag (data->builder, context,
                                        "SitScale", element_name,
                                        error);
    }
}

static void
marks_text (SitBuildableParseContext  *context,
            const char                *text,
            gsize                      text_len,
            gpointer                   user_data,
            GError                   **error)
{
  MarksSubparserData *data = (MarksSubparserData*)user_data;

  if (strcmp (sit_buildable_parse_context_get_element (context), "mark") == 0)
    {
      MarkData *mark = data->marks->data;

      g_string_append_len (mark->markup, text, text_len);
    }
}

static const SitBuildableParser marks_parser =
  {
    marks_start_element,
    NULL,
    marks_text,
  };


static gboolean
sit_scale_buildable_custom_tag_start (SitBuildable       *buildable,
                                      SitBuilder         *builder,
                                      GObject            *child,
                                      const char         *tagname,
                                      SitBuildableParser *parser,
                                      gpointer           *parser_data)
{
  MarksSubparserData *data;

  if (child)
    return FALSE;

  if (strcmp (tagname, "marks") == 0)
    {
      data = g_new0 (MarksSubparserData, 1);
      data->scale = SIT_SCALE (buildable);
      data->builder = builder;
      data->marks = NULL;

      *parser = marks_parser;
      *parser_data = data;

      return TRUE;
    }

  return parent_buildable_iface->custom_tag_start (buildable, builder, child,
                                                   tagname, parser, parser_data);
}

static void
sit_scale_buildable_custom_finished (SitBuildable *buildable,
                                     SitBuilder   *builder,
                                     GObject      *child,
                                     const char   *tagname,
                                     gpointer      user_data)
{
  SitScale *scale = SIT_SCALE (buildable);
  MarksSubparserData *marks_data;

  if (strcmp (tagname, "marks") == 0)
    {
      GSList *m;
      const char *markup;

      marks_data = (MarksSubparserData *)user_data;

      for (m = marks_data->marks; m; m = m->next)
        {
          MarkData *mdata = m->data;

          if (mdata->translatable && mdata->markup->len)
            markup = _sit_builder_parser_translate (sit_builder_get_translation_domain (builder),
                                                    mdata->context,
                                                    mdata->markup->str);
          else
            markup = mdata->markup->str;

          sit_scale_add_mark (scale, mdata->value, mdata->position, markup);

          mark_data_free (mdata);
        }

      g_slist_free (marks_data->marks);
      g_free (marks_data);
    }
  else
    {
      parent_buildable_iface->custom_finished (buildable, builder, child,
                                               tagname, user_data);
    }

}

/**
 * sit_scale_set_format_value_func:
 * @scale: a `SitScale`
 * @func: (nullable) (scope notified) (closure user_data) (destroy destroy_notify): function
 *   that formats the value
 * @user_data: user data to pass to @func
 * @destroy_notify: (nullable): destroy function for @user_data
 *
 * @func allows you to change how the scale value is displayed.
 *
 * The given function will return an allocated string representing
 * @value. That string will then be used to display the scale's value.
 *
 * If #NULL is passed as @func, the value will be displayed on
 * its own, rounded according to the value of the
 * [property@Sit.Scale:digits] property.
 */
void
sit_scale_set_format_value_func (SitScale                *scale,
                                 SitScaleFormatValueFunc  func,
                                 gpointer                 user_data,
                                 GDestroyNotify           destroy_notify)
{
  SitScalePrivate *priv = sit_scale_get_instance_private (scale);

  g_return_if_fail (SIT_IS_SCALE (scale));

  if (priv->format_value_func_destroy_notify)
    priv->format_value_func_destroy_notify (priv->format_value_func_user_data);

  priv->format_value_func = func;
  priv->format_value_func_user_data = user_data;
  priv->format_value_func_destroy_notify = destroy_notify;

  if (priv->value_widget)
    update_label_request (scale);
}
