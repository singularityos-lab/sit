#pragma once

#include "sitroot.h"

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
  SitDisplay * (* get_display)  (SitRoot *self);

  SitWidget *  (* get_focus)    (SitRoot   *self);
  void         (* set_focus)    (SitRoot   *self,
                                 SitWidget *focus);

};

void             sit_root_start_layout  (SitRoot *self);
void             sit_root_stop_layout   (SitRoot *self);
void             sit_root_queue_restyle (SitRoot *self);

G_END_DECLS

