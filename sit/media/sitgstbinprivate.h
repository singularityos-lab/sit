/*
 * Copyright (C) 2021 Red Hat, Inc
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library; if not, write to the
 * Free Software Foundation, Inc., 51 Franklin St, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 */

#ifndef __SIT_GST_BIN_PRIVATE_H__
#define __SIT_GST_BIN_PRIVATE_H__

#include <gio/gio.h>
#include <gst/gst.h>

#define SIT_TYPE_GST_BIN (sit_gst_bin_get_type ())
G_DECLARE_FINAL_TYPE (SitGstBin, sit_gst_bin, SIT, GST_BIN, GstBin);

void
sit_gst_bin_set_stream (SitGstBin    *bin,
                        GInputStream *stream);

#endif /* __SIT_GST_BIN_PRIVATE_H__ */
