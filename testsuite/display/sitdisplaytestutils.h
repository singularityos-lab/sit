#pragma once

#include <sit/display.h>

#include "sit/display/sitmemorylayoutprivate.h"

typedef enum {
  CHANNEL_UINT_8,
  CHANNEL_UINT_16,
  CHANNEL_FLOAT_16,
  CHANNEL_FLOAT_32,
} ChannelType;

typedef struct _TextureBuilder TextureBuilder;
struct _TextureBuilder
{
  guchar *pixels;
  SitMemoryLayout layout;
};

ChannelType     sit_memory_format_get_channel_type              (SitMemoryFormat                 format);
guint           sit_memory_format_n_colors                      (SitMemoryFormat                 format);

void            sit_memory_layout_fudge                         (SitMemoryLayout                *layout,
                                                                 gsize                           align);

void            sit_memory_pixel_print                          (const guchar                   *data,
                                                                 const SitMemoryLayout          *layout,
                                                                 gsize                           x,
                                                                 gsize                           y,
                                                                 GString                        *string);
gboolean        sit_memory_pixel_equal                          (const guchar                   *data1,
                                                                 const SitMemoryLayout          *layout1,
                                                                 const guchar                   *data2,
                                                                 const SitMemoryLayout          *layout2,
                                                                 gsize                           x,
                                                                 gsize                           y,
                                                                 gboolean                        accurate);

void            texture_builder_init                            (TextureBuilder                 *builder,
                                                                 SitMemoryFormat                 format,
                                                                 int                             width,
                                                                 int                             height);
SitTexture *    texture_builder_finish                          (TextureBuilder                 *builder);
void            texture_builder_fill                            (TextureBuilder                 *builder,
                                                                 const SitRGBA                  *color);
void            texture_builder_draw_color                      (TextureBuilder                 *builder,
                                                                 const cairo_rectangle_int_t    *area,
                                                                 const SitRGBA                  *color);
void            texture_builder_draw_data                       (TextureBuilder                 *builder,
                                                                 gsize                           x,
                                                                 gsize                           y,
                                                                 const guchar                   *data,
                                                                 const SitMemoryLayout          *layout);

void            compare_textures                                (SitTexture                     *texture1,
                                                                 SitTexture                     *texture2,
                                                                 gboolean                        accurate_compare);
