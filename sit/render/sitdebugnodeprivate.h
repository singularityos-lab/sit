#pragma once

#include "sitdebugnode.h"

G_BEGIN_DECLS

typedef struct _SitDebugProfile SitDebugProfile;

struct _SitDebugProfile {
  struct {
    /* recorded by the frame */
    guint64 cpu_ns;
    guint64 cpu_record_ns;
    guint64 cpu_submit_ns;
    guint64 gpu_ns;
    guint64 gpu_pixels;
    /* recorded while processing nodes */
    gsize n_offscreens;
    guint64 offscreen_pixels;
    gsize n_uploads;
    guint64 upload_pixels;
    gsize n_bases;
    guint64 base_pixels;
  } total, self;
};

SitRenderNode *         sit_debug_node_new_profile              (SitRenderNode                  *child,
                                                                 const SitDebugProfile          *profile,
                                                                 char *                          message);

const SitDebugProfile * sit_debug_node_get_profile              (SitRenderNode                  *node) G_GNUC_PURE;


G_END_DECLS
