#pragma once

#include "siticontheme.h"
#include "siticonpaintable.h"
#include "sit/render/sitrendertypes.h"

typedef struct {
  char **icon_names;
  int size;
  int scale;
  SitIconLookupFlags flags;
} IconKey;

struct _SitIconPaintable
{
  GObject parent_instance;

  /* Information about the source
   */
  IconKey key;
  SitIconTheme *in_cache; /* Protected by icon_cache lock */

  char *icon_name;
  char *filename;
  GLoadableIcon *loadable;

  /* Parameters influencing the scaled icon
   */
  int desired_size;
  int desired_scale;
  guint is_svg          : 1;
  guint is_resource     : 1;
  guint is_symbolic     : 1;
  guint only_fg         : 1;
  guint single_path     : 1;
  guint has_strokes     : 1;

  /* Debug flags for testing svg->node conversion */
  guint allow_node     : 1;
  guint allow_recolor  : 1;
  guint allow_mask     : 1;

  guint dark           : 1;
  guint32 accent;

  /* Cached information if we go ahead and try to load the icon.
   *
   * All access to these are protected by the texture_lock. Everything
   * above is immutable after construction and can be used without
   * locks.
   */
  GMutex texture_lock;

  SitRenderNode *node;
  double width;
  double height;
};

SitIconPaintable *sit_icon_paintable_new_for_texture (SitTexture *texture,
                                                      int         desired_size,
                                                      int         desired_scale);
SitIconPaintable *sit_icon_paintable_new_for_path     (const char *path,
                                                       gboolean    is_resource,
                                                       int         desired_size,
                                                       int         desired_scale);
SitIconPaintable *sit_icon_paintable_new_for_loadable (GLoadableIcon *loadable,
                                                       int            desired_size,
                                                       int            desired_scale);

void sit_icon_paintable_set_debug (SitIconPaintable *icon,
                                   gboolean          allow_node,
                                   gboolean          allow_recolor,
                                   gboolean          allow_mask);
void sit_icon_paintable_set_icon_name (SitIconPaintable *icon,
                                       const char       *name);

void sit_icon_paintable_load_in_thread (SitIconPaintable *self);

