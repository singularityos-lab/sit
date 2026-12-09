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

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/display.h>

G_BEGIN_DECLS

typedef struct _SitAdjustment          SitAdjustment;
typedef struct _SitATContext           SitATContext;
typedef struct _SitBitset              SitBitset;
typedef struct _SitBuilder             SitBuilder;
typedef struct _SitBuilderScope        SitBuilderScope;

/**
 * SitCssStyleChange:
 *
 * A CSS style change.
 */
typedef struct _SitCssStyleChange      SitCssStyleChange;
typedef struct _SitEventController     SitEventController;
typedef struct _SitGesture             SitGesture;
typedef struct _SitLayoutManager       SitLayoutManager;
typedef struct _SitListItem            SitListItem;
typedef struct _SitListItemFactory     SitListItemFactory;
typedef struct _SitNative              SitNative;
typedef struct _SitRequisition	       SitRequisition;
typedef struct _SitRoot  	       SitRoot;
typedef struct _SitScrollInfo  	       SitScrollInfo;
typedef struct _SitSettings            SitSettings;
typedef struct _SitShortcut            SitShortcut;
typedef struct _SitShortcutAction      SitShortcutAction;
typedef struct _SitShortcutTrigger     SitShortcutTrigger;
typedef SitSnapshotBase                    SitSnapshot;
typedef struct _SitStyleContext        SitStyleContext;
typedef struct _SitTooltip             SitTooltip;
typedef struct _SitWidget              SitWidget;
typedef struct _SitWindow              SitWindow;

/**
 * SIT_INVALID_LIST_POSITION:
 *
 * The value used to refer to a guaranteed invalid position
 * in a `GListModel`.
 *
 * This value may be returned from some functions, others may
 * accept it as input. Its interpretation may differ for different
 * functions.
 *
 * Refer to each function's documentation for if this value is
 * allowed and what it does.
 */
#define SIT_INVALID_LIST_POSITION ((guint) 0xffffffff)

G_END_DECLS

