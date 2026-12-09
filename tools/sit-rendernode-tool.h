#pragma once

#include <sit/render.h>

void do_benchmark   (int *argc, const char ***argv);
void do_compare     (int *argc, const char ***argv);
void do_convert     (int *argc, const char ***argv);
void do_extract     (int *argc, const char ***argv);
void do_filter      (int *argc, const char ***argv);
void do_info        (int *argc, const char ***argv);
void do_match       (int *argc, const char ***argv);
void do_show        (int *argc, const char ***argv);
void do_render      (int *argc, const char ***argv);

SitRenderNode *filter_copypaste     (SitRenderNode *node, int argc, const char **argv);
SitRenderNode *filter_strip         (SitRenderNode *node, int argc, const char **argv);
SitRenderNode *filter_texture       (SitRenderNode *node, int argc, const char **argv);
