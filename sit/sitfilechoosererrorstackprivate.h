/* This library is free software; you can redistribute it and/or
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


#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include "sitstack.h"

G_BEGIN_DECLS

#define SIT_TYPE_FILE_CHOOSER_ERROR_STACK                 (sit_file_chooser_error_stack_get_type ())
#define SIT_FILE_CHOOSER_ERROR_STACK(obj)                 (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_FILE_CHOOSER_ERROR_STACK, SitFileChooserErrorStack))
#define SIT_FILE_CHOOSER_ERROR_STACK_CLASS(klass)         (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_FILE_CHOOSER_ERROR_STACK, SitFileChooserErrorStackClass))
#define SIT_IS_FILE_CHOOSER_ERROR_STACK(obj)              (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_FILE_CHOOSER_ERROR_STACK))
#define SIT_IS_FILE_CHOOSER_ERROR_STACK_CLASS(klass)      (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_FILE_CHOOSER_ERROR_STACK))
#define SIT_FILE_CHOOSER_ERROR_STACK_GET_CLASS(obj)       (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_FILE_CHOOSER_ERROR_STACK, SitFileChooserErrorStackClass))

typedef struct _SitFileChooserErrorStack             SitFileChooserErrorStack;
typedef struct _SitFileChooserErrorStackClass        SitFileChooserErrorStackClass;

struct _SitFileChooserErrorStack
{
  SitWidget parent_instance;

  SitWidget *stack;
};

struct _SitFileChooserErrorStackClass
{
  SitWidgetClass parent_class;
};

GType  sit_file_chooser_error_stack_get_type          (void) G_GNUC_CONST;

void   sit_file_chooser_error_stack_set_error         (SitFileChooserErrorStack *self,
                                                       gboolean                  is_folder,
                                                       const char               *label_name);

void   sit_file_chooser_error_stack_set_custom_error  (SitFileChooserErrorStack *self,
                                                       const char               *label_text);
SitWidget *sit_file_chooser_error_stack_get_error     (SitFileChooserErrorStack *self);

G_END_DECLS

