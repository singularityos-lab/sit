#pragma once

#include "sitrendernode.h"
#include <cairo.h>

#include "sit/display/sitmemoryformatprivate.h"
#include "sit/display/sitcolorprivate.h"
#include "sitgradientprivate.h"

G_BEGIN_DECLS

typedef enum {
  /* No pixels are copied */
  SIT_COPY_NONE = 0,
  /* Pixels that are copied will be pasted to the same pixel */
  SIT_COPY_SAME_PIXEL,
  /* Pixels are copied and and will be pasted whereever */
  SIT_COPY_ANY
} SitCopyMode;

#define SIT_COPY_MODE_BITS 2

typedef struct _SitRenderNodeClass SitRenderNodeClass;

#define SIT_IS_RENDER_NODE_TYPE(node,type) \
  (G_TYPE_INSTANCE_GET_CLASS ((node), SIT_TYPE_RENDER_NODE, SitRenderNodeClass)->node_type == (type))

#define SIT_RENDER_NODE_TYPE(node) \
  (G_TYPE_INSTANCE_GET_CLASS ((node), SIT_TYPE_RENDER_NODE, SitRenderNodeClass)->node_type)

struct _SitRenderNode
{
  GTypeInstance parent_instance;

  gatomicrefcount ref_count;

  graphene_rect_t bounds;

  guint preferred_depth : SIT_MEMORY_DEPTH_BITS;
  guint copy_mode : SIT_COPY_MODE_BITS;
  guint fully_opaque : 1;
  guint is_hdr : 1;
  guint clears_background : 1; /* mostly relevant for tracking opacity */
  guint contains_subsurface_node : 1; /* contains a subsurface node */
  guint contains_paste_node : 1; /* contains a paste node that has no matching copy node */
  guint needs_blending : 1; /* This node cannot be drawn with glDisable (GL_BLEND) */
};

typedef struct
{
  cairo_region_t *region;
  GSList *copies;
  SitSurface *surface;
} SitDiffData;

typedef struct
{
  graphene_rect_t opaque;
  GSList *copies;
} SitOpacityData;

#define SIT_OPACITY_DATA_INIT_EMPTY(copies) { GRAPHENE_RECT_INIT(0, 0, 0, 0), (copies) }
#define SIT_OPACITY_DATA_INIT_COPY(data) (*(data))

typedef struct
{
  SitColorState *ccs;
} SitCairoData;

struct _SitRenderNodeClass
{
  GTypeClass parent_class;

  SitRenderNodeType node_type;

  void          (* finalize)                            (SitRenderNode               *node);
  void          (* draw)                                (SitRenderNode               *node,
                                                         cairo_t                     *cr,
                                                         SitCairoData                *data);
  gboolean      (* can_diff)                            (const SitRenderNode         *node1,
                                                         const SitRenderNode         *node2);
  void          (* diff)                                (SitRenderNode               *node1,
                                                         SitRenderNode               *node2,
                                                         SitDiffData                 *data);
  SitRenderNode**(* get_children)                       (SitRenderNode               *node,
                                                         gsize                       *n_children);
  SitRenderNode*(* replay)                              (SitRenderNode               *node,
                                                         SitRenderReplay             *replay);
  void          (* render_opacity)                      (SitRenderNode               *node,
                                                         SitOpacityData              *data);
};

void            sit_render_node_init_types              (void);

#define SIT_DEFINE_RENDER_NODE_TYPE(TypeName, type_name) \
GType \
type_name##_get_type (void) \
{ \
  static _g_type_once_init_type static_g_define_type_id = 0; \
  if (_g_type_once_init_enter (&static_g_define_type_id)) \
    { \
      GType g_define_type_id = sit_render_node_type_register_static (g_intern_static_string (#TypeName), \
                                                                     sizeof (TypeName), \
                                                                     type_name ## _class_init); \
      _g_type_once_init_leave (&static_g_define_type_id, g_define_type_id); \
    } \
  return static_g_define_type_id; \
}

GType           sit_render_node_type_register_static    (const char                  *node_name,
                                                         gsize                        instance_size,
                                                         GClassInitFunc               class_init);

gpointer        sit_render_node_alloc                   (GType                        node_type);

void            _sit_render_node_unref                  (SitRenderNode               *node);

gboolean        sit_render_node_can_diff                (const SitRenderNode         *node1,
                                                         const SitRenderNode         *node2) G_GNUC_PURE;
void            sit_render_node_diff                    (SitRenderNode               *node1,
                                                         SitRenderNode               *node2,
                                                         SitDiffData                 *data);
void            sit_render_node_diff_impossible         (SitRenderNode               *node1,
                                                         SitRenderNode               *node2,
                                                         SitDiffData                 *data);
void            sit_render_node_draw_full               (SitRenderNode               *node,
                                                         cairo_t                     *cr,
                                                         SitCairoData                *data);
void            sit_render_node_draw_with_color_state   (SitRenderNode               *node,
                                                         cairo_t                     *cr,
                                                         SitColorState               *color_state);
void            sit_render_node_draw_fallback           (SitRenderNode               *node,
                                                         cairo_t                     *cr);
void            sit_render_node_render_opacity          (SitRenderNode               *self,
                                                         SitOpacityData              *data);

SitMemoryDepth  sit_render_node_get_preferred_depth     (const SitRenderNode         *node) G_GNUC_PURE;
gboolean        sit_render_node_is_hdr                  (const SitRenderNode         *node) G_GNUC_PURE;
gboolean        sit_render_node_is_fully_opaque         (const SitRenderNode         *node) G_GNUC_PURE;
gboolean        sit_render_node_clears_background       (const SitRenderNode         *node) G_GNUC_PURE;
SitCopyMode     sit_render_node_get_copy_mode           (const SitRenderNode         *node) G_GNUC_PURE;
gboolean        sit_render_node_contains_subsurface_node(const SitRenderNode         *node) G_GNUC_PURE;
gboolean        sit_render_node_contains_paste_node     (const SitRenderNode         *node) G_GNUC_PURE;
gboolean        sit_render_node_needs_blending          (const SitRenderNode         *node) G_GNUC_PURE;

#define sit_render_node_ref(node)   _sit_render_node_ref(node)
#define sit_render_node_unref(node) _sit_render_node_unref(node)

static inline SitRenderNode *
_sit_render_node_ref (SitRenderNode *node)
{
  g_atomic_ref_count_inc (&node->ref_count);
  return node;
}

#define SIT_RENDER_NODE_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_RENDER_NODE, SitRenderNodeClass))

#define sit_render_node_get_node_type(node) _sit_render_node_get_node_type (node)

G_GNUC_PURE static inline
SitRenderNodeType
_sit_render_node_get_node_type (const SitRenderNode *node)
{
  return SIT_RENDER_NODE_GET_CLASS (node)->node_type;
}

const SitGradient * sit_gradient_node_get_gradient      (const SitRenderNode *node);

G_END_DECLS
