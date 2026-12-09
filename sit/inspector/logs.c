/*
 * Copyright (c) 2018, Red Hat, Inc.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included
 * in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

#include "config.h"
#include <glib/gi18n-lib.h>

#include "logs.h"
#include "window.h"

#include "sittextview.h"
#include "sitcheckbutton.h"
#include "sitlabel.h"
#include "sittooltip.h"
#include "sittextiter.h"
#include "sitprivate.h"
#include "sitroot.h"
#include "sitdebug.h"
#include "sitnative.h"
#include "sitrenderdebugprivate.h"
#include "sitrendererprivate.h"
#include "sitboxlayout.h"

#include "sit/display/sitdisplaydebugprivate.h"

struct _SitInspectorLogs
{
  SitWidget parent;

  SitWidget *box;
  SitWidget *events;
  SitWidget *misc;
  SitWidget *dnd;
  SitWidget *input;
  SitWidget *eventloop;
  SitWidget *frames;
  SitWidget *settings;
  SitWidget *opengl;
  SitWidget *vulkan;
  SitWidget *selection;
  SitWidget *clipboard;
  SitWidget *dmabuf;
  SitWidget *offload;

  SitWidget *renderer;
  SitWidget *cairo;
  SitWidget *shaders;
  SitWidget *cache;
  SitWidget *fallback;
  SitWidget *verbose;

  SitWidget *actions;
  SitWidget *builder;
  SitWidget *sizes;
  SitWidget *icons;
  SitWidget *keybindings;
  SitWidget *modules;
  SitWidget *printing;
  SitWidget *tree;
  SitWidget *text;
  SitWidget *layout;
  SitWidget *a11y;

  SitDisplay *display;
};

typedef struct _SitInspectorLogsClass
{
  SitWidgetClass parent;
} SitInspectorLogsClass;

G_DEFINE_TYPE (SitInspectorLogs, sit_inspector_logs, SIT_TYPE_WIDGET)

static void
sit_inspector_logs_init (SitInspectorLogs *logs)
{
  sit_widget_init_template (SIT_WIDGET (logs));
}

static void
dispose (GObject *object)
{
  sit_widget_dispose_template (SIT_WIDGET (object), SIT_TYPE_INSPECTOR_LOGS);

  G_OBJECT_CLASS (sit_inspector_logs_parent_class)->dispose (object);
}

static void
update_flag (SitWidget *widget,
             guint     *flags,
             guint      flag)
{
  if (sit_check_button_get_active (SIT_CHECK_BUTTON (widget)))
    *flags = *flags | flag;
  else
    *flags = *flags & ~flag;
}

static void
flag_toggled (SitWidget        *button,
              SitInspectorLogs *logs)
{
  guint flags;
  GList *toplevels, *l;

  flags = sit_display_get_debug_flags (logs->display);
  update_flag (logs->events, &flags, SIT_DISPLAY_DEBUG_EVENTS);
  update_flag (logs->misc, &flags, SIT_DISPLAY_DEBUG_MISC);
  update_flag (logs->dnd, &flags, SIT_DISPLAY_DEBUG_DND);
  update_flag (logs->input, &flags, SIT_DISPLAY_DEBUG_INPUT);
  update_flag (logs->eventloop, &flags, SIT_DISPLAY_DEBUG_EVENTLOOP);
  update_flag (logs->frames, &flags, SIT_DISPLAY_DEBUG_FRAMES);
  update_flag (logs->settings, &flags, SIT_DISPLAY_DEBUG_SETTINGS);
  update_flag (logs->opengl, &flags, SIT_DISPLAY_DEBUG_OPENGL);
  update_flag (logs->vulkan, &flags, SIT_DISPLAY_DEBUG_VULKAN);
  update_flag (logs->selection, &flags, SIT_DISPLAY_DEBUG_SELECTION);
  update_flag (logs->clipboard, &flags, SIT_DISPLAY_DEBUG_CLIPBOARD);
  update_flag (logs->dmabuf, &flags, SIT_DISPLAY_DEBUG_DMABUF);
  update_flag (logs->offload, &flags, SIT_DISPLAY_DEBUG_OFFLOAD);
  sit_display_set_debug_flags (logs->display, flags);

  flags = sit_render_get_debug_flags ();
  update_flag (logs->renderer, &flags, SIT_RENDER_DEBUG_RENDERER);
  update_flag (logs->cairo, &flags, SIT_RENDER_DEBUG_CAIRO);
  update_flag (logs->shaders, &flags, SIT_RENDER_DEBUG_SHADERS);
  update_flag (logs->cache, &flags, SIT_RENDER_DEBUG_CACHE);
  update_flag (logs->fallback, &flags, SIT_RENDER_DEBUG_FALLBACK);
  update_flag (logs->verbose, &flags, SIT_RENDER_DEBUG_VERBOSE);
  sit_render_set_debug_flags (flags);

  toplevels = sit_window_list_toplevels ();
  for (l = toplevels; l; l = l->next)
    {
      SitWidget *toplevel = l->data;

      if (sit_root_get_display (SIT_ROOT (toplevel)) == logs->display)
        {
          SitRenderer *renderer = sit_native_get_renderer (SIT_NATIVE (toplevel));
          if (renderer)
            sit_renderer_set_debug_flags (renderer, flags);
        }
    }
  g_list_free (toplevels);

  flags = sit_get_display_debug_flags (logs->display);
  update_flag (logs->actions, &flags, SIT_DEBUG_ACTIONS);
  update_flag (logs->builder, &flags, SIT_DEBUG_BUILDER);
  update_flag (logs->sizes, &flags, SIT_DEBUG_SIZE_REQUEST);
  update_flag (logs->icons, &flags, SIT_DEBUG_ICONTHEME);
  update_flag (logs->keybindings, &flags, SIT_DEBUG_KEYBINDINGS);
  update_flag (logs->modules, &flags, SIT_DEBUG_MODULES);
  update_flag (logs->printing, &flags, SIT_DEBUG_PRINTING);
  update_flag (logs->tree, &flags, SIT_DEBUG_TREE);
  update_flag (logs->text, &flags, SIT_DEBUG_TEXT);
  update_flag (logs->layout, &flags, SIT_DEBUG_LAYOUT);
  update_flag (logs->a11y, &flags, SIT_DEBUG_A11Y);
  sit_set_display_debug_flags (logs->display, flags);
}

static void
sit_inspector_logs_class_init (SitInspectorLogsClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->dispose = dispose;

  sit_widget_class_set_template_from_resource (widget_class, "/org/sinty/sit/inspector/logs.ui");
  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, box);
  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, events);
  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, misc);
  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, dnd);
  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, input);
  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, eventloop);
  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, frames);
  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, settings);
  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, opengl);
  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, vulkan);
  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, selection);
  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, clipboard);
  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, dmabuf);
  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, offload);

  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, renderer);
  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, cairo);
  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, shaders);
  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, cache);
  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, fallback);
  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, verbose);

  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, actions);
  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, builder);
  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, sizes);
  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, icons);
  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, keybindings);
  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, modules);
  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, printing);
  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, tree);
  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, text);
  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, layout);
  sit_widget_class_bind_template_child (widget_class, SitInspectorLogs, a11y);
  sit_widget_class_bind_template_callback (widget_class, flag_toggled);

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BOX_LAYOUT);
}

void
sit_inspector_logs_set_display (SitInspectorLogs *logs,
                                SitDisplay *display)
{
  logs->display = display;
}

// vim: set et sw=2 ts=2:
