#pragma once

#include <sit/sit.h>

G_BEGIN_DECLS

#define SIT_TYPE_SHADERTOY      (sit_shadertoy_get_type ())
#define SIT_SHADERTOY(inst)     (G_TYPE_CHECK_INSTANCE_CAST ((inst), \
                                 SIT_TYPE_SHADERTOY,                 \
                                 SitShadertoy))
#define SIT_IS_SHADERTOY(inst)  (G_TYPE_CHECK_INSTANCE_TYPE ((inst), \
                                 SIT_TYPE_SHADERTOY))

typedef struct _SitShadertoy SitShadertoy;
typedef struct _SitShadertoyClass SitShadertoyClass;

struct _SitShadertoy {
  SitGLArea parent;
};

struct _SitShadertoyClass {
  SitGLAreaClass parent_class;
};

GType       sit_shadertoy_get_type         (void) G_GNUC_CONST;
SitWidget  *sit_shadertoy_new              (void);
const char *sit_shadertoy_get_image_shader (SitShadertoy *shadertoy);
void        sit_shadertoy_set_image_shader (SitShadertoy *shadertoy,
                                            const char   *shader);

G_END_DECLS
