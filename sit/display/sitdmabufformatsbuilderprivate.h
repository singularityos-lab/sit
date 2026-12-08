#pragma once

#include "sitdmabufformats.h"

typedef struct SitDmabufFormatsBuilder SitDmabufFormatsBuilder;

SitDmabufFormatsBuilder *       sit_dmabuf_formats_builder_new                  (void);
SitDmabufFormats *              sit_dmabuf_formats_builder_free_to_formats      (SitDmabufFormatsBuilder        *self);

void                            sit_dmabuf_formats_builder_add_format           (SitDmabufFormatsBuilder        *self,
                                                                                 guint32                         fourcc,
                                                                                 guint64                         modifier);
void                            sit_dmabuf_formats_builder_add_formats          (SitDmabufFormatsBuilder        *self,
                                                                                 SitDmabufFormats               *formats);
