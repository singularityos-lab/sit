/* GTK - The GIMP Toolkit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.	 See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

/*
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/. 
 */

#include "config.h"

#include "sittexttagtable.h"
#include "sittexttagtableprivate.h"

#include "sitbuildable.h"
#include "sittexttagprivate.h"
#include "sitmarshalers.h"
#include "sittextbufferprivate.h" /* just for the lame notify_will_remove_tag hack */
#include "sitprivate.h"

#include <stdlib.h>


/**
 * SitTextTagTable:
 *
 * Collects the tags in a `SitTextBuffer`.
 *
 * You may wish to begin by reading the
 * [text widget conceptual overview](section-text-widget.html),
 * which gives an overview of all the objects and data types
 * related to the text widget and how they work together.
 *
 * # SitTextTagTables as SitBuildable
 *
 * The `SitTextTagTable` implementation of the `SitBuildable` interface
 * supports adding tags by specifying “tag” as the “type” attribute
 * of a `<child>` element.
 *
 * An example of a UI definition fragment specifying tags:
 * ```xml
 * <object class="SitTextTagTable">
 *  <child type="tag">
 *    <object class="SitTextTag"/>
 *  </child>
 * </object>
 * ```
 */

typedef struct _SitTextTagTablePrivate       SitTextTagTablePrivate;
typedef struct _SitTextTagTableClass         SitTextTagTableClass;

struct _SitTextTagTable
{
  GObject parent_instance;

  SitTextTagTablePrivate *priv;
};

struct _SitTextTagTableClass
{
  GObjectClass parent_class;

  void (* tag_changed) (SitTextTagTable *table, SitTextTag *tag, gboolean size_changed);
  void (* tag_added) (SitTextTagTable *table, SitTextTag *tag);
  void (* tag_removed) (SitTextTagTable *table, SitTextTag *tag);
};

struct _SitTextTagTablePrivate
{
  GHashTable *hash;
  GSList     *anonymous;
  GSList     *buffers;

  int anon_count;

  guint seen_invisible : 1;
};

enum {
  TAG_CHANGED,
  TAG_ADDED,
  TAG_REMOVED,
  LAST_SIGNAL
};

static void sit_text_tag_table_finalize                 (GObject             *object);

static void sit_text_tag_table_buildable_interface_init (SitBuildableIface   *iface);
static void sit_text_tag_table_buildable_add_child      (SitBuildable        *buildable,
							 SitBuilder          *builder,
							 GObject             *child,
							 const char          *type);

static guint signals[LAST_SIGNAL] = { 0 };

G_DEFINE_TYPE_WITH_CODE (SitTextTagTable, sit_text_tag_table, G_TYPE_OBJECT,
                         G_ADD_PRIVATE (SitTextTagTable)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
                                                sit_text_tag_table_buildable_interface_init))

static void
sit_text_tag_table_class_init (SitTextTagTableClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->finalize = sit_text_tag_table_finalize;

  /**
   * SitTextTagTable::tag-changed:
   * @texttagtable: the object which received the signal.
   * @tag: the changed tag.
   * @size_changed: whether the change affects the `SitTextView` layout.
   *
   * Emitted every time a tag in the `SitTextTagTable` changes.
   */
  signals[TAG_CHANGED] =
    g_signal_new (I_("tag-changed"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitTextTagTableClass, tag_changed),
                  NULL, NULL,
                  _sit_marshal_VOID__OBJECT_BOOLEAN,
                  G_TYPE_NONE,
                  2,
                  SIT_TYPE_TEXT_TAG,
                  G_TYPE_BOOLEAN);  
  g_signal_set_va_marshaller (signals[TAG_CHANGED],
                              G_OBJECT_CLASS_TYPE (object_class),
                              _sit_marshal_VOID__OBJECT_BOOLEANv);

  /**
   * SitTextTagTable::tag-added:
   * @texttagtable: the object which received the signal.
   * @tag: the added tag.
   *
   * Emitted every time a new tag is added in the `SitTextTagTable`.
   */
  signals[TAG_ADDED] =
    g_signal_new (I_("tag-added"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitTextTagTableClass, tag_added),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE,
                  1,
                  SIT_TYPE_TEXT_TAG);

  /**
   * SitTextTagTable::tag-removed:
   * @texttagtable: the object which received the signal.
   * @tag: the removed tag.
   *
   * Emitted every time a tag is removed from the `SitTextTagTable`.
   *
   * The @tag is still valid by the time the signal is emitted, but
   * it is not associated with a tag table any more.
   */
  signals[TAG_REMOVED] =
    g_signal_new (I_("tag-removed"),  
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitTextTagTableClass, tag_removed),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE,
                  1,
                  SIT_TYPE_TEXT_TAG);
}

static void
sit_text_tag_table_init (SitTextTagTable *table)
{
  table->priv = sit_text_tag_table_get_instance_private (table);
  table->priv->hash = g_hash_table_new (g_str_hash, g_str_equal);
}

static void
check_visible (SitTextTagTable *table,
               SitTextTag      *tag)
{
  if (table->priv->seen_invisible)
    return;

  if (tag->priv->invisible_set)
    {
      gboolean invisible;

      g_object_get (tag, "invisible", &invisible, NULL);
      table->priv->seen_invisible = invisible;
    }
}

/**
 * sit_text_tag_table_new:
 *
 * Creates a new `SitTextTagTable`.
 *
 * The table contains no tags by default.
 *
 * Returns: a new `SitTextTagTable`
 */
SitTextTagTable*
sit_text_tag_table_new (void)
{
  SitTextTagTable *table;

  table = g_object_new (SIT_TYPE_TEXT_TAG_TABLE, NULL);

  return table;
}

static void
foreach_unref (SitTextTag *tag, gpointer data)
{
  SitTextTagTable *table = SIT_TEXT_TAG_TABLE (tag->priv->table);
  SitTextTagTablePrivate *priv = table->priv;
  GSList *l;

  /* We don't want to emit the remove signal here; so we just unparent
   * and unref the tag.
   */

  for (l = priv->buffers; l != NULL; l = l->next)
    _sit_text_buffer_notify_will_remove_tag (SIT_TEXT_BUFFER (l->data),
                                             tag);

  tag->priv->table = NULL;
  g_object_unref (tag);
}

static void
sit_text_tag_table_finalize (GObject *object)
{
  SitTextTagTable *table = SIT_TEXT_TAG_TABLE (object);
  SitTextTagTablePrivate *priv = table->priv;

  sit_text_tag_table_foreach (table, foreach_unref, NULL);

  g_hash_table_destroy (priv->hash);
  g_slist_free (priv->anonymous);
  g_slist_free (priv->buffers);

  G_OBJECT_CLASS (sit_text_tag_table_parent_class)->finalize (object);
}

static void
sit_text_tag_table_buildable_interface_init (SitBuildableIface   *iface)
{
  iface->add_child = sit_text_tag_table_buildable_add_child;
}

static void
sit_text_tag_table_buildable_add_child (SitBuildable        *buildable,
					SitBuilder          *builder,
					GObject             *child,
					const char          *type)
{
  if (type && strcmp (type, "tag") == 0)
    sit_text_tag_table_add (SIT_TEXT_TAG_TABLE (buildable),
			    SIT_TEXT_TAG (child));
}

/**
 * sit_text_tag_table_add:
 * @table: a `SitTextTagTable`
 * @tag: a `SitTextTag`
 *
 * Add a tag to the table.
 *
 * The tag is assigned the highest priority in the table.
 *
 * @tag must not be in a tag table already, and may not have
 * the same name as an already-added tag.
 *
 * Returns: %TRUE on success.
 */
gboolean
sit_text_tag_table_add (SitTextTagTable *table,
                        SitTextTag      *tag)
{
  SitTextTagTablePrivate *priv;
  guint size;

  g_return_val_if_fail (SIT_IS_TEXT_TAG_TABLE (table), FALSE);
  g_return_val_if_fail (SIT_IS_TEXT_TAG (tag), FALSE);
  g_return_val_if_fail (tag->priv->table == NULL, FALSE);

  priv = table->priv;

  if (tag->priv->name && g_hash_table_lookup (priv->hash, tag->priv->name))
    {
      g_warning ("A tag named '%s' is already in the tag table.",
                 tag->priv->name);
      return FALSE;
    }
  
  g_object_ref (tag);

  if (tag->priv->name)
    g_hash_table_insert (priv->hash, tag->priv->name, tag);
  else
    {
      priv->anonymous = g_slist_prepend (priv->anonymous, tag);
      priv->anon_count++;
    }

  tag->priv->table = table;

  /* We get the highest tag priority, as the most-recently-added
     tag. Note that we do NOT use sit_text_tag_set_priority,
     as it assumes the tag is already in the table. */
  size = sit_text_tag_table_get_size (table);
  g_assert (size > 0);
  tag->priv->priority = size - 1;

  check_visible (table, tag);

  g_signal_emit (table, signals[TAG_ADDED], 0, tag);
  return TRUE;
}

/**
 * sit_text_tag_table_lookup:
 * @table: a `SitTextTagTable`
 * @name: name of a tag
 *
 * Look up a named tag.
 *
 * Returns: (nullable) (transfer none): The tag
 */
SitTextTag*
sit_text_tag_table_lookup (SitTextTagTable *table,
                           const char      *name)
{
  SitTextTagTablePrivate *priv;

  g_return_val_if_fail (SIT_IS_TEXT_TAG_TABLE (table), NULL);
  g_return_val_if_fail (name != NULL, NULL);

  priv = table->priv;

  return g_hash_table_lookup (priv->hash, name);
}

/**
 * sit_text_tag_table_remove:
 * @table: a `SitTextTagTable`
 * @tag: a `SitTextTag`
 *
 * Remove a tag from the table.
 *
 * If a `SitTextBuffer` has @table as its tag table, the tag is
 * removed from the buffer. The table’s reference to the tag is
 * removed, so the tag will end up destroyed if you don’t have
 * a reference to it.
 */
void
sit_text_tag_table_remove (SitTextTagTable *table,
                           SitTextTag      *tag)
{
  SitTextTagTablePrivate *priv;
  GSList *l;

  g_return_if_fail (SIT_IS_TEXT_TAG_TABLE (table));
  g_return_if_fail (SIT_IS_TEXT_TAG (tag));
  g_return_if_fail (tag->priv->table == table);

  priv = table->priv;

  /* Our little bad hack to be sure buffers don't still have the tag
   * applied to text in the buffer
   */
  for (l = priv->buffers; l != NULL; l = l->next)
    _sit_text_buffer_notify_will_remove_tag (SIT_TEXT_BUFFER (l->data),
                                             tag);

  /* Set ourselves to the highest priority; this means
     when we're removed, there won't be any gaps in the
     priorities of the tags in the table. */
  sit_text_tag_set_priority (tag, sit_text_tag_table_get_size (table) - 1);

  tag->priv->table = NULL;

  if (tag->priv->name)
    g_hash_table_remove (priv->hash, tag->priv->name);
  else
    {
      priv->anonymous = g_slist_remove (priv->anonymous, tag);
      priv->anon_count--;
    }

  g_signal_emit (table, signals[TAG_REMOVED], 0, tag);

  g_object_unref (tag);
}

struct ForeachData
{
  SitTextTagTableForeach func;
  gpointer data;
};

static void
hash_foreach (gpointer key, gpointer value, gpointer data)
{
  struct ForeachData *fd = data;

  g_return_if_fail (SIT_IS_TEXT_TAG (value));

  (* fd->func) (value, fd->data);
}

static void
list_foreach (gpointer data, gpointer user_data)
{
  struct ForeachData *fd = user_data;

  g_return_if_fail (SIT_IS_TEXT_TAG (data));

  (* fd->func) (data, fd->data);
}

/**
 * sit_text_tag_table_foreach:
 * @table: a `SitTextTagTable`
 * @func: (scope call): a function to call on each tag
 * @data: user data
 *
 * Calls @func on each tag in @table, with user data @data.
 *
 * Note that the table may not be modified while iterating
 * over it (you can’t add/remove tags).
 */
void
sit_text_tag_table_foreach (SitTextTagTable       *table,
                            SitTextTagTableForeach func,
                            gpointer               data)
{
  SitTextTagTablePrivate *priv;
  struct ForeachData d;

  g_return_if_fail (SIT_IS_TEXT_TAG_TABLE (table));
  g_return_if_fail (func != NULL);

  priv = table->priv;

  d.func = func;
  d.data = data;

  g_hash_table_foreach (priv->hash, hash_foreach, &d);
  g_slist_foreach (priv->anonymous, list_foreach, &d);
}

/**
 * sit_text_tag_table_get_size:
 * @table: a `SitTextTagTable`
 *
 * Returns the size of the table (number of tags)
 *
 * Returns: number of tags in @table
 */
int
sit_text_tag_table_get_size (SitTextTagTable *table)
{
  SitTextTagTablePrivate *priv;

  g_return_val_if_fail (SIT_IS_TEXT_TAG_TABLE (table), 0);

  priv = table->priv;

  return g_hash_table_size (priv->hash) + priv->anon_count;
}

void
_sit_text_tag_table_add_buffer (SitTextTagTable *table,
                                gpointer         buffer)
{
  SitTextTagTablePrivate *priv = table->priv;

  priv->buffers = g_slist_prepend (priv->buffers, buffer);
}

static void
foreach_remove_tag (SitTextTag *tag, gpointer data)
{
  SitTextBuffer *buffer;

  buffer = SIT_TEXT_BUFFER (data);

  _sit_text_buffer_notify_will_remove_tag (buffer, tag);
}

void
_sit_text_tag_table_remove_buffer (SitTextTagTable *table,
                                   gpointer         buffer)
{
  SitTextTagTablePrivate *priv = table->priv;

  sit_text_tag_table_foreach (table, foreach_remove_tag, buffer);

  priv->buffers = g_slist_remove (priv->buffers, buffer);
}

void
_sit_text_tag_table_tag_changed (SitTextTagTable *table,
                                 SitTextTag      *tag,
                                 gboolean         size_changed)
{
  check_visible (table, tag);
  g_signal_emit (table, signals[TAG_CHANGED], 0, tag, size_changed);
}

gboolean
_sit_text_tag_table_affects_visibility (SitTextTagTable *table)
{
  return table->priv->seen_invisible;
}
