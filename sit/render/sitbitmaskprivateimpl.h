/*
 * Copyright © 2011 Red Hat Inc.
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
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
 *
 * Authors: Benjamin Otte <otte@gnome.org>
 */


static inline SitBitmask *
_sit_bitmask_new (void)
{
  return _sit_bitmask_from_bits (0);
}

static inline SitBitmask *
_sit_bitmask_copy (const SitBitmask *mask)
{
  if (_sit_bitmask_is_allocated (mask))
    return _sit_allocated_bitmask_copy (mask);
  else
    return (SitBitmask *) mask;
}

static inline void
_sit_bitmask_free (SitBitmask *mask)
{
  if (_sit_bitmask_is_allocated (mask))
    _sit_allocated_bitmask_free (mask);
}

static inline char *
_sit_bitmask_to_string (const SitBitmask *mask)
{
  GString *string;
  
  string = g_string_new (NULL);
  _sit_allocated_bitmask_print (mask, string);
  return g_string_free (string, FALSE);
}

static inline void
_sit_bitmask_print (const SitBitmask *mask,
                    GString          *string)
{
  _sit_allocated_bitmask_print (mask, string);
}

static inline SitBitmask *
_sit_bitmask_intersect (SitBitmask       *mask,
                        const SitBitmask *other)
{
  return _sit_allocated_bitmask_intersect (mask, other);
}

static inline SitBitmask *
_sit_bitmask_union (SitBitmask       *mask,
                    const SitBitmask *other)
{
  if (_sit_bitmask_is_allocated (mask) ||
      _sit_bitmask_is_allocated (other))
    return _sit_allocated_bitmask_union (mask, other);
  else
    return _sit_bitmask_from_bits (_sit_bitmask_to_bits (mask)
                                   | _sit_bitmask_to_bits (other));
}

static inline SitBitmask *
_sit_bitmask_subtract (SitBitmask       *mask,
                       const SitBitmask *other)
{
  return _sit_allocated_bitmask_subtract (mask, other);
}

static inline gboolean
_sit_bitmask_get (const SitBitmask *mask,
                  guint             index_)
{
  if (_sit_bitmask_is_allocated (mask))
    return _sit_allocated_bitmask_get (mask, index_);
  else
    return index_ < SIT_BITMASK_N_DIRECT_BITS
           ? !!(_sit_bitmask_to_bits (mask) & (((gsize) 1) << index_))
           : FALSE;
}

static inline SitBitmask *
_sit_bitmask_set (SitBitmask *mask,
                  guint       index_,
                  gboolean    value)
{
  if (_sit_bitmask_is_allocated (mask) ||
      (index_ >= SIT_BITMASK_N_DIRECT_BITS && value))
    return _sit_allocated_bitmask_set (mask, index_, value);
  else if (index_ < SIT_BITMASK_N_DIRECT_BITS)
    {
      gsize bits = _sit_bitmask_to_bits (mask);

      if (value)
        bits |= ((gsize) 1) << index_;
      else
        bits &= ~(((gsize) 1) << index_);

      return _sit_bitmask_from_bits (bits);
    }
  else
    return mask;
}

static inline SitBitmask *
_sit_bitmask_invert_range (SitBitmask *mask,
                           guint       start,
                           guint       end)
{
  g_assert (start <= end);

  if (_sit_bitmask_is_allocated (mask) ||
      (end > SIT_BITMASK_N_DIRECT_BITS))
    return _sit_allocated_bitmask_invert_range (mask, start, end);
  else
    {
      gsize invert = (((gsize) 1) << end) - (((gsize) 1) << start);
      
      return _sit_bitmask_from_bits (_sit_bitmask_to_bits (mask) ^ invert);
    }
}

static inline gboolean
_sit_bitmask_is_empty (const SitBitmask *mask)
{
  return mask == _sit_bitmask_from_bits (0);
}

static inline gboolean
_sit_bitmask_equals (const SitBitmask *mask,
                     const SitBitmask *other)
{
  if (mask == other)
    return TRUE;

  if (!_sit_bitmask_is_allocated (mask) ||
      !_sit_bitmask_is_allocated (other))
    return FALSE;

  return _sit_allocated_bitmask_equals (mask, other);
}

static inline gboolean
_sit_bitmask_intersects (const SitBitmask *mask,
                         const SitBitmask *other)
{
  if (_sit_bitmask_is_allocated (mask) ||
      _sit_bitmask_is_allocated (other))
    return _sit_allocated_bitmask_intersects (mask, other);
  else
    return _sit_bitmask_to_bits (mask) & _sit_bitmask_to_bits (other) ? TRUE : FALSE;
}
