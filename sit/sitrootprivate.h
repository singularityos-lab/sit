#pragma once

#include "sitroot.h"

#include "sitconstraintsolverprivate.h"

G_BEGIN_DECLS

/**
 * SitRootIface:
 *
 * The list of functions that must be implemented for the `SitRoot` interface.
 */
struct _SitRootInterface
{
  /*< private >*/
  GTypeInterface g_iface;

  /*< public >*/
  GdkDisplay * (* get_display)  (SitRoot *self);

  SitConstraintSolver * (* get_constraint_solver) (SitRoot *self);

  SitWidget *  (* get_focus)    (SitRoot   *self);
  void         (* set_focus)    (SitRoot   *self,
                                 SitWidget *focus);

};

SitConstraintSolver *   sit_root_get_constraint_solver  (SitRoot *self);

void             sit_root_start_layout  (SitRoot *self);
void             sit_root_stop_layout   (SitRoot *self);
void             sit_root_queue_restyle (SitRoot *self);

G_END_DECLS

