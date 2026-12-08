/* SIT - The GIMP Drawing Kit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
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

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

/* SIT uses "glib". (And so does SIT).
 */
#include <glib.h>
#include <glib-object.h>
#include <gio/gio.h>
#include <cairo.h>
#include <pango/pango.h>

/* The system specific file sitdisplayconfig.h contains such configuration
 * settings that are needed not only when compiling SIT (or SIT)
 * itself, but also occasionally when compiling programs that use SIT
 * (or SIT). One such setting is what windowing API backend is in use.
 */
#include <sit/display/sitdisplayconfig.h>
#include <sit/display/sitdisplayenums.h>
#include <sit/display/version/sitversionmacros.h>

G_BEGIN_DECLS

/**
 * SIT_CURRENT_TIME:
 *
 * Represents the current time, and can be used anywhere a time is expected.
 */
#define SIT_CURRENT_TIME     0L

#ifdef __GI_SCANNER__
/* The introspection scanner is currently unable to lookup how
 * cairo_rectangle_int_t is actually defined. This prevents
 * introspection data for the SitRectangle type to include fields
 * descriptions. To workaround this issue, we define it with the same
 * content as cairo_rectangle_int_t, but only under the introspection
 * define.
 */
struct _SitRectangle
{
    int x, y;
    int width, height;
};
typedef struct _SitRectangle          SitRectangle;
#else
typedef cairo_rectangle_int_t         SitRectangle;
#endif

/* Forward declarations of commonly used types */
typedef struct _SitRGBA               SitRGBA;
typedef struct _SitCicpParams         SitCicpParams;
typedef struct _SitColorState         SitColorState;
typedef struct _SitContentFormats     SitContentFormats;
typedef struct _SitContentProvider    SitContentProvider;
typedef struct _SitCursor             SitCursor;
typedef struct _SitTexture            SitTexture;
typedef struct _SitTextureDownloader  SitTextureDownloader;
typedef struct _SitDevice             SitDevice;
typedef struct _SitDragOperation               SitDragOperation;
typedef struct _SitDropOperation               SitDropOperation;

typedef struct _SitClipboard          SitClipboard;
typedef struct _SitDisplayManager     SitDisplayManager;
typedef struct _SitDisplay            SitDisplay;
typedef struct _SitSurface             SitSurface;
typedef struct _SitAppLaunchContext   SitAppLaunchContext;
typedef struct _SitSeat               SitSeat;
typedef struct _SitSnapshotBase           SitSnapshotBase;

typedef struct _SitDrawContext        SitDrawContext;
typedef struct _SitCairoContext       SitCairoContext;
typedef struct _SitGLContext          SitGLContext;
typedef struct _SitVulkanContext      SitVulkanContext;

typedef struct _SitDmabufFormats      SitDmabufFormats;
typedef struct _SitDmabufTexture      SitDmabufTexture;

/*<private>
 * SIT_DECLARE_INTERNAL_TYPE:
 * @ModuleObjName: The name of the new type, in camel case (like SitWidget)
 * @module_obj_name: The name of the new type in lowercase, with words
 *  separated by '_' (like 'sit_widget')
 * @MODULE: The name of the module, in all caps (like 'SIT')
 * @OBJ_NAME: The bare name of the type, in all caps (like 'WIDGET')
 * @ParentName: the name of the parent type, in camel case (like SitWidget)
 *
 * A convenience macro for emitting the usual declarations in the
 * header file for a type which is intended to be subclassed only
 * by internal consumers.
 *
 * This macro differs from %G_DECLARE_DERIVABLE_TYPE and %G_DECLARE_FINAL_TYPE
 * by declaring a type that is only derivable internally. Internal users can
 * derive this type, assuming they have access to the instance and class
 * structures; external users will not be able to subclass this type.
 */
#define SIT_DECLARE_INTERNAL_TYPE(ModuleObjName, module_obj_name, MODULE, OBJ_NAME, ParentName) \
  GType module_obj_name##_get_type (void);                                                               \
  G_GNUC_BEGIN_IGNORE_DEPRECATIONS                                                                       \
  typedef struct _##ModuleObjName ModuleObjName;                                                         \
  typedef struct _##ModuleObjName##Class ModuleObjName##Class;                                           \
                                                                                                         \
  _GLIB_DEFINE_AUTOPTR_CHAINUP (ModuleObjName, ParentName)                                               \
  G_DEFINE_AUTOPTR_CLEANUP_FUNC (ModuleObjName##Class, g_type_class_unref)                               \
                                                                                                         \
  G_GNUC_UNUSED static inline ModuleObjName * MODULE##_##OBJ_NAME (gpointer ptr) {                       \
    return G_TYPE_CHECK_INSTANCE_CAST (ptr, module_obj_name##_get_type (), ModuleObjName); }             \
  G_GNUC_UNUSED static inline ModuleObjName##Class * MODULE##_##OBJ_NAME##_CLASS (gpointer ptr) {        \
    return G_TYPE_CHECK_CLASS_CAST (ptr, module_obj_name##_get_type (), ModuleObjName##Class); }         \
  G_GNUC_UNUSED static inline gboolean MODULE##_IS_##OBJ_NAME (gpointer ptr) {                           \
    return G_TYPE_CHECK_INSTANCE_TYPE (ptr, module_obj_name##_get_type ()); }                            \
  G_GNUC_UNUSED static inline gboolean MODULE##_IS_##OBJ_NAME##_CLASS (gpointer ptr) {                   \
    return G_TYPE_CHECK_CLASS_TYPE (ptr, module_obj_name##_get_type ()); }                               \
  G_GNUC_UNUSED static inline ModuleObjName##Class * MODULE##_##OBJ_NAME##_GET_CLASS (gpointer ptr) {    \
    return G_TYPE_INSTANCE_GET_CLASS (ptr, module_obj_name##_get_type (), ModuleObjName##Class); }       \
  G_GNUC_END_IGNORE_DEPRECATIONS

typedef struct _SitKeymapKey SitKeymapKey;

/**
 * SitKeymapKey:
 * @keycode: the hardware keycode. This is an identifying number for a
 *   physical key.
 * @group: indicates movement in a horizontal direction. Usually groups are used
 *   for two different languages. In group 0, a key might have two English
 *   characters, and in group 1 it might have two Hebrew characters. The Hebrew
 *   characters will be printed on the key next to the English characters.
 * @level: indicates which symbol on the key will be used, in a vertical direction.
 *   So on a standard US keyboard, the key with the number “1” on it also has the
 *   exclamation point ("!") character on it. The level indicates whether to use
 *   the “1” or the “!” symbol. The letter keys are considered to have a lowercase
 *   letter at level 0, and an uppercase letter at level 1, though only the
 *   uppercase letter is printed.
 *
 * Represents a hardware key that can be mapped to a keyval.
 */
struct _SitKeymapKey
{
  guint keycode;
  int   group;
  int   level;
};

G_END_DECLS

