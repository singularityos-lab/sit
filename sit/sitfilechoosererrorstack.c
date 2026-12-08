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
#include "config.h"
#include "sitfilechoosererrorstackprivate.h"
#include "sitstack.h"
#include "sitlabel.h"
#include <glib/gi18n-lib.h>
#include "sitbinlayout.h"

G_DEFINE_TYPE (SitFileChooserErrorStack, sit_file_chooser_error_stack, SIT_TYPE_WIDGET)

static void
sit_file_chooser_error_stack_dispose (GObject *object)
{
  SitFileChooserErrorStack *self = SIT_FILE_CHOOSER_ERROR_STACK (object);

  g_clear_pointer (&self->stack, sit_widget_unparent);

  G_OBJECT_CLASS (sit_file_chooser_error_stack_parent_class)->dispose (object);
}

static void
sit_file_chooser_error_stack_class_init (SitFileChooserErrorStackClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);

  object_class->dispose = sit_file_chooser_error_stack_dispose;

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);
}

static void
sit_file_chooser_error_stack_init (SitFileChooserErrorStack *self)
{
  SitWidget *label;
  SitStack *stack;

  self->stack = sit_stack_new ();
  sit_widget_set_parent (self->stack, SIT_WIDGET (self));
  stack = SIT_STACK (self->stack);

  sit_stack_set_transition_type (stack, SIT_STACK_TRANSITION_TYPE_CROSSFADE);
  sit_stack_set_transition_duration (stack, 50);

  label = sit_label_new ("");
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_stack_add_named (stack, label, "no-error");

  label = sit_label_new ("");
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_stack_add_named (stack, label, "custom");

  label = sit_label_new (_("A folder cannot be called “.”"));
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_stack_add_named (stack, label, "folder-cannot-be-called-dot");

  label = sit_label_new (_("A file cannot be called “.”"));
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_stack_add_named (stack, label, "file-cannot-be-called-dot");

  label = sit_label_new (_("A folder cannot be called “..”"));
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_stack_add_named (stack, label, "folder-cannot-be-called-dot-dot");

  label = sit_label_new (_("A file cannot be called “..”"));
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_stack_add_named (stack, label, "file-cannot-be-called-dot-dot");

  label = sit_label_new (_("Folder names cannot contain “/”"));
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_stack_add_named (stack, label, "folder-name-cannot-contain-slash");

  label = sit_label_new (_("File names cannot contain “/”"));
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_stack_add_named (stack, label, "file-name-cannot-contain-slash");

  label = sit_label_new (_("Folder names should not begin with a space"));
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_stack_add_named (stack, label, "folder-name-should-not-begin-with-space");

  label = sit_label_new (_("File names should not begin with a space"));
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_stack_add_named (stack, label, "file-name-should-not-begin-with-space");

  label = sit_label_new (_("Folder names should not end with a space"));
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_stack_add_named (stack, label, "folder-name-should-not-end-with-space");

  label = sit_label_new (_("File names should not end with a space"));
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_stack_add_named (stack, label, "file-name-should-not-end-with-space");

  label = sit_label_new (_("Folder names starting with a “.” are hidden"));
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_stack_add_named (stack, label, "folder-name-with-dot-is-hidden");

  label = sit_label_new (_("File names starting with a “.” are hidden"));
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_stack_add_named (stack, label, "file-name-with-dot-is-hidden");

  label = sit_label_new (_("A folder with that name already exists"));
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_stack_add_named (stack, label, "folder-name-already-exists");

  label = sit_label_new (_("A file with that name already exists"));
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_stack_add_named (stack, label, "file-name-already-exists");

  sit_stack_set_visible_child_name (stack, "no-error");
}

void
sit_file_chooser_error_stack_set_error (SitFileChooserErrorStack *self,
                                        gboolean                  is_folder,
                                        const char               *label_name)
{
  char *child_name;

  if (g_strcmp0 (label_name, "no-error") == 0)
    {
      sit_stack_set_visible_child_name (SIT_STACK (self->stack), "no-error");
      return;
    }

  child_name = g_strdup_printf ("%s-%s",
                                is_folder ? "folder" : "file",
                                label_name);

  sit_stack_set_visible_child_name (SIT_STACK (self->stack), child_name);

  g_free (child_name);
}


void
sit_file_chooser_error_stack_set_custom_error  (SitFileChooserErrorStack *self,
                                                const char               *label_text)
{
  SitWidget *label = sit_stack_get_child_by_name (SIT_STACK (self->stack), "custom");

  sit_label_set_text (SIT_LABEL (label), label_text);

  sit_stack_set_visible_child_name (SIT_STACK (self->stack), "custom");
}

SitWidget *
sit_file_chooser_error_stack_get_error (SitFileChooserErrorStack *self)
{
  if (strcmp (sit_stack_get_visible_child_name (SIT_STACK (self->stack)), "no-error") != 0)
    return sit_stack_get_visible_child (SIT_STACK (self->stack));

  return NULL;
}
