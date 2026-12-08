#pragma once

#include <sit/sit.h>

G_BEGIN_DECLS

enum {
  SIT_GEARS_X_AXIS,
  SIT_GEARS_Y_AXIS,
  SIT_GEARS_Z_AXIS,

  SIT_GEARS_N_AXIS
};

#define SIT_TYPE_GEARS      (sit_gears_get_type ())
#define SIT_GEARS(inst)     (G_TYPE_CHECK_INSTANCE_CAST ((inst), \
                             SIT_TYPE_GEARS,             \
                             SitGears))
#define SIT_IS_GEARS(inst)  (G_TYPE_CHECK_INSTANCE_TYPE ((inst), \
                             SIT_TYPE_GEARS))

typedef struct _SitGears SitGears;
typedef struct _SitGearsClass SitGearsClass;

struct _SitGears {
  SitGLArea parent;
};

struct _SitGearsClass {
  SitGLAreaClass parent_class;
};

GType      sit_gears_get_type      (void) G_GNUC_CONST;

SitWidget *sit_gears_new           (void);
void       sit_gears_set_axis      (SitGears *gears,
                                    int       axis,
                                    double    value);
double     sit_gears_get_axis      (SitGears *gears,
                                    int       axis);
void       sit_gears_set_fps_label (SitGears *gears,
                                    SitLabel *label);


G_END_DECLS
