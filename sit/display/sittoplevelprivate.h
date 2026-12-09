#pragma once

#include "sittoplevel.h"
#include "sittoplevelsizeprivate.h"

#include <graphene.h>

G_BEGIN_DECLS


struct _SitToplevelInterface
{
  GTypeInterface g_iface;

  void          (* present)             (SitToplevel       *toplevel,
                                         SitToplevelLayout *layout);
  gboolean      (* minimize)            (SitToplevel       *toplevel);
  gboolean      (* lower)               (SitToplevel       *toplevel);
  void          (* focus)               (SitToplevel       *toplevel,
                                         guint32            timestamp);
  gboolean      (* show_window_menu)    (SitToplevel       *toplevel,
                                         SitEvent          *event);
  gboolean      (* supports_edge_constraints) (SitToplevel *toplevel);
  void          (* inhibit_system_shortcuts)  (SitToplevel *toplevel,
                                               SitEvent    *event);
  void          (* restore_system_shortcuts)  (SitToplevel *toplevel);
  void          (* begin_resize)        (SitToplevel       *toplevel,
                                         SitSurfaceEdge     edge,
                                         SitDevice         *device,
                                         int                button,
                                         double             x,
                                         double             y,
                                         guint32            timestamp);
  void          (* begin_move)          (SitToplevel       *toplevel,
                                         SitDevice         *device,
                                         int                button,
                                         double             x,
                                         double             y,
                                         guint32            timestamp);
  gboolean      (* titlebar_gesture)    (SitToplevel       *toplevel,
                                         SitTitlebarGesture gesture);

  void          (* export_handle)          (SitToplevel          *toplevel,
                                            GCancellable         *cancellable,
                                            GAsyncReadyCallback   callback,
                                            gpointer              user_data);

  char *        (* export_handle_finish)   (SitToplevel          *toplevel,
                                            GAsyncResult         *result,
                                            GError              **error);

  void          (* unexport_handle)        (SitToplevel          *toplevel,
                                            const char           *handle);
};

typedef enum
{
  SIT_TOPLEVEL_PROP_STATE,
  SIT_TOPLEVEL_PROP_TITLE,
  SIT_TOPLEVEL_PROP_STARTUP_ID,
  SIT_TOPLEVEL_PROP_TRANSIENT_FOR,
  SIT_TOPLEVEL_PROP_MODAL,
  SIT_TOPLEVEL_PROP_ICON_LIST,
  SIT_TOPLEVEL_PROP_DECORATED,
  SIT_TOPLEVEL_PROP_DELETABLE,
  SIT_TOPLEVEL_PROP_FULLSCREEN_MODE,
  SIT_TOPLEVEL_PROP_SHORTCUTS_INHIBITED,
  SIT_TOPLEVEL_PROP_CAPABILITIES,
  SIT_TOPLEVEL_PROP_GRAVITY,
  SIT_TOPLEVEL_NUM_PROPERTIES
} SitToplevelProperties;

guint sit_toplevel_install_properties (GObjectClass *object_class,
                                       guint         first_prop);

void sit_toplevel_notify_compute_size (SitToplevel     *toplevel,
                                       SitToplevelSize *size);

void  sit_toplevel_export_handle        (SitToplevel          *toplevel,
                                         GCancellable         *cancellable,
                                         GAsyncReadyCallback   callback,
                                         gpointer              user_data);

char *sit_toplevel_export_handle_finish (SitToplevel          *toplevel,
                                         GAsyncResult         *result,
                                         GError              **error);

void  sit_toplevel_unexport_handle      (SitToplevel          *toplevel,
                                         const char           *handle);

G_END_DECLS

