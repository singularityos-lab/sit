
#pragma once

#include "sitwidget.h"
#include "sitenums.h"

#define SIT_TYPE_GIZMO                 (sit_gizmo_get_type ())
#define SIT_GIZMO(obj)                 (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_GIZMO, SitGizmo))
#define SIT_GIZMO_CLASS(klass)         (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_GIZMO, SitGizmoClass))
#define SIT_IS_GIZMO(obj)              (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_GIZMO))
#define SIT_IS_GIZMO_CLASS(klass)      (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_GIZMO))
#define SIT_GIZMO_GET_CLASS(obj)       (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_GIZMO, SitGizmoClass))

typedef struct _SitGizmo             SitGizmo;
typedef struct _SitGizmoClass        SitGizmoClass;

typedef void    (* SitGizmoMeasureFunc)   (SitGizmo       *gizmo,
                                           SitOrientation  orientation,
                                           int             for_size,
                                           int            *minimum,
                                           int            *natural,
                                           int            *minimum_baseline,
                                           int            *natural_baseline);
typedef void    (* SitGizmoAllocateFunc)  (SitGizmo *gizmo,
                                           int       width,
                                           int       height,
                                           int       baseline);
typedef void    (* SitGizmoSnapshotFunc)  (SitGizmo    *gizmo,
                                           SitSnapshot *snapshot);
typedef gboolean (* SitGizmoContainsFunc) (SitGizmo  *gizmo,
                                           double     x,
                                           double     y);
typedef gboolean (* SitGizmoFocusFunc)    (SitGizmo         *gizmo,
                                           SitDirectionType  direction);
typedef gboolean (* SitGizmoGrabFocusFunc)(SitGizmo         *gizmo);

struct _SitGizmo
{
  SitWidget parent_instance;

  SitGizmoMeasureFunc   measure_func;
  SitGizmoAllocateFunc  allocate_func;
  SitGizmoSnapshotFunc  snapshot_func;
  SitGizmoContainsFunc  contains_func;
  SitGizmoFocusFunc     focus_func;
  SitGizmoGrabFocusFunc grab_focus_func;
};

struct _SitGizmoClass
{
  SitWidgetClass parent_class;
};

GType      sit_gizmo_get_type (void) G_GNUC_CONST;

SitWidget *sit_gizmo_new (const char            *css_name,
                          SitGizmoMeasureFunc    measure_func,
                          SitGizmoAllocateFunc   allocate_func,
                          SitGizmoSnapshotFunc   snapshot_func,
                          SitGizmoContainsFunc   contains_func,
                          SitGizmoFocusFunc      focus_func,
                          SitGizmoGrabFocusFunc  grab_focus_func);

SitWidget *sit_gizmo_new_with_role (const char            *css_name,
                                    SitAccessibleRole      role,
                                    SitGizmoMeasureFunc    measure_func,
                                    SitGizmoAllocateFunc   allocate_func,
                                    SitGizmoSnapshotFunc   snapshot_func,
                                    SitGizmoContainsFunc   contains_func,
                                    SitGizmoFocusFunc      focus_func,
                                    SitGizmoGrabFocusFunc  grab_focus_func);


