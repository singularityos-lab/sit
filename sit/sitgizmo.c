
#include "sitgizmoprivate.h"
#include "sitwidgetprivate.h"


G_DEFINE_TYPE (SitGizmo, sit_gizmo, SIT_TYPE_WIDGET);

static void
sit_gizmo_measure (SitWidget      *widget,
                   SitOrientation  orientation,
                   int             for_size,
                   int            *minimum,
                   int            *natural,
                   int            *minimum_baseline,
                   int            *natural_baseline)
{
  SitGizmo *self = SIT_GIZMO (widget);

  if (self->measure_func)
    self->measure_func (self, orientation, for_size,
                        minimum, natural,
                        minimum_baseline, natural_baseline);
}

static void
sit_gizmo_size_allocate (SitWidget *widget,
                         int        width,
                         int        height,
                         int        baseline)
{
  SitGizmo *self = SIT_GIZMO (widget);

  if (self->allocate_func)
    self->allocate_func (self, width, height, baseline);
}

static void
sit_gizmo_snapshot (SitWidget   *widget,
                    SitSnapshot *snapshot)
{
  SitGizmo *self = SIT_GIZMO (widget);

  if (self->snapshot_func)
    self->snapshot_func (self, snapshot);
  else
    SIT_WIDGET_CLASS (sit_gizmo_parent_class)->snapshot (widget, snapshot);
}

static gboolean
sit_gizmo_contains (SitWidget *widget,
                    double     x,
                    double     y)
{
  SitGizmo *self = SIT_GIZMO (widget);

  if (self->contains_func)
    return self->contains_func (self, x, y);
  else
    return SIT_WIDGET_CLASS (sit_gizmo_parent_class)->contains (widget, x, y);
}

static gboolean
sit_gizmo_focus (SitWidget        *widget,
                 SitDirectionType  direction)
{
  SitGizmo *self = SIT_GIZMO (widget);

  if (self->focus_func)
    return self->focus_func (self, direction);

  return FALSE;
}

static gboolean
sit_gizmo_grab_focus (SitWidget *widget)
{
  SitGizmo *self = SIT_GIZMO (widget);

  if (self->grab_focus_func)
    return self->grab_focus_func (self);

  return FALSE;
}

static void
sit_gizmo_finalize (GObject *object)
{
  SitGizmo *self = SIT_GIZMO (object);
  SitWidget *widget;

  widget = _sit_widget_get_first_child (SIT_WIDGET (self));
  while (widget != NULL)
    {
      SitWidget *next = _sit_widget_get_next_sibling (widget);

      sit_widget_unparent (widget);

      widget = next;
    }

  G_OBJECT_CLASS (sit_gizmo_parent_class)->finalize (object);
}

static void
sit_gizmo_class_init (SitGizmoClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->finalize = sit_gizmo_finalize;

  widget_class->measure = sit_gizmo_measure;
  widget_class->size_allocate = sit_gizmo_size_allocate;
  widget_class->snapshot = sit_gizmo_snapshot;
  widget_class->contains = sit_gizmo_contains;
  widget_class->grab_focus = sit_gizmo_grab_focus;
  widget_class->focus = sit_gizmo_focus;
}

static void
sit_gizmo_init (SitGizmo *self)
{
}

SitWidget *
sit_gizmo_new (const char            *css_name,
               SitGizmoMeasureFunc    measure_func,
               SitGizmoAllocateFunc   allocate_func,
               SitGizmoSnapshotFunc   snapshot_func,
               SitGizmoContainsFunc   contains_func,
               SitGizmoFocusFunc      focus_func,
               SitGizmoGrabFocusFunc  grab_focus_func)
{
  return sit_gizmo_new_with_role (css_name,
                                  SIT_ACCESSIBLE_ROLE_GENERIC,
                                  measure_func,
                                  allocate_func,
                                  snapshot_func,
                                  contains_func,
                                  focus_func,
                                  grab_focus_func);
}

SitWidget *
sit_gizmo_new_with_role (const char            *css_name,
                         SitAccessibleRole      role,
                         SitGizmoMeasureFunc    measure_func,
                         SitGizmoAllocateFunc   allocate_func,
                         SitGizmoSnapshotFunc   snapshot_func,
                         SitGizmoContainsFunc   contains_func,
                         SitGizmoFocusFunc      focus_func,
                         SitGizmoGrabFocusFunc  grab_focus_func)
{
  SitGizmo *gizmo = SIT_GIZMO (g_object_new (SIT_TYPE_GIZMO,
                                             "css-name", css_name,
                                             "accessible-role", role,
                                             NULL));

  gizmo->measure_func  = measure_func;
  gizmo->allocate_func = allocate_func;
  gizmo->snapshot_func = snapshot_func;
  gizmo->contains_func = contains_func;
  gizmo->focus_func = focus_func;
  gizmo->grab_focus_func = grab_focus_func;

  return SIT_WIDGET (gizmo);
}
