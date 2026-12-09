/* SIT - The GIMP Drawing Kit
 *
 * sitcairocontextprivate.h: specific Cairo wrappers
 *
 * Copyright © 2018  Benjamin Otte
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
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include "sitcairocontext.h"

#include "sitdrawcontextprivate.h"

#include <cairo.h>

G_BEGIN_DECLS

#define SIT_CAIRO_CONTEXT_CLASS(klass) 	        (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_CAIRO_CONTEXT, SitCairoContextClass))
#define SIT_IS_CAIRO_CONTEXT_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_CAIRO_CONTEXT))
#define SIT_CAIRO_CONTEXT_GET_CLASS(obj)	(G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CAIRO_CONTEXT, SitCairoContextClass))

typedef struct _SitCairoContextClass SitCairoContextClass;

struct _SitCairoContext
{
  SitDrawContext parent_instance;
};

struct _SitCairoContextClass
{
  SitDrawContextClass parent_class;

  cairo_t *     (* cairo_create)                (SitCairoContext        *self);
};

G_END_DECLS

