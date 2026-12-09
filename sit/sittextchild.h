/* GTK - The GIMP Toolkit
 * sittextchild.h Copyright (C) 2000 Red Hat, Inc.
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

/*
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * SIT at ftp://ftp.gtk.org/pub/gtk/.
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/display.h>
#include <glib-object.h>
#include <sit/sitwidget.h>

G_BEGIN_DECLS


/**
 * SitTextChildAnchor:
 *
 * Marks a spot in a `SitTextBuffer` where child widgets can be “anchored”.
 *
 * The anchor can have multiple widgets anchored, to allow for multiple views.
 */
typedef struct _SitTextChildAnchor      SitTextChildAnchor;
typedef struct _SitTextChildAnchorClass SitTextChildAnchorClass;

#define SIT_TYPE_TEXT_CHILD_ANCHOR              (sit_text_child_anchor_get_type ())
#define SIT_TEXT_CHILD_ANCHOR(object)           (G_TYPE_CHECK_INSTANCE_CAST ((object), SIT_TYPE_TEXT_CHILD_ANCHOR, SitTextChildAnchor))
#define SIT_TEXT_CHILD_ANCHOR_CLASS(klass)      (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_TEXT_CHILD_ANCHOR, SitTextChildAnchorClass))
#define SIT_IS_TEXT_CHILD_ANCHOR(object)        (G_TYPE_CHECK_INSTANCE_TYPE ((object), SIT_TYPE_TEXT_CHILD_ANCHOR))
#define SIT_IS_TEXT_CHILD_ANCHOR_CLASS(klass)   (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_TEXT_CHILD_ANCHOR))
#define SIT_TEXT_CHILD_ANCHOR_GET_CLASS(obj)    (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_TEXT_CHILD_ANCHOR, SitTextChildAnchorClass))

struct _SitTextChildAnchor
{
  GObject parent_instance;

  /*< private >*/
  gpointer segment;
};

struct _SitTextChildAnchorClass
{
  GObjectClass parent_class;

  /* Padding for future expansion */
  void (*_sit_reserved1) (void);
  void (*_sit_reserved2) (void);
  void (*_sit_reserved3) (void);
  void (*_sit_reserved4) (void);
};

SIT_AVAILABLE_IN_ALL
GType sit_text_child_anchor_get_type (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitTextChildAnchor *sit_text_child_anchor_new (void);

SIT_AVAILABLE_IN_4_6
SitTextChildAnchor *sit_text_child_anchor_new_with_replacement (const char *character);

SIT_AVAILABLE_IN_ALL
SitWidget **sit_text_child_anchor_get_widgets (SitTextChildAnchor *anchor,
                                               guint *out_len);
SIT_AVAILABLE_IN_ALL
gboolean sit_text_child_anchor_get_deleted (SitTextChildAnchor *anchor);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitTextChildAnchor, g_object_unref)

G_END_DECLS

