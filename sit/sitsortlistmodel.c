/*
 * Copyright © 2018 Benjamin Otte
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

#include "sitsortlistmodel.h"

#include "sitbitset.h"
#include "sitmultisorter.h"
#include "sitprivate.h"
#include "sitsectionmodel.h"
#include "sitsorterprivate.h"
#include "timsort/sittimsortprivate.h"
#include "sit/display/sitschedulerprivate.h"

#include <string.h>

/* The maximum amount of items to merge for a single merge step
 *
 * Making this smaller will result in more steps, which has more overhead and slows
 * down total sort time.
 * Making it larger will result in fewer steps, which increases the time taken for
 * a single step.
 *
 * As merges are the most expensive steps, this is essentially a tunable for the
 * longest time spent in sit_tim_sort_step().
 *
 * Note that this should be reset to 0 when not doing incremental sorting to get
 * rid of all the overhead.
 */
#define SIT_SORT_MAX_MERGE_SIZE (1024)

/* Time we spend in the sort callback before returning to the main loop
 *
 * Increasing this number will make the callback take longer and potentially
 * reduce responsiveness of an application, but will increase the amount of
 * work done per step. And we emit an ::items-changed() signal after every
 * step, so if we can avoid that, we recuce the overhead in the list widget
 * and in turn reduce the total sort time.
 */
#define SIT_SORT_STEP_TIME_US (1000) /* 1 millisecond */

#define SIT_SORT_PARALLEL_MIN (16384)
#define SIT_SORT_ASYNC_MIN (1024)
#define SIT_SORT_CHUNK_MIN (4096)
#define SIT_SORT_MAX_CHUNKS (64)
#define SIT_SORT_INSERTION (32)

/**
 * SitSortListModel:
 *
 * A list model that sorts the elements of another model.
 *
 * The elements are sorted according to a `SitSorter`.
 *
 * The model is a stable sort. If two items compare equal according
 * to the sorter, the one that appears first in the original model will
 * also appear first after sorting.
 *
 * Note that if you change the sorter, the previous order will have no
 * influence on the new order. If you want that, consider using a
 * `SitMultiSorter` and appending the previous sorter to it.
 *
 * The model can be set up to do incremental sorting, so that
 * sorting long lists doesn't block the UI. See
 * [method@Sit.SortListModel.set_incremental] for details.
 *
 * `SitSortListModel` is a generic model and because of that it
 * cannot take advantage of any external knowledge when sorting.
 * If you run into performance issues with `SitSortListModel`,
 * it is strongly recommended that you write your own sorting list
 * model.
 *
 * `SitSortListModel` allows sorting the items into sections. It
 * implements `SitSectionModel` and when [property@Sit.SortListModel:section-sorter]
 * is set, it will sort all items with that sorter and items comparing
 * equal with it will be put into the same section.
 * The [property@Sit.SortListModel:sorter] will then be used to sort items
 * inside their sections.
 */

enum {
  PROP_0,
  PROP_INCREMENTAL,
  PROP_ITEM_TYPE,
  PROP_MODEL,
  PROP_N_ITEMS,
  PROP_PENDING,
  PROP_SECTION_SORTER,
  PROP_SORTER,
  NUM_PROPERTIES
};

struct _SitSortListModel
{
  GObject parent_instance;

  GListModel *model;
  SitSorter *sorter;
  SitSorter *section_sorter;
  SitSorter *real_sorter;
  gboolean incremental;

  SitTimSort sort; /* ongoing sort operation */
  guint sort_cb; /* 0 or current ongoing sort callback */

  guint n_items;
  SitSortKeys *sort_keys;
  SitSortKeys *section_sort_keys; /* we assume they are compatible with the sort keys because they're the first element */
  gsize key_size;
  gpointer keys;
  SitBitset *missing_keys;

  gpointer *positions;

  struct _SortJob *job;
};

struct _SitSortListModelClass
{
  GObjectClass parent_class;
};

static GParamSpec *properties[NUM_PROPERTIES] = { NULL, };

static guint
pos_from_key (SitSortListModel *self,
              gpointer          key)
{
  guint pos = ((char *) key - (char *) self->keys) / self->key_size;

  g_assert (pos < self->n_items);

  return pos;
}

static gpointer
key_from_pos (SitSortListModel *self,
              guint             pos)
{
  return (char *) self->keys + self->key_size * pos;
}

static GType
sit_sort_list_model_get_item_type (GListModel *list)
{
  return G_TYPE_OBJECT;
}

static guint
sit_sort_list_model_get_n_items (GListModel *list)
{
  SitSortListModel *self = SIT_SORT_LIST_MODEL (list);

  if (self->model == NULL)
    return 0;

  return g_list_model_get_n_items (self->model);
}

static gpointer
sit_sort_list_model_get_item (GListModel *list,
                              guint       position)
{
  SitSortListModel *self = SIT_SORT_LIST_MODEL (list);

  if (self->model == NULL)
    return NULL;

  if (position >= self->n_items)
    return NULL;

  if (self->positions)
    position = pos_from_key (self, self->positions[position]);

  return g_list_model_get_item (self->model, position);
}

static void
sit_sort_list_model_model_init (GListModelInterface *iface)
{
  iface->get_item_type = sit_sort_list_model_get_item_type;
  iface->get_n_items = sit_sort_list_model_get_n_items;
  iface->get_item = sit_sort_list_model_get_item;
}

static void
sit_sort_list_model_ensure_key (SitSortListModel *self,
                                guint             pos)
{
  gpointer item;

  if (!sit_bitset_contains (self->missing_keys, pos))
    return;

 item = g_list_model_get_item (self->model, pos);
 sit_sort_keys_init_key (self->sort_keys, item, key_from_pos (self, pos));
 g_object_unref (item);

  sit_bitset_remove (self->missing_keys, pos);
}

static void
sit_sort_list_model_get_section_unsorted (SitSortListModel *self,
                                          guint             position,
                                          guint            *out_start,
                                          guint            *out_end)
{
  gpointer *pos, *start, *end;

  pos = &self->positions[position];
  sit_sort_list_model_ensure_key (self, pos_from_key (self, *pos));

  for (start = pos;
       start > self->positions;
       start--)
    {
      sit_sort_list_model_ensure_key (self, pos_from_key (self, start[-1]));
      if (sit_sort_keys_compare (self->section_sort_keys, start[-1], *pos) != SIT_ORDERING_EQUAL)
        break;
    }

  for (end = pos + 1;
       end < &self->positions[self->n_items];
       end++)
    {
      sit_sort_list_model_ensure_key (self, pos_from_key (self, *end));
      if (sit_sort_keys_compare (self->section_sort_keys, *end, *pos) != SIT_ORDERING_EQUAL)
        break;
    }

  *out_start = start - self->positions;
  *out_end = end - self->positions;
}

static void
sit_sort_list_model_get_section_sorted (SitSortListModel *self,
                                        guint             position,
                                        guint            *out_start,
                                        guint            *out_end)
{
  gpointer *pos;
  guint step, min, max, mid;

  pos = &self->positions[position];
  
  max = position;
  step = 1;
  while (max > 0)
    {
      min = max - MIN (max, step);
      step *= 2;
      if (sit_sort_keys_compare (self->section_sort_keys, self->positions[min], *pos) == SIT_ORDERING_EQUAL)
        {
          max = min;
          continue;
        }
      /* now min is different, max is equal, bsearch where that changes */
      while (max - min > 1)
        {
          mid = (max + min) / 2;
          if (sit_sort_keys_compare (self->section_sort_keys, self->positions[mid], *pos) == SIT_ORDERING_EQUAL)
            max = mid;
          else
            min = mid;
        }
      break;
    }
  *out_start = max;

  min = position;
  step = 1;
  while (min < self->n_items - 1)
    {
      max = min + MIN (self->n_items - 1 - min, step);
      step *= 2;
      if (sit_sort_keys_compare (self->section_sort_keys, self->positions[max], *pos) == SIT_ORDERING_EQUAL)
        {
          min = max;
          continue;
        }
      /* now min is equal, max is different, bsearch where that changes */
      while (max - min > 1)
        {
          mid = (max + min) / 2;
          if (sit_sort_keys_compare (self->section_sort_keys, self->positions[mid], *pos) == SIT_ORDERING_EQUAL)
            min = mid;
          else
            max = mid;
        }
      break;
    }
  *out_end = min + 1;
}

static void
sit_sort_list_model_get_section (SitSectionModel *model,
                                 guint            position,
                                 guint           *out_start,
                                 guint           *out_end)
{
  SitSortListModel *self = SIT_SORT_LIST_MODEL (model);

  if (position >= self->n_items)
    {
      *out_start = self->n_items;
      *out_end = G_MAXUINT;
      return;
    }

  if (self->section_sort_keys == NULL)
    {
      *out_start = 0;
      *out_end = self->n_items;
      return;
    }

  /* When the list is not sorted:
   * - keys may not exist yet
   * - equal items may not be adjacent
   * So add a slow path that can deal with that, but is O(N).
   * The fast path is O(log N) and will be used for I guess
   * 99% of cases.
   */
  if (self->sort_cb)
    sit_sort_list_model_get_section_unsorted (self, position, out_start, out_end);
  else
    sit_sort_list_model_get_section_sorted (self, position, out_start, out_end);
}

static void
sit_sort_list_model_section_model_init (SitSectionModelInterface *iface)
{
  iface->get_section = sit_sort_list_model_get_section;
}

G_DEFINE_TYPE_WITH_CODE (SitSortListModel, sit_sort_list_model, G_TYPE_OBJECT,
                         G_IMPLEMENT_INTERFACE (G_TYPE_LIST_MODEL, sit_sort_list_model_model_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_SECTION_MODEL, sit_sort_list_model_section_model_init))


typedef struct
{
  SitSortKeys *keys;
  gpointer *items;
  gpointer *tmp;
  gpointer *src;
  gpointer *dst;
  gsize n;
  gsize width;
  const int *cancel;
} SortPass;

static inline int
sort_compare (SitSortKeys *keys,
              gpointer     a,
              gpointer     b)
{
  int result = sit_sort_keys_compare (keys, a, b);

  if (result)
    return result;

  return a < b ? -1 : 1;
}

static void
sort_merge (SitSortKeys *keys,
            gpointer    *src,
            gpointer    *dst,
            gsize        lo,
            gsize        mid,
            gsize        hi)
{
  gsize i = lo, j = mid, k = lo;

  if (mid <= lo || mid >= hi || sort_compare (keys, src[mid - 1], src[mid]) < 0)
    {
      memcpy (dst + lo, src + lo, (hi - lo) * sizeof (gpointer));
      return;
    }

  while (i < mid && j < hi)
    dst[k++] = sort_compare (keys, src[i], src[j]) < 0 ? src[i++] : src[j++];

  memcpy (dst + k, src + i, (mid - i) * sizeof (gpointer));
  k += mid - i;
  memcpy (dst + k, src + j, (hi - j) * sizeof (gpointer));
}

static void
sort_chunk (SitSortKeys *keys,
            gpointer    *items,
            gpointer    *tmp,
            gsize        lo,
            gsize        hi,
            const int   *cancel)
{
  gpointer *src = items, *dst = tmp;

  for (gsize start = lo; start < hi; start += SIT_SORT_INSERTION)
    {
      gsize end = MIN (start + SIT_SORT_INSERTION, hi);

      for (gsize i = start + 1; i < end; i++)
        {
          gpointer value = items[i];
          gsize j = i;

          while (j > start && sort_compare (keys, items[j - 1], value) > 0)
            {
              items[j] = items[j - 1];
              j--;
            }
          items[j] = value;
        }
    }

  for (gsize width = SIT_SORT_INSERTION; width < hi - lo; width *= 2)
    {
      gpointer *swap;

      if (g_atomic_int_get (cancel))
        return;

      for (gsize start = lo; start < hi; start += 2 * width)
        sort_merge (keys, src, dst, start, MIN (start + width, hi), MIN (start + 2 * width, hi));

      swap = src;
      src = dst;
      dst = swap;
    }

  if (src != items)
    memcpy (items + lo, src + lo, (hi - lo) * sizeof (gpointer));
}

static void
sort_chunk_cb (guint    index,
               gpointer data)
{
  SortPass *pass = data;
  gsize lo = index * pass->width;

  if (g_atomic_int_get (pass->cancel))
    return;

  sort_chunk (pass->keys, pass->items, pass->tmp, lo, MIN (lo + pass->width, pass->n), pass->cancel);
}

static void
sort_merge_cb (guint    index,
               gpointer data)
{
  SortPass *pass = data;
  gsize lo = index * 2 * pass->width;

  if (g_atomic_int_get (pass->cancel))
    return;

  sort_merge (pass->keys, pass->src, pass->dst, lo,
              MIN (lo + pass->width, pass->n),
              MIN (lo + 2 * pass->width, pass->n));
}

static void
sort_parallel (SitSortKeys *keys,
               gpointer    *items,
               gsize        n,
               SitJobClass  qos,
               const int   *cancel)
{
  SortPass pass = { keys, items, g_new (gpointer, n), NULL, NULL, n, 0, cancel };
  guint n_chunks = CLAMP (n / SIT_SORT_CHUNK_MIN, 1, SIT_SORT_MAX_CHUNKS);

  pass.width = (n + n_chunks - 1) / n_chunks;
  sit_scheduler_parallel (qos, n_chunks, sort_chunk_cb, &pass);

  pass.src = items;
  pass.dst = pass.tmp;
  while (pass.width < n && !g_atomic_int_get (cancel))
    {
      gpointer *swap;

      sit_scheduler_parallel (qos, (n + 2 * pass.width - 1) / (2 * pass.width), sort_merge_cb, &pass);
      swap = pass.src;
      pass.src = pass.dst;
      pass.dst = swap;
      pass.width *= 2;
    }

  if (pass.src != items)
    memcpy (items, pass.src, n * sizeof (gpointer));

  g_free (pass.tmp);
}

enum {
  SORT_JOB_QUEUED,
  SORT_JOB_RUNNING,
  SORT_JOB_DONE,
  SORT_JOB_CANCELLED
};

typedef struct _SortJob
{
  SitJob job;
  SitSortListModel *model;
  SitSortKeys *keys;
  gpointer *items;
  gsize n;
  int state;
  int cancel;
  gboolean abandoned;
  GMutex lock;
  GCond cond;
} SortJob;

static gboolean
sit_sort_list_model_can_sort_parallel (SitSortListModel *self,
                                       gsize             min)
{
  return self->n_items >= min &&
         self->sort.pending_runs == 0 &&
         sit_sort_keys_is_threadsafe (self->sort_keys) &&
         sit_scheduler_enabled ();
}

static void
sort_job_free (SortJob *job)
{
  g_object_unref (job->model);
  sit_sort_keys_unref (job->keys);
  g_free (job->items);
  g_mutex_clear (&job->lock);
  g_cond_clear (&job->cond);
  g_free (job);
}

static void
sort_job_run (SitJob *sit_job)
{
  SortJob *job = (SortJob *) sit_job;

  if (g_atomic_int_compare_and_exchange (&job->state, SORT_JOB_QUEUED, SORT_JOB_RUNNING))
    {
      sort_parallel (job->keys, job->items, job->n, SIT_JOB_USER, &job->cancel);

      g_mutex_lock (&job->lock);
      g_atomic_int_set (&job->state, SORT_JOB_DONE);
      g_cond_broadcast (&job->cond);
      g_mutex_unlock (&job->lock);
    }

  sit_scheduler_post (sit_job);
}

static void
sit_sort_list_model_cancel_job (SitSortListModel *self)
{
  SortJob *job = self->job;

  if (job == NULL)
    return;

  self->job = NULL;
  job->abandoned = TRUE;
  g_atomic_int_set (&job->cancel, 1);
  if (g_atomic_int_compare_and_exchange (&job->state, SORT_JOB_QUEUED, SORT_JOB_CANCELLED))
    return;

  g_mutex_lock (&job->lock);
  while (g_atomic_int_get (&job->state) != SORT_JOB_DONE)
    g_cond_wait (&job->cond, &job->lock);
  g_mutex_unlock (&job->lock);
}

static void
sort_job_deliver (SitJob *sit_job)
{
  SortJob *job = (SortJob *) sit_job;
  SitSortListModel *self = job->model;
  gsize start, end;

  if (job->abandoned || self->job != job)
    {
      sort_job_free (job);
      return;
    }

  self->job = NULL;

  for (start = 0; start < job->n && job->items[start] == self->positions[start]; start++)
    ;
  for (end = job->n; end > start && job->items[end - 1] == self->positions[end - 1]; end--)
    ;
  memcpy (self->positions, job->items, job->n * sizeof (gpointer));
  sit_tim_sort_finish (&self->sort);

  if (end > start)
    g_list_model_items_changed (G_LIST_MODEL (self), start, end - start, end - start);
  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_PENDING]);

  sort_job_free (job);
}

static void
sit_sort_list_model_start_job (SitSortListModel *self)
{
  SortJob *job = g_new0 (SortJob, 1);

  job->job.qos = SIT_JOB_USER;
  job->job.run = sort_job_run;
  job->job.deliver = sort_job_deliver;
  job->model = g_object_ref (self);
  job->keys = sit_sort_keys_ref (self->sort_keys);
  job->n = self->n_items;
  job->items = g_memdup2 (self->positions, self->n_items * sizeof (gpointer));
  job->state = SORT_JOB_QUEUED;
  g_mutex_init (&job->lock);
  g_cond_init (&job->cond);

  self->job = job;
  sit_scheduler_submit (&job->job);
}

static gboolean
sit_sort_list_model_is_sorting (SitSortListModel *self)
{
  return self->sort_cb != 0 || self->job != NULL;
}

static void
sit_sort_list_model_stop_sorting (SitSortListModel *self,
                                  gsize            *runs)
{
  if (!sit_sort_list_model_is_sorting (self))
    {
      if (runs)
        {
          runs[0] = self->n_items;
          runs[1] = 0;
        }
      return;
    }

  sit_sort_list_model_cancel_job (self);
  if (runs)
    sit_tim_sort_get_runs (&self->sort, runs);
  sit_tim_sort_finish (&self->sort);
  g_clear_handle_id (&self->sort_cb, g_source_remove);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_PENDING]);
}

static gboolean
sit_sort_list_model_sort_step (SitSortListModel *self,
                               gboolean          finish,
                               guint            *out_position,
                               guint            *out_n_items)
{
  gint64 end_time = g_get_monotonic_time ();
  gboolean result = FALSE;
  SitTimSortRun change;
  gpointer *start_change, *end_change;

  end_time += SIT_SORT_STEP_TIME_US;

  if (!sit_bitset_is_empty (self->missing_keys))
    {
      SitBitsetIter iter;
      guint pos;

      for (sit_bitset_iter_init_first (&iter, self->missing_keys, &pos);
           sit_bitset_iter_is_valid (&iter);
           sit_bitset_iter_next (&iter, &pos))
        {
          gpointer item = g_list_model_get_item (self->model, pos);
          sit_sort_keys_init_key (self->sort_keys, item, key_from_pos (self, pos));
          g_object_unref (item);

          if (g_get_monotonic_time () >= end_time && !finish)
            {
              sit_bitset_remove_range_closed (self->missing_keys, 0, pos);
              *out_position = 0;
              *out_n_items = 0;
              return TRUE;
            }
        }
      result = TRUE;
      sit_bitset_remove_all (self->missing_keys);
    }

  if (!finish && self->job == NULL &&
      sit_sort_list_model_can_sort_parallel (self, SIT_SORT_ASYNC_MIN))
    {
      sit_sort_list_model_start_job (self);
      *out_position = 0;
      *out_n_items = 0;
      return TRUE;
    }

  if (finish && sit_sort_list_model_can_sort_parallel (self, SIT_SORT_PARALLEL_MIN))
    {
      gpointer *before = g_memdup2 (self->positions, self->n_items * sizeof (gpointer));
      guint start, stop;

      sort_parallel (self->sort_keys, self->positions, self->n_items, SIT_JOB_INTERACTIVE, &(const int) { 0 });
      for (start = 0; start < self->n_items && before[start] == self->positions[start]; start++)
        ;
      for (stop = self->n_items; stop > start && before[stop - 1] == self->positions[stop - 1]; stop--)
        ;
      g_free (before);
      *out_position = stop > start ? start : 0;
      *out_n_items = stop - start;
      return TRUE;
    }

  end_change = self->positions;
  start_change = self->positions + self->n_items;

  while (sit_tim_sort_step (&self->sort, &change))
    {
      result = TRUE;
      if (change.len)
        {
          start_change = MIN (start_change, (gpointer *) change.base);
          end_change = MAX (end_change, ((gpointer *) change.base) + change.len);
        }
     
      if (g_get_monotonic_time () >= end_time && !finish)
        break;
    }

  if (start_change < end_change)
    {
      *out_position = start_change - self->positions;
      *out_n_items = end_change - start_change;
    }
  else
    {
      *out_position = 0;
      *out_n_items = 0;
    }

  return result;
}

static gboolean
sit_sort_list_model_sort_cb (gpointer data)
{
  SitSortListModel *self = data;
  guint pos, n_items;

  if (sit_sort_list_model_sort_step (self, FALSE, &pos, &n_items))
    {
      if (n_items)
        g_list_model_items_changed (G_LIST_MODEL (self), pos, n_items, n_items);
      if (self->job)
        {
          self->sort_cb = 0;
          return G_SOURCE_REMOVE;
        }
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_PENDING]);
      return G_SOURCE_CONTINUE;
    }

  sit_sort_list_model_stop_sorting (self, NULL);
  return G_SOURCE_REMOVE;
}

static int
sort_func (gconstpointer a,
           gconstpointer b,
           gpointer      data)
{
  gpointer *sa = (gpointer *) a;
  gpointer *sb = (gpointer *) b;
  int result;

  result = sit_sort_keys_compare (data, *sa, *sb);
  if (result)
    return result;

  return *sa < *sb ? -1 : 1;
}

static gboolean
sit_sort_list_model_start_sorting (SitSortListModel *self,
                                   gsize            *runs)
{
  g_assert (self->sort_cb == 0);

  sit_tim_sort_init (&self->sort,
                     self->positions,
                     self->n_items,
                     sizeof (gpointer),
                     sort_func,
                     self->sort_keys);
  if (runs)
    sit_tim_sort_set_runs (&self->sort, runs);
  if (self->incremental)
    sit_tim_sort_set_max_merge_size (&self->sort, SIT_SORT_MAX_MERGE_SIZE);

  if (!self->incremental)
    return FALSE;

  self->sort_cb = g_idle_add (sit_sort_list_model_sort_cb, self);
  sit_source_set_static_name_by_id (self->sort_cb, "[sit] sit_sort_list_model_sort_cb");
  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_PENDING]);
  return TRUE;
}

static void
sit_sort_list_model_finish_sorting (SitSortListModel *self,
                                    guint            *pos,
                                    guint            *n_items)
{
  sit_sort_list_model_cancel_job (self);
  sit_tim_sort_set_max_merge_size (&self->sort, 0);

  sit_sort_list_model_sort_step (self, TRUE, pos, n_items);
  sit_tim_sort_finish (&self->sort);

  sit_sort_list_model_stop_sorting (self, NULL);
}

static void
sit_sort_list_model_clear_sort_keys (SitSortListModel *self,
                                     guint             position,
                                     guint             n_items)
{
  SitBitsetIter iter;
  SitBitset *clear;
  guint pos;

  if (!sit_sort_keys_needs_clear_key (self->sort_keys))
    return;

  clear = sit_bitset_new_range (position, n_items);
  sit_bitset_subtract (clear, self->missing_keys);

  for (sit_bitset_iter_init_first (&iter, clear, &pos);
       sit_bitset_iter_is_valid (&iter);
       sit_bitset_iter_next (&iter, &pos))
    {
      sit_sort_keys_clear_key (self->sort_keys, key_from_pos (self, pos));
    }

  sit_bitset_unref (clear);
}

static void
sit_sort_list_model_clear_keys (SitSortListModel *self)
{
  sit_sort_list_model_clear_sort_keys (self, 0, self->n_items);

  g_clear_pointer (&self->missing_keys, sit_bitset_unref);
  g_clear_pointer (&self->keys, g_free);
  g_clear_pointer (&self->sort_keys, sit_sort_keys_unref);
  g_clear_pointer (&self->section_sort_keys, sit_sort_keys_unref);
  self->key_size = 0;
}

static void
sit_sort_list_model_clear_items (SitSortListModel *self,
                                 guint            *pos,
                                 guint            *n_items)
{
  sit_sort_list_model_stop_sorting (self, NULL);

  if (self->sort_keys == NULL)
    {
      if (pos || n_items)
        *pos = *n_items = 0;
      return;
    }

  if (pos || n_items)
    {
      guint start, end;

      for (start = 0; start < self->n_items; start++)
        {
          if (pos_from_key (self, self->positions[start]) != + start)
            break;
        }
      for (end = self->n_items; end > start; end--)
        {
          if (pos_from_key (self, self->positions[end - 1]) != end - 1)
            break;
        }

      *n_items = end - start;
      if (*n_items == 0)
        *pos = 0;
      else
        *pos = start;
    }

  g_clear_pointer (&self->positions, g_free);

  sit_sort_list_model_clear_keys (self);
} 

static gboolean
sit_sort_list_model_should_sort (SitSortListModel *self)
{
  return self->real_sorter != NULL &&
         self->model != NULL &&
         sit_sorter_get_order (self->real_sorter) != SIT_SORTER_ORDER_NONE;
}

static void
sit_sort_list_model_create_keys (SitSortListModel *self)
{
  g_assert (self->keys == NULL);
  g_assert (self->sort_keys == NULL);
  g_assert (self->section_sort_keys == NULL);
  g_assert (self->key_size == 0);

  self->sort_keys = sit_sorter_get_keys (self->real_sorter);
  if (self->section_sorter)
    self->section_sort_keys = sit_sorter_get_keys (self->section_sorter);
  self->key_size = SIT_SORT_KEYS_ALIGN (sit_sort_keys_get_key_size (self->sort_keys),
                                        sit_sort_keys_get_key_align (self->sort_keys));
  self->keys = g_malloc_n (self->n_items, self->key_size);
  self->missing_keys = sit_bitset_new_range (0, self->n_items);
}

static void
sit_sort_list_model_create_items (SitSortListModel *self)
{
  guint i;

  if (!sit_sort_list_model_should_sort (self))
    return;

  g_assert (self->sort_keys == NULL);

  self->positions = g_new (gpointer, self->n_items);

  sit_sort_list_model_create_keys (self);

  for (i = 0; i < self->n_items; i++)
    self->positions[i] = key_from_pos (self, i);
}

/* This realloc()s the arrays but does not set the added values. */
static void
sit_sort_list_model_update_items (SitSortListModel *self,
                                  gsize             runs[SIT_TIM_SORT_MAX_PENDING + 1],
                                  guint             position,
                                  guint             removed,
                                  guint             added,
                                  guint            *unmodified_start,
                                  guint            *unmodified_end)
{
  guint i, n_items, valid;
  guint run_index, valid_run, valid_run_end, run_end;
  guint start, end;
  gpointer *old_keys;

  n_items = self->n_items;
  start = n_items;
  end = n_items;
  
  /* first, move the keys over */
  old_keys = self->keys;
  sit_sort_list_model_clear_sort_keys (self, position, removed);

  if (removed > added)
    {
      memmove (key_from_pos (self, position + added),
               key_from_pos (self, position + removed),
               self->key_size * (n_items - position - removed));
      self->keys = g_realloc_n (self->keys, n_items - removed + added, self->key_size);
    }
  else if (removed < added)
    {
      self->keys = g_realloc_n (self->keys, n_items - removed + added, self->key_size);
      memmove (key_from_pos (self, position + added),
               key_from_pos (self, position + removed),
               self->key_size * (n_items - position - removed));
    }

  /* then, update the positions */
  valid = 0;
  valid_run = 0;
  valid_run_end = 0;
  run_index = 0;
  run_end = 0;
  for (i = 0; i < n_items;)
    {
      if (runs[run_index] == 0)
        {
          run_end = n_items;
          valid_run_end = G_MAXUINT;
        }
      else
        {
          run_end += runs[run_index++];
        }

      for (; i < run_end; i++)
        {
          guint pos = ((char *) self->positions[i] - (char *) old_keys) / self->key_size;

          if (pos >= position + removed)
            pos = pos - removed + added;
          else if (pos >= position)
            { 
              start = MIN (start, valid);
              end = n_items - i - 1;
              continue;
            }

          self->positions[valid] = key_from_pos (self, pos);
          valid++;
        }

      if (valid_run_end < valid)
        {
          runs[valid_run++] = valid - valid_run_end;
          valid_run_end = valid;
        }
    }
  g_assert (i == n_items);
  g_assert (valid == n_items - removed);
  runs[valid_run] = 0;

  self->positions = g_renew (gpointer, self->positions, n_items - removed + added);

  if (self->missing_keys)
    {
      sit_bitset_splice (self->missing_keys, position, removed, added);
      sit_bitset_add_range (self->missing_keys, position, added);
    }

  self->n_items = n_items - removed + added;

  for (i = 0; i < added; i++)
    {
      self->positions[self->n_items - added + i] = key_from_pos (self, position + i);
    }

  *unmodified_start = start;
  *unmodified_end = end;
}

static void
sit_sort_list_model_items_changed_cb (GListModel       *model,
                                      guint             position,
                                      guint             removed,
                                      guint             added,
                                      SitSortListModel *self)
{
  gsize runs[SIT_TIM_SORT_MAX_PENDING + 1];
  guint i, n_items, start, end;
  gboolean was_sorting;

  if (removed == 0 && added == 0)
    return;

  if (!sit_sort_list_model_should_sort (self))
    {
      self->n_items = self->n_items - removed + added;
      g_list_model_items_changed (G_LIST_MODEL (self), position, removed, added);
      if (removed != added)
        g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_N_ITEMS]);
      return;
    }

  was_sorting = sit_sort_list_model_is_sorting (self);
  sit_sort_list_model_stop_sorting (self, runs);

  sit_sort_list_model_update_items (self, runs, position, removed, added, &start, &end);

  if (added > 0)
    {
      if (sit_sort_list_model_start_sorting (self, runs))
        {
          end = 0;
        }
      else
        {
          guint pos, n;
          sit_sort_list_model_finish_sorting (self, &pos, &n);
          if (n)
            start = MIN (start, pos);
          /* find first item that was added */
          for (i = 0; i < end; i++)
            {
              pos = pos_from_key (self, self->positions[self->n_items - i - 1]);
              if (pos >= position && pos < position + added)
                {
                  end = i;
                  break;
                }
            }
        }
    }
  else
    {
      if (was_sorting)
        sit_sort_list_model_start_sorting (self, runs);
    }

  n_items = self->n_items - start - end;
  g_list_model_items_changed (G_LIST_MODEL (self), start, n_items - added + removed, n_items);
  if (removed != added)
    g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_N_ITEMS]);
}

static void
sit_sort_list_model_set_property (GObject      *object,
                                  guint         prop_id,
                                  const GValue *value,
                                  GParamSpec   *pspec)
{
  SitSortListModel *self = SIT_SORT_LIST_MODEL (object);

  switch (prop_id)
    {
    case PROP_INCREMENTAL:
      sit_sort_list_model_set_incremental (self, g_value_get_boolean (value));
      break;

    case PROP_MODEL:
      sit_sort_list_model_set_model (self, g_value_get_object (value));
      break;

    case PROP_SECTION_SORTER:
      sit_sort_list_model_set_section_sorter (self, g_value_get_object (value));
      break;

    case PROP_SORTER:
      sit_sort_list_model_set_sorter (self, g_value_get_object (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void 
sit_sort_list_model_get_property (GObject     *object,
                                  guint        prop_id,
                                  GValue      *value,
                                  GParamSpec  *pspec)
{
  SitSortListModel *self = SIT_SORT_LIST_MODEL (object);

  switch (prop_id)
    {
    case PROP_INCREMENTAL:
      g_value_set_boolean (value, self->incremental);
      break;

    case PROP_ITEM_TYPE:
      g_value_set_gtype (value, sit_sort_list_model_get_item_type (G_LIST_MODEL (self)));
      break;

    case PROP_MODEL:
      g_value_set_object (value, self->model);
      break;

    case PROP_N_ITEMS:
      g_value_set_uint (value, sit_sort_list_model_get_n_items (G_LIST_MODEL (self)));
      break;

    case PROP_PENDING:
      g_value_set_uint (value, sit_sort_list_model_get_pending (self));
      break;

    case PROP_SECTION_SORTER:
      g_value_set_object (value, self->section_sorter);
      break;

    case PROP_SORTER:
      g_value_set_object (value, self->sorter);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_sort_list_model_sorter_changed (SitSorter        *sorter,
                                    int               change,
                                    SitSortListModel *self,
                                    gboolean          sections_changed)
{
  guint pos, n_items;

  if (sit_sort_list_model_should_sort (self))
    {
      sit_sort_list_model_stop_sorting (self, NULL);

      if (self->sort_keys == NULL)
        {
          sit_sort_list_model_create_items (self);
        }
      else
        {
          SitSortKeys *new_keys = sit_sorter_get_keys (sorter);

          if (!sit_sort_keys_is_compatible (new_keys, self->sort_keys))
            {
              char *old_keys = self->keys;
              gsize old_key_size = self->key_size;
              guint i;

              sit_sort_list_model_clear_keys (self);
              sit_sort_list_model_create_keys (self);

              for (i = 0; i < self->n_items; i++)
                self->positions[i] = key_from_pos (self, ((char *) self->positions[i] - old_keys) / old_key_size);

              sit_sort_keys_unref (new_keys);
            }
          else
            {
              sit_sort_keys_unref (self->sort_keys);
              self->sort_keys = new_keys;
            }
        }

      if (self->section_sorter)
        {
          sit_sort_keys_unref (self->section_sort_keys);
          self->section_sort_keys = sit_sorter_get_keys (self->section_sorter);
        }

      if (sit_sort_list_model_start_sorting (self, NULL))
        pos = n_items = 0;
      else
        sit_sort_list_model_finish_sorting (self, &pos, &n_items);
    }
  else
    {
      sit_sort_list_model_clear_items (self, &pos, &n_items);
    }

  if (sections_changed && self->n_items > 0)
    {
      if (n_items > 0)
        g_list_model_items_changed (G_LIST_MODEL (self), 0, self->n_items, self->n_items);
      else
        sit_section_model_sections_changed (SIT_SECTION_MODEL (self), 0, self->n_items);
    }
  else if (n_items > 0)
    {
      g_list_model_items_changed (G_LIST_MODEL (self), pos, n_items, n_items);
    }
}

static void
sit_sort_list_model_sorter_changed_cb (SitSorter        *sorter,
                                       int               change,
                                       SitSortListModel *self)
{
  sit_sort_list_model_sorter_changed (sorter, change, self, FALSE);
}

static void
sit_sort_list_model_clear_model (SitSortListModel *self)
{
  if (self->model == NULL)
    return;

  g_signal_handlers_disconnect_by_func (self->model, sit_sort_list_model_items_changed_cb, self);
  g_clear_object (&self->model);
  sit_sort_list_model_clear_items (self, NULL, NULL);
  self->n_items = 0;
}

static void
sit_sort_list_model_clear_real_sorter (SitSortListModel *self)
{
  if (self->real_sorter == NULL)
    return;

  g_signal_handlers_disconnect_by_func (self->real_sorter, sit_sort_list_model_sorter_changed_cb, self);
  g_clear_object (&self->real_sorter);
}

static void
sit_sort_list_model_ensure_real_sorter (SitSortListModel *self,
                                        gboolean          sections_changed)
{
  if (self->sorter)
    {
      if (self->section_sorter)
        {
          SitMultiSorter *multi;

          multi = sit_multi_sorter_new ();
          self->real_sorter = SIT_SORTER (multi);
          sit_multi_sorter_append (multi, g_object_ref (self->section_sorter));
          sit_multi_sorter_append (multi, g_object_ref (self->sorter));
        }
      else
        self->real_sorter = g_object_ref (self->sorter);
    }
  else
    {
      if (self->section_sorter)
        self->real_sorter = g_object_ref (self->section_sorter);
    }

  if (self->real_sorter)
    g_signal_connect (self->real_sorter, "changed", G_CALLBACK (sit_sort_list_model_sorter_changed_cb), self);

  sit_sort_list_model_sorter_changed (self->real_sorter, SIT_SORTER_CHANGE_DIFFERENT, self, sections_changed);
}

static void
sit_sort_list_model_dispose (GObject *object)
{
  SitSortListModel *self = SIT_SORT_LIST_MODEL (object);

  sit_sort_list_model_clear_model (self);
  sit_sort_list_model_clear_real_sorter (self);
  g_clear_object (&self->section_sorter);
  g_clear_object (&self->sorter);

  G_OBJECT_CLASS (sit_sort_list_model_parent_class)->dispose (object);
};

static void
sit_sort_list_model_class_init (SitSortListModelClass *class)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (class);

  gobject_class->set_property = sit_sort_list_model_set_property;
  gobject_class->get_property = sit_sort_list_model_get_property;
  gobject_class->dispose = sit_sort_list_model_dispose;

  /**
   * SitSortListModel:incremental:
   *
   * If the model should sort items incrementally.
   */
  properties[PROP_INCREMENTAL] =
      g_param_spec_boolean ("incremental", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitSortListModel:item-type:
   *
   * The type of items. See [method@Gio.ListModel.get_item_type].
   *
   * Since: 4.8
   **/
  properties[PROP_ITEM_TYPE] =
    g_param_spec_gtype ("item-type", NULL, NULL,
                        G_TYPE_OBJECT,
                        G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  /**
   * SitSortListModel:model:
   *
   * The model being sorted.
   */
  properties[PROP_MODEL] =
      g_param_spec_object ("model", NULL, NULL,
                           G_TYPE_LIST_MODEL,
                           SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitSortListModel:n-items:
   *
   * The number of items. See [method@Gio.ListModel.get_n_items].
   *
   * Since: 4.8
   **/
  properties[PROP_N_ITEMS] =
    g_param_spec_uint ("n-items", NULL, NULL,
                       0, G_MAXUINT, 0,
                       G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  /**
   * SitSortListModel:pending:
   *
   * Estimate of unsorted items remaining.
   */
  properties[PROP_PENDING] =
      g_param_spec_uint ("pending", NULL, NULL,
                         0, G_MAXUINT, 0,
                         SIT_PARAM_READABLE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitSortListModel:section-sorter:
   *
   * The section sorter for this model, if one is set.
   *
   * Since: 4.12
   */
  properties[PROP_SECTION_SORTER] =
      g_param_spec_object ("section-sorter", NULL, NULL,
                           SIT_TYPE_SORTER,
                           SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitSortListModel:sorter:
   *
   * The sorter for this model.
   */
  properties[PROP_SORTER] =
      g_param_spec_object ("sorter", NULL, NULL,
                            SIT_TYPE_SORTER,
                            SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (gobject_class, NUM_PROPERTIES, properties);
}

static void
sit_sort_list_model_init (SitSortListModel *self)
{
}

/**
 * sit_sort_list_model_new:
 * @model: (nullable) (transfer full): the model to sort
 * @sorter: (nullable) (transfer full): the `SitSorter` to sort @model with,
 *
 * Creates a new sort list model that uses the @sorter to sort @model.
 *
 * Returns: a new `SitSortListModel`
 */
SitSortListModel *
sit_sort_list_model_new (GListModel *model,
                         SitSorter  *sorter)
{
  SitSortListModel *result;

  g_return_val_if_fail (model == NULL || G_IS_LIST_MODEL (model), NULL);
  g_return_val_if_fail (sorter == NULL || SIT_IS_SORTER (sorter), NULL);

  result = g_object_new (SIT_TYPE_SORT_LIST_MODEL,
                         "model", model,
                         "sorter", sorter,
                         NULL);

  /* consume the references */
  g_clear_object (&model);
  g_clear_object (&sorter);

  return result;
}

/**
 * sit_sort_list_model_set_model:
 * @self: a `SitSortListModel`
 * @model: (nullable): The model to be sorted
 *
 * Sets the model to be sorted.
 *
 * The @model's item type must conform to the item type of @self.
 */
void
sit_sort_list_model_set_model (SitSortListModel *self,
                               GListModel       *model)
{
  guint removed;

  g_return_if_fail (SIT_IS_SORT_LIST_MODEL (self));
  g_return_if_fail (model == NULL || G_IS_LIST_MODEL (model));

  if (self->model == model)
    return;

  removed = g_list_model_get_n_items (G_LIST_MODEL (self));
  sit_sort_list_model_clear_model (self);

  if (model)
    {
      guint ignore1, ignore2;

      self->model = g_object_ref (model);
      self->n_items = g_list_model_get_n_items (model);
      g_signal_connect (model, "items-changed", G_CALLBACK (sit_sort_list_model_items_changed_cb), self);

      if (sit_sort_list_model_should_sort (self))
        {
          sit_sort_list_model_create_items (self);
          if (!sit_sort_list_model_start_sorting (self, NULL))
            sit_sort_list_model_finish_sorting (self, &ignore1, &ignore2);
        }
    }
  
  if (removed > 0 || self->n_items > 0)
    g_list_model_items_changed (G_LIST_MODEL (self), 0, removed, self->n_items);
  if (removed != self->n_items)
    g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_N_ITEMS]);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_MODEL]);
}

/**
 * sit_sort_list_model_get_model:
 * @self: a `SitSortListModel`
 *
 * Gets the model currently sorted or %NULL if none.
 *
 * Returns: (nullable) (transfer none): The model that gets sorted
 */
GListModel *
sit_sort_list_model_get_model (SitSortListModel *self)
{
  g_return_val_if_fail (SIT_IS_SORT_LIST_MODEL (self), NULL);

  return self->model;
}

/**
 * sit_sort_list_model_set_sorter:
 * @self: a `SitSortListModel`
 * @sorter: (nullable): the `SitSorter` to sort @model with
 *
 * Sets a new sorter on @self.
 */
void
sit_sort_list_model_set_sorter (SitSortListModel *self,
                                SitSorter        *sorter)
{
  g_return_if_fail (SIT_IS_SORT_LIST_MODEL (self));
  g_return_if_fail (sorter == NULL || SIT_IS_SORTER (sorter));

  if (self->sorter == sorter)
    return;

  sit_sort_list_model_clear_real_sorter (self);
  g_set_object (&self->sorter, sorter);
  sit_sort_list_model_ensure_real_sorter (self, FALSE);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_SORTER]);
}

/**
 * sit_sort_list_model_get_sorter:
 * @self: a `SitSortListModel`
 *
 * Gets the sorter that is used to sort @self.
 *
 * Returns: (nullable) (transfer none): the sorter of #self
 */
SitSorter *
sit_sort_list_model_get_sorter (SitSortListModel *self)
{
  g_return_val_if_fail (SIT_IS_SORT_LIST_MODEL (self), NULL);

  return self->sorter;
}

/**
 * sit_sort_list_model_set_section_sorter:
 * @self: a `SitSortListModel`
 * @sorter: (nullable): the `SitSorter` to sort @model with
 *
 * Sets a new section sorter on @self.
 *
 * Since: 4.12
 */
void
sit_sort_list_model_set_section_sorter (SitSortListModel *self,
                                        SitSorter        *sorter)
{
  g_return_if_fail (SIT_IS_SORT_LIST_MODEL (self));
  g_return_if_fail (sorter == NULL || SIT_IS_SORTER (sorter));

  if (self->section_sorter == sorter)
    return;

  sit_sort_list_model_clear_real_sorter (self);
  g_set_object (&self->section_sorter, sorter);
  sit_sort_list_model_ensure_real_sorter (self, TRUE);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_SECTION_SORTER]);
}

/**
 * sit_sort_list_model_get_section_sorter:
 * @self: a `SitSortListModel`
 *
 * Gets the section sorter that is used to sort items of @self into
 * sections.
 *
 * Returns: (nullable) (transfer none): the sorter of #self
 *
 * Since: 4.12
 */
SitSorter *
sit_sort_list_model_get_section_sorter (SitSortListModel *self)
{
  g_return_val_if_fail (SIT_IS_SORT_LIST_MODEL (self), NULL);

  return self->section_sorter;
}

/**
 * sit_sort_list_model_set_incremental:
 * @self: a `SitSortListModel`
 * @incremental: %TRUE to sort incrementally
 *
 * Sets the sort model to do an incremental sort.
 *
 * When incremental sorting is enabled, the `SitSortListModel` will not do
 * a complete sort immediately, but will instead queue an idle handler that
 * incrementally sorts the items towards their correct position. This of
 * course means that items do not instantly appear in the right place. It
 * also means that the total sorting time is a lot slower.
 *
 * When your filter blocks the UI while sorting, you might consider
 * turning this on. Depending on your model and sorters, this may become
 * interesting around 10,000 to 100,000 items.
 *
 * By default, incremental sorting is disabled.
 *
 * See [method@Sit.SortListModel.get_pending] for progress information
 * about an ongoing incremental sorting operation.
 */
void
sit_sort_list_model_set_incremental (SitSortListModel *self,
                                     gboolean          incremental)
{
  g_return_if_fail (SIT_IS_SORT_LIST_MODEL (self));

  if (self->incremental == incremental)
    return;

  self->incremental = incremental;

  if (!incremental && sit_sort_list_model_is_sorting (self))
    {
      guint pos, n_items;

      sit_sort_list_model_finish_sorting (self, &pos, &n_items);
      if (n_items)
        g_list_model_items_changed (G_LIST_MODEL (self), pos, n_items, n_items);
    }

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_INCREMENTAL]);
}

/**
 * sit_sort_list_model_get_incremental:
 * @self: a `SitSortListModel`
 *
 * Returns whether incremental sorting is enabled.
 *
 * See [method@Sit.SortListModel.set_incremental].
 *
 * Returns: %TRUE if incremental sorting is enabled
 */
gboolean
sit_sort_list_model_get_incremental (SitSortListModel *self)
{
  g_return_val_if_fail (SIT_IS_SORT_LIST_MODEL (self), FALSE);

  return self->incremental;
}

/**
 * sit_sort_list_model_get_pending:
 * @self: a `SitSortListModel`
 *
 * Estimates progress of an ongoing sorting operation.
 *
 * The estimate is the number of items that would still need to be
 * sorted to finish the sorting operation if this was a linear
 * algorithm. So this number is not related to how many items are
 * already correctly sorted.
 *
 * If you want to estimate the progress, you can use code like this:
 * ```c
 * pending = sit_sort_list_model_get_pending (self);
 * model = sit_sort_list_model_get_model (self);
 * progress = 1.0 - pending / (double) MAX (1, g_list_model_get_n_items (model));
 * ```
 *
 * If no sort operation is ongoing - in particular when
 * [property@Sit.SortListModel:incremental] is %FALSE - this
 * function returns 0.
 *
 * Returns: a progress estimate of remaining items to sort
 */
guint
sit_sort_list_model_get_pending (SitSortListModel *self)
{
  g_return_val_if_fail (SIT_IS_SORT_LIST_MODEL (self), FALSE);

  if (!sit_sort_list_model_is_sorting (self))
    return 0;

  /* We do a random guess that 50% of time is spent generating keys
   * and the other 50% is spent actually sorting.
   *
   * This is of course massively wrong, but it depends on the sorter
   * in use, and estimating this correctly is hard, so this will have
   * to be good enough.
   */
  if (!sit_bitset_is_empty (self->missing_keys))
    {
      return (self->n_items + sit_bitset_get_size (self->missing_keys)) / 2;
    }
  else
    {
      return (self->n_items - sit_tim_sort_get_progress (&self->sort)) / 2;
    }
}

