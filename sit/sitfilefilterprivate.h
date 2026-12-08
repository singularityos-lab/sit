/* -*- Mode: C; tab-width: 8; indent-tabs-mode: nil; c-basic-offset: 2 -*- */
/* GTK - The GIMP Toolkit
 * Copyright (C) 2015 Red Hat, Inc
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

#include <sit/sitfilefilter.h>
#include <gdk/gdkconfig.h>

#ifdef GDK_WINDOWING_MACOS
#import <Foundation/Foundation.h>
#endif

#ifdef GDK_WINDOWING_ANDROID
#include <jni.h>
#endif

G_BEGIN_DECLS

#ifdef GDK_WINDOWING_WIN32
char ** _sit_file_filter_get_as_patterns (SitFileFilter      *filter);
#endif

#ifdef GDK_WINDOWING_MACOS
NSArray * _sit_file_filter_get_as_pattern_nsstrings (SitFileFilter *filter);
#endif

#ifdef GDK_WINDOWING_ANDROID
void _sit_file_filter_store_types_in_list (SitFileFilter *filter, jobject list);
#endif

G_END_DECLS

