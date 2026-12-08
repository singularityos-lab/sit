/*
 * Copyright (c) 2021 Red Hat, Inc.
 *
 * This library is free software; you can redistribute it and/or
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
#include <glib/gi18n-lib.h>

#include "recorderrow.h"

#include <sit/sitbinlayout.h>

/* This is a minimal widget whose purpose it is to compare the event sequence
 * of its row in the recordings list with the event sequence of the selected
 * row, and highlight itself if they match.
 */

struct _SitInspectorRecorderRow
{
  SitWidget parent;

  gpointer sequence;
  gpointer match_sequence;
};

enum {
  PROP_SEQUENCE = 1,
  PROP_MATCH_SEQUENCE,
  LAST_PROP
};

static GParamSpec *props[LAST_PROP] = { NULL, };

G_DEFINE_TYPE (SitInspectorRecorderRow, sit_inspector_recorder_row, SIT_TYPE_WIDGET)

static void
sit_inspector_recorder_row_init (SitInspectorRecorderRow *self)
{
}

static void
dispose (GObject *object)
{
  SitInspectorRecorderRow *self = SIT_INSPECTOR_RECORDER_ROW (object);

  sit_widget_unparent (sit_widget_get_first_child (SIT_WIDGET (self)));

  G_OBJECT_CLASS (sit_inspector_recorder_row_parent_class)->dispose (object);
}

static void
update_style (SitInspectorRecorderRow *self)
{
  if (self->sequence == self->match_sequence && self->sequence != NULL)
    sit_widget_add_css_class (SIT_WIDGET (self), "highlight");
  else
    sit_widget_remove_css_class (SIT_WIDGET (self), "highlight");
}

static void
sit_inspector_recorder_row_get_property (GObject    *object,
                                         guint       param_id,
                                         GValue     *value,
                                         GParamSpec *pspec)
{
  SitInspectorRecorderRow *self = SIT_INSPECTOR_RECORDER_ROW (object);

  switch (param_id)
    {
    case PROP_SEQUENCE:
      g_value_set_pointer (value, self->sequence);
      break;

    case PROP_MATCH_SEQUENCE:
      g_value_set_pointer (value, self->match_sequence);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, param_id, pspec);
      break;
    }
}

static void
sit_inspector_recorder_row_set_property (GObject      *object,
                                         guint         param_id,
                                         const GValue *value,
                                         GParamSpec   *pspec)
{
  SitInspectorRecorderRow *self = SIT_INSPECTOR_RECORDER_ROW (object);

  switch (param_id)
    {
    case PROP_SEQUENCE:
      self->sequence = g_value_get_pointer (value);
      update_style (self);
      break;

    case PROP_MATCH_SEQUENCE:
      self->match_sequence = g_value_get_pointer (value);
      update_style (self);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, param_id, pspec);
      break;
    }
}

static void
sit_inspector_recorder_row_class_init (SitInspectorRecorderRowClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->dispose = dispose;
  object_class->set_property = sit_inspector_recorder_row_set_property;
  object_class->get_property = sit_inspector_recorder_row_get_property;

  props[PROP_SEQUENCE] = g_param_spec_pointer ("sequence", NULL, NULL, G_PARAM_READWRITE);
  props[PROP_MATCH_SEQUENCE] = g_param_spec_pointer ("match-sequence", NULL, NULL, G_PARAM_READWRITE);

  g_object_class_install_properties (object_class, LAST_PROP, props);

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);
}
