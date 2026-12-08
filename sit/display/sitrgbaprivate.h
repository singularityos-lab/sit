/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2010, Red Hat, Inc
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include "sitrgba.h"

#include <sit/css/sitcss.h>

#include "sit/css/sitcssparserprivate.h"

#define _SIT_RGBA_DECODE(c) ((unsigned)(((c) >= 'A' && (c) <= 'F') ? ((c)-'A'+10) : \
                                        ((c) >= 'a' && (c) <= 'f') ? ((c)-'a'+10) : \
                                        ((c) >= '0' && (c) <= '9') ? ((c)-'0') : \
                                        -1))
#define _SIT_RGBA_SELECT_COLOR(_str, index3, index6) (sizeof(_str) <= 4 ? _SIT_RGBA_DECODE ((_str)[index3]) : _SIT_RGBA_DECODE ((_str)[index6]))
#define SIT_RGBA(str) ((SitRGBA) {\
    ((_SIT_RGBA_SELECT_COLOR(str, 0, 0) << 4) | _SIT_RGBA_SELECT_COLOR(str, 0, 1)) / 255., \
    ((_SIT_RGBA_SELECT_COLOR(str, 1, 2) << 4) | _SIT_RGBA_SELECT_COLOR(str, 1, 3)) / 255., \
    ((_SIT_RGBA_SELECT_COLOR(str, 2, 4) << 4) | _SIT_RGBA_SELECT_COLOR(str, 2, 5)) / 255., \
    ((sizeof(str) % 4 == 1) ? ((_SIT_RGBA_SELECT_COLOR(str, 3, 6) << 4) | _SIT_RGBA_SELECT_COLOR(str, 3, 7)) : 0xFF) / 255. })

#define SIT_RGBA_INIT_ALPHA(rgba,opacity) ((SitRGBA) { (rgba)->red, (rgba)->green, (rgba)->blue, (rgba)->alpha * (opacity) })

#define SIT_RGBA_TRANSPARENT ((SitRGBA) { 0, 0, 0, 0 })
#define SIT_RGBA_BLACK ((SitRGBA) { 0, 0, 0, 1 })
#define SIT_RGBA_WHITE ((SitRGBA) { 1, 1, 1, 1 })

gboolean               sit_rgba_parser_parse                    (SitCssParser           *parser,
                                                                 SitRGBA                *rgba);

#define sit_rgba_is_clear(rgba) _sit_rgba_is_clear (rgba)
#define sit_rgba_is_opaque(rgba) _sit_rgba_is_opaque (rgba)
#define sit_rgba_equal(p1, p2) _sit_rgba_equal (p1, p2)

static inline gboolean
_sit_rgba_is_clear (const SitRGBA *rgba)
{
  return rgba->alpha < ((float) 0x00ff / (float) 0xffff);
}

static inline gboolean
_sit_rgba_is_opaque (const SitRGBA *rgba)
{
  return rgba->alpha > ((float)0xff00 / (float)0xffff);
}

static inline gboolean
_sit_rgba_equal (gconstpointer p1,
                 gconstpointer p2)
{
  const SitRGBA *rgba1 = p1;
  const SitRGBA *rgba2 = p2;

  return rgba1->red == rgba2->red &&
         rgba1->green == rgba2->green &&
         rgba1->blue == rgba2->blue &&
         rgba1->alpha == rgba2->alpha;
}

G_END_DECLS

