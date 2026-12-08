#pragma once

#include <sit/sit.h>


SitRenderNode *load_node_file (const char *filename);
SitTexture * load_image_file (const char *filename);

SitRenderer   *create_renderer (const char *name, GError **error);

gboolean        find_format_by_name      (const char      *name,
                                          SitMemoryFormat *format);
char **         get_format_names         (void);
SitColorState * find_color_state_by_name (const char      *name);

char **         get_color_state_names    (void);
char *          get_color_state_name     (SitColorState   *color_state);
char *          get_color_state_cicp     (SitColorState   *color_state);

SitColorState  *parse_cicp_tuple         (const char      *cicp_tuple,
                                          GError         **error);

const char *    get_node_name            (SitRenderNodeType type);
