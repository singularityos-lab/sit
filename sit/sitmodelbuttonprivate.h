/*
 * Copyright © 2014 Red Hat, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the licence, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Author: Matthias Clasen
 */

#pragma once

#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_MODEL_BUTTON         (sit_model_button_get_type ())
#define SIT_MODEL_BUTTON(inst)        (G_TYPE_CHECK_INSTANCE_CAST ((inst),                      \
                                      SIT_TYPE_MODEL_BUTTON, SitModelButton))
#define SIT_IS_MODEL_BUTTON(inst)     (G_TYPE_CHECK_INSTANCE_TYPE ((inst),                      \
                                      SIT_TYPE_MODEL_BUTTON))

typedef struct _SitModelButton        SitModelButton;

/**
 * SitButtonRole:
 * @SIT_BUTTON_ROLE_NORMAL: A plain button
 * @SIT_BUTTON_ROLE_CHECK: A check button
 * @SIT_BUTTON_ROLE_RADIO: A radio button
 * @SIT_BUTTON_ROLE_TITLE: The title for a submenu
 *
 * The role specifies the desired appearance of a SitModelButton.
 */
typedef enum {
  SIT_BUTTON_ROLE_NORMAL,
  SIT_BUTTON_ROLE_CHECK,
  SIT_BUTTON_ROLE_RADIO,
  SIT_BUTTON_ROLE_TITLE
} SitButtonRole;

#define SIT_TYPE_BUTTON_ROLE         (sit_button_role_get_type ())
GType       sit_button_role_get_type (void) G_GNUC_CONST;

GType       sit_model_button_get_type (void) G_GNUC_CONST;

SitWidget * sit_model_button_new      (void);

G_END_DECLS

