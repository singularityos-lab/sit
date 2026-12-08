/*
 * sitimmodulebroadway
 * Copyright (C) 2013 Alexander Larsson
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
 * License along with this library; if not, see <http://www.gnu.org/licenses/>.
 *
 * $Id:$
 */

#include "config.h"
#include <string.h>

#include "sit/sitimcontextbroadway.h"
#include "sit/sitimmoduleprivate.h"

#include "sit/display/broadway/sitbroadway.h"

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

#define SIT_TYPE_IM_CONTEXT_BROADWAY (sit_im_context_broadway_get_type ())
#define SIT_IM_CONTEXT_BROADWAY(obj) (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_IM_CONTEXT_BROADWAY, SitIMContextBroadway))
#define SIT_IM_CONTEXT_BROADWAY_GET_CLASS(obj) (G_TYPE_INSTANCE_GET_CLASS((obj), SIT_TYPE_IM_CONTEXT_BROADWAY, SitIMContextBroadwayClass))

typedef struct _SitIMContextBroadway
{
  SitIMContextSimple parent;
  SitWidget *client_widget;
} SitIMContextBroadway;

typedef struct _SitIMContextBroadwayClass
{
  SitIMContextSimpleClass parent_class;
} SitIMContextBroadwayClass;

G_DEFINE_TYPE_WITH_CODE (SitIMContextBroadway, sit_im_context_broadway, SIT_TYPE_IM_CONTEXT_SIMPLE,
                         sit_im_module_ensure_extension_point ();
                         g_io_extension_point_implement (SIT_IM_MODULE_EXTENSION_POINT_NAME,
                                                         g_define_type_id,
                                                         "broadway",
                                                         0))

static void
broadway_set_client_widget (SitIMContext *context, SitWidget *widget)
{
  SitIMContextBroadway *bw = SIT_IM_CONTEXT_BROADWAY (context);

  bw->client_widget = widget;
}

static void
broadway_focus_in (SitIMContext *context)
{
  SitIMContextBroadway *bw = SIT_IM_CONTEXT_BROADWAY (context);
  SitDisplay *display;

  if (bw->client_widget)
    {
      display = sit_widget_get_display (bw->client_widget);
      sit_broadway_display_show_keyboard (SIT_BROADWAY_DISPLAY (display));
    }
}

static void
broadway_focus_out (SitIMContext *context)
{
  SitIMContextBroadway *bw = SIT_IM_CONTEXT_BROADWAY (context);
  SitDisplay *display;

  if (bw->client_widget)
    {
      display = sit_widget_get_display (bw->client_widget);
      sit_broadway_display_hide_keyboard (SIT_BROADWAY_DISPLAY (display));
    }
}

static void
sit_im_context_broadway_class_init (SitIMContextBroadwayClass *class)
{
  SitIMContextClass *klass = SIT_IM_CONTEXT_CLASS (class);

  klass->focus_in = broadway_focus_in;
  klass->focus_out = broadway_focus_out;
  klass->set_client_widget = broadway_set_client_widget;
}

static void
sit_im_context_broadway_init (SitIMContextBroadway *im_context)
{
}
