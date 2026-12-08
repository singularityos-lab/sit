#pragma once

#include "sitdmabufformats.h"

typedef struct _SitDmabufFormat SitDmabufFormat;
struct _SitDmabufFormat
{
  guint32 fourcc;
  guint64 modifier;
};

SitDmabufFormats *      sit_dmabuf_formats_new                  (SitDmabufFormat  *formats,
                                                                 gsize             n_formats);

const SitDmabufFormat * sit_dmabuf_formats_peek_formats         (SitDmabufFormats *self);
