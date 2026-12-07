/* GTK - The GIMP Toolkit
 *
 * Copyright (C) 2007 John Stowers, Neil Jagdish Patel.
 * Copyright (C) 2009 Bastien Nocera, David Zeuthen
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.	 See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Code adapted from egg-spinner
 * by Christian Hergert <christian.hergert@gmail.com>
 */

/*
 * Modified by the GTK+ Team and others 2007.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

#include "config.h"

#include "sitspinner.h"

#include "sitimage.h"
#include "sitprivate.h"
#include "sitcssnodeprivate.h"
#include "sitwidgetprivate.h"
#include "sitcssnumbervalueprivate.h"
#include "sitrendericonprivate.h"


/**
 * SitSpinner:
 *
 * Displays an icon-size spinning animation.
 *
 * It is often used as an alternative to a [class@Sit.ProgressBar]
 * for displaying indefinite activity, instead of actual progress.
 *
 * <picture>
 *   <source srcset="spinner-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitSpinner" src="spinner.png">
 * </picture>
 *
 * To start the animation, use [method@Sit.Spinner.start], to stop it
 * use [method@Sit.Spinner.stop].
 *
 * # CSS nodes
 *
 * `SitSpinner` has a single CSS node with the name spinner.
 * When the animation is active, the :checked pseudoclass is
 * added to this node.
 *
 * # Accessibility
 *
 * `SitSpinner` uses the [enum@Sit.AccessibleRole.progress_bar] role.
 */

typedef struct _SitSpinnerClass SitSpinnerClass;

struct _SitSpinner
{
  SitWidget parent;

  guint spinning : 1;
};

struct _SitSpinnerClass
{
  SitWidgetClass parent_class;
};


enum {
  PROP_0,
  PROP_SPINNING
};

G_DEFINE_TYPE (SitSpinner, sit_spinner, SIT_TYPE_WIDGET)

#define DEFAULT_SIZE 16

static void
update_state_flags (SitSpinner *spinner)
{
  if (spinner->spinning && sit_widget_get_mapped (SIT_WIDGET (spinner)))
    sit_widget_set_state_flags (SIT_WIDGET (spinner),
                                SIT_STATE_FLAG_CHECKED, FALSE);
  else
    sit_widget_unset_state_flags (SIT_WIDGET (spinner),
                                  SIT_STATE_FLAG_CHECKED);
}

static void
sit_spinner_measure (SitWidget      *widget,
                     SitOrientation  orientation,
                     int             for_size,
                     int            *minimum,
                     int            *natural,
                     int            *minimum_baseline,
                     int            *natural_baseline)
{
  SitCssStyle *style;

  style = sit_css_node_get_style (sit_widget_get_css_node (widget));
  *minimum = *natural = sit_css_number_value_get (style->icon->icon_size, 100);
}

static void
sit_spinner_snapshot (SitWidget   *widget,
                      SitSnapshot *snapshot)
{
  SitCssStyle *style = sit_css_node_get_style (sit_widget_get_css_node (widget));

  sit_css_style_snapshot_icon (style,
                               snapshot,
                               sit_widget_get_width (widget),
                               sit_widget_get_height (widget));
}

static void
sit_spinner_map (SitWidget *widget)
{
  SitSpinner *spinner = SIT_SPINNER (widget);

  SIT_WIDGET_CLASS (sit_spinner_parent_class)->map (widget);

  update_state_flags (spinner);
}

static void
sit_spinner_unmap (SitWidget *widget)
{
  SitSpinner *spinner = SIT_SPINNER (widget);

  SIT_WIDGET_CLASS (sit_spinner_parent_class)->unmap (widget);

  update_state_flags (spinner);
}

static void
sit_spinner_css_changed (SitWidget         *widget,
                         SitCssStyleChange *change)
{ 
  SIT_WIDGET_CLASS (sit_spinner_parent_class)->css_changed (widget, change);
  
  if (change == NULL ||
      sit_css_style_change_affects (change, SIT_CSS_AFFECTS_ICON_SIZE))
    {
      sit_widget_queue_resize (widget);
    }
  else if (sit_css_style_change_affects (change, SIT_CSS_AFFECTS_ICON_TEXTURE |
                                                 SIT_CSS_AFFECTS_ICON_REDRAW))
    {
      sit_widget_queue_draw (widget);
    }
}

/**
 * sit_spinner_get_spinning:
 * @spinner: a `SitSpinner`
 *
 * Returns whether the spinner is spinning.
 *
 * Returns: %TRUE if the spinner is active
 */
gboolean
sit_spinner_get_spinning (SitSpinner *spinner)
{
  g_return_val_if_fail (SIT_IS_SPINNER (spinner), FALSE);

  return spinner->spinning;
}

/**
 * sit_spinner_set_spinning:
 * @spinner: a `SitSpinner`
 * @spinning: whether the spinner should be spinning
 *
 * Sets the activity of the spinner.
 */
void
sit_spinner_set_spinning (SitSpinner *spinner,
                          gboolean    spinning)
{
  g_return_if_fail (SIT_IS_SPINNER (spinner));

  spinning = !!spinning;

  if (spinning == spinner->spinning)
    return;

  spinner->spinning = spinning;

  update_state_flags (spinner);

  g_object_notify (G_OBJECT (spinner), "spinning");
}

static void
sit_spinner_get_property (GObject    *object,
                          guint       param_id,
                          GValue     *value,
                          GParamSpec *pspec)
{
  switch (param_id)
    {
      case PROP_SPINNING:
        g_value_set_boolean (value, sit_spinner_get_spinning (SIT_SPINNER (object)));
        break;
      default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID (object, param_id, pspec);
    }
}

static void
sit_spinner_set_property (GObject      *object,
                          guint         param_id,
                          const GValue *value,
                          GParamSpec   *pspec)
{
  switch (param_id)
    {
      case PROP_SPINNING:
        sit_spinner_set_spinning (SIT_SPINNER (object), g_value_get_boolean (value));
        break;
      default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID (object, param_id, pspec);
    }
}

static void
sit_spinner_class_init (SitSpinnerClass *klass)
{
  GObjectClass *gobject_class;
  SitWidgetClass *widget_class;

  gobject_class = G_OBJECT_CLASS(klass);
  gobject_class->get_property = sit_spinner_get_property;
  gobject_class->set_property = sit_spinner_set_property;

  widget_class = SIT_WIDGET_CLASS(klass);
  widget_class->snapshot = sit_spinner_snapshot;
  widget_class->measure = sit_spinner_measure;
  widget_class->map = sit_spinner_map;
  widget_class->unmap = sit_spinner_unmap;
  widget_class->css_changed = sit_spinner_css_changed;

  /**
   * SitSpinner:spinning:
   *
   * Whether the spinner is spinning
   */
  g_object_class_install_property (gobject_class,
                                   PROP_SPINNING,
                                   g_param_spec_boolean ("spinning", NULL, NULL,
                                                         FALSE,
                                                         SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));

  sit_widget_class_set_css_name (widget_class, I_("spinner"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_PROGRESS_BAR);
}

static void
sit_spinner_init (SitSpinner *spinner)
{
}

/**
 * sit_spinner_new:
 *
 * Returns a new spinner widget. Not yet started.
 *
 * Returns: a new `SitSpinner`
 */
SitWidget *
sit_spinner_new (void)
{
  return g_object_new (SIT_TYPE_SPINNER, NULL);
}

/**
 * sit_spinner_start:
 * @spinner: a `SitSpinner`
 *
 * Starts the animation of the spinner.
 */
void
sit_spinner_start (SitSpinner *spinner)
{
  g_return_if_fail (SIT_IS_SPINNER (spinner));

  sit_spinner_set_spinning (spinner, TRUE);

  sit_accessible_update_state (SIT_ACCESSIBLE (spinner),
                               SIT_ACCESSIBLE_STATE_BUSY, TRUE,
                               -1);
}

/**
 * sit_spinner_stop:
 * @spinner: a `SitSpinner`
 *
 * Stops the animation of the spinner.
 */
void
sit_spinner_stop (SitSpinner *spinner)
{
  g_return_if_fail (SIT_IS_SPINNER (spinner));

  sit_spinner_set_spinning (spinner, FALSE);

  sit_accessible_update_state (SIT_ACCESSIBLE (spinner),
                               SIT_ACCESSIBLE_STATE_BUSY, FALSE,
                               -1);
}
