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

#include "sitfilterlistmodel.h"

#include "sitbitset.h"
#include "sitfilterprivate.h"
#include "sitprivate.h"
#include "sitsectionmodelprivate.h"
#include "sitstringfilterprivate.h"
#include "sit/display/sitschedulerprivate.h"

/**
 * SitFilterListModel:
 *
 * A list model that filters the elements of another model.
 *
 * It hides some elements from the underlying model according to
 * criteria given by a `SitFilter`.
 *
 * The model can be set up to do incremental filtering, so that
 * filtering long lists doesn't block the UI. See
 * [method@Sit.FilterListModel.set_incremental] for details.
 *
 * `SitFilterListModel` passes through sections from the underlying model.
 */

enum {
  PROP_0,
  PROP_FILTER,
  PROP_INCREMENTAL,
  PROP_ITEM_TYPE,
  PROP_MODEL,
  PROP_N_ITEMS,
  PROP_PENDING,
  PROP_WATCH_ITEMS,
  NUM_PROPERTIES
};

typedef struct _WatchData
{
  SitFilter *filter;
  gpointer watch;
} WatchData;

struct _SitFilterListModel
{
  GObject parent_instance;

  GListModel *model;
  SitFilter *filter;
  SitFilterMatch strictness;
  gboolean incremental;
  gboolean watch_items;

  GSequence *watches; /* NULL if watch_items == FALSE */
  SitBitset *watched_items; /* NULL if watch_items == FALSE */

  SitBitset *matches; /* NULL if strictness != SIT_FILTER_MATCH_SOME */
  SitBitset *pending; /* not yet filtered items or NULL if all filtered */
  guint pending_cb; /* idle callback handle */
};

struct _SitFilterListModelClass
{
  GObjectClass parent_class;
};

static GParamSpec *properties[NUM_PROPERTIES] = { NULL, };

static void
watch_data_free (gpointer data)
{
  WatchData *self = (WatchData *) data;

  if (self->watch)
    sit_filter_unwatch (self->filter, g_steal_pointer (&self->watch));

  g_free (self);
}

static WatchData *
watch_data_new (SitFilter *filter,
                gpointer   watch)
{
  WatchData *self = g_new0 (WatchData, 1);
  self->filter = filter;
  self->watch = watch;
  return g_steal_pointer (&self);
}

static GType
sit_filter_list_model_get_item_type (GListModel *list)
{
  return G_TYPE_OBJECT;
}

static guint
sit_filter_list_model_get_n_items (GListModel *list)
{
  SitFilterListModel *self = SIT_FILTER_LIST_MODEL (list);

  switch (self->strictness)
    {
    case SIT_FILTER_MATCH_NONE:
      return 0;

    case SIT_FILTER_MATCH_ALL:
      return g_list_model_get_n_items (self->model);

    case SIT_FILTER_MATCH_SOME:
      return sit_bitset_get_size (self->matches);

    default:
      g_assert_not_reached ();
      return 0;
    }
}

static gpointer
sit_filter_list_model_get_item (GListModel *list,
                                guint       position)
{
  SitFilterListModel *self = SIT_FILTER_LIST_MODEL (list);
  guint unfiltered;

  switch (self->strictness)
    {
    case SIT_FILTER_MATCH_NONE:
      return NULL;

    case SIT_FILTER_MATCH_ALL:
      unfiltered = position;
      break;

    case SIT_FILTER_MATCH_SOME:
      unfiltered = sit_bitset_get_nth (self->matches, position);
      if (unfiltered == 0 && position >= sit_bitset_get_size (self->matches))
        return NULL;
      break;

    default:
      g_assert_not_reached ();
    }

  return g_list_model_get_item (self->model, unfiltered);
}

static void
sit_filter_list_model_model_init (GListModelInterface *iface)
{
  iface->get_item_type = sit_filter_list_model_get_item_type;
  iface->get_n_items = sit_filter_list_model_get_n_items;
  iface->get_item = sit_filter_list_model_get_item;
}

static void
sit_filter_list_model_get_section (SitSectionModel *model,
                                   guint            position,
                                   guint           *out_start,
                                   guint           *out_end)
{
  SitFilterListModel *self = SIT_FILTER_LIST_MODEL (model);
  guint n_items;
  guint pos, start, end;

  switch (self->strictness)
    {
    case SIT_FILTER_MATCH_NONE:
      *out_start = 0;
      *out_end = G_MAXUINT;
      return;

    case SIT_FILTER_MATCH_ALL:
      sit_list_model_get_section (self->model, position, out_start, out_end);
      return;

    case SIT_FILTER_MATCH_SOME:
      n_items = sit_bitset_get_size (self->matches);
      if (position >= n_items)
        {
          *out_start = n_items;
          *out_end = G_MAXUINT;
          return;
        }
      if (!SIT_IS_SECTION_MODEL (self->model))
        {
          *out_start = 0;
          *out_end = n_items;
          return;
        }
      break;

    default:
      g_assert_not_reached ();
    }

  /* if we get here, we have a section model, and are MATCH_SOME */

  pos = sit_bitset_get_nth (self->matches, position);
  sit_section_model_get_section (SIT_SECTION_MODEL (self->model), pos, &start, &end);
  if (start == 0)
    *out_start = 0;
  else
    *out_start = sit_bitset_get_size_in_range (self->matches, 0, start - 1);
  *out_end = *out_start + sit_bitset_get_size_in_range (self->matches, start, end - 1);
}

static void
sit_filter_list_model_sections_changed_cb (SitSectionModel *model,
                                           unsigned int     position,
                                           unsigned int     n_items,
                                           gpointer         user_data)
{
  SitFilterListModel *self = SIT_FILTER_LIST_MODEL (user_data);
  unsigned int start, end;

  switch (self->strictness)
    {
    case SIT_FILTER_MATCH_NONE:
      return;

    case SIT_FILTER_MATCH_ALL:
      sit_section_model_sections_changed (SIT_SECTION_MODEL (self), position, n_items);
      break;

    case SIT_FILTER_MATCH_SOME:
      if (position > 0)
        start = sit_bitset_get_size_in_range (self->matches, 0, position - 1);
      else
        start = 0;
      end = sit_bitset_get_size_in_range (self->matches, 0, position + n_items - 1);
      if (end - start > 0)
        sit_section_model_sections_changed (SIT_SECTION_MODEL (self), start, end - start);
      break;

    default:
      g_assert_not_reached ();
    }
}

static void
sit_filter_list_model_section_model_init (SitSectionModelInterface *iface)
{
  iface->get_section = sit_filter_list_model_get_section;
}

G_DEFINE_TYPE_WITH_CODE (SitFilterListModel, sit_filter_list_model, G_TYPE_OBJECT,
                         G_IMPLEMENT_INTERFACE (G_TYPE_LIST_MODEL, sit_filter_list_model_model_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_SECTION_MODEL, sit_filter_list_model_section_model_init))

static gboolean
sit_filter_list_model_run_filter_on_item (SitFilterListModel *self,
                                          gpointer            item)
{
  /* all other cases should have been optimized away */
  g_assert (self->strictness == SIT_FILTER_MATCH_SOME);

  return sit_filter_match (self->filter, item);
}

static void
sit_filter_list_model_emit_items_changed_for_changes (SitFilterListModel *self,
                                                      SitBitset          *old)
{
  SitBitset *changes;

  changes = sit_bitset_copy (self->matches);
  sit_bitset_difference (changes, old);
  if (!sit_bitset_is_empty (changes))
    {
      guint min, max, removed, added;

      min = sit_bitset_get_minimum (changes);
      max = sit_bitset_get_maximum (changes);
      removed = sit_bitset_get_size_in_range (old, min, max);
      added = sit_bitset_get_size_in_range (self->matches, min, max);
      g_list_model_items_changed (G_LIST_MODEL (self),
                                  min > 0 ? sit_bitset_get_size_in_range (self->matches, 0, min - 1) : 0,
                                  removed,
                                  added);
      if (removed != added)
        g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_N_ITEMS]);
    }
  sit_bitset_unref (changes);
  sit_bitset_unref (old);
}

static void sit_filter_list_model_start_filtering (SitFilterListModel *self,
                                                   SitBitset          *items);

static void
item_changed_cb (gpointer item,
                 gpointer user_data)
{
  SitFilterListModel *self = (SitFilterListModel *) user_data;
  SitBitset *item_to_refilter = NULL;
  unsigned int position = SIT_INVALID_LIST_POSITION;
  unsigned int n_items;
  gboolean was_filtered;
  gboolean is_filtered;

  g_assert (SIT_IS_FILTER_LIST_MODEL (self));
  g_assert (G_IS_LIST_MODEL (self->model));
  g_assert (SIT_IS_FILTER (self->filter));

  item_to_refilter = sit_bitset_new_empty ();
  n_items = g_list_model_get_n_items (self->model);

  for (position = 0; position < n_items; position++)
    {
      gpointer aux = g_list_model_get_item (self->model, position);

      if (aux == item)
        {
          sit_bitset_add (item_to_refilter, position);
          g_clear_object (&aux);
          break;
        }

      g_clear_object (&aux);
    }

  g_assert (!sit_bitset_is_empty (item_to_refilter));
  g_assert (position != SIT_INVALID_LIST_POSITION);

  was_filtered = sit_bitset_contains (self->matches, position);

  sit_filter_list_model_start_filtering (self, g_steal_pointer (&item_to_refilter));

  is_filtered = sit_bitset_contains (self->matches, position);
  if (was_filtered != is_filtered)
    {
      g_list_model_items_changed (G_LIST_MODEL (self),
                                  position > 0 ? sit_bitset_get_size_in_range (self->matches, 0, position - 1) : 0,
                                  is_filtered ? 0 : 1,
                                  is_filtered ? 1 : 0);

      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_N_ITEMS]);
    }
}

#define PARALLEL_MIN 2048
#define PARALLEL_CHUNK 1024

typedef struct
{
  SitStringFilter *filter;
  char **strings;
  guint8 *matched;
  guint n;
} FilterPass;

static void
filter_chunk_cb (guint    index,
                 gpointer data)
{
  FilterPass *pass = data;
  guint end = MIN (pass->n, (index + 1) * PARALLEL_CHUNK);

  for (guint i = index * PARALLEL_CHUNK; i < end; i++)
    pass->matched[i] = pass->strings[i] != NULL &&
                       sit_string_filter_match_string (pass->filter, pass->strings[i]);
}

static gboolean
sit_filter_list_model_run_filter_parallel (SitFilterListModel *self,
                                           guint               n_steps)
{
  SitBitsetIter iter;
  FilterPass pass;
  guint *positions;
  guint pos, n;
  gboolean more;

  if (!SIT_IS_STRING_FILTER (self->filter) ||
      self->watch_items ||
      MIN (n_steps, sit_bitset_get_size (self->pending)) < PARALLEL_MIN ||
      !sit_scheduler_enabled ())
    return FALSE;

  n = MIN (n_steps, sit_bitset_get_size (self->pending));
  positions = g_new (guint, n);
  pass.filter = SIT_STRING_FILTER (self->filter);
  pass.strings = g_new (char *, n);
  pass.matched = g_new (guint8, n);
  pass.n = n;

  more = sit_bitset_iter_init_first (&iter, self->pending, &pos);
  for (guint i = 0; i < n && more; i++, more = sit_bitset_iter_next (&iter, &pos))
    {
      gpointer item = g_list_model_get_item (self->model, pos);

      positions[i] = pos;
      pass.strings[i] = sit_string_filter_evaluate (pass.filter, item);
      g_clear_object (&item);
    }

  sit_scheduler_parallel (SIT_JOB_INTERACTIVE, (n + PARALLEL_CHUNK - 1) / PARALLEL_CHUNK,
                          filter_chunk_cb, &pass);

  for (guint i = 0; i < n; i++)
    {
      if (pass.matched[i])
        sit_bitset_add (self->matches, positions[i]);
      else
        sit_bitset_remove (self->matches, positions[i]);
      g_free (pass.strings[i]);
    }

  if (more)
    sit_bitset_remove_range_closed (self->pending, 0, pos - 1);
  else
    g_clear_pointer (&self->pending, sit_bitset_unref);

  g_free (positions);
  g_free (pass.strings);
  g_free (pass.matched);

  return TRUE;
}

static void
sit_filter_list_model_run_filter (SitFilterListModel *self,
                                  guint               n_steps)
{
  SitBitsetIter iter;
  guint i, pos;
  gboolean more;

  g_return_if_fail (SIT_IS_FILTER_LIST_MODEL (self));

  if (self->pending == NULL)
    return;

  if (sit_filter_list_model_run_filter_parallel (self, n_steps))
    return;

  for (i = 0, more = sit_bitset_iter_init_first (&iter, self->pending, &pos);
       i < n_steps && more;
       i++, more = sit_bitset_iter_next (&iter, &pos))
    {
      gpointer item = g_list_model_get_item (self->model, pos);

      if (sit_filter_list_model_run_filter_on_item (self, item))
        sit_bitset_add (self->matches, pos);
      else
        sit_bitset_remove (self->matches, pos);

      if (self->watch_items && !sit_bitset_contains (self->watched_items, pos))
        {
          gpointer watch;

          watch = sit_filter_watch (self->filter, item, item_changed_cb, self, NULL);
          g_sequence_insert_before (g_sequence_get_iter_at_pos (self->watches, pos),
                                    watch_data_new (self->filter, watch));

          sit_bitset_add (self->watched_items, pos);
        }

      g_clear_object (&item);
    }

  if (more)
    sit_bitset_remove_range_closed (self->pending, 0, pos - 1);
  else
    g_clear_pointer (&self->pending, sit_bitset_unref);
}

static void
sit_filter_list_model_stop_filtering (SitFilterListModel *self)
{
  gboolean notify_pending = self->pending != NULL;

  g_clear_pointer (&self->pending, sit_bitset_unref);
  g_clear_handle_id (&self->pending_cb, g_source_remove);

  if (notify_pending)
    g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_PENDING]);
}

static void
setup_all_watches (SitFilterListModel *self)
{
  unsigned int n_items;

  if (self->filter == NULL || self->model == NULL)
    return;

  n_items = g_list_model_get_n_items (self->model);

  for (size_t i = 0; i < n_items; i++)
    {
      gpointer item = g_list_model_get_item (self->model, i);
      gpointer watch = sit_filter_watch (self->filter, item, item_changed_cb, self, NULL);

      g_sequence_append (self->watches, watch_data_new (self->filter, watch));

      g_clear_object (&item);
    }

  sit_bitset_add_range (self->watched_items, 0, n_items);
}

static gboolean
sit_filter_list_model_run_filter_cb (gpointer data)
{
  SitFilterListModel *self = data;
  SitBitset *old;

  old = sit_bitset_copy (self->matches);
  sit_filter_list_model_run_filter (self, 512);

  if (self->pending == NULL)
    sit_filter_list_model_stop_filtering (self);

  sit_filter_list_model_emit_items_changed_for_changes (self, old);
  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_PENDING]);

  return G_SOURCE_CONTINUE;
}

/* NB: bitset is (transfer full) */
static void
sit_filter_list_model_start_filtering (SitFilterListModel *self,
                                       SitBitset          *items)
{
  if (self->pending)
    {
      sit_bitset_union (self->pending, items);
      sit_bitset_unref (items);
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_PENDING]);
      return;
    }

  if (sit_bitset_is_empty (items))
    {
      sit_bitset_unref (items);
      return;
    }

  self->pending = items;

  if (!self->incremental)
    {
      sit_filter_list_model_run_filter (self, G_MAXUINT);
      g_assert (self->pending == NULL);
      return;
    }

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_PENDING]);
  g_assert (self->pending_cb == 0);
  self->pending_cb = g_idle_add (sit_filter_list_model_run_filter_cb, self);
  sit_source_set_static_name_by_id (self->pending_cb, "[sit] sit_filter_list_model_run_filter_cb");
}

static void
sit_filter_list_model_items_changed_cb (GListModel         *model,
                                        guint               position,
                                        guint               removed,
                                        guint               added,
                                        SitFilterListModel *self)
{
  guint filter_removed, filter_added;

  switch (self->strictness)
    {
    case SIT_FILTER_MATCH_NONE:
      return;

    case SIT_FILTER_MATCH_ALL:
      g_list_model_items_changed (G_LIST_MODEL (self), position, removed, added);
      if (removed != added)
        g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_N_ITEMS]);
      return;

    case SIT_FILTER_MATCH_SOME:
      break;

    default:
      g_assert_not_reached ();
    }

  if (removed > 0)
    filter_removed = sit_bitset_get_size_in_range (self->matches, position, position + removed - 1);
  else
    filter_removed = 0;

  sit_bitset_splice (self->matches, position, removed, added);
  if (self->pending)
    sit_bitset_splice (self->pending, position, removed, added);

  if (self->watch_items)
    {
      GSequenceIter *start = g_sequence_get_iter_at_pos (self->watches, position);
      g_sequence_remove_range (start, g_sequence_iter_move (start, removed));
      sit_bitset_splice (self->watched_items, position, removed, added);
    }

  if (added > 0)
    {
      sit_filter_list_model_start_filtering (self, sit_bitset_new_range (position, added));
      filter_added = sit_bitset_get_size_in_range (self->matches, position, position + added - 1);
    }
  else
    filter_added = 0;

  if (filter_removed > 0 || filter_added > 0)
    g_list_model_items_changed (G_LIST_MODEL (self),
                                position > 0 ? sit_bitset_get_size_in_range (self->matches, 0, position - 1) : 0,
                                filter_removed, filter_added);
  if (filter_removed != filter_added)
    g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_N_ITEMS]);
}

static void
sit_filter_list_model_set_property (GObject      *object,
                                    guint         prop_id,
                                    const GValue *value,
                                    GParamSpec   *pspec)
{
  SitFilterListModel *self = SIT_FILTER_LIST_MODEL (object);

  switch (prop_id)
    {
    case PROP_FILTER:
      sit_filter_list_model_set_filter (self, g_value_get_object (value));
      break;

    case PROP_INCREMENTAL:
      sit_filter_list_model_set_incremental (self, g_value_get_boolean (value));
      break;

    case PROP_MODEL:
      sit_filter_list_model_set_model (self, g_value_get_object (value));
      break;

    case PROP_WATCH_ITEMS:
      sit_filter_list_model_set_watch_items (self, g_value_get_boolean (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_filter_list_model_get_property (GObject     *object,
                                    guint        prop_id,
                                    GValue      *value,
                                    GParamSpec  *pspec)
{
  SitFilterListModel *self = SIT_FILTER_LIST_MODEL (object);

  switch (prop_id)
    {
    case PROP_FILTER:
      g_value_set_object (value, self->filter);
      break;

    case PROP_INCREMENTAL:
      g_value_set_boolean (value, self->incremental);
      break;

    case PROP_ITEM_TYPE:
      g_value_set_gtype (value, sit_filter_list_model_get_item_type (G_LIST_MODEL (self)));
      break;

    case PROP_MODEL:
      g_value_set_object (value, self->model);
      break;

    case PROP_N_ITEMS:
      g_value_set_uint (value, sit_filter_list_model_get_n_items (G_LIST_MODEL (self)));
      break;

    case PROP_PENDING:
      g_value_set_uint (value, sit_filter_list_model_get_pending (self));
      break;

    case PROP_WATCH_ITEMS:
      g_value_set_boolean (value, sit_filter_list_model_get_watch_items (self));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static inline void
remove_all_watches (SitFilterListModel *self)
{
  if (self->watches && !g_sequence_is_empty (self->watches))
    g_sequence_remove_range (g_sequence_get_begin_iter (self->watches),
                             g_sequence_get_end_iter (self->watches));
  if (self->watched_items)
    sit_bitset_remove_all (self->watched_items);
}

static void
sit_filter_list_model_clear_model (SitFilterListModel *self)
{
  if (self->model == NULL)
    return;

  remove_all_watches (self);

  sit_filter_list_model_stop_filtering (self);
  g_signal_handlers_disconnect_by_func (self->model, sit_filter_list_model_items_changed_cb, self);
  g_signal_handlers_disconnect_by_func (self->model, sit_filter_list_model_sections_changed_cb, self);
  g_clear_object (&self->model);
  if (self->matches)
    sit_bitset_remove_all (self->matches);
}

static void
sit_filter_list_model_refilter (SitFilterListModel *self,
                                SitFilterChange     change)
{
  SitFilterMatch new_strictness;

  if (self->model == NULL)
    new_strictness = SIT_FILTER_MATCH_NONE;
  else if (self->filter == NULL)
    new_strictness = SIT_FILTER_MATCH_ALL;
  else
    new_strictness = sit_filter_get_strictness (self->filter);

  /* Item watches only make sense with SIT_FILTER_MATCH_SOME; drop
   * them for every other situation.
   */
  if (new_strictness != self->strictness && new_strictness != SIT_FILTER_MATCH_SOME)
    remove_all_watches (self);

  /* don't set self->strictness yet so get_n_items() and friends return old values */

  switch (new_strictness)
    {
    case SIT_FILTER_MATCH_NONE:
      {
        guint n_before = g_list_model_get_n_items (G_LIST_MODEL (self));
        g_clear_pointer (&self->matches, sit_bitset_unref);
        self->strictness = new_strictness;
        sit_filter_list_model_stop_filtering (self);
        if (n_before > 0)
          {
            g_list_model_items_changed (G_LIST_MODEL (self), 0, n_before, 0);
            g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_N_ITEMS]);
          }
      }
      break;

    case SIT_FILTER_MATCH_ALL:
      switch (self->strictness)
        {
        case SIT_FILTER_MATCH_NONE:
          {
            guint n_items;

            self->strictness = new_strictness;
            n_items = g_list_model_get_n_items (self->model);
            if (n_items > 0)
              {
                g_list_model_items_changed (G_LIST_MODEL (self), 0, 0, n_items);
                g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_N_ITEMS]);
              }
          }
          break;
        case SIT_FILTER_MATCH_ALL:
          self->strictness = new_strictness;
          break;
        default:
        case SIT_FILTER_MATCH_SOME:
          {
            guint n_before, n_after;

            sit_filter_list_model_stop_filtering (self);
            self->strictness = new_strictness;
            n_after = g_list_model_get_n_items (G_LIST_MODEL (self));
            n_before = sit_bitset_get_size (self->matches);
            if (n_before == n_after)
              {
                g_clear_pointer (&self->matches, sit_bitset_unref);
              }
            else
              {
                SitBitset *inverse;
                guint start, end;

                inverse = sit_bitset_new_range (0, n_after);
                sit_bitset_subtract (inverse, self->matches);
                /* otherwise all items would be visible */
                g_assert (!sit_bitset_is_empty (inverse));

                /* find first filtered */
                start = sit_bitset_get_minimum (inverse);
                end = n_after - sit_bitset_get_maximum (inverse) - 1;

                sit_bitset_unref (inverse);

                g_clear_pointer (&self->matches, sit_bitset_unref);
                g_list_model_items_changed (G_LIST_MODEL (self), start, n_before - end - start, n_after - end - start);
                g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_N_ITEMS]);
              }
          }
          break;
        }
      break;

    default:
      g_assert_not_reached ();
      break;

    case SIT_FILTER_MATCH_SOME:
      {
        SitBitset *old, *pending;

        if (self->matches == NULL)
          {
            if (self->strictness == SIT_FILTER_MATCH_ALL)
              old = sit_bitset_new_range (0, g_list_model_get_n_items (self->model));
            else
              old = sit_bitset_new_empty ();
          }
        else
          {
            old = self->matches;
          }
        self->strictness = new_strictness;
        switch (change)
          {
          default:
            g_assert_not_reached ();
            /* fall thru */
          case SIT_FILTER_CHANGE_DIFFERENT_REWATCH:
            remove_all_watches (self);
            G_GNUC_FALLTHROUGH;
          case SIT_FILTER_CHANGE_DIFFERENT:
            self->matches = sit_bitset_new_empty ();
            pending = sit_bitset_new_range (0, g_list_model_get_n_items (self->model));
            break;

          case SIT_FILTER_CHANGE_LESS_STRICT_REWATCH:
            remove_all_watches (self);
            G_GNUC_FALLTHROUGH;
          case SIT_FILTER_CHANGE_LESS_STRICT:
            self->matches = sit_bitset_copy (old);
            pending = sit_bitset_new_range (0, g_list_model_get_n_items (self->model));
            sit_bitset_subtract (pending, self->matches);
            break;

          case SIT_FILTER_CHANGE_MORE_STRICT_REWATCH:
            remove_all_watches (self);
            G_GNUC_FALLTHROUGH;
          case SIT_FILTER_CHANGE_MORE_STRICT:
            self->matches = sit_bitset_new_empty ();
            pending = sit_bitset_copy (old);
            break;
          }
        sit_filter_list_model_start_filtering (self, pending);

        sit_filter_list_model_emit_items_changed_for_changes (self, old);
      }
    }
}

static void
sit_filter_list_model_filter_changed_cb (SitFilter          *filter,
                                         SitFilterChange     change,
                                         SitFilterListModel *self)
{
  sit_filter_list_model_refilter (self, change);
}

static void
sit_filter_list_model_clear_filter (SitFilterListModel *self)
{
  if (self->filter == NULL)
    return;

  remove_all_watches (self);

  g_signal_handlers_disconnect_by_func (self->filter, sit_filter_list_model_filter_changed_cb, self);
  g_clear_object (&self->filter);
}

static void
sit_filter_list_model_dispose (GObject *object)
{
  SitFilterListModel *self = SIT_FILTER_LIST_MODEL (object);

  sit_filter_list_model_clear_model (self);
  sit_filter_list_model_clear_filter (self);
  g_clear_pointer (&self->matches, sit_bitset_unref);
  g_clear_pointer (&self->watched_items, sit_bitset_unref);
  g_clear_pointer (&self->watches, g_sequence_free);

  G_OBJECT_CLASS (sit_filter_list_model_parent_class)->dispose (object);
}

static void
sit_filter_list_model_class_init (SitFilterListModelClass *class)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (class);

  gobject_class->set_property = sit_filter_list_model_set_property;
  gobject_class->get_property = sit_filter_list_model_get_property;
  gobject_class->dispose = sit_filter_list_model_dispose;

  /**
   * SitFilterListModel:filter:
   *
   * The filter for this model.
   */
  properties[PROP_FILTER] =
      g_param_spec_object ("filter", NULL, NULL,
                           SIT_TYPE_FILTER,
                           SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitFilterListModel:incremental:
   *
   * If the model should filter items incrementally.
   */
  properties[PROP_INCREMENTAL] =
      g_param_spec_boolean ("incremental", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitFilterListModel:item-type:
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
   * SitFilterListModel:model:
   *
   * The model being filtered.
   */
  properties[PROP_MODEL] =
      g_param_spec_object ("model", NULL, NULL,
                           G_TYPE_LIST_MODEL,
                           SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitFilterListModel:n-items:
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
   * SitFilterListModel:pending:
   *
   * Number of items not yet filtered.
   */
  properties[PROP_PENDING] =
      g_param_spec_uint ("pending", NULL, NULL,
                         0, G_MAXUINT, 0,
                         SIT_PARAM_READABLE | G_PARAM_EXPLICIT_NOTIFY);


  /**
   * SitFilterListModel:watch-items:
   *
   * Monitor the list items for changes. It may impact performance.
   *
   * Since: 4.20
   */
  properties[PROP_WATCH_ITEMS] =
      g_param_spec_boolean ("watch-items", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (gobject_class, NUM_PROPERTIES, properties);
}

static void
sit_filter_list_model_init (SitFilterListModel *self)
{
  self->strictness = SIT_FILTER_MATCH_NONE;
}

/**
 * sit_filter_list_model_new:
 * @model: (nullable) (transfer full): the model to sort
 * @filter: (nullable) (transfer full): filter
 *
 * Creates a new `SitFilterListModel` that will filter @model using the given
 * @filter.
 *
 * Returns: a new `SitFilterListModel`
 **/
SitFilterListModel *
sit_filter_list_model_new (GListModel *model,
                           SitFilter  *filter)
{
  SitFilterListModel *result;

  g_return_val_if_fail (model == NULL || G_IS_LIST_MODEL (model), NULL);
  g_return_val_if_fail (filter == NULL || SIT_IS_FILTER (filter), NULL);

  result = g_object_new (SIT_TYPE_FILTER_LIST_MODEL,
                         "model", model,
                         "filter", filter,
                         NULL);

  /* consume the references */
  g_clear_object (&model);
  g_clear_object (&filter);

  return result;
}

/**
 * sit_filter_list_model_set_filter:
 * @self: a `SitFilterListModel`
 * @filter: (nullable) (transfer none): filter to use
 *
 * Sets the filter used to filter items.
 **/
void
sit_filter_list_model_set_filter (SitFilterListModel *self,
                                  SitFilter          *filter)
{
  g_return_if_fail (SIT_IS_FILTER_LIST_MODEL (self));
  g_return_if_fail (filter == NULL || SIT_IS_FILTER (filter));

  if (self->filter == filter)
    return;

  sit_filter_list_model_clear_filter (self);

  if (filter)
    {
      self->filter = g_object_ref (filter);
      g_signal_connect (filter, "changed", G_CALLBACK (sit_filter_list_model_filter_changed_cb), self);
      sit_filter_list_model_filter_changed_cb (filter, SIT_FILTER_CHANGE_DIFFERENT, self);
    }
  else
    {
      sit_filter_list_model_refilter (self, SIT_FILTER_CHANGE_LESS_STRICT);
    }

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_FILTER]);
}

/**
 * sit_filter_list_model_get_filter:
 * @self: a `SitFilterListModel`
 *
 * Gets the `SitFilter` currently set on @self.
 *
 * Returns: (nullable) (transfer none): The filter currently in use
 */
SitFilter *
sit_filter_list_model_get_filter (SitFilterListModel *self)
{
  g_return_val_if_fail (SIT_IS_FILTER_LIST_MODEL (self), FALSE);

  return self->filter;
}

/**
 * sit_filter_list_model_set_model:
 * @self: a `SitFilterListModel`
 * @model: (nullable): The model to be filtered
 *
 * Sets the model to be filtered.
 *
 * Note that SIT makes no effort to ensure that @model conforms to
 * the item type of @self. It assumes that the caller knows what they
 * are doing and have set up an appropriate filter to ensure that item
 * types match.
 */
void
sit_filter_list_model_set_model (SitFilterListModel *self,
                                 GListModel         *model)
{
  guint removed, added;

  g_return_if_fail (SIT_IS_FILTER_LIST_MODEL (self));
  g_return_if_fail (model == NULL || G_IS_LIST_MODEL (model));
  /* Note: We don't check for matching item type here, we just assume the
   * filter func takes care of filtering wrong items. */

  if (self->model == model)
    return;

  removed = g_list_model_get_n_items (G_LIST_MODEL (self));
  sit_filter_list_model_clear_model (self);

  if (model)
    {
      self->model = g_object_ref (model);
      g_signal_connect (model, "items-changed", G_CALLBACK (sit_filter_list_model_items_changed_cb), self);
      if (SIT_IS_SECTION_MODEL (model))
        g_signal_connect (model, "sections-changed", G_CALLBACK (sit_filter_list_model_sections_changed_cb), self);
      if (removed == 0)
        {
          self->strictness = SIT_FILTER_MATCH_NONE;
          sit_filter_list_model_refilter (self, SIT_FILTER_CHANGE_LESS_STRICT);
          added = 0;
        }
      else if (self->matches)
        {
          sit_filter_list_model_start_filtering (self, sit_bitset_new_range (0, g_list_model_get_n_items (model)));
          added = sit_bitset_get_size (self->matches);
        }
      else
        {
          added = g_list_model_get_n_items (model);
        }
    }
  else
    {
      self->strictness = SIT_FILTER_MATCH_NONE;
      added = 0;
    }

  if (removed > 0 || added > 0)
    g_list_model_items_changed (G_LIST_MODEL (self), 0, removed, added);
  if (removed != added)
    g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_N_ITEMS]);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_MODEL]);
}

/**
 * sit_filter_list_model_get_model:
 * @self: a `SitFilterListModel`
 *
 * Gets the model currently filtered or %NULL if none.
 *
 * Returns: (nullable) (transfer none): The model that gets filtered
 */
GListModel *
sit_filter_list_model_get_model (SitFilterListModel *self)
{
  g_return_val_if_fail (SIT_IS_FILTER_LIST_MODEL (self), NULL);

  return self->model;
}

/**
 * sit_filter_list_model_set_incremental:
 * @self: a `SitFilterListModel`
 * @incremental: %TRUE to enable incremental filtering
 *
 * Sets the filter model to do an incremental sort.
 *
 * When incremental filtering is enabled, the `SitFilterListModel` will not
 * run filters immediately, but will instead queue an idle handler that
 * incrementally filters the items and adds them to the list. This of course
 * means that items are not instantly added to the list, but only appear
 * incrementally.
 *
 * When your filter blocks the UI while filtering, you might consider
 * turning this on. Depending on your model and filters, this may become
 * interesting around 10,000 to 100,000 items.
 *
 * By default, incremental filtering is disabled.
 *
 * See [method@Sit.FilterListModel.get_pending] for progress information
 * about an ongoing incremental filtering operation.
 **/
void
sit_filter_list_model_set_incremental (SitFilterListModel *self,
                                       gboolean            incremental)
{
  g_return_if_fail (SIT_IS_FILTER_LIST_MODEL (self));

  if (self->incremental == incremental)
    return;

  self->incremental = incremental;

  if (!incremental)
    {
      SitBitset *old;
      sit_filter_list_model_run_filter (self, G_MAXUINT);

      old = sit_bitset_copy (self->matches);
      sit_filter_list_model_run_filter (self, 512);

      sit_filter_list_model_stop_filtering (self);

      sit_filter_list_model_emit_items_changed_for_changes (self, old);
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_PENDING]);
    }

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_INCREMENTAL]);
}

/**
 * sit_filter_list_model_get_incremental:
 * @self: a `SitFilterListModel`
 *
 * Returns whether incremental filtering is enabled.
 *
 * See [method@Sit.FilterListModel.set_incremental].
 *
 * Returns: %TRUE if incremental filtering is enabled
 */
gboolean
sit_filter_list_model_get_incremental (SitFilterListModel *self)
{
  g_return_val_if_fail (SIT_IS_FILTER_LIST_MODEL (self), FALSE);

  return self->incremental;
}

/**
 * sit_filter_list_model_get_pending:
 * @self: a `SitFilterListModel`
 *
 * Returns the number of items that have not been filtered yet.
 *
 * You can use this value to check if @self is busy filtering by
 * comparing the return value to 0 or you can compute the percentage
 * of the filter remaining by dividing the return value by the total
 * number of items in the underlying model:
 *
 * ```c
 * pending = sit_filter_list_model_get_pending (self);
 * model = sit_filter_list_model_get_model (self);
 * percentage = pending / (double) g_list_model_get_n_items (model);
 * ```
 *
 * If no filter operation is ongoing - in particular when
 * [property@Sit.FilterListModel:incremental] is %FALSE - this
 * function returns 0.
 *
 * Returns: The number of items not yet filtered
 */
guint
sit_filter_list_model_get_pending (SitFilterListModel *self)
{
  g_return_val_if_fail (SIT_IS_FILTER_LIST_MODEL (self), FALSE);

  if (self->pending == NULL)
    return 0;

  return sit_bitset_get_size (self->pending);
}

/**
 * sit_filter_list_model_get_watch_items:
 * @self: a `SitFilterListModel`
 *
 * Returns whether watching items is enabled.
 *
 * See [method@Sit.FilterListModel.set_watch_items].
 *
 * Returns: %TRUE if watching items is enabled
 *
 * Since: 4.20
 */
gboolean
sit_filter_list_model_get_watch_items (SitFilterListModel *self)
{
  g_return_val_if_fail (SIT_IS_FILTER_LIST_MODEL (self), FALSE);

  return self->watch_items;
}

/**
 * sit_filter_list_model_set_watch_items:
 * @self: a `SitFilterListModel`
 * @watch_items: %TRUE to watch items for property changes
 *
 * Sets the filter model to monitor properties of its items.
 *
 * This allows implementations of [class@Sit.Filter] that support expression
 * watching to react to property changes. This property has no effect if the
 * current filter doesn't support watching items.
 *
 * By default, watching items is disabled.
 *
 * Since: 4.20
 **/
void
sit_filter_list_model_set_watch_items (SitFilterListModel *self,
                                       gboolean            watch_items)
{
  g_return_if_fail (SIT_IS_FILTER_LIST_MODEL (self));

  if (self->watch_items == watch_items)
    return;

  self->watch_items = watch_items;

  if (watch_items)
    {
      g_assert (self->watches == NULL);
      g_assert (self->watched_items == NULL);
      self->watched_items = sit_bitset_new_empty ();
      self->watches = g_sequence_new (watch_data_free);
      setup_all_watches (self);
    }
  else
    {
      g_assert (self->watches != NULL);
      g_assert (self->watched_items != NULL);
      g_clear_pointer (&self->watches, g_sequence_free);
      g_clear_pointer (&self->watched_items, sit_bitset_unref);
    }

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_WATCH_ITEMS]);
}
