#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwindow.h>

G_BEGIN_DECLS

typedef enum
{
  SIT_LAYER_SHELL_LAYER_BACKGROUND,
  SIT_LAYER_SHELL_LAYER_BOTTOM,
  SIT_LAYER_SHELL_LAYER_TOP,
  SIT_LAYER_SHELL_LAYER_OVERLAY,
  SIT_LAYER_SHELL_LAYER_ENTRY_NUMBER
} SitLayerShellLayer;

typedef enum
{
  SIT_LAYER_SHELL_EDGE_LEFT,
  SIT_LAYER_SHELL_EDGE_RIGHT,
  SIT_LAYER_SHELL_EDGE_TOP,
  SIT_LAYER_SHELL_EDGE_BOTTOM,
  SIT_LAYER_SHELL_EDGE_ENTRY_NUMBER
} SitLayerShellEdge;

typedef enum
{
  SIT_LAYER_SHELL_KEYBOARD_MODE_NONE,
  SIT_LAYER_SHELL_KEYBOARD_MODE_EXCLUSIVE,
  SIT_LAYER_SHELL_KEYBOARD_MODE_ON_DEMAND,
  SIT_LAYER_SHELL_KEYBOARD_MODE_ENTRY_NUMBER
} SitLayerShellKeyboardMode;

SIT_AVAILABLE_IN_ALL
gboolean                  sit_layer_is_supported                (void);
SIT_AVAILABLE_IN_ALL
guint                     sit_layer_get_protocol_version        (void);
SIT_AVAILABLE_IN_ALL
void                      sit_layer_init_for_window             (SitWindow                 *window);
SIT_AVAILABLE_IN_ALL
gboolean                  sit_layer_is_layer_window             (SitWindow                 *window);
SIT_AVAILABLE_IN_ALL
void                      sit_layer_set_namespace               (SitWindow                 *window,
                                                                 const char                *name_space);
SIT_AVAILABLE_IN_ALL
const char *              sit_layer_get_namespace               (SitWindow                 *window);
SIT_AVAILABLE_IN_ALL
void                      sit_layer_set_layer                   (SitWindow                 *window,
                                                                 SitLayerShellLayer         layer);
SIT_AVAILABLE_IN_ALL
SitLayerShellLayer        sit_layer_get_layer                   (SitWindow                 *window);
SIT_AVAILABLE_IN_ALL
void                      sit_layer_set_monitor                 (SitWindow                 *window,
                                                                 SitMonitor                *monitor);
SIT_AVAILABLE_IN_ALL
SitMonitor *              sit_layer_get_monitor                 (SitWindow                 *window);
SIT_AVAILABLE_IN_ALL
void                      sit_layer_set_anchor                  (SitWindow                 *window,
                                                                 SitLayerShellEdge          edge,
                                                                 gboolean                   anchor_to_edge);
SIT_AVAILABLE_IN_ALL
gboolean                  sit_layer_get_anchor                  (SitWindow                 *window,
                                                                 SitLayerShellEdge          edge);
SIT_AVAILABLE_IN_ALL
void                      sit_layer_set_margin                  (SitWindow                 *window,
                                                                 SitLayerShellEdge          edge,
                                                                 int                        margin_size);
SIT_AVAILABLE_IN_ALL
int                       sit_layer_get_margin                  (SitWindow                 *window,
                                                                 SitLayerShellEdge          edge);
SIT_AVAILABLE_IN_ALL
void                      sit_layer_set_exclusive_zone          (SitWindow                 *window,
                                                                 int                        exclusive_zone);
SIT_AVAILABLE_IN_ALL
int                       sit_layer_get_exclusive_zone          (SitWindow                 *window);
SIT_AVAILABLE_IN_ALL
void                      sit_layer_auto_exclusive_zone_enable  (SitWindow                 *window);
SIT_AVAILABLE_IN_ALL
gboolean                  sit_layer_auto_exclusive_zone_is_enabled
                                                                (SitWindow                 *window);
SIT_AVAILABLE_IN_ALL
void                      sit_layer_set_keyboard_mode           (SitWindow                 *window,
                                                                 SitLayerShellKeyboardMode  mode);
SIT_AVAILABLE_IN_ALL
SitLayerShellKeyboardMode sit_layer_get_keyboard_mode           (SitWindow                 *window);
SIT_AVAILABLE_IN_ALL
void                      sit_layer_set_respect_close           (SitWindow                 *window,
                                                                 gboolean                   respect_close);
SIT_AVAILABLE_IN_ALL
gboolean                  sit_layer_get_respect_close           (SitWindow                 *window);

G_END_DECLS
