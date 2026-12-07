/*
 * Copyright © 2019 Benjamin Otte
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
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#include "config.h"

#include "sitdirectorylist.h"

#include "sitprivate.h"
#include "gdk/sitschedulerprivate.h"

/**
 * SitDirectoryList:
 *
 * A list model that wraps [method@Gio.File.enumerate_children_async].
 *
 * It presents a `GListModel` and fills it asynchronously with the `GFileInfo`s
 * returned from that function.
 *
 * Enumeration will start automatically when the
 * [property@Sit.DirectoryList:file] property is set.
 *
 * While the `SitDirectoryList` is being filled, the
 * [property@Sit.DirectoryList:loading] property will be set to %TRUE. You can
 * listen to that property if you want to show information like a `SitSpinner`
 * or a "Loading..." text.
 *
 * If loading fails at any point, the [property@Sit.DirectoryList:error]
 * property will be set to give more indication about the failure.
 *
 * The `GFileInfo`s returned from a `SitDirectoryList` have the "standard::file"
 * attribute set to the `GFile` they refer to. This way you can get at the file
 * that is referred to in the same way you would via g_file_enumerator_get_child().
 * This means you do not need access to the `SitDirectoryList`, but can access
 * the `GFile` directly from the `GFileInfo` when operating with a `SitListView`
 * or similar.
 */

/* random number that everyone else seems to use, too */
#define FILES_PER_QUERY 100

enum {
  PROP_0,
  PROP_ATTRIBUTES,
  PROP_ERROR,
  PROP_FILE,
  PROP_IO_PRIORITY,
  PROP_ITEM_TYPE,
  PROP_LOADING,
  PROP_MONITORED,
  PROP_N_ITEMS,

  NUM_PROPERTIES
};

typedef struct _QueuedEvent QueuedEvent;
struct _QueuedEvent
{
  SitDirectoryList *list;
  GFile *file;
  GFileInfo *info;
  GFileMonitorEvent event;
  gboolean pending;
};

static void
free_queued_event (gpointer data)
{
  QueuedEvent *event = data;

  g_clear_object (&event->file);
  g_clear_object (&event->info);
  g_free (event);
}

struct _SitDirectoryList
{
  GObject parent_instance;

  char *attributes;
  GFile *file;
  GFileMonitor *monitor;
  gboolean monitored;
  int io_priority;

  GCancellable *cancellable;
  GError *error; /* Error while loading */
  GSequence *items; /* Use GPtrArray or GListStore here? */
  GHashTable *index;
  GQueue events;
  struct _LoadJob *job;
};

struct _SitDirectoryListClass
{
  GObjectClass parent_class;
};

static GParamSpec *properties[NUM_PROPERTIES] = { NULL, };

static GType
sit_directory_list_get_item_type (GListModel *list)
{
  return G_TYPE_FILE_INFO;
}

static guint
sit_directory_list_get_n_items (GListModel *list)
{
  SitDirectoryList *self = SIT_DIRECTORY_LIST (list);

  return g_sequence_get_length (self->items);
}

static gpointer
sit_directory_list_get_item (GListModel *list,
                             guint       position)
{
  SitDirectoryList *self = SIT_DIRECTORY_LIST (list);
  GSequenceIter *iter;

  iter = g_sequence_get_iter_at_pos (self->items, position);

  if (g_sequence_iter_is_end (iter))
    return NULL;
  else
    return g_object_ref (g_sequence_get (iter));
}

static void
sit_directory_list_model_init (GListModelInterface *iface)
{
  iface->get_item_type = sit_directory_list_get_item_type;
  iface->get_n_items = sit_directory_list_get_n_items;
  iface->get_item = sit_directory_list_get_item;
}

G_DEFINE_TYPE_WITH_CODE (SitDirectoryList, sit_directory_list, G_TYPE_OBJECT,
                         G_IMPLEMENT_INTERFACE (G_TYPE_LIST_MODEL, sit_directory_list_model_init))

static void
sit_directory_list_set_property (GObject      *object,
                                 guint         prop_id,
                                 const GValue *value,
                                 GParamSpec   *pspec)
{
  SitDirectoryList *self = SIT_DIRECTORY_LIST (object);

  switch (prop_id)
    {
    case PROP_ATTRIBUTES:
      sit_directory_list_set_attributes (self, g_value_get_string (value));
      break;
    case PROP_FILE:
      sit_directory_list_set_file (self, g_value_get_object (value));
      break;

    case PROP_IO_PRIORITY:
      sit_directory_list_set_io_priority (self, g_value_get_int (value));
      break;

    case PROP_MONITORED:
      sit_directory_list_set_monitored (self, g_value_get_boolean (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_directory_list_get_property (GObject     *object,
                                 guint        prop_id,
                                 GValue      *value,
                                 GParamSpec  *pspec)
{
  SitDirectoryList *self = SIT_DIRECTORY_LIST (object);

  switch (prop_id)
    {
    case PROP_ATTRIBUTES:
      g_value_set_string (value, self->attributes);
      break;

    case PROP_ERROR:
      g_value_set_boxed (value, self->error);
      break;

    case PROP_FILE:
      g_value_set_object (value, self->file);
      break;

    case PROP_IO_PRIORITY:
      g_value_set_int (value, self->io_priority);
      break;

    case PROP_ITEM_TYPE:
      g_value_set_gtype (value, G_TYPE_FILE_INFO);
      break;

    case PROP_LOADING:
      g_value_set_boolean (value, sit_directory_list_is_loading (self));
      break;

    case PROP_MONITORED:
      g_value_set_boolean (value, sit_directory_list_get_monitored (self));
      break;

    case PROP_N_ITEMS:
      g_value_set_uint (value, g_sequence_get_length (self->items));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static GFile *
info_file (GFileInfo *info)
{
  return G_FILE (g_file_info_get_attribute_object (info, "standard::file"));
}

static void
sit_directory_list_append (SitDirectoryList *self,
                           GFileInfo        *info)
{
  GSequenceIter *iter = g_sequence_append (self->items, info);

  g_hash_table_replace (self->index, g_object_ref (info_file (info)), iter);
}

#define LOAD_FIRST_BATCH 128
#define LOAD_BATCH 4096
#define LOAD_FLUSH_US (8 * G_TIME_SPAN_MILLISECOND)

typedef struct _LoadJob
{
  SitJob job;
  SitDirectoryList *list;
  GFile *file;
  char *attributes;
  GCancellable *cancellable;
  GMutex lock;
  GPtrArray *ready;
  GError *error;
  gboolean finished;
  gboolean posted;
  gboolean abandoned;
} LoadJob;

static void
load_job_free (LoadJob *job)
{
  g_object_unref (job->file);
  g_free (job->attributes);
  g_object_unref (job->cancellable);
  g_ptr_array_unref (job->ready);
  g_clear_error (&job->error);
  g_mutex_clear (&job->lock);
  g_free (job);
}

static void
load_job_flush (LoadJob   *job,
                GPtrArray *batch,
                gboolean   finished,
                GError    *error)
{
  gboolean post;

  g_mutex_lock (&job->lock);
  if (batch)
    {
      for (guint i = 0; i < batch->len; i++)
        g_ptr_array_add (job->ready, g_ptr_array_index (batch, i));
      g_ptr_array_set_size (batch, 0);
    }
  if (finished)
    {
      job->finished = TRUE;
      job->error = error;
    }
  post = !job->posted;
  job->posted = TRUE;
  g_mutex_unlock (&job->lock);

  if (post)
    sit_scheduler_post (&job->job);
}

static void
load_job_run (SitJob *sit_job)
{
  LoadJob *job = (LoadJob *) sit_job;
  GFileEnumerator *enumerator;
  GError *error = NULL;
  GPtrArray *batch;
  guint limit = LOAD_FIRST_BATCH;
  gint64 last_flush;

  enumerator = g_file_enumerate_children (job->file, job->attributes, G_FILE_QUERY_INFO_NONE,
                                          job->cancellable, &error);
  if (enumerator == NULL)
    {
      load_job_flush (job, NULL, TRUE, error);
      return;
    }

  batch = g_ptr_array_new ();
  last_flush = g_get_monotonic_time ();
  for (;;)
    {
      GFileInfo *info = g_file_enumerator_next_file (enumerator, job->cancellable, &error);
      GFile *child;

      if (info == NULL)
        break;

      child = g_file_enumerator_get_child (enumerator, info);
      g_file_info_set_attribute_object (info, "standard::file", G_OBJECT (child));
      g_object_unref (child);
      g_ptr_array_add (batch, info);

      if (batch->len >= limit || g_get_monotonic_time () - last_flush >= LOAD_FLUSH_US)
        {
          load_job_flush (job, batch, FALSE, NULL);
          limit = LOAD_BATCH;
          last_flush = g_get_monotonic_time ();
        }
    }

  g_file_enumerator_close (enumerator, NULL, NULL);
  g_object_unref (enumerator);
  load_job_flush (job, batch, TRUE, error);
  g_ptr_array_unref (batch);
}

static void
load_job_deliver (SitJob *sit_job)
{
  LoadJob *job = (LoadJob *) sit_job;
  SitDirectoryList *self = job->list;
  GPtrArray *items;
  gboolean finished;
  GError *error;
  guint position;

  g_mutex_lock (&job->lock);
  items = job->ready;
  job->ready = g_ptr_array_new_with_free_func (g_object_unref);
  finished = job->finished;
  error = g_steal_pointer (&job->error);
  job->posted = FALSE;
  g_mutex_unlock (&job->lock);

  if (job->abandoned)
    {
      g_ptr_array_unref (items);
      g_clear_error (&error);
      if (finished)
        load_job_free (job);
      return;
    }

  position = g_sequence_get_length (self->items);
  for (guint i = 0; i < items->len; i++)
    sit_directory_list_append (self, g_object_ref (g_ptr_array_index (items, i)));

  g_object_freeze_notify (G_OBJECT (self));
  if (items->len > 0)
    {
      g_list_model_items_changed (G_LIST_MODEL (self), position, 0, items->len);
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_N_ITEMS]);
    }
  g_ptr_array_unref (items);

  if (finished)
    {
      self->job = NULL;
      g_clear_object (&self->cancellable);
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_LOADING]);
      if (error && !g_error_matches (error, G_IO_ERROR, G_IO_ERROR_CANCELLED))
        {
          self->error = g_steal_pointer (&error);
          g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ERROR]);
        }
      g_clear_error (&error);
      load_job_free (job);
    }
  g_object_thaw_notify (G_OBJECT (self));
}

static void
sit_directory_list_start_job (SitDirectoryList *self,
                              const char       *attributes)
{
  LoadJob *job = g_new0 (LoadJob, 1);

  job->job.qos = self->io_priority >= G_PRIORITY_LOW ? SIT_JOB_UTILITY : SIT_JOB_USER;
  job->job.run = load_job_run;
  job->job.deliver = load_job_deliver;
  job->list = self;
  job->file = g_object_ref (self->file);
  job->attributes = g_strdup (attributes);
  job->cancellable = g_object_ref (self->cancellable);
  job->ready = g_ptr_array_new_with_free_func (g_object_unref);
  g_mutex_init (&job->lock);

  self->job = job;
  sit_scheduler_submit (&job->job);
}

static gboolean
sit_directory_list_stop_loading (SitDirectoryList *self)
{
  if (self->job)
    {
      self->job->abandoned = TRUE;
      self->job = NULL;
    }

  if (self->cancellable == NULL)
    return FALSE;

  g_cancellable_cancel (self->cancellable);
  g_clear_object (&self->cancellable);
  return TRUE;
}

static void directory_changed (GFileMonitor       *monitor,
                               GFile              *file,
                               GFile              *other_file,
                               GFileMonitorEvent   event,
                               gpointer            data);

static void
sit_directory_list_stop_monitoring (SitDirectoryList *self)
{
  if (self->monitor)
    g_signal_handlers_disconnect_by_func (self->monitor, directory_changed, self);
  g_clear_object (&self->monitor);
}

static void
sit_directory_list_dispose (GObject *object)
{
  SitDirectoryList *self = SIT_DIRECTORY_LIST (object);

  sit_directory_list_stop_loading (self);
  sit_directory_list_stop_monitoring (self);

  g_clear_object (&self->file);
  g_clear_pointer (&self->attributes, g_free);

  g_clear_error (&self->error);
  g_clear_pointer (&self->index, g_hash_table_unref);
  g_clear_pointer (&self->items, g_sequence_free);

  g_queue_foreach (&self->events, (GFunc) free_queued_event, NULL);
  g_queue_clear (&self->events);

  G_OBJECT_CLASS (sit_directory_list_parent_class)->dispose (object);
}

static void
sit_directory_list_class_init (SitDirectoryListClass *class)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (class);

  gobject_class->set_property = sit_directory_list_set_property;
  gobject_class->get_property = sit_directory_list_get_property;
  gobject_class->dispose = sit_directory_list_dispose;

  /**
   * SitDirectoryList:attributes:
   *
   * The attributes to query.
   */
  properties[PROP_ATTRIBUTES] =
      g_param_spec_string ("attributes", NULL, NULL,
                           NULL,
                           SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitDirectoryList:error:
   *
   * Error encountered while loading files.
   */
  properties[PROP_ERROR] =
      g_param_spec_boxed ("error", NULL, NULL,
                          G_TYPE_ERROR,
                          SIT_PARAM_READABLE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitDirectoryList:file:
   *
   * File to query.
   */
  properties[PROP_FILE] =
      g_param_spec_object ("file", NULL, NULL,
                           G_TYPE_FILE,
                           SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitDirectoryList:io-priority:
   *
   * Priority used when loading.
   */
  properties[PROP_IO_PRIORITY] =
      g_param_spec_int ("io-priority", NULL, NULL,
                        -G_MAXINT, G_MAXINT, G_PRIORITY_DEFAULT,
                        SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitDirectoryList:item-type:
   *
   * The type of items. See [method@Gio.ListModel.get_item_type].
   *
   * Since: 4.8
   **/
  properties[PROP_ITEM_TYPE] =
    g_param_spec_gtype ("item-type", NULL, NULL,
                        G_TYPE_FILE_INFO,
                        G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  /**
   * SitDirectoryList:loading: (getter is_loading)
   *
   * %TRUE if files are being loaded.
   */
  properties[PROP_LOADING] =
      g_param_spec_boolean ("loading", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READABLE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitDirectoryList:monitored:
   *
   * %TRUE if the directory is monitored for changed.
   */
  properties[PROP_MONITORED] =
      g_param_spec_boolean ("monitored", NULL, NULL,
                            TRUE,
                            SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitDirectoryList:n-items:
   *
   * The number of items. See [method@Gio.ListModel.get_n_items].
   *
   * Since: 4.8
   **/
  properties[PROP_N_ITEMS] =
    g_param_spec_uint ("n-items", NULL, NULL,
                       0, G_MAXUINT, 0,
                       G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (gobject_class, NUM_PROPERTIES, properties);
}

static void
sit_directory_list_init (SitDirectoryList *self)
{
  self->items = g_sequence_new (g_object_unref);
  self->index = g_hash_table_new_full (g_file_hash, (GEqualFunc) g_file_equal, g_object_unref, NULL);
  self->io_priority = G_PRIORITY_DEFAULT;
  self->monitored = TRUE;
  g_queue_init (&self->events);
}

/**
 * sit_directory_list_new:
 * @file: (nullable): The file to query
 * @attributes: (nullable): The attributes to query with
 *
 * Creates a new `SitDirectoryList`.
 *
 * The `SitDirectoryList` is querying the given @file
 * with the given @attributes.
 *
 * Returns: a new `SitDirectoryList`
 **/
SitDirectoryList *
sit_directory_list_new (const char *attributes,
                        GFile      *file)
{
  g_return_val_if_fail (file == NULL || G_IS_FILE (file), NULL);

  return g_object_new (SIT_TYPE_DIRECTORY_LIST,
                       "attributes", attributes,
                       "file", file,
                       NULL);
}

static void
sit_directory_list_clear_items (SitDirectoryList *self)
{
  guint n_items;

  n_items = g_sequence_get_length (self->items);
  if (n_items > 0)
    {
      g_hash_table_remove_all (self->index);
      g_sequence_remove_range (g_sequence_get_begin_iter (self->items),
                               g_sequence_get_end_iter (self->items));

      g_list_model_items_changed (G_LIST_MODEL (self), 0, n_items, 0);
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_N_ITEMS]);
    }

  if (self->error)
    {
      g_clear_error (&self->error);
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ERROR]);
    }
}

static void
sit_directory_list_enumerator_closed_cb (GObject      *source,
                                         GAsyncResult *res,
                                         gpointer      user_data)
{
  g_file_enumerator_close_finish (G_FILE_ENUMERATOR (source), res, NULL);
}

static void
sit_directory_list_got_files_cb (GObject      *source,
                                 GAsyncResult *res,
                                 gpointer      user_data)
{
  SitDirectoryList *self = user_data; /* invalid if cancelled */
  GFileEnumerator *enumerator = G_FILE_ENUMERATOR (source);
  GError *error = NULL;
  GList *l, *files;
  guint n;

  files = g_file_enumerator_next_files_finish (enumerator, res, &error);

  if (files == NULL)
    {
      if (g_error_matches (error, G_IO_ERROR, G_IO_ERROR_CANCELLED))
        {
          g_clear_error (&error);
          return;
        }

      g_file_enumerator_close_async (enumerator,
                                     self->io_priority,
                                     NULL,
                                     sit_directory_list_enumerator_closed_cb,
                                     NULL);

      g_object_freeze_notify (G_OBJECT (self));

      g_clear_object (&self->cancellable);
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_LOADING]);

      if (error)
        {
          self->error = error;
          g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ERROR]);
        }

      g_object_thaw_notify (G_OBJECT (self));
      return;
    }

  n = 0;
  for (l = files; l; l = l->next)
    {
      GFileInfo *info;
      GFile *file;

      info = l->data;
      file = g_file_enumerator_get_child (enumerator, info);
      g_file_info_set_attribute_object (info, "standard::file", G_OBJECT (file));
      g_object_unref (file);
      sit_directory_list_append (self, info);
      n++;
    }
  g_list_free (files);

  g_file_enumerator_next_files_async (enumerator,
                                      g_file_is_native (self->file) ? 50 * FILES_PER_QUERY : FILES_PER_QUERY,
                                      self->io_priority,
                                      self->cancellable,
                                      sit_directory_list_got_files_cb,
                                      self);

  if (n > 0)
    {
      g_list_model_items_changed (G_LIST_MODEL (self), g_sequence_get_length (self->items) - n, 0, n);
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_N_ITEMS]);
    }
}

static void
sit_directory_list_got_enumerator_cb (GObject      *source,
                                      GAsyncResult *res,
                                      gpointer      user_data)
{
  SitDirectoryList *self = user_data; /* invalid if cancelled */
  GFile *file = G_FILE (source);
  GFileEnumerator *enumerator;
  GError *error = NULL;

  enumerator = g_file_enumerate_children_finish (file, res, &error);
  if (enumerator == NULL)
    {
      if (g_error_matches (error, G_IO_ERROR, G_IO_ERROR_CANCELLED))
        {
          g_clear_error (&error);
          return;
        }

      g_object_freeze_notify (G_OBJECT (self));
      self->error = error;
      g_clear_object (&self->cancellable);
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_LOADING]);
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ERROR]);
      g_object_thaw_notify (G_OBJECT (self));
      return;
    }

  g_file_enumerator_next_files_async (enumerator,
                                      g_file_is_native (file) ? 50 * FILES_PER_QUERY : FILES_PER_QUERY,
                                      self->io_priority,
                                      self->cancellable,
                                      sit_directory_list_got_files_cb,
                                      self);
  g_object_unref (enumerator);
}

static void
sit_directory_list_start_loading (SitDirectoryList *self)
{
  gboolean was_loading;
  char *glib_apis_suck;

  was_loading = sit_directory_list_stop_loading (self);
  sit_directory_list_clear_items (self);

  if (self->file == NULL)
    {
      if (was_loading)
        g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_LOADING]);
      return;
    }

  glib_apis_suck = g_strconcat ("standard::name,", self->attributes, NULL);
  self->cancellable = g_cancellable_new ();
  if (sit_scheduler_enabled ())
    {
      sit_directory_list_start_job (self, glib_apis_suck);
      g_free (glib_apis_suck);
      if (!was_loading)
        g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_LOADING]);
      return;
    }
  g_file_enumerate_children_async (self->file,
                                   glib_apis_suck,
                                   G_FILE_QUERY_INFO_NONE,
                                   self->io_priority,
                                   self->cancellable,
                                   sit_directory_list_got_enumerator_cb,
                                   self);
  g_free (glib_apis_suck);

  if (!was_loading)
    g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_LOADING]);
}

static GSequenceIter *
find_file (SitDirectoryList *self,
           GFile            *file)
{
  return g_hash_table_lookup (self->index, file);
}

static gboolean
handle_event (QueuedEvent *event)
{
  SitDirectoryList *self = event->list;
  GFile *file = event->file;
  GFileInfo *info = event->info;
  GSequenceIter *iter;
  unsigned int position;

  switch ((int)event->event)
    {
    case G_FILE_MONITOR_EVENT_MOVED_IN:
    case G_FILE_MONITOR_EVENT_CREATED:
      if (event->pending)
        return FALSE;
      if (!info)
        return TRUE;

      g_file_info_set_attribute_object (info, "standard::file", G_OBJECT (file));

      iter = find_file (self, file);
      if (iter)
        {
          position = g_sequence_iter_get_position (iter);
          g_sequence_set (iter, g_object_ref (info));
          g_list_model_items_changed (G_LIST_MODEL (self), position, 1, 1);
        }
      else
        {
          position = g_sequence_get_length (self->items);
          sit_directory_list_append (self, g_object_ref (info));
          g_list_model_items_changed (G_LIST_MODEL (self), position, 0, 1);
          g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_N_ITEMS]);
        }
      break;

    case G_FILE_MONITOR_EVENT_MOVED_OUT:
    case G_FILE_MONITOR_EVENT_DELETED:
      iter = find_file (self, file);
      if (iter)
        {
          position = g_sequence_iter_get_position (iter);
          g_hash_table_remove (self->index, file);
          g_sequence_remove (iter);
          g_list_model_items_changed (G_LIST_MODEL (self), position, 1, 0);
          g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_N_ITEMS]);
        }
      break;

    case G_FILE_MONITOR_EVENT_ATTRIBUTE_CHANGED:
      if (event->pending)
        return FALSE;
      if (!info)
        return TRUE;

      g_file_info_set_attribute_object (info, "standard::file", G_OBJECT (file));

      iter = find_file (self, file);
      if (iter)
        {
          position = g_sequence_iter_get_position (iter);
          g_sequence_set (iter, g_object_ref (info));
          g_list_model_items_changed (G_LIST_MODEL (self), position, 1, 1);
        }
      break;

    default:
      g_assert_not_reached ();
    }

  return TRUE;
}

static void
handle_events (SitDirectoryList *self)
{
  QueuedEvent *event;

  do
    {
      event = g_queue_peek_tail (&self->events);
      if (!event)
        return;

      if (!handle_event (event))
        return;

      event = g_queue_pop_tail (&self->events);
      free_queued_event (event);
    }
  while (TRUE);
}

static void
got_new_file_info_cb (GObject      *source,
                      GAsyncResult *res,
                      gpointer      data)
{
  QueuedEvent *event = data;
  SitDirectoryList *self = event->list;
  GFile *file = event->file;

  event->info = g_file_query_info_finish (file, res, NULL);
  event->pending = FALSE;
  handle_events (self);
}

static void
got_existing_file_info_cb (GObject      *source,
                           GAsyncResult *res,
                           gpointer      data)
{
  QueuedEvent *event = data;
  SitDirectoryList *self = event->list;
  GFile *file = event->file;

  event->info = g_file_query_info_finish (file, res, NULL);
  event->pending = FALSE;
  handle_events (self);
}

static void
directory_changed (GFileMonitor       *monitor,
                   GFile              *file,
                   GFile              *other_file,
                   GFileMonitorEvent   event,
                   gpointer            data)
{
  SitDirectoryList *self = SIT_DIRECTORY_LIST (data);
  QueuedEvent *ev;

  switch (event)
    {
    case G_FILE_MONITOR_EVENT_MOVED_IN:
    case G_FILE_MONITOR_EVENT_CREATED:
      ev = g_new0 (QueuedEvent, 1);
      ev->list = self;
      ev->event = event;
      ev->file = g_object_ref (file);
      ev->pending = TRUE;
      g_queue_push_head (&self->events, ev);

      g_file_query_info_async (file,
                               self->attributes,
                               G_FILE_QUERY_INFO_NONE,
                               self->io_priority,
                               self->cancellable,
                               got_new_file_info_cb,
                               ev);
      break;

    case G_FILE_MONITOR_EVENT_MOVED_OUT:
    case G_FILE_MONITOR_EVENT_DELETED:
      ev = g_new0 (QueuedEvent, 1);
      ev->list = self;
      ev->event = event;
      ev->file = g_object_ref (file);
      g_queue_push_head (&self->events, ev);

      handle_events (self);
      break;

    case G_FILE_MONITOR_EVENT_ATTRIBUTE_CHANGED:
      ev = g_new0 (QueuedEvent, 1);
      ev->list = self;
      ev->event = event;
      ev->file = g_object_ref (file);
      ev->pending = TRUE;
      g_queue_push_head (&self->events, ev);

      g_file_query_info_async (file,
                               self->attributes,
                               G_FILE_QUERY_INFO_NONE,
                               self->io_priority,
                               self->cancellable,
                               got_existing_file_info_cb,
                               ev);
      break;

    case G_FILE_MONITOR_EVENT_RENAMED:
      ev = g_new0 (QueuedEvent, 1);
      ev->list = self;
      ev->event = G_FILE_MONITOR_EVENT_DELETED;
      ev->file = g_object_ref (file);
      g_queue_push_head (&self->events, ev);

      ev = g_new0 (QueuedEvent, 1);
      ev->list = self;
      ev->event = G_FILE_MONITOR_EVENT_CREATED;
      ev->file = g_object_ref (other_file);
      ev->pending = TRUE;
      g_queue_push_head (&self->events, ev);

      g_file_query_info_async (other_file,
                               self->attributes,
                               G_FILE_QUERY_INFO_NONE,
                               self->io_priority,
                               self->cancellable,
                               got_existing_file_info_cb,
                               ev);
      break;

    case G_FILE_MONITOR_EVENT_CHANGED:
    case G_FILE_MONITOR_EVENT_CHANGES_DONE_HINT:
    case G_FILE_MONITOR_EVENT_PRE_UNMOUNT:
    case G_FILE_MONITOR_EVENT_UNMOUNTED:
    case G_FILE_MONITOR_EVENT_MOVED:
    default:
      break;
    }
}

static void
sit_directory_list_start_monitoring (SitDirectoryList *self)
{
  g_assert (self->monitor == NULL);
  self->monitor = g_file_monitor_directory (self->file, G_FILE_MONITOR_WATCH_MOVES, NULL, NULL);
  if (self->monitor)
    g_signal_connect (self->monitor, "changed", G_CALLBACK (directory_changed), self);
}

static void
sit_directory_list_update_monitoring (SitDirectoryList *self)
{
  sit_directory_list_stop_monitoring (self);
  if (self->file && self->monitored)
    sit_directory_list_start_monitoring (self);
}

/**
 * sit_directory_list_set_file:
 * @self: a `SitDirectoryList`
 * @file: (nullable): the `GFile` to be enumerated
 *
 * Sets the @file to be enumerated and starts the enumeration.
 *
 * If @file is %NULL, the result will be an empty list.
 */
void
sit_directory_list_set_file (SitDirectoryList *self,
                             GFile            *file)
{
  g_return_if_fail (SIT_IS_DIRECTORY_LIST (self));
  g_return_if_fail (file == NULL || G_IS_FILE (file));

  if (self->file == file ||
      (self->file && file && g_file_equal (self->file, file)))
    return;

  g_object_freeze_notify (G_OBJECT (self));

  g_set_object (&self->file, file);

  sit_directory_list_update_monitoring (self);
  sit_directory_list_start_loading (self);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_FILE]);

  g_object_thaw_notify (G_OBJECT (self));
}

/**
 * sit_directory_list_get_file:
 * @self: a `SitDirectoryList`
 *
 * Gets the file whose children are currently enumerated.
 *
 * Returns: (nullable) (transfer none): The file whose children are enumerated
 **/
GFile *
sit_directory_list_get_file (SitDirectoryList *self)
{
  g_return_val_if_fail (SIT_IS_DIRECTORY_LIST (self), NULL);

  return self->file;
}

/**
 * sit_directory_list_set_attributes:
 * @self: a `SitDirectoryList`
 * @attributes: (nullable): the attributes to enumerate
 *
 * Sets the @attributes to be enumerated and starts the enumeration.
 *
 * If @attributes is %NULL, the list of file infos will still be created, it will just
 * not contain any extra attributes.
 */
void
sit_directory_list_set_attributes (SitDirectoryList *self,
                                   const char       *attributes)
{
  g_return_if_fail (SIT_IS_DIRECTORY_LIST (self));

  if (self->attributes == attributes)
    return;

  g_object_freeze_notify (G_OBJECT (self));

  g_free (self->attributes);
  self->attributes = g_strdup (attributes);

  sit_directory_list_start_loading (self);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ATTRIBUTES]);

  g_object_thaw_notify (G_OBJECT (self));
}

/**
 * sit_directory_list_get_attributes:
 * @self: a `SitDirectoryList`
 *
 * Gets the attributes queried on the children.
 *
 * Returns: (nullable) (transfer none): The queried attributes
 */
const char *
sit_directory_list_get_attributes (SitDirectoryList *self)
{
  g_return_val_if_fail (SIT_IS_DIRECTORY_LIST (self), NULL);

  return self->attributes;
}

/**
 * sit_directory_list_set_io_priority:
 * @self: a `SitDirectoryList`
 * @io_priority: IO priority to use
 *
 * Sets the IO priority to use while loading directories.
 *
 * Setting the priority while @self is loading will reprioritize the
 * ongoing load as soon as possible.
 *
 * The default IO priority is %G_PRIORITY_DEFAULT, which is higher than
 * the GTK redraw priority. If you are loading a lot of directories in
 * parallel, lowering it to something like %G_PRIORITY_DEFAULT_IDLE
 * may increase responsiveness.
 */
void
sit_directory_list_set_io_priority (SitDirectoryList *self,
                                    int               io_priority)
{
  g_return_if_fail (SIT_IS_DIRECTORY_LIST (self));

  if (self->io_priority == io_priority)
    return;

  self->io_priority = io_priority;

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_IO_PRIORITY]);
}

/**
 * sit_directory_list_get_io_priority:
 * @self: a `SitDirectoryList`
 *
 * Gets the IO priority set via sit_directory_list_set_io_priority().
 *
 * Returns: The IO priority.
 */
int
sit_directory_list_get_io_priority (SitDirectoryList *self)
{
  g_return_val_if_fail (SIT_IS_DIRECTORY_LIST (self), G_PRIORITY_DEFAULT);

  return self->io_priority;
}

/**
 * sit_directory_list_is_loading: (get-property loading)
 * @self: a `SitDirectoryList`
 *
 * Returns %TRUE if the children enumeration is currently in
 * progress.
 *
 * Files will be added to @self from time to time while loading is
 * going on. The order in which are added is undefined and may change
 * in between runs.
 *
 * Returns: %TRUE if @self is loading
 */
gboolean
sit_directory_list_is_loading (SitDirectoryList *self)
{
  g_return_val_if_fail (SIT_IS_DIRECTORY_LIST (self), FALSE);

  return self->cancellable != NULL;
}

/**
 * sit_directory_list_get_error:
 * @self: a `SitDirectoryList`
 *
 * Gets the loading error, if any.
 *
 * If an error occurs during the loading process, the loading process
 * will finish and this property allows querying the error that happened.
 * This error will persist until a file is loaded again.
 *
 * An error being set does not mean that no files were loaded, and all
 * successfully queried files will remain in the list.
 *
 * Returns: (nullable) (transfer none): The loading error or %NULL if
 *   loading finished successfully
 */
const GError *
sit_directory_list_get_error (SitDirectoryList *self)
{
  g_return_val_if_fail (SIT_IS_DIRECTORY_LIST (self), FALSE);

  return self->error;
}

/**
 * sit_directory_list_set_monitored:
 * @self: a `SitDirectoryList`
 * @monitored: %TRUE to monitor the directory for changes
 *
 * Sets whether the directory list will monitor the directory
 * for changes.
 *
 * If monitoring is enabled, the ::items-changed signal will
 * be emitted when the directory contents change.
 *
 *
 * When monitoring is turned on after the initial creation
 * of the directory list, the directory is reloaded to avoid
 * missing files that appeared between the initial loading
 * and when monitoring was turned on.
 */
void
sit_directory_list_set_monitored (SitDirectoryList *self,
                                  gboolean          monitored)
{
  g_return_if_fail (SIT_IS_DIRECTORY_LIST (self));

  if (self->monitored == monitored)
    return;

  self->monitored = monitored;

  sit_directory_list_update_monitoring (self);
  if (monitored)
    sit_directory_list_start_loading (self);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_MONITORED]);
}

/**
 * sit_directory_list_get_monitored:
 * @self: a `SitDirectoryList`
 *
 * Returns whether the directory list is monitoring
 * the directory for changes.
 *
 * Returns: %TRUE if the directory is monitored
 */
gboolean
sit_directory_list_get_monitored (SitDirectoryList *self)
{
  g_return_val_if_fail (SIT_IS_DIRECTORY_LIST (self), TRUE);

  return self->monitored;
}
