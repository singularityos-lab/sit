/*
 * Copyright © 2020 Benjamin Otte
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

#include <glib.h>

G_BEGIN_DECLS

#ifndef SIT_ARRAY_TYPE_NAME
#define SIT_ARRAY_TYPE_NAME SitArray
#endif

#ifndef SIT_ARRAY_NAME
#define SIT_ARRAY_NAME sit_array
#endif

#ifndef SIT_ARRAY_ELEMENT_TYPE
#define SIT_ARRAY_ELEMENT_TYPE gpointer
#endif

#ifdef SIT_ARRAY_PREALLOC
#if SIT_ARRAY_PREALLOC == 0
#undef SIT_ARRAY_PREALLOC
#endif
#endif

#ifdef SIT_ARRAY_NULL_TERMINATED
#define SIT_ARRAY_REAL_SIZE(_size) ((_size) + 1)
#define SIT_ARRAY_MAX_SIZE (G_MAXSIZE / sizeof (_T_) - 1)
#else
#define SIT_ARRAY_REAL_SIZE(_size) (_size)
#define SIT_ARRAY_MAX_SIZE (G_MAXSIZE / sizeof (_T_))
#endif

/* make this readable */
#define _T_ SIT_ARRAY_ELEMENT_TYPE
#define SitArray SIT_ARRAY_TYPE_NAME
#define sit_array_paste_more(SIT_ARRAY_NAME, func_name) SIT_ARRAY_NAME ## _ ## func_name
#define sit_array_paste(SIT_ARRAY_NAME, func_name) sit_array_paste_more (SIT_ARRAY_NAME, func_name)
#define sit_array(func_name) sit_array_paste (SIT_ARRAY_NAME, func_name)

typedef struct SitArray SitArray;

struct SitArray
{
  _T_ *start;
  _T_ *end;
  _T_ *end_allocation;
#ifdef SIT_ARRAY_PREALLOC
  _T_ preallocated[SIT_ARRAY_REAL_SIZE(SIT_ARRAY_PREALLOC)];
#endif
};

/* no G_GNUC_UNUSED here, if you don't use an array type, remove it. */
static inline void
sit_array(init) (SitArray *self)
{
#ifdef SIT_ARRAY_PREALLOC
  self->start = self->preallocated;
  self->end = self->start;
  self->end_allocation = self->start + SIT_ARRAY_PREALLOC;
#ifdef SIT_ARRAY_NULL_TERMINATED
  *self->start = *(_T_[1]) { 0 };
#endif
#else
  self->start = NULL;
  self->end = NULL;
  self->end_allocation = NULL;
#endif
}

G_GNUC_UNUSED static inline gsize
sit_array(get_capacity) (const SitArray *self)
{
  return self->end_allocation - self->start;
}

G_GNUC_UNUSED static inline gsize
sit_array(get_size) (const SitArray *self)
{
  return self->end - self->start;
}

static inline void
sit_array(free_elements) (_T_ *start,
                          _T_ *end)
{
#ifdef SIT_ARRAY_FREE_FUNC
  _T_ *e;
  for (e = start; e < end; e++)
#ifdef SIT_ARRAY_BY_VALUE
    SIT_ARRAY_FREE_FUNC (e);
#else
    SIT_ARRAY_FREE_FUNC (*e);
#endif
#endif
}

/* no G_GNUC_UNUSED here */
static inline void
sit_array(clear) (SitArray *self)
{
  sit_array(free_elements) (self->start, self->end);

#ifdef SIT_ARRAY_PREALLOC
  if (self->start != self->preallocated)
#endif
    g_free_sized (self->start, sit_array(get_capacity) (self) * sizeof (_T_));
  sit_array(init) (self);
}

/*
 * sit_array_steal:
 * @self: the array
 *
 * Steals all data in the array and clears the array.
 *
 * If you need to know the size of the data, you should query it
 * beforehand.
 *
 * Returns: The array's data
 **/
G_GNUC_UNUSED static inline _T_ *
sit_array(steal) (SitArray *self)
{
  _T_ *result;

#ifdef SIT_ARRAY_PREALLOC
  if (self->start == self->preallocated)
    {
      gsize size = SIT_ARRAY_REAL_SIZE (sit_array(get_size) (self));
      result = g_new (_T_, size);
      memcpy (result, self->preallocated, sizeof (_T_) * size);
    }
  else
#endif
    result = self->start;

  sit_array(init) (self);

  return result;
}

G_GNUC_UNUSED static inline _T_ *
sit_array(get_data) (const SitArray *self)
{
  return self->start;
}

G_GNUC_UNUSED static inline _T_ *
sit_array(index) (const SitArray *self,
                  gsize           pos)
{
  return self->start + pos;
}

G_GNUC_UNUSED static inline gboolean
sit_array(is_empty) (const SitArray *self)
{
  return self->end == self->start;
}

G_GNUC_UNUSED static inline void
sit_array(reserve) (SitArray *self,
                    gsize      n)
{
  gsize new_capacity, size, capacity;

  if (G_UNLIKELY (n > SIT_ARRAY_MAX_SIZE))
    g_error ("requesting array size of %zu, but maximum size is %zu", n, SIT_ARRAY_MAX_SIZE);

  capacity = sit_array(get_capacity) (self);
  if (n <= capacity)
     return;

  size = sit_array(get_size) (self);
  /* capacity * 2 can overflow, that's why we MAX() */
  new_capacity = MAX (SIT_ARRAY_REAL_SIZE (n), capacity * 2);

#ifdef SIT_ARRAY_PREALLOC
  if (self->start == self->preallocated)
    {
      self->start = g_new (_T_, new_capacity);
      memcpy (self->start, self->preallocated, sizeof (_T_) * SIT_ARRAY_REAL_SIZE (size));
    }
  else
#endif
#ifdef SIT_ARRAY_NULL_TERMINATED
  if (self->start == NULL)
    {
      self->start = g_new (_T_, new_capacity);
      *self->start = *(_T_[1]) { 0 };
    }
  else
#endif
    self->start = g_renew (_T_, self->start, new_capacity);

  self->end = self->start + size;
  self->end_allocation = self->start + new_capacity;
#ifdef SIT_ARRAY_NULL_TERMINATED
  self->end_allocation--;
#endif
}

G_GNUC_UNUSED static inline void
sit_array(splice) (SitArray *self,
                   gsize      pos,
                   gsize      removed,
                   gboolean   stolen,
#ifdef SIT_ARRAY_BY_VALUE
                   const _T_ *additions,
#else
                   _T_       *additions,
#endif
                   gsize      added)
{
  gsize size;
  gsize remaining;

  size = sit_array(get_size) (self);
  g_assert (pos + removed <= size);
  remaining = size - pos - removed;

  if (!stolen)
    sit_array(free_elements) (sit_array(index) (self, pos),
                              sit_array(index) (self, pos + removed));

  sit_array(reserve) (self, size - removed + added);

  if (SIT_ARRAY_REAL_SIZE (remaining) && removed != added)
    memmove (sit_array(index) (self, pos + added),
             sit_array(index) (self, pos + removed),
             SIT_ARRAY_REAL_SIZE (remaining) * sizeof (_T_));

  if (added)
    {
      if (additions)
        memcpy (sit_array(index) (self, pos),
                additions,
                added * sizeof (_T_));
#ifndef SIT_ARRAY_NO_MEMSET
      else
        memset (sit_array(index) (self, pos), 0, added * sizeof (_T_));
#endif
    }


  /* might overflow, but does the right thing */
  self->end += added - removed;
}

G_GNUC_UNUSED static void
sit_array(set_size) (SitArray *self,
                     gsize     new_size)
{
  gsize old_size = sit_array(get_size) (self);
  if (new_size > old_size)
    sit_array(splice) (self, old_size, 0, FALSE, NULL, new_size - old_size);
  else
    sit_array(splice) (self, new_size, old_size - new_size, FALSE, NULL, 0);
}

G_GNUC_UNUSED static void
sit_array(append) (SitArray *self,
#ifdef SIT_ARRAY_BY_VALUE
                   _T_       *value)
#else
                   _T_        value)
#endif
{
  sit_array(splice) (self, 
                     sit_array(get_size) (self),
                     0,
                     FALSE,
#ifdef SIT_ARRAY_BY_VALUE
                     value,
#else
                     &value,
#endif
                     1);
}

#ifdef SIT_ARRAY_BY_VALUE
G_GNUC_UNUSED static _T_ *
sit_array(get) (const SitArray *self,
                gsize           pos)
{
  return sit_array(index) (self, pos);
}
#else
G_GNUC_UNUSED static _T_
sit_array(get) (const SitArray *self,
                gsize           pos)
 {
   return *sit_array(index) (self, pos);
 }
#endif

#ifndef SIT_ARRAY_NO_UNDEF

#undef _T_
#undef SitArray
#undef sit_array_paste_more
#undef sit_array_paste
#undef sit_array
#undef SIT_ARRAY_REAL_SIZE
#undef SIT_ARRAY_MAX_SIZE

#undef SIT_ARRAY_BY_VALUE
#undef SIT_ARRAY_ELEMENT_TYPE
#undef SIT_ARRAY_FREE_FUNC
#undef SIT_ARRAY_NAME
#undef SIT_ARRAY_NULL_TERMINATED
#undef SIT_ARRAY_PREALLOC
#undef SIT_ARRAY_TYPE_NAME
#undef SIT_ARRAY_NO_MEMSET
#endif

G_END_DECLS
