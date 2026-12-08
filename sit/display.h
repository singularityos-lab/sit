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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.	 See the GNU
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

#define __SIT_DISPLAY_H_INSIDE__

#include <sit/display/sitapplaunchcontext.h>
#include <sit/display/sitcairo.h>
#include <sit/display/sitcairocontext.h>
#include <sit/display/sitcicpparams.h>
#include <sit/display/sitclipboard.h>
#include <sit/display/sitcolorstate.h>
#include <sit/display/sitdisplayconfig.h>
#include <sit/display/sitcontentdeserializer.h>
#include <sit/display/sitcontentformats.h>
#include <sit/display/sitcontentprovider.h>
#include <sit/display/sitcontentproviderimpl.h>
#include <sit/display/sitcontentserializer.h>
#include <sit/display/sitcursor.h>
#include <sit/display/sitdevice.h>
#include <sit/display/sitdevicepad.h>
#include <sit/display/sitdevicetool.h>
#include <sit/display/sitdisplay.h>
#include <sit/display/sitdisplaymanager.h>
#include <sit/display/sitdmabufformats.h>
#include <sit/display/sitdmabuftexture.h>
#include <sit/display/sitdmabuftexturebuilder.h>
#include <sit/display/sitdrag.h>
#include <sit/display/sitdragsurface.h>
#include <sit/display/sitdragsurfacesize.h>
#include <sit/display/sitdrawcontext.h>
#include <sit/display/sitdisplaydrop.h>
#include <sit/display/sitdisplayenums.h>
#include <sit/display/sitdisplayenumtypes.h>
#include <sit/display/sitevents.h>
#include <sit/display/sitframeclock.h>
#include <sit/display/sitframetimings.h>
#include <sit/display/sitglcontext.h>
#include <sit/display/sitgltexture.h>
#include <sit/display/sitgltexturebuilder.h>
#include <sit/display/sitkeys.h>
#include <sit/display/sitkeysyms.h>
#include <sit/display/sitmemorytexture.h>
#include <sit/display/sitmemorytexturebuilder.h>
#include <sit/display/sitmonitor.h>
#include <sit/display/sitpaintable.h>
#include <sit/display/sitdisplaypango.h>
#include <sit/display/sitpopup.h>
#include <sit/display/sitpopuplayout.h>
#include <sit/display/sitrectangle.h>
#include <sit/display/sitrgba.h>
#include <sit/display/sitseat.h>
#include <sit/display/sitdisplaysnapshot.h>
#include <sit/display/sitsurface.h>
#include <sit/display/sittexture.h>
#include <sit/display/sittexturedownloader.h>
#include <sit/display/sittoplevel.h>
#include <sit/display/sittoplevellayout.h>
#include <sit/display/sittoplevelsize.h>
#include <sit/display/sitdisplaytypes.h>
#include <sit/display/version/sitversionmacros.h>
#include <sit/display/sitvulkancontext.h>

#undef __SIT_DISPLAY_H_INSIDE__

