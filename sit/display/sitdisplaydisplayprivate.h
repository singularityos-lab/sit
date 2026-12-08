/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2010 Red Hat, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include "sitdisplay.h"

#include "sitcursor.h"
#include "sitdisplaydebugprivate.h"
#include "sitdeviceprivate.h"
#include "sitdmabufdownloaderprivate.h"
#include "sitdmabufprivate.h"
#include "sitkeysprivate.h"
#include "sitmemoryformatprivate.h"
#include "sitmonitor.h"
#include "sitsurfaceprivate.h"

#ifdef SIT_RENDERING_VULKAN
#include <vulkan/vulkan.h>
#endif

G_BEGIN_DECLS

#define SIT_DISPLAY_CLASS(klass)      (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_DISPLAY, SitDisplayClass))
#define SIT_IS_DISPLAY_CLASS(klass)   (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_DISPLAY))
#define SIT_DISPLAY_GET_CLASS(obj)    (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_DISPLAY, SitDisplayClass))


typedef struct _SitDisplayClass SitDisplayClass;

typedef enum {
  SIT_VULKAN_FEATURE_DUAL_SOURCE_BLEND          = 1 << 0,
  SIT_VULKAN_FEATURE_PROFILE                    = 1 << 1,
  SIT_VULKAN_FEATURE_DMABUF                     = 1 << 2,
  SIT_VULKAN_FEATURE_WIN32                      = 1 << 3,
  SIT_VULKAN_FEATURE_YCBCR                      = 1 << 4,
  SIT_VULKAN_FEATURE_TIMELINE_SEMAPHORE         = 1 << 5,
  SIT_VULKAN_FEATURE_SEMAPHORE_EXPORT           = 1 << 6,
  SIT_VULKAN_FEATURE_SEMAPHORE_IMPORT           = 1 << 7,
  SIT_VULKAN_FEATURE_WIN32_SEMAPHORE            = 1 << 8,
  SIT_VULKAN_FEATURE_INCREMENTAL_PRESENT        = 1 << 9,
  SIT_VULKAN_FEATURE_SWAPCHAIN_MAINTENANCE      = 1 << 10,
  SIT_VULKAN_FEATURE_PORTABILITY_SUBSET         = 1 << 11,
} SitVulkanFeatures;

#define SIT_VULKAN_N_FEATURES 11

#ifdef SIT_RENDERING_VULKAN
extern const SitDebugKey sit_vulkan_feature_keys[];
#endif

/* Tracks information about the device grab on this display */
typedef struct
{
  SitSurface *surface;
  gulong serial_start;
  gulong serial_end; /* exclusive, i.e. not active on serial_end */
  guint event_mask;
  guint32 time;

  guint activated : 1;
  guint implicit_ungrab : 1;
  guint owner_events : 1;
  guint implicit : 1;
} SitDisplayDeviceGrabInfo;

/* Tracks information about which surface and position the pointer last was in.
 * This is useful when we need to synthesize events later.
 * Note that we track toplevel_under_pointer using enter/leave events,
 * so in the case of a grab, either with owner_events==FALSE or with the
 * pointer in no clients surface the x/y coordinates may actually be outside
 * the surface.
 */
typedef struct
{
  SitSurface *surface_under_pointer;   /* surface that last got a normal enter event */
  double toplevel_x, toplevel_y;
  guint32 state;
  guint32 button;
  SitDevice *last_physical_device;
} SitPointerSurfaceInfo;

struct _SitDisplay
{
  GObject parent_instance;

  GQueue queued_events;

  guint event_pause_count;       /* How many times events are blocked */

  guint closed             : 1;  /* Whether this display has been closed */

  GHashTable *device_grabs;

  SitClipboard *clipboard;
  SitClipboard *primary_clipboard;

  GHashTable *pointers_info;  /* SitPointerSurfaceInfo for each device */
  guint32 last_event_time;    /* Last reported event time from server */

  guint double_click_time;  /* Maximum time between clicks in msecs */
  guint double_click_distance;   /* Maximum distance between clicks in pixels */

  GList *seats;

#ifdef SIT_RENDERING_VULKAN
  VkInstance vk_instance;
  VkDebugReportCallbackEXT vk_debug_callback;
  VkPhysicalDevice vk_physical_device;
  VkDevice vk_device;
  VkQueue vk_queue;
  uint32_t vk_queue_family_index;
  VkPipelineCache vk_pipeline_cache;
  gsize vk_pipeline_cache_size;
  char *vk_pipeline_cache_etag;
  guint vk_save_pipeline_cache_source;
  GHashTable *vk_shader_modules;
  SitDmabufFormats *vk_dmabuf_formats;
  SitVulkanFeatures vulkan_features;

  GError *vulkan_error;
#endif /* SIT_RENDERING_VULKAN */

  /* egl info */
  guint have_egl_buffer_age : 1;
  guint have_egl_no_config_context : 1;
  guint have_egl_pixel_format_float : 1;
  guint have_egl_dma_buf_import : 1;
  guint have_egl_dma_buf_export : 1;
  guint have_egl_gl_colorspace : 1;

  /* atomic */ SitDmabufFormats *dmabuf_formats;
  SitDmabufDownloader *egl_downloader;
  SitDmabufDownloader *vk_downloader;

   /* Cached data the EGL dmabuf downloader */
  SitDmabufFormats *egl_dmabuf_formats;
  SitDmabufFormats *egl_internal_formats;
  SitDmabufFormats *egl_external_formats;
};

struct _SitDisplayClass
{
  GObjectClass parent_class;

  GType toplevel_type;        /* Type for SitToplevel, must be set */
  GType popup_type;           /* Type for SitPopup, must be set */
  GType cairo_context_type;   /* type for SitCairoContext, must be set */
  GType vk_context_type;      /* type for SitVulkanContext, must be set if vk_extension_name != NULL */
  const char *vk_extension_name; /* Name of required windowing vulkan extension or %NULL (default) if Vulkan isn't supported */

  const char *              (*get_name)           (SitDisplay *display);
  void                       (*beep)               (SitDisplay *display);
  void                       (*sync)               (SitDisplay *display);
  void                       (*flush)              (SitDisplay *display);
  void                       (*queue_events)       (SitDisplay *display);
  void                       (*make_default)       (SitDisplay *display);

  SitAppLaunchContext *      (*get_app_launch_context) (SitDisplay *display);

  gulong                     (*get_next_serial) (SitDisplay *display);

  void                       (*notify_startup_complete) (SitDisplay  *display,
                                                         const char *startup_id);
  const char *              (*get_startup_notification_id) (SitDisplay  *display);

  SitKeymap *            (*get_keymap)                 (SitDisplay        *display);

  SitGLContext *         (* init_gl)                   (SitDisplay        *display,
                                                        GError           **error);
  /* Returns the distance from a perfect score EGL config.
   * SIT chooses the one with the *LOWEST* score */
  guint                  (* rate_egl_config)           (SitDisplay        *display,
                                                        gpointer           egl_display,
                                                        gpointer           egl_config);

  SitSeat *              (*get_default_seat)           (SitDisplay        *display);

  GListModel *           (*get_monitors)               (SitDisplay     *self);
  SitMonitor *           (*get_monitor_at_surface)     (SitDisplay     *display,
                                                        SitSurface      *surface);
  gboolean               (*get_setting)                (SitDisplay     *display,
                                                        const char     *name,
                                                        GValue         *value);
  void                   (*set_cursor_theme)           (SitDisplay     *display,
                                                        const char     *name,
                                                        int             size);

  /* Signals */
  void                   (*opened)                     (SitDisplay     *display);
  void                   (*closed)                     (SitDisplay     *display,
                                                        gboolean        is_error);
};


typedef void (* SitDisplayPointerInfoForeach) (SitDisplay           *display,
                                               SitDevice            *device,
                                               SitPointerSurfaceInfo *device_info,
                                               gpointer              user_data);

void                _sit_display_update_last_event    (SitDisplay     *display,
                                                       SitEvent       *event);
void                _sit_display_device_grab_update   (SitDisplay *display,
                                                       SitDevice  *device,
                                                       gulong      current_serial);
SitDisplayDeviceGrabInfo * _sit_display_get_last_device_grab (SitDisplay *display,
                                                       SitDevice  *device);
SitDisplayDeviceGrabInfo * _sit_display_add_device_grab      (SitDisplay       *display,
                                                       SitDevice        *device,
                                                       SitSurface        *surface,
                                                       gboolean          owner_events,
                                                       SitEventMask      event_mask,
                                                       gulong            serial_start,
                                                       guint32           time,
                                                       gboolean          implicit);
SitDisplayDeviceGrabInfo * _sit_display_has_device_grab      (SitDisplay       *display,
                                                       SitDevice        *device,
                                                       gulong            serial);
gboolean            _sit_display_end_device_grab      (SitDisplay       *display,
                                                       SitDevice        *device,
                                                       gulong            serial,
                                                       SitSurface        *if_child,
                                                       gboolean          implicit);
SitPointerSurfaceInfo * _sit_display_get_pointer_info  (SitDisplay       *display,
                                                       SitDevice        *device);
void                _sit_display_pointer_info_foreach (SitDisplay       *display,
                                                       SitDisplayPointerInfoForeach func,
                                                       gpointer          user_data);
gulong              _sit_display_get_next_serial      (SitDisplay       *display);
void                _sit_display_pause_events         (SitDisplay       *display);
void                _sit_display_unpause_events       (SitDisplay       *display);

void                sit_display_init_dmabuf           (SitDisplay       *self);

gboolean            sit_display_prepare_vulkan        (SitDisplay       *self,
                                                       GError          **error);
gboolean            sit_display_has_vulkan_feature    (SitDisplay       *self,
                                                       SitVulkanFeatures feature);
SitVulkanContext *  sit_display_create_vulkan_context (SitDisplay       *self,
                                                       SitSurface       *surface,
                                                       GError          **error);

SitGLContext *      sit_display_get_gl_context        (SitDisplay       *self);

gboolean            sit_display_init_egl              (SitDisplay       *self,
                                                       int /*EGLenum*/   platform,
                                                       gpointer          native_display,
                                                       gboolean          allow_any,
                                                       GError          **error);
gpointer            sit_display_get_egl_display       (SitDisplay       *self);
gpointer            sit_display_get_egl_config        (SitDisplay       *self,
                                                       SitMemoryDepth    depth);

void                sit_display_set_rgba              (SitDisplay       *display,
                                                       gboolean          rgba);
void                sit_display_set_composited        (SitDisplay       *display,
                                                       gboolean          composited);
void                sit_display_set_input_shapes      (SitDisplay       *display,
                                                       gboolean          input_shapes);
void                sit_display_set_shadow_width      (SitDisplay       *display,
                                                       gboolean          shadow_width);

void                sit_display_add_seat              (SitDisplay       *display,
                                                       SitSeat          *seat);
void                sit_display_remove_seat           (SitDisplay       *display,
                                                       SitSeat          *seat);
void                sit_display_emit_opened           (SitDisplay       *display);

void                sit_display_setting_changed       (SitDisplay       *display,
                                                       const char       *name);

SitEvent *          sit_display_get_event             (SitDisplay       *display);

SitKeymap *  sit_display_get_keymap  (SitDisplay *display);

void _sit_display_set_surface_under_pointer (SitDisplay *display,
                                             SitDevice  *device,
                                             SitSurface  *surface);

void _sit_windowing_got_event                (SitDisplay       *display,
                                              GList            *event_link,
                                              SitEvent         *event,
                                              gulong            serial);

SitDisplay *    sit_display_open_default        (void);

void sit_display_set_double_click_time     (SitDisplay   *display,
                                            guint         msec);
void sit_display_set_double_click_distance (SitDisplay   *display,
                                            guint         distance);
void sit_display_set_cursor_theme          (SitDisplay   *display,
                                            const char   *name,
                                            int           size);

int sit_display_guess_scale_factor         (SitDisplay   *display);

G_END_DECLS

