#pragma once

#include "sit/display/sitdisplaytypes.h"

#ifndef G_ENABLE_CONSISTENCY_CHECKS
/* This is true for buildtypes release and debugoptimized */
#define sit_internal_return_if_fail(__expr) G_STMT_START{ (void)0; }G_STMT_END
#define sit_internal_return_val_if_fail(__expr, __val) G_STMT_START{ (void)0; }G_STMT_END
#else
/* This is true for debug builds */
#define sit_internal_return_if_fail(__expr) g_return_if_fail(__expr)
#define sit_internal_return_val_if_fail(__expr, __val) g_return_val_if_fail(__expr, __val)
#endif

/* Private API for use in SIT */

void            sit_pre_parse                   (void);
gboolean        sit_display_is_initialized              (void);

#define sit_ensure_initialized() \
G_STMT_START { \
  if (!sit_display_is_initialized ()) \
    g_error ("%s() was called before sit_init()", G_STRFUNC); \
} G_STMT_END

gboolean sit_running_in_sandbox (void);
void     sit_display_disable_portals (const char **portal_interfaces);
void     sit_disable_all_portals (void);
void     sit_set_portals_app_id (const char *app_id);

gboolean sit_display_should_use_portal (SitDisplay *display,
                                        const char *portal_interface,
                                        guint       min_version);

const char *   sit_get_startup_notification_id (void);

PangoDirection sit_unichar_direction (gunichar    ch) G_GNUC_CONST;
PangoDirection sit_find_base_dir     (const char *text,
                                      int         len);

void sit_source_set_static_name_by_id (guint       tag,
                                       const char *name);

#ifndef I_
#define I_(string) g_intern_static_string (string)
#endif
