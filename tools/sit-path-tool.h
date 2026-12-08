#pragma once

#include <sit/render.h>

void do_info      (int *argc, const char ***argv);
void do_decompose (int *argc, const char ***argv);
void do_restrict  (int *argc, const char ***argv);
void do_reverse   (int *argc, const char ***argv);
void do_render    (int *argc, const char ***argv);
void do_show      (int *argc, const char ***argv);

SitPath *get_path       (const char *arg);
int      get_enum_value (GType       type,
                         const char *type_nick,
                         const char *str);
void     get_color      (SitRGBA    *rgba,
                         const char *str);

void     _sit_stroke_set_dashes (SitStroke  *stroke,
                                 const char *dashes);

void collect_render_data (SitPath   *path,
                          gboolean   points,
                          gboolean   controls,
                          double     zoom,
                          SitPath  **scaled_path,
                          SitPath  **line_path,
                          SitPath  **point_path);

void collect_intersections (SitPath  *path1,
                            SitPath  *path2,
                            double    zoom,
                            SitPath **lines,
                            SitPath **points);

