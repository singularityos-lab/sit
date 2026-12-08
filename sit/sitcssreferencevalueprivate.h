/*
 * Copyright (C) 2023 GNOME Foundation Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Alice Mikhaylenko <alicem@gnome.org>
 */

#pragma once

#include <sit/css/sitcss.h>
#include "sitcssvalueprivate.h"
#include "sitstylepropertyprivate.h"
#include "css/sitcssvariablevalueprivate.h"

G_BEGIN_DECLS

SitCssValue *_sit_css_reference_value_new             (SitStyleProperty    *property,
                                                       SitCssVariableValue *value,
                                                       GFile               *file);
void         _sit_css_reference_value_set_subproperty (SitCssValue         *value,
                                                       guint                property);

G_END_DECLS
