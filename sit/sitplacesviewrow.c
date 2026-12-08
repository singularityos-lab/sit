/* sitplacesviewrow.c
 *
 * Copyright (C) 2015 Georges Basile Stavracas Neto <georges.stavracas@gmail.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 2.1 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "config.h"

#include <gio/gio.h>

#include "sitplacesviewrowprivate.h"

/* As this widget is shared with Nautilus, we use this guard to
 * ensure that internally we only include the files that we need
 * instead of including gtk.h
 */
#ifdef SIT_COMPILATION
#include "sitbutton.h"
#include "sitgesture.h"
#include "sitimage.h"
#include <glib/gi18n-lib.h>
#include "sitlabel.h"
#include "sitspinner.h"
#include "sitstack.h"
#include "sittypebuiltins.h"
#include "sitnative.h"
#include "sitpopover.h"
#else
#include <sit/sit.h>
#endif

struct _SitPlacesViewRow
{
  SitListBoxRow  parent_instance;

  SitLabel      *available_space_label;
  SitStack      *mount_stack;
  SitSpinner    *busy_spinner;
  SitButton     *eject_button;
  SitImage      *eject_icon;
  SitImage      *icon_image;
  SitLabel      *name_label;
  SitLabel      *path_label;

  GVolume       *volume;
  GMount        *mount;
  GFile         *file;

  GCancellable  *cancellable;

  int            is_network : 1;
};

G_DEFINE_TYPE (SitPlacesViewRow, sit_places_view_row, SIT_TYPE_LIST_BOX_ROW)

enum {
  PROP_0,
  PROP_ICON,
  PROP_NAME,
  PROP_PATH,
  PROP_VOLUME,
  PROP_MOUNT,
  PROP_FILE,
  PROP_IS_NETWORK,
  LAST_PROP
};

static GParamSpec *properties [LAST_PROP];

static void
measure_available_space_finished (GObject      *object,
                                  GAsyncResult *res,
                                  gpointer      user_data)
{
  SitPlacesViewRow *row = user_data;
  GFileInfo *info;
  GError *error;
  guint64 free_space;
  guint64 total_space;
  char *formatted_free_size;
  char *formatted_total_size;
  char *label;
  guint plural_form;

  error = NULL;

  info = g_file_query_filesystem_info_finish (G_FILE (object),
                                              res,
                                              &error);

  if (error)
    {
      if (!g_error_matches (error, G_IO_ERROR, G_IO_ERROR_CANCELLED) &&
          !g_error_matches (error, G_IO_ERROR, G_IO_ERROR_NOT_MOUNTED))
        {
          g_warning ("Failed to measure available space: %s", error->message);
        }

      g_clear_error (&error);
      goto out;
    }

  if (!g_file_info_has_attribute (info, G_FILE_ATTRIBUTE_FILESYSTEM_FREE) ||
      !g_file_info_has_attribute (info, G_FILE_ATTRIBUTE_FILESYSTEM_SIZE))
    {
      g_object_unref (info);
      goto out;
    }

  free_space = g_file_info_get_attribute_uint64 (info, G_FILE_ATTRIBUTE_FILESYSTEM_FREE);
  total_space = g_file_info_get_attribute_uint64 (info, G_FILE_ATTRIBUTE_FILESYSTEM_SIZE);

  formatted_free_size = g_format_size (free_space);
  formatted_total_size = g_format_size (total_space);

  /* read g_format_size code in glib for further understanding */
  plural_form = free_space < 1000 ? free_space : free_space % 1000 + 1000;

  /* Translators: respectively, free and total space of the drive. The plural form
   * should be based on the free space available.
   * i.e. 1 GB / 24 GB available.
   */
  label = g_strdup_printf (dngettext (GETTEXT_PACKAGE, "%s / %s available", "%s / %s available", plural_form),
                           formatted_free_size, formatted_total_size);

  sit_label_set_label (row->available_space_label, label);

  g_object_unref (info);
  g_free (formatted_total_size);
  g_free (formatted_free_size);
  g_free (label);
out:
  g_object_unref (object);
}

static void
measure_available_space (SitPlacesViewRow *row)
{
  gboolean should_measure;

  should_measure = (!row->is_network && (row->volume || row->mount || row->file));

  sit_label_set_label (row->available_space_label, "");
  sit_widget_set_visible (SIT_WIDGET (row->available_space_label), should_measure);

  if (should_measure)
    {
      GFile *file = NULL;

      if (row->file)
        {
          file = g_object_ref (row->file);
        }
      else if (row->mount)
        {
          file = g_mount_get_root (row->mount);
        }
      else if (row->volume)
        {
          GMount *mount;

          mount = g_volume_get_mount (row->volume);

          if (mount)
            file = g_mount_get_root (row->mount);

          g_clear_object (&mount);
        }

      if (file)
        {
          g_cancellable_cancel (row->cancellable);
          g_clear_object (&row->cancellable);
          row->cancellable = g_cancellable_new ();

          g_file_query_filesystem_info_async (file,
                                              G_FILE_ATTRIBUTE_FILESYSTEM_FREE "," G_FILE_ATTRIBUTE_FILESYSTEM_SIZE,
                                              G_PRIORITY_DEFAULT,
                                              row->cancellable,
                                              measure_available_space_finished,
                                              row);
        }
    }
}

static void
sit_places_view_row_finalize (GObject *object)
{
  SitPlacesViewRow *self = SIT_PLACES_VIEW_ROW (object);

  g_cancellable_cancel (self->cancellable);

  g_clear_object (&self->volume);
  g_clear_object (&self->mount);
  g_clear_object (&self->file);
  g_clear_object (&self->cancellable);

  G_OBJECT_CLASS (sit_places_view_row_parent_class)->finalize (object);
}

static void
sit_places_view_row_get_property (GObject    *object,
                                  guint       prop_id,
                                  GValue     *value,
                                  GParamSpec *pspec)
{
  SitPlacesViewRow *self;

  self = SIT_PLACES_VIEW_ROW (object);

  switch (prop_id)
    {
    case PROP_ICON:
      g_value_set_object (value, sit_image_get_gicon (self->icon_image));
      break;

    case PROP_NAME:
      g_value_set_string (value, sit_label_get_label (self->name_label));
      break;

    case PROP_PATH:
      g_value_set_string (value, sit_label_get_label (self->path_label));
      break;

    case PROP_VOLUME:
      g_value_set_object (value, self->volume);
      break;

    case PROP_MOUNT:
      g_value_set_object (value, self->mount);
      break;

    case PROP_FILE:
      g_value_set_object (value, self->file);
      break;

    case PROP_IS_NETWORK:
      g_value_set_boolean (value, self->is_network);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
sit_places_view_row_set_property (GObject      *object,
                                  guint         prop_id,
                                  const GValue *value,
                                  GParamSpec   *pspec)
{
  SitPlacesViewRow *self = SIT_PLACES_VIEW_ROW (object);

  switch (prop_id)
    {
    case PROP_ICON:
      sit_image_set_from_gicon (self->icon_image, g_value_get_object (value));
      break;

    case PROP_NAME:
      sit_label_set_label (self->name_label, g_value_get_string (value));
      break;

    case PROP_PATH:
      sit_label_set_label (self->path_label, g_value_get_string (value));
      break;

    case PROP_VOLUME:
      g_set_object (&self->volume, g_value_get_object (value));
      break;

    case PROP_MOUNT:
      g_set_object (&self->mount, g_value_get_object (value));
      if (self->mount != NULL)
        {
          sit_stack_set_visible_child (self->mount_stack, SIT_WIDGET (self->eject_button));
          sit_widget_set_child_visible (SIT_WIDGET (self->mount_stack), TRUE);
        }
      else
        {
          sit_widget_set_child_visible (SIT_WIDGET (self->mount_stack), FALSE);
        }
      measure_available_space (self);
      break;

    case PROP_FILE:
      g_set_object (&self->file, g_value_get_object (value));
      measure_available_space (self);
      break;

    case PROP_IS_NETWORK:
      sit_places_view_row_set_is_network (self, g_value_get_boolean (value));
      measure_available_space (self);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
sit_places_view_row_size_allocate (SitWidget *widget,
                                   int        width,
                                   int        height,
                                   int        baseline)
{
  SitWidget *menu = SIT_WIDGET (g_object_get_data (G_OBJECT (widget), "menu"));

  SIT_WIDGET_CLASS (sit_places_view_row_parent_class)->size_allocate (widget, width, height, baseline);
  if (menu)
    sit_popover_present (SIT_POPOVER (menu));
}

static void
sit_places_view_row_class_init (SitPlacesViewRowClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->finalize = sit_places_view_row_finalize;
  object_class->get_property = sit_places_view_row_get_property;
  object_class->set_property = sit_places_view_row_set_property;

  widget_class->size_allocate = sit_places_view_row_size_allocate;

  properties[PROP_ICON] =
          g_param_spec_object ("icon", NULL, NULL,
                               G_TYPE_ICON,
                               G_PARAM_READWRITE);

  properties[PROP_NAME] =
          g_param_spec_string ("name", NULL, NULL,
                               "",
                               G_PARAM_READWRITE);

  properties[PROP_PATH] =
          g_param_spec_string ("path", NULL, NULL,
                               "",
                               G_PARAM_READWRITE);

  properties[PROP_VOLUME] =
          g_param_spec_object ("volume", NULL, NULL,
                               G_TYPE_VOLUME,
                               G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY);

  properties[PROP_MOUNT] =
          g_param_spec_object ("mount", NULL, NULL,
                               G_TYPE_MOUNT,
                               G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY);

  properties[PROP_FILE] =
          g_param_spec_object ("file", NULL, NULL,
                               G_TYPE_FILE,
                               G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY);

  properties[PROP_IS_NETWORK] =
          g_param_spec_boolean ("is-network", NULL, NULL,
                                FALSE,
                                G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY);

  g_object_class_install_properties (object_class, LAST_PROP, properties);

  sit_widget_class_set_template_from_resource (widget_class, "/org/gtk/libgtk/ui/sitplacesviewrow.ui");

  sit_widget_class_bind_template_child (widget_class, SitPlacesViewRow, available_space_label);
  sit_widget_class_bind_template_child (widget_class, SitPlacesViewRow, mount_stack);
  sit_widget_class_bind_template_child (widget_class, SitPlacesViewRow, busy_spinner);
  sit_widget_class_bind_template_child (widget_class, SitPlacesViewRow, eject_button);
  sit_widget_class_bind_template_child (widget_class, SitPlacesViewRow, eject_icon);
  sit_widget_class_bind_template_child (widget_class, SitPlacesViewRow, icon_image);
  sit_widget_class_bind_template_child (widget_class, SitPlacesViewRow, name_label);
  sit_widget_class_bind_template_child (widget_class, SitPlacesViewRow, path_label);
}

static void
sit_places_view_row_init (SitPlacesViewRow *self)
{
  sit_widget_init_template (SIT_WIDGET (self));
}

SitWidget*
sit_places_view_row_new (GVolume *volume,
                         GMount  *mount)
{
  return g_object_new (SIT_TYPE_PLACES_VIEW_ROW,
                       "volume", volume,
                       "mount", mount,
                       NULL);
}

GMount*
sit_places_view_row_get_mount (SitPlacesViewRow *row)
{
  g_return_val_if_fail (SIT_IS_PLACES_VIEW_ROW (row), NULL);

  return row->mount;
}

GVolume*
sit_places_view_row_get_volume (SitPlacesViewRow *row)
{
  g_return_val_if_fail (SIT_IS_PLACES_VIEW_ROW (row), NULL);

  return row->volume;
}

GFile*
sit_places_view_row_get_file (SitPlacesViewRow *row)
{
  g_return_val_if_fail (SIT_IS_PLACES_VIEW_ROW (row), NULL);

  return row->file;
}

SitWidget*
sit_places_view_row_get_eject_button (SitPlacesViewRow *row)
{
  g_return_val_if_fail (SIT_IS_PLACES_VIEW_ROW (row), NULL);

  return SIT_WIDGET (row->eject_button);
}

void
sit_places_view_row_set_busy (SitPlacesViewRow *row,
                              gboolean          is_busy)
{
  g_return_if_fail (SIT_IS_PLACES_VIEW_ROW (row));

  if (is_busy)
    {
      sit_stack_set_visible_child (row->mount_stack, SIT_WIDGET (row->busy_spinner));
      sit_widget_set_child_visible (SIT_WIDGET (row->mount_stack), TRUE);
      sit_spinner_start (row->busy_spinner);
    }
  else
    {
      sit_widget_set_child_visible (SIT_WIDGET (row->mount_stack), FALSE);
      sit_spinner_stop (row->busy_spinner);
    }
}

gboolean
sit_places_view_row_get_is_network (SitPlacesViewRow *row)
{
  g_return_val_if_fail (SIT_IS_PLACES_VIEW_ROW (row), FALSE);

  return row->is_network;
}

void
sit_places_view_row_set_is_network (SitPlacesViewRow *row,
                                    gboolean          is_network)
{
  if (row->is_network != is_network)
    {
      row->is_network = is_network;

      sit_image_set_from_icon_name (row->eject_icon, "media-eject-symbolic");
      sit_widget_set_tooltip_text (SIT_WIDGET (row->eject_button), is_network ? _("Disconnect") : _("Unmount"));
    }
}

void
sit_places_view_row_set_path_size_group (SitPlacesViewRow *row,
                                         SitSizeGroup     *group)
{
  if (group)
    sit_size_group_add_widget (group, SIT_WIDGET (row->path_label));
}

void
sit_places_view_row_set_space_size_group (SitPlacesViewRow *row,
                                          SitSizeGroup     *group)
{
  if (group)
    sit_size_group_add_widget (group, SIT_WIDGET (row->available_space_label));
}
