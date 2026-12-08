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

#include "sitdisplaysnapshotprivate.h"

/**
 * SitSnapshotBase:
 *
 * Base type for snapshot operations.
 *
 * The subclass of `SitSnapshotBase` used by SIT is [SitSnapshot](../sit/class.Snapshot.html).
 */

G_DEFINE_ABSTRACT_TYPE (SitSnapshotBase, sit_snapshot_base, G_TYPE_OBJECT)

static void
sit_snapshot_base_class_init (SitSnapshotBaseClass *klass)
{
}

static void
sit_snapshot_base_init (SitSnapshotBase *self)
{
}

