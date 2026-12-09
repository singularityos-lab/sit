#pragma once

#include <sit/display/sitdisplaytypes.h>

#include "sitdeviceprivate.h"

#include "broadway-protocol.h"

typedef struct _SitBroadwayServer SitBroadwayServer;
typedef struct _SitBroadwayServerClass SitBroadwayServerClass;

#define SIT_TYPE_BROADWAY_SERVER              (sit_broadway_server_get_type())
#define SIT_BROADWAY_SERVER(object)           (G_TYPE_CHECK_INSTANCE_CAST ((object), SIT_TYPE_BROADWAY_SERVER, SitBroadwayServer))
#define SIT_BROADWAY_SERVER_CLASS(klass)      (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_BROADWAY_SERVER, SitBroadwayServerClass))
#define SIT_IS_BROADWAY_SERVER(object)        (G_TYPE_CHECK_INSTANCE_TYPE ((object), SIT_TYPE_BROADWAY_SERVER))
#define SIT_IS_BROADWAY_SERVER_CLASS(klass)   (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_BROADWAY_SERVER))
#define SIT_BROADWAY_SERVER_GET_CLASS(obj)    (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_BROADWAY_SERVER, SitBroadwayServerClass))

SitBroadwayServer *_sit_broadway_server_new                      (SitDisplay         *display,
                                                                  const char         *display_name,
								  GError            **error);
void               _sit_broadway_server_flush                    (SitBroadwayServer  *server);
void               _sit_broadway_server_sync                     (SitBroadwayServer  *server);
void               _sit_broadway_server_roundtrip                (SitBroadwayServer *server,
                                                                  gint32            id,
                                                                  guint32           tag);
gulong             _sit_broadway_server_get_next_serial          (SitBroadwayServer  *server);
gboolean           _sit_broadway_server_lookahead_event          (SitBroadwayServer  *server,
								  const char         *types);
void               _sit_broadway_server_query_mouse              (SitBroadwayServer  *server,
								  guint32            *surface,
								  gint32             *root_x,
								  gint32             *root_y,
								  guint32            *mask);
SitGrabStatus      _sit_broadway_server_grab_pointer             (SitBroadwayServer  *server,
								  int                 id,
								  gboolean            owner_events,
								  guint32             event_mask,
								  guint32             time_);
guint32            _sit_broadway_server_ungrab_pointer           (SitBroadwayServer  *server,
								  guint32             time_);
gint32             _sit_broadway_server_get_mouse_surface       (SitBroadwayServer  *server);
guint32            _sit_broadway_server_new_surface               (SitBroadwayServer  *server,
								  int                 x,
								  int                 y,
								  int                 width,
								  int                 height);
void               _sit_broadway_server_destroy_surface           (SitBroadwayServer  *server,
								  int                 id);
gboolean           _sit_broadway_server_surface_show              (SitBroadwayServer  *server,
								  int                 id);
gboolean           _sit_broadway_server_surface_hide              (SitBroadwayServer  *server,
								  int                 id);
void               _sit_broadway_server_surface_focus             (SitBroadwayServer  *server,
								  int                 id);
void               _sit_broadway_server_surface_set_transient_for (SitBroadwayServer  *server,
								  int                 id,
								  int                 parent);
void               _sit_broadway_server_set_show_keyboard        (SitBroadwayServer  *server,
								  gboolean            show_keyboard);
gboolean           _sit_broadway_server_surface_translate         (SitBroadwayServer  *server,
								  int                 id,
								  cairo_region_t     *area,
								  int                 dx,
								  int                 dy);
guint32             sit_broadway_server_upload_texture           (SitBroadwayServer  *server,
                                                                  SitTexture         *texture);
void                sit_broadway_server_release_texture          (SitBroadwayServer  *server,
                                                                  guint32             id);
void               sit_broadway_server_surface_set_nodes          (SitBroadwayServer *server,
                                                                  guint32            id,
                                                                  GArray             *nodes);
gboolean           _sit_broadway_server_surface_move_resize       (SitBroadwayServer  *server,
								  int                 id,
								  gboolean            with_move,
								  int                 x,
								  int                 y,
								  int                 width,
								  int                 height);
void               _sit_broadway_server_surface_set_modal_hint   (SitBroadwayServer *server,
                                                                  int                id,
                                                                  gboolean           modal_hint);

