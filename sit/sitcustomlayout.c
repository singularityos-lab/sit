/**
 * SitCustomLayout:
 *
 * Uses closures for size negotiation.
 *
 * A `SitCustomLayout` uses closures matching to the old `SitWidget`
 * virtual functions for size negotiation, as a convenience API to
 * ease the porting towards the corresponding `SitLayoutManager`
 * virtual functions.
 */

#include "config.h"

#include "sitcustomlayout.h"

struct _SitCustomLayout
{
  SitLayoutManager parent_instance;

  SitCustomRequestModeFunc request_mode_func;
  SitCustomMeasureFunc measure_func;
  SitCustomAllocateFunc allocate_func;
};

G_DEFINE_TYPE (SitCustomLayout, sit_custom_layout, SIT_TYPE_LAYOUT_MANAGER)

static SitSizeRequestMode
sit_custom_layout_get_request_mode (SitLayoutManager *manager,
                                    SitWidget        *widget)
{
  SitCustomLayout *self = SIT_CUSTOM_LAYOUT (manager);

  if (self->request_mode_func != NULL)
    return self->request_mode_func (widget);

  return SIT_LAYOUT_MANAGER_CLASS (sit_custom_layout_parent_class)->get_request_mode (manager, widget);
}

static void
sit_custom_layout_measure (SitLayoutManager *manager,
                           SitWidget        *widget,
                           SitOrientation    orientation,
                           int               for_size,
                           int              *minimum,
                           int              *natural,
                           int              *minimum_baseline,
                           int              *natural_baseline)
{
  SitCustomLayout *self = SIT_CUSTOM_LAYOUT (manager);
  int min = 0, nat = 0;
  int min_baseline = -1, nat_baseline = -1;

  self->measure_func (widget, orientation, for_size,
                      &min, &nat,
                      &min_baseline, &nat_baseline);

  if (minimum != NULL)
    *minimum = min;
  if (natural != NULL)
    *natural = nat;

  if (minimum_baseline != NULL)
    *minimum_baseline = min_baseline;
  if (natural_baseline != NULL)
    *natural_baseline = nat_baseline;
}

static void
sit_custom_layout_allocate (SitLayoutManager *manager,
                            SitWidget        *widget,
                            int               width,
                            int               height,
                            int               baseline)
{
  SitCustomLayout *self = SIT_CUSTOM_LAYOUT (manager);

  self->allocate_func (widget, width, height, baseline);
}

static void
sit_custom_layout_class_init (SitCustomLayoutClass *klass)
{
  SitLayoutManagerClass *layout_class = SIT_LAYOUT_MANAGER_CLASS (klass);

  layout_class->get_request_mode = sit_custom_layout_get_request_mode;
  layout_class->measure = sit_custom_layout_measure;
  layout_class->allocate = sit_custom_layout_allocate;
}

static void
sit_custom_layout_init (SitCustomLayout *self)
{
}

/**
 * sit_custom_layout_new:
 * @request_mode: (nullable) (scope call): a function to retrieve
 *   the `SitSizeRequestMode` of the widget using the layout; the
 *   default request mode is %SIT_SIZE_REQUEST_CONSTANT_SIZE
 * @measure: (not nullable) (scope call): a function to measure the widget using the layout manager
 * @allocate: (not nullable) (scope call): a function to allocate the children of the widget using
 *   the layout manager
 *
 * Creates a new legacy layout manager.
 *
 * Legacy layout managers map to the old `SitWidget` size negotiation
 * virtual functions, and are meant to be used during the transition
 * from layout containers to layout manager delegates.
 *
 * Returns: (transfer full): the newly created `SitCustomLayout`
 */
SitLayoutManager *
sit_custom_layout_new (SitCustomRequestModeFunc request_mode,
                       SitCustomMeasureFunc measure,
                       SitCustomAllocateFunc allocate)
{
  SitCustomLayout *self = g_object_new (SIT_TYPE_CUSTOM_LAYOUT, NULL);

  g_return_val_if_fail (measure != NULL, NULL);
  g_return_val_if_fail (allocate != NULL, NULL);

  self->request_mode_func = request_mode;
  self->measure_func = measure;
  self->allocate_func = allocate;

  return SIT_LAYOUT_MANAGER (self);
}
