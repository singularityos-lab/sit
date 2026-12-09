/*
 * Copyright (c) 2016 Red Hat, Inc.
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

#include "recorder.h"

#include <sit/sitbinlayout.h>
#include <sit/sitbox.h>
#include <sit/sitdragsource.h>
#include <sit/siteventcontroller.h>
#include <sit/sitfiledialog.h>
#include <sit/sitinscription.h>
#include <sit/sitimage.h>
#include <sit/sitlabel.h>
#include <sit/sitlistbox.h>
#include <sit/sitlistitem.h>
#include <sit/sitlistview.h>
#include <sit/sitalertdialog.h>
#include <sit/sitpicture.h>
#include <sit/sitpopover.h>
#include <sit/sitsignallistitemfactory.h>
#include <sit/sitsingleselection.h>
#include <sit/sittogglebutton.h>
#include <sit/sittreeexpander.h>
#include <sit/sittreelistmodel.h>
#include <sit/sitstack.h>
#include <sit/sitnoselection.h>
#include <sit/sitcolumnview.h>
#include <sit/sitcolumnviewcolumn.h>
#include <sit/sitnative.h>
#include <sit/sitprivate.h>
#include <sit/render/sitarithmeticnodeprivate.h>
#include <sit/render/sitblendnodeprivate.h>
#include <sit/render/sitbordernodeprivate.h>
#include <sit/render/sitcolormatrixnodeprivate.h>
#include <sit/render/sitcolornodeprivate.h>
#include <sit/render/sitcomponenttransfernodeprivate.h>
#include <sit/render/sitcopypasteutilsprivate.h>
#include <sit/render/sitinsetshadownodeprivate.h>
#include <sit/render/sitoutsetshadownodeprivate.h>
#include <sit/render/sitrendererprivate.h>
#include <sit/render/sitrendernodeprivate.h>
#include <sit/render/sitroundedrectprivate.h>
#include <sit/render/sitshadownodeprivate.h>
#include <sit/render/sittextnodeprivate.h>
#include <sit/render/sittransformprivate.h>
#include <sit/render/sitcomponenttransferprivate.h>
#include <sit/render/sitdisplacementnodeprivate.h>

#include <cairo-gobject.h>
#include <glib/gi18n-lib.h>
#include <sit/display/sitdmabufprivate.h>
#include <sit/display/sitdmabuftextureprivate.h>
#include <sit/display/sitgltextureprivate.h>
#include <sit/display/sitmemorytextureprivate.h>
#include <sit/display/sitsubsurfaceprivate.h>
#include <sit/display/sitsurfaceprivate.h>
#include <sit/display/sittextureprivate.h>
#include <sit/display/sitrgbaprivate.h>
#include <sit/display/sitcolorstateprivate.h>
#include "sit/sitbuiltiniconprivate.h"
#include "sit/sitdebug.h"
#include "sit/sitpopcountprivate.h"
#include "sit/render/sitrendernodepaintableprivate.h"
#include "sit/display/sitcairoprivate.h"

#include "nodewrapper.h"
#include "recording.h"
#include "renderrecording.h"
#include "startrecording.h"
#include "eventrecording.h"
#include "recorderrow.h"

/* {{{ ObjectProperty object */

typedef struct _ObjectProperty ObjectProperty;

G_DECLARE_FINAL_TYPE (ObjectProperty, object_property, OBJECT, PROPERTY, GObject);

struct _ObjectProperty
{
  GObject parent;

  char *name;
  char *value;
  SitTexture *texture;
  SitRenderNode *node;
};

enum {
  OBJECT_PROPERTY_PROP_NAME = 1,
  OBJECT_PROPERTY_PROP_VALUE,
  OBJECT_PROPERTY_PROP_TEXTURE,
  OBJECT_PROPERTY_NUM_PROPERTIES
};

G_DEFINE_TYPE (ObjectProperty, object_property, G_TYPE_OBJECT);

static void
object_property_init (ObjectProperty *self)
{
}

static void
object_property_finalize (GObject *object)
{
  ObjectProperty *self = OBJECT_PROPERTY (object);

  g_free (self->name);
  g_free (self->value);
  g_clear_object (&self->texture);
  g_clear_pointer (&self->node, sit_render_node_unref);

  G_OBJECT_CLASS (object_property_parent_class)->finalize (object);
}

static void
object_property_get_property (GObject    *object,
                              guint       property_id,
                              GValue     *value,
                              GParamSpec *pspec)
{
  ObjectProperty *self = OBJECT_PROPERTY (object);

  switch (property_id)
    {
    case OBJECT_PROPERTY_PROP_NAME:
      g_value_set_string (value, self->name);
      break;

    case OBJECT_PROPERTY_PROP_VALUE:
      g_value_set_string (value, self->value ? self->value : "");
      break;

    case OBJECT_PROPERTY_PROP_TEXTURE:
      g_value_set_object (value, self->value);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
object_property_class_init (ObjectPropertyClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  GParamSpec *pspec;

  object_class->finalize = object_property_finalize;
  object_class->get_property = object_property_get_property;

  pspec = g_param_spec_string ("name", NULL, NULL,
                               NULL,
                               G_PARAM_READABLE |
                               G_PARAM_STATIC_STRINGS);

  g_object_class_install_property (object_class, OBJECT_PROPERTY_PROP_NAME, pspec);

  pspec = g_param_spec_string ("value", NULL, NULL,
                               NULL,
                               G_PARAM_READABLE |
                               G_PARAM_STATIC_STRINGS);

  g_object_class_install_property (object_class, OBJECT_PROPERTY_PROP_VALUE, pspec);

  pspec = g_param_spec_object ("texture", NULL, NULL,
                               SIT_TYPE_TEXTURE,
                               G_PARAM_READABLE |
                               G_PARAM_STATIC_STRINGS);

  g_object_class_install_property (object_class, OBJECT_PROPERTY_PROP_TEXTURE, pspec);
}

static ObjectProperty *
object_property_new (const char    *name,
                     const char    *value,
                     SitTexture    *texture,
                     SitRenderNode *node)
{
  ObjectProperty *self;

  self = g_object_new (object_property_get_type (), NULL);

  self->name = g_strdup (name);
  self->value = g_strdup (value);
  g_set_object (&self->texture, texture);
  if (node)
    self->node = sit_render_node_ref (node);

  return self;
}

/* }}} */

struct _SitInspectorRecorder
{
  SitWidget parent;

  GListModel *recordings;
  SitTreeListModel *render_node_model;
  GListStore *render_node_root_model;
  SitSingleSelection *render_node_selection;

  SitWidget *box;
  SitWidget *recordings_list;
  SitWidget *render_node_view;
  SitWidget *render_node_list;
  SitWidget *render_node_save_button;
  SitWidget *render_node_clip_button;
  SitWidget *rendering_mode_dropdown;
  SitWidget *node_property_tree;
  SitWidget *recording_data_stack;
  GListStore *render_node_properties;
  GListStore *event_properties;
  SitSingleSelection *event_properties_selection;
  SitWidget *event_property_tree;
  SitWidget *event_view;

  SitInspectorRecording *recording; /* start recording if recording or NULL if not */
  gint64 start_time;

  gboolean debug_nodes;
  gboolean highlight_sequences;
  gboolean record_events;
  gboolean stop_after_next_frame;
  gboolean save_to_file;
  gboolean dark;

  SitEventSequence *selected_sequence;

  SitInspectorEventRecording *last_event_recording;

  GSettings *settings;
};

typedef struct _SitInspectorRecorderClass
{
  SitWidgetClass parent;
} SitInspectorRecorderClass;


enum
{
  PROP_0,
  PROP_RECORDING,
  PROP_DEBUG_NODES,
  PROP_HIGHLIGHT_SEQUENCES,
  PROP_SELECTED_SEQUENCE,
  PROP_RECORD_EVENTS,
  PROP_DARK,
  LAST_PROP
};

static GParamSpec *props[LAST_PROP] = { NULL, };

G_DEFINE_TYPE (SitInspectorRecorder, sit_inspector_recorder, SIT_TYPE_WIDGET)

static void
recordings_clear_all (SitButton            *button,
                      SitInspectorRecorder *recorder)
{
  g_list_store_remove_all (G_LIST_STORE (recorder->recordings));
}

static const char *
node_type_name (SitRenderNodeType type)
{
  switch (type)
    {
    case SIT_NOT_A_RENDER_NODE:
    default:
      g_assert_not_reached ();
      return "Unknown";
    case SIT_CONTAINER_NODE:
      return "Container";
    case SIT_RENDER_DEBUG_NODE:
      return "Debug";
    case SIT_CAIRO_NODE:
      return "Cairo";
    case SIT_COLOR_NODE:
      return "Color";
    case SIT_LINEAR_GRADIENT_NODE:
      return "Linear Gradient";
    case SIT_REPEATING_LINEAR_GRADIENT_NODE:
      return "Repeating Linear Gradient";
    case SIT_RADIAL_GRADIENT_NODE:
      return "Radial Gradient";
    case SIT_REPEATING_RADIAL_GRADIENT_NODE:
      return "Repeating Radial Gradient";
    case SIT_CONIC_GRADIENT_NODE:
      return "Conic Gradient";
    case SIT_BORDER_NODE:
      return "Border";
    case SIT_TEXTURE_NODE:
      return "Texture";
    case SIT_TEXTURE_SCALE_NODE:
      return "Scaled Texture";
    case SIT_INSET_SHADOW_NODE:
      return "Inset Shadow";
    case SIT_OUTSET_SHADOW_NODE:
      return "Outset Shadow";
    case SIT_TRANSFORM_NODE:
      return "Transform";
    case SIT_OPACITY_NODE:
      return "Opacity";
    case SIT_COLOR_MATRIX_NODE:
      return "Color Matrix";
    case SIT_REPEAT_NODE:
      return "Repeat";
    case SIT_CLIP_NODE:
      return "Clip";
    case SIT_ROUNDED_CLIP_NODE:
      return "Rounded Clip";
    case SIT_FILL_NODE:
      return "Fill";
    case SIT_STROKE_NODE:
      return "Stroke";
    case SIT_SHADOW_NODE:
      return "Shadow";
    case SIT_BLEND_NODE:
      return "Blend";
    case SIT_MASK_NODE:
      return "Mask";
    case SIT_CROSS_FADE_NODE:
      return "CrossFade";
    case SIT_TEXT_NODE:
      return "Text";
    case SIT_BLUR_NODE:
      return "Blur";
    case SIT_GL_SHADER_NODE:
      return "GL Shader";
    case SIT_SUBSURFACE_NODE:
      return "Subsurface";
    case SIT_COMPONENT_TRANSFER_NODE:
      return "Component Transfer";
    case SIT_COPY_NODE:
      return "Copy";
    case SIT_PASTE_NODE:
      return "Paste";
    case SIT_COMPOSITE_NODE:
      return "Composite";
    case SIT_ISOLATION_NODE:
      return "Isolation";
    case SIT_DISPLACEMENT_NODE:
      return "Displacement";
    case SIT_ARITHMETIC_NODE:
      return "Arithmetic";
    }
}

static char *
node_name (SitRenderNode *node)
{
  switch (sit_render_node_get_node_type (node))
    {
    case SIT_NOT_A_RENDER_NODE:
    default:
      g_assert_not_reached ();
    case SIT_CONTAINER_NODE:
    case SIT_CAIRO_NODE:
    case SIT_LINEAR_GRADIENT_NODE:
    case SIT_REPEATING_LINEAR_GRADIENT_NODE:
    case SIT_RADIAL_GRADIENT_NODE:
    case SIT_REPEATING_RADIAL_GRADIENT_NODE:
    case SIT_CONIC_GRADIENT_NODE:
    case SIT_BORDER_NODE:
    case SIT_INSET_SHADOW_NODE:
    case SIT_OUTSET_SHADOW_NODE:
    case SIT_TRANSFORM_NODE:
    case SIT_OPACITY_NODE:
    case SIT_COLOR_MATRIX_NODE:
    case SIT_REPEAT_NODE:
    case SIT_CLIP_NODE:
    case SIT_ROUNDED_CLIP_NODE:
    case SIT_FILL_NODE:
    case SIT_STROKE_NODE:
    case SIT_SHADOW_NODE:
    case SIT_BLEND_NODE:
    case SIT_MASK_NODE:
    case SIT_CROSS_FADE_NODE:
    case SIT_TEXT_NODE:
    case SIT_BLUR_NODE:
    case SIT_GL_SHADER_NODE:
    case SIT_SUBSURFACE_NODE:
    case SIT_COMPONENT_TRANSFER_NODE:
    case SIT_COPY_NODE:
    case SIT_PASTE_NODE:
    case SIT_COMPOSITE_NODE:
    case SIT_ISOLATION_NODE:
    case SIT_DISPLACEMENT_NODE:
    case SIT_ARITHMETIC_NODE:
      return g_strdup (node_type_name (sit_render_node_get_node_type (node)));

    case SIT_RENDER_DEBUG_NODE:
      return g_strdup (sit_debug_node_get_message (node));

    case SIT_COLOR_NODE:
      return sit_color_to_string (sit_color_node_get_sit_color (node));

    case SIT_TEXTURE_NODE:
      {
        SitTexture *texture = sit_texture_node_get_texture (node);
        return g_strdup_printf ("%dx%d Texture", sit_texture_get_width (texture), sit_texture_get_height (texture));
      }
    case SIT_TEXTURE_SCALE_NODE:
      {
        SitTexture *texture = sit_texture_node_get_texture (node);
        return g_strdup_printf ("%dx%d Texture, Filter %d", sit_texture_get_width (texture), sit_texture_get_height (texture), sit_texture_scale_node_get_filter (node));
      }
    }
}

static SitContentProvider *
prepare_render_node_drag (SitDragSource  *source,
                          double          x,
                          double          y,
                          SitListItem    *list_item)
{
  SitTreeListRow *row_item;
  SitInspectorNodeWrapper *wrapper;
  SitRenderNode *node;

  row_item = sit_list_item_get_item (list_item);
  if (row_item == NULL)
    return NULL;

  wrapper = sit_tree_list_row_get_item (row_item);
  node = sit_inspector_node_wrapper_get_profile_node (wrapper);
  if (node == NULL)
    node = sit_inspector_node_wrapper_get_node (wrapper);
  g_object_unref (wrapper);

  return sit_content_provider_new_typed (SIT_TYPE_RENDER_NODE, node);
}

static void
setup_widget_for_render_node (SitSignalListItemFactory *factory,
                              SitListItem              *list_item)
{
  SitWidget *expander, *box, *child;
  SitDragSource *source;

  /* expander */
  expander = sit_tree_expander_new ();
  sit_list_item_set_child (list_item, expander);
  source = sit_drag_source_new ();
  g_signal_connect (source, "prepare", G_CALLBACK (prepare_render_node_drag), list_item);
  sit_widget_add_controller (expander, SIT_EVENT_CONTROLLER (source));

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 3);
  sit_tree_expander_set_child (SIT_TREE_EXPANDER (expander), box);

  /* icon */
  child = sit_image_new ();
  sit_box_append (SIT_BOX (box), child);

  /* name */
  child = sit_inscription_new (NULL);
  sit_widget_set_hexpand (child, TRUE);
  sit_box_append (SIT_BOX (box), child);
}

static void
bind_widget_for_render_node (SitSignalListItemFactory *factory,
                             SitListItem              *list_item)
{
  SitInspectorNodeWrapper *wrapper;
  SitRenderNode *node, *draw_node;
  SitPaintable *paintable;
  graphene_rect_t bounds;
  SitTreeListRow *row_item;
  SitWidget *expander, *box, *child;
  char *name;

  row_item = sit_list_item_get_item (list_item);
  wrapper = sit_tree_list_row_get_item (row_item);
  node = sit_inspector_node_wrapper_get_node (wrapper);
  draw_node = sit_inspector_node_wrapper_get_draw_node (wrapper);

  /* expander */
  expander = sit_list_item_get_child (list_item);
  sit_tree_expander_set_list_row (SIT_TREE_EXPANDER (expander), row_item);
  box = sit_tree_expander_get_child (SIT_TREE_EXPANDER (expander));

  /* icon */
  sit_render_node_get_bounds (draw_node, &bounds);
  paintable = sit_render_node_paintable_new (draw_node, &bounds);
  child = sit_widget_get_first_child (box);
  sit_image_set_from_paintable (SIT_IMAGE (child), paintable);
  g_object_unref (paintable);

  /* name */
  name = node_name (node);
  child = sit_widget_get_last_child (box);
  sit_inscription_set_text (SIT_INSCRIPTION (child), name);
  g_free (name);

  g_object_unref (wrapper);
}

static void
show_render_node (SitInspectorRecorder *recorder,
                  SitRenderNode        *node,
                  SitRenderNode        *profile_node)
{
  SitInspectorNodeWrapper *wrapper;
  SitRenderNode *draw_node;
  SitPaintable *paintable;
  graphene_rect_t bounds;

  if (strcmp (sit_stack_get_visible_child_name (SIT_STACK (recorder->recording_data_stack)), "frame_data") == 0)
    {
      draw_node = sit_render_node_replace_copy_paste (sit_render_node_ref (node));
      wrapper = sit_inspector_node_wrapper_new (node, profile_node, draw_node, "Root");

      g_list_store_splice (recorder->render_node_root_model,
                           0, g_list_model_get_n_items (G_LIST_MODEL (recorder->render_node_root_model)),
                           (gpointer[1]) { wrapper },
                           1);

      g_object_unref (wrapper);
      sit_render_node_unref (draw_node);
    }
  else
    {
      sit_render_node_get_bounds (node, &bounds);
      paintable = sit_render_node_paintable_new (node, &bounds);
      sit_picture_set_paintable (SIT_PICTURE (recorder->event_view), paintable);
      g_object_unref (paintable);
    }
}

static void
setup_label (SitSignalListItemFactory *factory,
             SitListItem              *list_item)
{
  SitWidget *label;

  label = sit_label_new (NULL);
  sit_label_set_xalign (SIT_LABEL (label), 0.);
  sit_list_item_set_child (list_item, label);
}

static void
bind_property_name (SitSignalListItemFactory *factory,
                    SitListItem              *list_item)
{
  SitWidget *label;
  ObjectProperty *property;

  property = sit_list_item_get_item (list_item);
  label = sit_list_item_get_child (list_item);
  sit_label_set_text (SIT_LABEL (label), property->name);
}

static void
setup_value_widgets (SitSignalListItemFactory *factory,
                     SitListItem              *list_item)
{
  SitWidget *label;
  SitWidget *picture;
  SitWidget *box;

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
  label = sit_label_new (NULL);
  sit_label_set_xalign (SIT_LABEL (label), 0.);
  sit_label_set_selectable (SIT_LABEL (label), TRUE);
  sit_box_append (SIT_BOX (box), label);
  picture = sit_picture_new ();
  sit_picture_set_can_shrink (SIT_PICTURE (picture), TRUE);
  sit_picture_set_content_fit (SIT_PICTURE (picture), SIT_CONTENT_FIT_CONTAIN);
  sit_box_append (SIT_BOX (box), picture);
  sit_list_item_set_child (list_item, box);
}

static void
bind_value_widgets (SitSignalListItemFactory *factory,
                    SitListItem              *list_item)
{
  SitWidget *box, *label, *picture;
  ObjectProperty *property;

  property = sit_list_item_get_item (list_item);
  box = sit_list_item_get_child (list_item);
  label = sit_widget_get_first_child (box);
  picture = sit_widget_get_next_sibling (label);
  sit_label_set_text (SIT_LABEL (label), property->value);
  sit_widget_set_visible (picture, property->texture != NULL);
  if (property->texture)
    sit_picture_set_paintable (SIT_PICTURE (picture), SIT_PAINTABLE (property->texture));
}

static SitRenderNode *
make_dot (double x, double y)
{
  SitRenderNode *dot;
  SitRenderNode *nodes[3];
  SitRoundedRect rr;
  float widths[4] = { 1, 1, 1, 1 };
  SitRGBA colors[4] = {
    { 1, 0, 0, 1 },
    { 1, 0, 0, 1 },
    { 1, 0, 0, 1 },
    { 1, 0, 0, 1 },
  };

  nodes[0] = sit_color_node_new (&colors[0], &GRAPHENE_RECT_INIT (x - 7.5, y - 0.5, 15, 1));
  nodes[1] = sit_color_node_new (&colors[0], &GRAPHENE_RECT_INIT (x - 0.5, y - 7.5, 1, 15));
  nodes[2] = sit_border_node_new (sit_rounded_rect_init (&rr,
                                                         &GRAPHENE_RECT_INIT (x - 5, y - 5, 10, 10),
                                                         &GRAPHENE_SIZE_INIT (5, 5),
                                                         &GRAPHENE_SIZE_INIT (5, 5),
                                                         &GRAPHENE_SIZE_INIT (5, 5),
                                                         &GRAPHENE_SIZE_INIT (5, 5)),
                                  widths,
                                  colors);

  dot = sit_container_node_new (nodes, 3);

  sit_render_node_unref (nodes[0]);
  sit_render_node_unref (nodes[1]);
  sit_render_node_unref (nodes[2]);

  return dot;
}

static SitRenderNode *
make_rect (const graphene_rect_t *bounds)
{
  return sit_color_node_new (&(SitRGBA){ 0.2, 0, 0, 0.2 }, bounds);
}

static SitRenderNode *
make_event_node (SitEvent              *event,
                 SitRenderNode         *frame,
                 const graphene_rect_t *bounds)
{
  double x, y;
  SitRenderNode *nodes[3];
  int n_nodes = 0;
  SitRenderNode *node;

  if (!frame)
    return NULL;

  nodes[n_nodes++] = sit_render_node_ref (frame);

  if (bounds)
    nodes[n_nodes++] = make_rect (bounds);

  if (sit_event_get_position (event, &x, &y))
    nodes[n_nodes++] = make_dot (x, y);

  if (n_nodes == 1)
    return nodes[0];

  node = sit_container_node_new (nodes, n_nodes);

  for (int i = 0; i < n_nodes; i++)
    sit_render_node_unref (nodes[i]);

  return node;
}

static void populate_event_properties (GListStore *store,
                                       SitRenderNode *node,
                                       SitInspectorEventRecording *recording);

static void
recording_selected (SitSingleSelection   *selection,
                    GParamSpec           *pspec,
                    SitInspectorRecorder *recorder)
{
  SitInspectorRecording *recording;
  SitEventSequence *selected_sequence = NULL;

  if (recorder->recordings == NULL)
    {
      sit_stack_set_visible_child_name (SIT_STACK (recorder->recording_data_stack), "no_data");
      return;
    }

  recording = sit_single_selection_get_selected_item (selection);

  if (SIT_INSPECTOR_IS_RENDER_RECORDING (recording))
    {
      sit_stack_set_visible_child_name (SIT_STACK (recorder->recording_data_stack), "frame_data");

      show_render_node (recorder,
                        sit_inspector_render_recording_get_node (SIT_INSPECTOR_RENDER_RECORDING (recording)),
                        sit_inspector_render_recording_get_profile_node (SIT_INSPECTOR_RENDER_RECORDING (recording)));
    }
  else if (SIT_INSPECTOR_IS_EVENT_RECORDING (recording))
    {
      SitEvent *event;
      SitRenderNode *node = NULL;

      sit_stack_set_visible_child_name (SIT_STACK (recorder->recording_data_stack), "event_data");

      event = sit_inspector_event_recording_get_event (SIT_INSPECTOR_EVENT_RECORDING (recording));

      for (guint pos = sit_single_selection_get_selected (selection) - 1; pos > 0; pos--)
        {
          SitInspectorRecording *item = g_list_model_get_item (G_LIST_MODEL (selection), pos);

          g_object_unref (item);
          if (SIT_INSPECTOR_IS_RENDER_RECORDING (item) &&
              sit_event_get_surface (event) == sit_inspector_render_recording_get_surface (SIT_INSPECTOR_RENDER_RECORDING (item)))
            {
              node = sit_inspector_render_recording_get_node (SIT_INSPECTOR_RENDER_RECORDING (item));

              if (node)
                {
                  SitRenderNode *temp;

                  temp = make_event_node (event, node, NULL);
                  show_render_node (recorder, temp, NULL);
                  sit_render_node_unref (temp);
                }

              break;
            }
        }

      populate_event_properties (recorder->event_properties, node, SIT_INSPECTOR_EVENT_RECORDING (recording));

      if (recorder->highlight_sequences)
        selected_sequence = sit_event_get_event_sequence (event);
    }
  else
    {
      sit_stack_set_visible_child_name (SIT_STACK (recorder->recording_data_stack), "no_data");

      sit_picture_set_paintable (SIT_PICTURE (recorder->render_node_view), NULL);
      g_list_store_remove_all (recorder->render_node_root_model);
    }

  sit_inspector_recorder_set_selected_sequence (recorder, selected_sequence);
}

static SitTexture *
get_color2_texture (const SitColor *color)
{
  SitMemoryTextureBuilder *builder;
  SitTexture *texture;
  gsize stride;
  guchar *data;
  GBytes *bytes;
  int width = 30;
  int height = 30;

  stride = width * 4 * sizeof (float);
  data = g_malloc (stride * height);
  for (int i = 0; i < width * height; i++)
    memcpy (data + 4 * sizeof (float) * i, color->values, 4 * sizeof (float));

  bytes = g_bytes_new_take (data, stride * height);

  builder = sit_memory_texture_builder_new ();
  sit_memory_texture_builder_set_bytes (builder, bytes);
  sit_memory_texture_builder_set_stride (builder, stride);
  sit_memory_texture_builder_set_width (builder, 30);
  sit_memory_texture_builder_set_height (builder, 30);
  sit_memory_texture_builder_set_format (builder, SIT_MEMORY_R32G32B32A32_FLOAT);
  sit_memory_texture_builder_set_color_state (builder, color->color_state);

  texture = sit_memory_texture_builder_build (builder);

  g_object_unref (builder);
  g_bytes_unref (bytes);

  return texture;
}

static SitTexture *
get_linear_gradient_texture (gsize n_stops, const SitGradientStop *stops)
{
  cairo_surface_t *surface;
  cairo_t *cr;
  cairo_pattern_t *pattern;
  SitTexture *texture;
  int i;

  surface = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, 90, 30);
  cr = cairo_create (surface);

  pattern = cairo_pattern_create_linear (0, 0, 90, 0);
  for (i = 0; i < n_stops; i++)
    sit_cairo_pattern_add_color_stop_color (pattern, SIT_COLOR_STATE_SRGB, stops[i].offset, &stops[i].color);

  cairo_set_source (cr, pattern);
  cairo_pattern_destroy (pattern);
  cairo_rectangle (cr, 0, 0, 90, 30);
  cairo_fill (cr);
  cairo_destroy (cr);

  texture = sit_texture_new_for_surface (surface);
  cairo_surface_destroy (surface);

  return texture;
}

static void
list_store_add_object_property (GListStore    *store,
                                const char    *name,
                                const char    *value,
                                SitTexture    *texture,
                                SitRenderNode *node)
{
  gpointer object = object_property_new (name, value, texture, node);
  g_list_store_append (store, object);
  g_object_unref (object);
}

static void
add_text_row (GListStore *store,
              const char *name,
              const char *format,
              ...) G_GNUC_PRINTF(3, 4);
static void
add_text_row (GListStore *store,
              const char *name,
              const char *format,
              ...)
{
  va_list args;
  char *text;

  va_start (args, format);
  text = g_strdup_vprintf (format, args);
  va_end (args);
  list_store_add_object_property (store, name, text, NULL, NULL);
  g_free (text);
}

static void
add_color_row (GListStore     *store,
               const char     *name,
               const SitColor *color)
{
  char *text;
  SitTexture *texture;

  text = sit_color_to_string (color);
  texture = get_color2_texture (color);
  list_store_add_object_property (store, name, text, texture, NULL);
  g_free (text);
  g_object_unref (texture);
}

static void
add_int_row (GListStore  *store,
             const char  *name,
             int          value)
{
  add_text_row (store, name, "%d", value);
}

static void
add_uint_row (GListStore         *store,
              const char         *name,
              unsigned long long  value)
{
  add_text_row (store, name, "%llu", value);
}

static void
add_boolean_row (GListStore  *store,
                 const char  *name,
                 gboolean     value)
{
  add_text_row (store, name, value ? "TRUE" : "FALSE");
}

static void
add_float_row (GListStore  *store,
               const char  *name,
               float        value)
{
  add_text_row (store, name, "%.2f", value);
}

static const char *
enum_to_nick (GType type,
              int   value)
{
  GEnumClass *class;
  GEnumValue *v;

  class = g_type_class_ref (type);
  v = g_enum_get_value (class, value);
  g_type_class_unref (class);

  return v->value_nick;
}

static const char *
hue_interpolation_to_string (SitHueInterpolation value)
{
  const char *name[] = { "shorter", "longer", "increasing", "decreasing" };

  return name[value];
}

static void
add_texture_rows (GListStore *store,
                  SitTexture *texture)
{
  list_store_add_object_property (store, "Texture", NULL, texture, NULL);
  add_text_row (store, "Type", "%s", G_OBJECT_TYPE_NAME (texture));
  add_text_row (store, "Size", "%u x %u", sit_texture_get_width (texture), sit_texture_get_height (texture));
  add_text_row (store, "Format", "%s (%s)",
                sit_memory_format_get_name (sit_texture_get_format (texture)),
                enum_to_nick (SIT_TYPE_MEMORY_FORMAT, sit_texture_get_format (texture)));
  add_text_row (store, "Color State", "%s", sit_color_state_get_name (sit_texture_get_color_state (texture)));

  if (SIT_IS_MEMORY_TEXTURE (texture))
    {
      const SitMemoryLayout *layout;

      layout = sit_memory_texture_get_layout (SIT_MEMORY_TEXTURE (texture));
      add_uint_row (store, "Buffer Size", layout->size);
      switch (sit_memory_format_get_n_planes (layout->format))
        {
        case 1:
          if (layout->planes[0].offset)
            add_uint_row (store, "Offset", layout->planes[0].offset);
          add_uint_row (store, "Stride", layout->planes[0].stride);
          break;

        case 2:
          add_text_row (store, "Offsets", "%zu, %zu",
                        layout->planes[0].offset, layout->planes[1].offset);
          add_text_row (store, "Strides", "%zu, %zu",
                        layout->planes[0].stride, layout->planes[1].stride);
          break;

        case 3:
          add_text_row (store, "Offsets", "%zu, %zu, %zu",
                        layout->planes[0].offset, layout->planes[1].offset, layout->planes[2].offset);
          add_text_row (store, "Strides", "%zu, %zu, %zu",
                        layout->planes[0].stride, layout->planes[1].stride, layout->planes[2].stride);
          break;
        
        case 4:
          add_text_row (store, "Offsets", "%zu, %zu, %zu, %zu",
                        layout->planes[0].offset, layout->planes[1].offset,
                        layout->planes[2].offset, layout->planes[3].offset);
          add_text_row (store, "Strides", "%zu, %zu, %zu, %zu",
                        layout->planes[0].stride, layout->planes[1].stride,
                        layout->planes[2].stride, layout->planes[3].stride);
          break;

        default:
          g_assert_not_reached ();
          break;
        }
    }
  else if (SIT_IS_GL_TEXTURE (texture))
    {
      add_uint_row (store, "Texture Id", sit_gl_texture_get_id (SIT_GL_TEXTURE (texture)));
      add_text_row (store, "Mipmap", sit_gl_texture_has_mipmap (SIT_GL_TEXTURE (texture)) ? "yes" : "no");
      add_text_row (store, "Sync", sit_gl_texture_get_sync (SIT_GL_TEXTURE (texture)) ? "yes" : "no");
    }
  else if (SIT_IS_DMABUF_TEXTURE (texture))
    {
      const SitDmabuf *dmabuf = sit_dmabuf_texture_get_dmabuf (SIT_DMABUF_TEXTURE (texture));
      unsigned i;

      add_text_row (store, "Dmabuf Format", "%.4s:%#" G_GINT64_MODIFIER "x", (char *) &dmabuf->fourcc, dmabuf->modifier);
      add_uint_row (store, "Planes", dmabuf->n_planes);
      for (i = 0; i < dmabuf->n_planes; i++)
        {
          char *name = g_strdup_printf ("File Descriptor %u", i);
          add_int_row (store, name, dmabuf->planes[i].fd);
          g_free (name);
          name = g_strdup_printf ("Stride %u", i);
          add_uint_row (store, name, dmabuf->planes[i].stride);
          g_free (name);
          name = g_strdup_printf ("Offset %u", i);
          add_uint_row (store, name, dmabuf->planes[i].offset);
          g_free (name);
        }
    }
}

static void
add_rect_row (GListStore            *store,
              const char            *label,
              const graphene_rect_t *rect)
{
  add_text_row (store, label,
                       "(%.2f, %.2f) to (%.2f, %.2f) - %.2f x %.2f",
                       rect->origin.x,
                       rect->origin.y,
                       rect->origin.x + rect->size.width,
                       rect->origin.y + rect->size.height,
                       rect->size.width,
                       rect->size.height);
}

static void
populate_render_node_properties (GListStore            *store,
                                 SitRenderNode         *node,
                                 const char            *role,
                                 const SitDebugProfile *profile)
{
  graphene_rect_t bounds, opaque;

  g_list_store_remove_all (store);

  sit_render_node_get_bounds (node, &bounds);

  if (role)
    add_text_row (store, "Role", "%s", role);

  add_text_row (store, "Type", "%s", node_type_name (sit_render_node_get_node_type (node)));

  add_rect_row (store, "Bounds", &bounds);

  if (sit_render_node_get_opaque_rect (node, &opaque))
    add_rect_row (store, "Opaque", &opaque);
  else
    add_text_row (store, "Opaque", "no");

  switch (sit_render_node_get_node_type (node))
    {
    case SIT_CAIRO_NODE:
      {
        SitTexture *texture;
        cairo_surface_t *drawn_surface;
        cairo_t *cr;

        drawn_surface = cairo_image_surface_create (CAIRO_FORMAT_ARGB32,
                                                    ceilf (node->bounds.size.width),
                                                    ceilf (node->bounds.size.height));
        cr = cairo_create (drawn_surface);
        cairo_save (cr);
        cairo_translate (cr, -node->bounds.origin.x, -node->bounds.origin.y);
        sit_render_node_draw (node, cr);
        cairo_restore (cr);

        cairo_destroy (cr);

        texture = sit_texture_new_for_surface (drawn_surface);
        cairo_surface_destroy (drawn_surface);

        list_store_add_object_property (store, "Surface", NULL, texture, NULL);
        g_object_unref (texture);
      }
      break;

    case SIT_TEXTURE_NODE:
      {
        SitTexture *texture = sit_texture_node_get_texture (node);

        add_texture_rows (store, texture);
      }
      break;

    case SIT_TEXTURE_SCALE_NODE:
      {
        SitTexture *texture = sit_texture_scale_node_get_texture (node);
        SitScalingFilter filter = sit_texture_scale_node_get_filter (node);
        gchar *tmp;

        add_texture_rows (store, texture);

        tmp = g_enum_to_string (SIT_TYPE_SCALING_FILTER, filter);
        add_text_row (store, "Filter", "%s", tmp);
        g_free (tmp);
      }
      break;

    case SIT_COLOR_NODE:
      add_color_row (store, "Color", sit_color_node_get_sit_color (node));
      break;

    case SIT_LINEAR_GRADIENT_NODE:
    case SIT_REPEATING_LINEAR_GRADIENT_NODE:
      {
        const graphene_point_t *start = sit_linear_gradient_node_get_start (node);
        const graphene_point_t *end = sit_linear_gradient_node_get_end (node);
        const SitGradient *gradient = sit_gradient_node_get_gradient (node);
        const gsize n_stops = sit_gradient_get_n_stops (gradient);
        const SitGradientStop *stops = sit_gradient_get_stops (gradient);
        SitColorState *interpolation = sit_gradient_get_interpolation (gradient);
        SitHueInterpolation hue_interpolation = sit_gradient_get_hue_interpolation (gradient);
        gboolean premultiplied = sit_gradient_get_premultiplied (gradient);
        int i;
        GString *s;
        SitTexture *texture;

        add_text_row (store, "Direction", "%.2f %.2f ⟶ %.2f %.2f", start->x, start->y, end->x, end->y);
        add_text_row (store, "Interpolation", "%s", sit_color_state_get_name (interpolation));
        add_text_row (store, "Hue Interpolation", "%s", hue_interpolation_to_string (hue_interpolation));
        add_boolean_row (store, "Premultiplied", premultiplied);

        s = g_string_new ("");
        for (i = 0; i < n_stops; i++)
          {
            if (i > 0 && stops[i].transition_hint != 0.5)
              g_string_append_printf (s, "⟝ %.2f ⟞\n", stops[i].transition_hint);
            g_string_append_printf (s, "%.2f, ", stops[i].offset);
            sit_color_print (&stops[i].color, s);
            g_string_append_c (s, '\n');
          }

        texture = get_linear_gradient_texture (n_stops, stops);
        list_store_add_object_property (store, "Color Stops", s->str, texture, NULL);
        g_object_unref (texture);

        g_string_free (s, TRUE);
      }
      break;

    case SIT_RADIAL_GRADIENT_NODE:
    case SIT_REPEATING_RADIAL_GRADIENT_NODE:
      {
        const graphene_point_t *center = sit_radial_gradient_node_get_center (node);
        const float start = sit_radial_gradient_node_get_start (node);
        const float end = sit_radial_gradient_node_get_end (node);
        const float hradius = sit_radial_gradient_node_get_hradius (node);
        const float vradius = sit_radial_gradient_node_get_vradius (node);
        const SitGradient *gradient = sit_gradient_node_get_gradient (node);
        const gsize n_stops = sit_gradient_get_n_stops (gradient);
        const SitGradientStop *stops = sit_gradient_get_stops (gradient);
        SitColorState *interpolation = sit_gradient_get_interpolation (gradient);
        SitHueInterpolation hue_interpolation = sit_gradient_get_hue_interpolation (gradient);
        gboolean premultiplied = sit_gradient_get_premultiplied (gradient);

        int i;
        GString *s;
        SitTexture *texture;

        add_text_row (store, "Center", "%.2f, %.2f", center->x, center->y);
        add_text_row (store, "Direction", "%.2f ⟶  %.2f", start, end);
        add_text_row (store, "Radius", "%.2f, %.2f", hradius, vradius);
        add_text_row (store, "Interpolation", "%s", sit_color_state_get_name (interpolation));
        add_text_row (store, "Hue Interpolation", "%s", hue_interpolation_to_string (hue_interpolation));
        add_boolean_row (store, "Premultiplied", premultiplied);

        s = g_string_new ("");
        for (i = 0; i < n_stops; i++)
          {
            if (i > 0 && stops[i].transition_hint != 0.5)
              g_string_append_printf (s, "⟝ %.2f ⟞\n", stops[i].transition_hint);
            g_string_append_printf (s, "%.2f, ", stops[i].offset);
            sit_color_print (&stops[i].color, s);
            g_string_append_c (s, '\n');
          }

        texture = get_linear_gradient_texture (n_stops, stops);
        list_store_add_object_property (store, "Color Stops", s->str, texture, NULL);
        g_object_unref (texture);

        g_string_free (s, TRUE);
      }
      break;

    case SIT_CONIC_GRADIENT_NODE:
      {
        const graphene_point_t *center = sit_conic_gradient_node_get_center (node);
        const float rotation = sit_conic_gradient_node_get_rotation (node);
        const SitGradient *gradient = sit_gradient_node_get_gradient (node);
        const gsize n_stops = sit_gradient_get_n_stops (gradient);
        const SitGradientStop *stops = sit_gradient_get_stops (gradient);
        SitColorState *interpolation = sit_gradient_get_interpolation (gradient);
        SitHueInterpolation hue_interpolation = sit_gradient_get_hue_interpolation (gradient);
        gboolean premultiplied = sit_gradient_get_premultiplied (gradient);
        gsize i;
        GString *s;
        SitTexture *texture;

        add_text_row (store, "Center", "%.2f, %.2f", center->x, center->y);
        add_text_row (store, "Rotation", "%.2f", rotation);
        add_text_row (store, "Interpolation", "%s", sit_color_state_get_name (interpolation));
        add_text_row (store, "Hue Interpolation", "%s", hue_interpolation_to_string (hue_interpolation));
        add_boolean_row (store, "Premultiplied", premultiplied);

        s = g_string_new ("");
        for (i = 0; i < n_stops; i++)
          {
            if (i > 0 && stops[i].transition_hint != 0.5)
              g_string_append_printf (s, "⟝ %.2f ⟞\n", stops[i].transition_hint);
            g_string_append_printf (s, "%.2f, ", stops[i].offset);
            sit_color_print (&stops[i].color, s);
            g_string_append_c (s, '\n');
          }

        texture = get_linear_gradient_texture (n_stops, stops);
        list_store_add_object_property (store, "Color Stops", s->str, texture, NULL);
        g_object_unref (texture);

        g_string_free (s, TRUE);
      }
      break;

    case SIT_TEXT_NODE:
      {
        const PangoFont *font = sit_text_node_get_font (node);
        const graphene_point_t *offset = sit_text_node_get_offset (node);
        PangoFontDescription *desc;
        GString *s;
        gchar *tmp;
        cairo_scaled_font_t *sf;
        cairo_font_options_t *options;
        cairo_hint_style_t hint_style;
        cairo_antialias_t antialias;
        cairo_hint_metrics_t hint_metrics;

        desc = pango_font_describe ((PangoFont *)font);
        tmp = pango_font_description_to_string (desc);
        add_text_row (store, "Font", "%s", tmp);
        g_free (tmp);
        pango_font_description_free (desc);

        sf = pango_cairo_font_get_scaled_font (PANGO_CAIRO_FONT (font));
        options = cairo_font_options_create ();
        cairo_scaled_font_get_font_options (sf, options);
        hint_style = cairo_font_options_get_hint_style (options);
        antialias = cairo_font_options_get_antialias (options);
        hint_metrics = cairo_font_options_get_hint_metrics (options);
        cairo_font_options_destroy (options);

        add_text_row (store, "Hint Style", "%s", enum_to_nick (CAIRO_GOBJECT_TYPE_HINT_STYLE, hint_style));
        add_text_row (store, "Antialias", "%s", enum_to_nick (CAIRO_GOBJECT_TYPE_ANTIALIAS, antialias));
        add_text_row (store, "Hint Metrics", "%s", enum_to_nick (CAIRO_GOBJECT_TYPE_HINT_METRICS, hint_metrics));

        s = g_string_sized_new (0);
        sit_text_node_serialize_glyphs (node, s);
        add_text_row (store, "Glyphs", "%s", s->str);
        g_string_free (s, TRUE);

        add_text_row (store, "Position", "%.2f %.2f", offset->x, offset->y);

        add_color_row (store, "Color", sit_text_node_get_sit_color (node));
      }
      break;

    case SIT_BORDER_NODE:
      {
        const char *name[4] = { "Top", "Right", "Bottom", "Left" };
        const float *widths = sit_border_node_get_widths (node);
        const SitColor *colors = sit_border_node_get_sit_colors (node);
        int i;

        for (i = 0; i < 4; i++)
          {
            SitTexture *texture;
            char *text, *tmp;

            text = sit_color_to_string (&colors[i]);
            tmp = g_strdup_printf ("%.2f, %s", widths[i], text);
            texture = get_color2_texture (&colors[i]);
            list_store_add_object_property (store, name[i], tmp, texture, NULL);
            g_object_unref (texture);

            g_free (text);
            g_free (tmp);
          }
      }
      break;

    case SIT_OPACITY_NODE:
      add_float_row (store, "Opacity", sit_opacity_node_get_opacity (node));
      break;

    case SIT_CROSS_FADE_NODE:
      add_float_row (store, "Progress", sit_cross_fade_node_get_progress (node));
      break;

    case SIT_BLEND_NODE:
      {
        SitBlendMode mode = sit_blend_node_get_blend_mode (node);
        add_text_row (store, "Blendmode", "%s", enum_to_nick (SIT_TYPE_BLEND_MODE, mode));
        add_text_row (store, "Color State", "%s", sit_color_state_get_name (sit_blend_node_get_color_state (node)));
      }
      break;

    case SIT_MASK_NODE:
      {
        SitMaskMode mode = sit_mask_node_get_mask_mode (node);
        gchar *tmp = g_enum_to_string (SIT_TYPE_MASK_MODE, mode);
        add_text_row (store, "Mask mode", "%s", tmp);
        g_free (tmp);
      }
      break;

    case SIT_BLUR_NODE:
      add_float_row (store, "Radius", sit_blur_node_get_radius (node));
      break;

    case SIT_GL_SHADER_NODE:
      {
G_GNUC_BEGIN_IGNORE_DEPRECATIONS
        SitGLShader *shader = sit_gl_shader_node_get_shader (node);
        GBytes *args = sit_gl_shader_node_get_args (node);
        int i;

        add_int_row (store, "Required textures", sit_gl_shader_get_n_textures (shader));
        for (i = 0; i < sit_gl_shader_get_n_uniforms (shader); i++)
          {
            const char *name;
            char *title;

            name = sit_gl_shader_get_uniform_name (shader, i);
            title = g_strdup_printf ("Uniform %s", name);

            switch (sit_gl_shader_get_uniform_type (shader, i))
              {
              case SIT_GL_UNIFORM_TYPE_NONE:
              default:
                g_assert_not_reached ();
                break;

              case SIT_GL_UNIFORM_TYPE_FLOAT:
                add_float_row (store, title,
                               sit_gl_shader_get_arg_float (shader, args, i));
                break;

              case SIT_GL_UNIFORM_TYPE_INT:
                add_int_row (store, title,
                             sit_gl_shader_get_arg_int (shader, args, i));
                break;

              case SIT_GL_UNIFORM_TYPE_UINT:
                add_uint_row (store, title,
                              sit_gl_shader_get_arg_uint (shader, args, i));
                break;

              case SIT_GL_UNIFORM_TYPE_BOOL:
                add_boolean_row (store, title,
                                 sit_gl_shader_get_arg_bool (shader, args, i));
                break;

              case SIT_GL_UNIFORM_TYPE_VEC2:
                {
                  graphene_vec2_t v;
                  sit_gl_shader_get_arg_vec2 (shader, args, i, &v);
                  float x = graphene_vec2_get_x (&v);
                  float y = graphene_vec2_get_x (&v);
                  add_text_row (store, title, "%.2f %.2f", x, y);
                }
                break;

              case SIT_GL_UNIFORM_TYPE_VEC3:
                {
                  graphene_vec3_t v;
                  sit_gl_shader_get_arg_vec3 (shader, args, i, &v);
                  float x = graphene_vec3_get_x (&v);
                  float y = graphene_vec3_get_y (&v);
                  float z = graphene_vec3_get_z (&v);
                  add_text_row (store, title, "%.2f %.2f %.2f", x, y, z);
                }
                break;

              case SIT_GL_UNIFORM_TYPE_VEC4:
                {
                  graphene_vec4_t v;
                  sit_gl_shader_get_arg_vec4 (shader, args, i, &v);
                  float x = graphene_vec4_get_x (&v);
                  float y = graphene_vec4_get_y (&v);
                  float z = graphene_vec4_get_z (&v);
                  float w = graphene_vec4_get_w (&v);
                  add_text_row (store, title, "%.2f %.2f %.2f %.2f", x, y, z, w);
                }
                break;
              }
            g_free (title);
          }
G_GNUC_END_IGNORE_DEPRECATIONS
      }
      break;

    case SIT_INSET_SHADOW_NODE:
      {
        const SitColor *color = sit_inset_shadow_node_get_sit_color (node);
        float dx = sit_inset_shadow_node_get_dx (node);
        float dy = sit_inset_shadow_node_get_dy (node);
        float spread = sit_inset_shadow_node_get_spread (node);
        float radius = sit_inset_shadow_node_get_blur_radius (node);

        add_color_row (store, "Color", color);

        add_text_row (store, "Offset", "%.2f %.2f", dx, dy);

        add_float_row (store, "Spread", spread);
        add_float_row (store, "Radius", radius);
      }
      break;

    case SIT_OUTSET_SHADOW_NODE:
      {
        const SitRoundedRect *outline = sit_outset_shadow_node_get_outline (node);
        const SitColor *color = sit_outset_shadow_node_get_sit_color (node);
        float dx = sit_outset_shadow_node_get_dx (node);
        float dy = sit_outset_shadow_node_get_dy (node);
        float spread = sit_outset_shadow_node_get_spread (node);
        float radius = sit_outset_shadow_node_get_blur_radius (node);
        float rect[12];

        sit_rounded_rect_to_float (outline, graphene_point_zero (), rect);
        add_rect_row (store, "Outline", &outline->bounds);

        add_color_row (store, "Color", color);

        add_text_row (store, "Offset", "%.2f %.2f", dx, dy);

        add_float_row (store, "Spread", spread);
        add_float_row (store, "Radius", radius);
      }
      break;

    case SIT_REPEAT_NODE:
      {
        const graphene_rect_t *child_bounds = sit_repeat_node_get_child_bounds (node);

        add_rect_row (store, "Child Bounds", child_bounds);
      }
      break;

    case SIT_COLOR_MATRIX_NODE:
      {
        const graphene_matrix_t *matrix = sit_color_matrix_node_get_color_matrix (node);
        const graphene_vec4_t *offset = sit_color_matrix_node_get_color_offset (node);

        add_text_row (store, "Matrix",
                             "% .2f % .2f % .2f % .2f\n"
                             "% .2f % .2f % .2f % .2f\n"
                             "% .2f % .2f % .2f % .2f\n"
                             "% .2f % .2f % .2f % .2f",
                             graphene_matrix_get_value (matrix, 0, 0),
                             graphene_matrix_get_value (matrix, 0, 1),
                             graphene_matrix_get_value (matrix, 0, 2),
                             graphene_matrix_get_value (matrix, 0, 3),
                             graphene_matrix_get_value (matrix, 1, 0),
                             graphene_matrix_get_value (matrix, 1, 1),
                             graphene_matrix_get_value (matrix, 1, 2),
                             graphene_matrix_get_value (matrix, 1, 3),
                             graphene_matrix_get_value (matrix, 2, 0),
                             graphene_matrix_get_value (matrix, 2, 1),
                             graphene_matrix_get_value (matrix, 2, 2),
                             graphene_matrix_get_value (matrix, 2, 3),
                             graphene_matrix_get_value (matrix, 3, 0),
                             graphene_matrix_get_value (matrix, 3, 1),
                             graphene_matrix_get_value (matrix, 3, 2),
                             graphene_matrix_get_value (matrix, 3, 3));
        add_text_row (store, "Offset",
                             "%.2f %.2f %.2f %.2f",
                             graphene_vec4_get_x (offset),
                             graphene_vec4_get_y (offset),
                             graphene_vec4_get_z (offset),
                             graphene_vec4_get_w (offset));
        add_text_row (store, "Color State", "%s", sit_color_state_get_name (sit_color_matrix_node_get_color_state (node)));
      }
      break;

    case SIT_CLIP_NODE:
      {
        const graphene_rect_t *clip = sit_clip_node_get_clip (node);
        add_rect_row (store, "Clip", clip);
      }
      break;

    case SIT_ROUNDED_CLIP_NODE:
      {
        const SitRoundedRect *clip = sit_rounded_clip_node_get_clip (node);
        add_rect_row (store, "Clip", &clip->bounds);

        add_text_row (store, "Top Left Corner Size", "%.2f x %.2f", clip->corner[0].width, clip->corner[0].height);
        add_text_row (store, "Top Right Corner Size", "%.2f x %.2f", clip->corner[1].width, clip->corner[1].height);
        add_text_row (store, "Bottom Right Corner Size", "%.2f x %.2f", clip->corner[2].width, clip->corner[2].height);
        add_text_row (store, "Bottom Left Corner Size", "%.2f x %.2f", clip->corner[3].width, clip->corner[3].height);
      }
      break;

    case SIT_FILL_NODE:
      {
        SitPath *path = sit_fill_node_get_path (node);
        SitFillRule fill_rule = sit_fill_node_get_fill_rule (node);
        char *tmp;

        tmp = sit_path_to_string (path);
        add_text_row (store, "Path", "%s", tmp);
        g_free (tmp);

        add_text_row (store, "Fill rule", "%s", enum_to_nick (SIT_TYPE_FILL_RULE, fill_rule));
      }
      break;

    case SIT_STROKE_NODE:
      {
        SitPath *path = sit_stroke_node_get_path (node);
        const SitStroke *stroke = sit_stroke_node_get_stroke (node);
        SitLineCap line_cap = sit_stroke_get_line_cap (stroke);
        SitLineJoin line_join = sit_stroke_get_line_join (stroke);
        char *tmp;

        tmp = sit_path_to_string (path);
        add_text_row (store, "Path", "%s", tmp);
        g_free (tmp);

        add_text_row (store, "Line width", "%.2f", sit_stroke_get_line_width (stroke));
        add_text_row (store, "Line cap", "%s", enum_to_nick (SIT_TYPE_LINE_CAP, line_cap));
        add_text_row (store, "Line join", "%s", enum_to_nick (SIT_TYPE_LINE_JOIN, line_join));
      }
      break;

    case SIT_CONTAINER_NODE:
      add_uint_row (store, "Children", sit_container_node_get_n_children (node));
      break;

    case SIT_RENDER_DEBUG_NODE:
      add_text_row (store, "Message", "%s", sit_debug_node_get_message (node));
      break;

    case SIT_SHADOW_NODE:
      {
        int i;

        for (i = 0; i < sit_shadow_node_get_n_shadows (node); i++)
          {
            char *label;
            const SitShadowEntry *shadow = sit_shadow_node_get_shadow_entry (node, i);

            label = g_strdup_printf ("Color %d", i);
            add_color_row (store, label, &shadow->color);
            g_free (label);

            label = g_strdup_printf ("Offset %d", i);
            add_text_row (store, label, "%.2f %.2f", shadow->offset.x, shadow->offset.y);
            g_free (label);

            label = g_strdup_printf ("Radius %d", i);
            add_float_row (store, label, shadow->radius);
            g_free (label);
          }
      }
      break;

    case SIT_TRANSFORM_NODE:
      {
        static const char * category_names[] = {
          [SIT_FINE_TRANSFORM_CATEGORY_UNKNOWN] = "unknown",
          [SIT_FINE_TRANSFORM_CATEGORY_ANY] = "any",
          [SIT_FINE_TRANSFORM_CATEGORY_3D] = "3D",
          [SIT_FINE_TRANSFORM_CATEGORY_2D] = "2D",
          [SIT_FINE_TRANSFORM_CATEGORY_2D_DIHEDRAL] = "2D dihedral",
          [SIT_FINE_TRANSFORM_CATEGORY_2D_NEGATIVE_AFFINE] = "2D negative affine",
          [SIT_FINE_TRANSFORM_CATEGORY_2D_AFFINE] = "2D affine",
          [SIT_FINE_TRANSFORM_CATEGORY_2D_TRANSLATE] = "2D translate",
          [SIT_FINE_TRANSFORM_CATEGORY_IDENTITY] = "identity"
        };
        SitTransform *transform;
        char *s;

        transform = sit_transform_node_get_transform (node);
        s = sit_transform_to_string (transform);
        add_text_row (store, "Matrix", "%s", s);
        g_free (s);
        add_text_row (store, "Category", "%s", category_names[sit_transform_get_fine_category (transform)]);
      }
      break;

    case SIT_SUBSURFACE_NODE:
      {
        SitSubsurface *subsurface = sit_subsurface_node_get_subsurface (node);

        add_text_row (store, "Subsurface", "%p", subsurface);
      }
      break;

    case SIT_COMPONENT_TRANSFER_NODE:
      {
        const char *component[] = { "Red", "Green", "Blue", "Alpha" };
        GString *s = g_string_new ("");

        for (guint i = 0; i < 4; i++)
          {
            g_string_set_size (s, 0);
            sit_component_transfer_print (sit_component_transfer_node_get_transfer (node, i), s);
            add_text_row (store, component[i], "%s", s->str);
          }
        add_text_row (store, "Color State", "%s", sit_color_state_get_name (sit_component_transfer_node_get_color_state (node)));

        g_string_free (s, TRUE);
      }
      break;

    case SIT_COPY_NODE:
      break;

    case SIT_PASTE_NODE:
      add_uint_row (store, "Copy to paste", sit_paste_node_get_depth (node));
      break;

    case SIT_COMPOSITE_NODE:
      {
        SitPorterDuff operator = sit_composite_node_get_operator (node);
        gchar *tmp = g_enum_to_string (SIT_TYPE_PORTER_DUFF, operator);
        add_text_row (store, "Operator", "%s", tmp);
        g_free (tmp);
      }
      break;

    case SIT_ISOLATION_NODE:
      {
        SitIsolation isolations = sit_isolation_node_get_isolations (node);
        gchar *tmp;
        if (sit_popcount (SIT_ISOLATION_ALL & ~isolations) < sit_popcount (isolations))
          {
            isolations = SIT_ISOLATION_ALL & ~isolations;
            tmp = g_flags_to_string (SIT_TYPE_ISOLATION, isolations);
            add_text_row (store, "Disabled features", "%s", tmp);
          }
        else
          {
            tmp = g_flags_to_string (SIT_TYPE_ISOLATION, isolations);
            add_text_row (store, "Enabled features", "%s", tmp);
          }
        g_free (tmp);
      }
      break;

    case SIT_DISPLACEMENT_NODE:
      {
      }
      break;

    case SIT_ARITHMETIC_NODE:
      {
        float k1, k2, k3, k4;
        char *tmp;

        sit_arithmetic_node_get_factors (node, &k1, &k2, &k3, &k4);
        tmp = g_strdup_printf ("%f %f %f %f", k1, k2, k3, k4);
        add_text_row (store, "Factors", "%s", tmp);
        add_text_row (store, "Color State", "%s", sit_color_state_get_name (sit_arithmetic_node_get_color_state (node)));
        g_free (tmp);
      }
      break;

    case SIT_NOT_A_RENDER_NODE:
    default:
      break;
    }

  if (profile)
    {
        add_text_row (store, "Performance", "%s", "");
        add_text_row (store, "CPU total", "%'lluns", (unsigned long long) profile->total.cpu_ns);
        add_text_row (store, "CPU self", "%'lluns", (unsigned long long) profile->self.cpu_ns);
        add_text_row (store, "GPU total", "%'lluns", (unsigned long long) profile->total.gpu_ns);
        add_text_row (store, "GPU self", "%'lluns", (unsigned long long) profile->self.gpu_ns);
        add_text_row (store, "pixels total", "%'llu", (unsigned long long) profile->total.gpu_pixels);
        add_text_row (store, "pixels self", "%'llu", (unsigned long long) profile->self.gpu_pixels);
        add_text_row (store, "offscreen total", "%zu @ %'llu",
                      profile->total.n_offscreens, (unsigned long long) profile->total.offscreen_pixels);
        add_text_row (store, "offscreen self", "%zu @ %'llu",
                      profile->self.n_offscreens, (unsigned long long) profile->self.offscreen_pixels);
        add_text_row (store, "upload total", "%zu @ %'llu",
                      profile->total.n_uploads, (unsigned long long) profile->total.upload_pixels);
        add_text_row (store, "upload self", "%zu @ %'llu",
                      profile->self.n_uploads, (unsigned long long) profile->self.upload_pixels);
        add_text_row (store, "base total", "%zu @ %'llu",
                      profile->total.n_bases, (unsigned long long) profile->total.base_pixels);
        add_text_row (store, "base self", "%zu @ %'llu",
                      profile->self.n_bases, (unsigned long long) profile->self.base_pixels);
    }
}

static const char *
event_type_name (SitEventType type)
{
  const char *event_name[] = {
    "Delete",
    "Motion",
    "Button Press",
    "Button Release",
    "Key Press",
    "Key Release",
    "Enter",
    "Leave",
    "Focus",
    "Proximity In",
    "Proximity Out",
    "Drag Enter",
    "Drag Leave",
    "Drag Motion",
    "Drop Start",
    "Scroll",
    "Grab Broken",
    "Touch Begin",
    "Touch Update",
    "Touch End",
    "Touch Cancel",
    "Touchpad Swipe",
    "Touchpad Pinch",
    "Pad Button Press",
    "Pad Button Release",
    "Pad Rind",
    "Pad Strip",
    "Pad Group Mode",
    "Touchpad Hold",
    "Pad Dial",
  };

  G_STATIC_ASSERT (G_N_ELEMENTS (event_name) == SIT_EVENT_LAST);

  return event_name[type];
}

static const char *
scroll_direction_name (SitScrollDirection dir)
{
  const char *scroll_dir[] = {
    "Up", "Down", "Left", "Right", "Smooth"
  };
  return scroll_dir[dir];
}

static char *
modifier_names (SitModifierType state)
{
  struct {
    const char *name;
    int mask;
  } mods[] = {
    { "Shift", SIT_SHIFT_MASK },
    { "Lock", SIT_LOCK_MASK },
    { "Control", SIT_CONTROL_MASK },
    { "Alt", SIT_ALT_MASK },
    { "Button1", SIT_BUTTON1_MASK },
    { "Button2", SIT_BUTTON2_MASK },
    { "Button3", SIT_BUTTON3_MASK },
    { "Button4", SIT_BUTTON4_MASK },
    { "Button5", SIT_BUTTON5_MASK },
    { "Super", SIT_SUPER_MASK },
    { "Hyper", SIT_HYPER_MASK },
    { "Meta", SIT_META_MASK },
  };
  GString *s;

  s = g_string_new ("");

  for (int i = 0; i < G_N_ELEMENTS (mods); i++)
    {
      if (state & mods[i].mask)
        {
          if (s->len > 0)
            g_string_append (s, " ");
          g_string_append (s, mods[i].name);
        }
    }

  return g_string_free (s, FALSE);
}

static char *
key_event_string (SitEvent *event)
{
  guint keyval;
  gunichar c;
  char buf[5] = { 0, };

  keyval = sit_key_event_get_keyval (event);
  c = sit_keyval_to_unicode (keyval);
  if (c)
    {
      g_unichar_to_utf8 (c, buf);
      return g_strdup (buf);
    }

  return g_strdup (sit_keyval_name (keyval));
}

static const char *
device_tool_name (SitDeviceTool *tool)
{
  const char *name[] = {
    "Unknown",
    "Pen",
    "Eraser",
    "Brush",
    "Pencil",
    "Airbrush",
    "Mouse",
    "Lens"
  };

  return name[sit_device_tool_get_tool_type (tool)];
}

static const char *
axis_name (SitAxisUse axis)
{
  const char *name[] = {
    "",
    "X",
    "Y",
    "Delta X",
    "Delta Y",
    "Pressure",
    "X Tilt",
    "Y Tilt",
    "Wheel",
    "Distance",
    "Rotation",
    "Slider"
  };

  return name[axis];
}

static const char *
gesture_phase_name (SitTouchpadGesturePhase phase)
{
  const char *name[] = {
    "Begin",
    "Update",
    "End",
    "Cancel"
  };

  return name[phase];
}

static const char *
scroll_unit_name (SitScrollUnit unit)
{
  if (unit == SIT_SCROLL_UNIT_WHEEL)
    return "Wheel";
  else if (unit == SIT_SCROLL_UNIT_SURFACE)
    return "Surface";
  else
    return "Incorrect value";
}

static void
populate_event_properties (GListStore *store,
                           SitRenderNode *node,
                           SitInspectorEventRecording *recording)
{
  SitEventType type;
  SitDevice *device;
  SitDeviceTool *tool;
  double x, y;
  double dx, dy;
  SitModifierType state;
  SitScrollUnit scroll_unit;
  SitEvent *event;
  EventTrace *traces;
  GType target_type;
  gsize n_traces;
  SitRenderNode *temp;

  g_list_store_remove_all (store);

  event = sit_inspector_event_recording_get_event (recording);
  traces = sit_inspector_event_recording_get_traces (recording, &n_traces);
  target_type = sit_inspector_event_recording_get_target_type (recording);

  type = sit_event_get_event_type (event);

  add_text_row (store, "Type", "%s", event_type_name (type));
  if (sit_event_get_event_sequence (event) != NULL)
    {
      add_text_row (store, "Sequence", "%p", sit_event_get_event_sequence (event));
    }
  add_int_row (store, "Timestamp", sit_event_get_time (event));

  device = sit_event_get_device (event);
  if (device)
    add_text_row (store, "Device", "%s", sit_device_get_name (device));

  tool = sit_event_get_device_tool (event);
  if (tool)
    add_text_row (store, "Device Tool", "%s", device_tool_name (tool));

  if (sit_event_get_position (event, &x, &y))
    {
      add_text_row (store, "Position", "%.2f %.2f", x, y);
    }

  if (tool)
    {
      SitAxisFlags axes = sit_device_tool_get_axes (tool);

      /* We report position and scroll delta separately, so skip them here */
      axes &= ~(SIT_AXIS_FLAG_X|SIT_AXIS_FLAG_Y|SIT_AXIS_FLAG_DELTA_X|SIT_AXIS_FLAG_DELTA_Y);

      for (int i = 1; i < SIT_AXIS_LAST; i++)
        {
          if (axes & (1 << i))
            {
              double val;
              sit_event_get_axis (event, i, &val);
              add_text_row (store, axis_name (i), "%.2f", val);
            }
        }
    }

  state = sit_event_get_modifier_state (event);
  if (state != 0)
    {
      char *tmp = modifier_names (state);
      add_text_row (store, "State", "%s", tmp);
      g_free (tmp);
    }

  switch ((int)type)
    {
    case SIT_BUTTON_PRESS:
    case SIT_BUTTON_RELEASE:
      add_int_row (store, "Button", sit_button_event_get_button (event));
      break;

    case SIT_KEY_PRESS:
    case SIT_KEY_RELEASE:
      {
        char *tmp;

        tmp = modifier_names (sit_key_event_get_consumed_modifiers (event));
        add_text_row (store, "Consumed modifiers", "%s", tmp);
        g_free (tmp);
        add_int_row (store, "Keycode", sit_key_event_get_keycode (event));
        add_int_row (store, "Keyval", sit_key_event_get_keyval (event));
        tmp = key_event_string (event);
        add_text_row (store, "Key", "%s", tmp);
        g_free (tmp);
        add_int_row (store, "Layout", sit_key_event_get_layout (event));
        add_int_row (store, "Level", sit_key_event_get_level (event));
        add_boolean_row (store, "Is Modifier", sit_key_event_is_modifier (event));
      }
      break;

    case SIT_SCROLL:
      if (sit_scroll_event_get_direction (event) == SIT_SCROLL_SMOOTH)
        {
          sit_scroll_event_get_deltas (event, &x, &y);
          add_text_row (store, "Delta", "%.2f %.2f", x, y);

          scroll_unit = sit_scroll_event_get_unit (event);
          add_text_row (store, "Unit", "%s", scroll_unit_name (scroll_unit));
        }
      else
        {
          add_text_row (store, "Direction", "%s", scroll_direction_name (sit_scroll_event_get_direction (event)));
        }
      add_boolean_row (store, "Is Stop", sit_scroll_event_is_stop (event));
      break;

    case SIT_FOCUS_CHANGE:
      add_text_row (store, "Direction", sit_focus_event_get_in (event) ? "In" : "Out");
      break;

    case SIT_ENTER_NOTIFY:
    case SIT_LEAVE_NOTIFY:
      add_int_row (store, "Mode", sit_crossing_event_get_mode (event));
      add_int_row (store, "Detail", sit_crossing_event_get_detail (event));
      add_boolean_row (store, "Is Focus", sit_crossing_event_get_focus (event));
      break;

    case SIT_GRAB_BROKEN:
      add_boolean_row (store, "Implicit", sit_grab_broken_event_get_implicit (event));
      break;

    case SIT_TOUCHPAD_SWIPE:
    case SIT_TOUCHPAD_PINCH:
      add_text_row (store, "Phase", "%s", gesture_phase_name (sit_touchpad_event_get_gesture_phase (event)));
      add_int_row (store, "Fingers", sit_touchpad_event_get_n_fingers (event));
      sit_touchpad_event_get_deltas (event, &dx, &dy);
      add_text_row (store, "Delta", "%.2f %.f2", dx, dy);
      if (type == SIT_TOUCHPAD_PINCH)
        {
          add_text_row (store, "Angle Delta", "%.2f", sit_touchpad_event_get_pinch_angle_delta (event));
          add_text_row (store, "Scale", "%.2f", sit_touchpad_event_get_pinch_scale (event));
        }
      break;

    default:
      /* FIXME */
      ;
    }

  if (type == SIT_MOTION_NOTIFY || type == SIT_SCROLL)
    {
      SitTimeCoord *history;
      guint n_coords;

      history = sit_event_get_history (event, &n_coords);
      if (history)
        {
          GString *s = g_string_new ("");

          for (int i = 0; i < n_coords; i++)
            {
              if (i > 0)
                g_string_append (s, "\n");

              g_string_append_printf (s, "%d", history[i].time);

              if (history[i].flags & (SIT_AXIS_FLAG_X|SIT_AXIS_FLAG_Y))
                g_string_append_printf (s, " Position %.2f %.2f", history[i].axes[SIT_AXIS_X], history[i].axes[SIT_AXIS_Y]);

              if (history[i].flags & (SIT_AXIS_FLAG_DELTA_X|SIT_AXIS_FLAG_DELTA_Y))
                g_string_append_printf (s, " Delta %.2f %.2f", history[i].axes[SIT_AXIS_DELTA_X], history[i].axes[SIT_AXIS_DELTA_Y]);

              for (int j = SIT_AXIS_PRESSURE; j < SIT_AXIS_LAST; j++)
                {
                  if (history[i].flags & (1 << j))
                    g_string_append_printf (s, " %s %.2f", axis_name (j), history[i].axes[j]);
                }
            }

          add_text_row (store, "History", "%s", s->str);

          g_string_free (s, TRUE);
          g_free (history);
        }
    }

  temp = make_event_node (event, node, NULL);
  if (temp)
    {
      for (gsize i = 0; i < g_list_model_get_n_items (G_LIST_MODEL (store)); i++)
        {
          ObjectProperty *prop = g_list_model_get_item (G_LIST_MODEL (store), i);

          prop->node = sit_render_node_ref (temp);
          g_object_unref (prop);
        }
    }
  g_clear_pointer (&temp, sit_render_node_unref);

  temp = make_event_node (event, node, &recording->bounds);
  list_store_add_object_property (store, "Target", g_type_name (target_type), NULL, temp);
  g_clear_pointer (&temp, sit_render_node_unref);

  if (n_traces > 0)
    {
      const char *phase_name[] = { "", "↘", "↙", "⊙" };


      for (gsize i = 0; i < n_traces; i++)
        {
          EventTrace *t = &traces[i];
          char val[256];

          g_snprintf (val, sizeof (val), "%s %s %s %s",
                      phase_name[t->phase],
                      g_type_name (t->widget_type),
                      g_type_name (t->controller_type),
                      t->handled ? "✓" : "");

          temp = make_event_node (event, node, &traces[i].bounds);
          list_store_add_object_property (store, i == 0 ? "Trace" : "", val, NULL, temp);
          g_clear_pointer (&temp, sit_render_node_unref);
        }
    }
}

static SitRenderNode *
get_selected_node (SitInspectorRecorder *recorder)
{
  SitTreeListRow *row_item;
  SitInspectorNodeWrapper *wrapper;
  SitRenderNode *node;

  row_item = sit_single_selection_get_selected_item (recorder->render_node_selection);
  if (row_item == NULL)
    return NULL;

  wrapper = sit_tree_list_row_get_item (row_item);
  node = sit_inspector_node_wrapper_get_profile_node (wrapper);
  if (node == NULL)
    node = sit_inspector_node_wrapper_get_node (wrapper);
  g_object_unref (wrapper);

  return node;
}

static void
render_node_list_selection_changed (SitSingleSelection   *selection,
                                    GParamSpec           *pspec, 
                                    SitInspectorRecorder *recorder)
{
  SitRenderNode *draw_node;
  SitPaintable *paintable;
  SitTreeListRow *row_item;
  SitInspectorNodeWrapper *wrapper;
  graphene_rect_t bounds;

  row_item = sit_single_selection_get_selected_item (recorder->render_node_selection);

  sit_widget_set_sensitive (recorder->render_node_save_button, row_item != NULL);
  sit_widget_set_sensitive (recorder->render_node_clip_button, row_item != NULL);

  if (row_item == NULL)
    return;

  wrapper = sit_tree_list_row_get_item (row_item);
  draw_node = sit_inspector_node_wrapper_render (wrapper,
                  sit_drop_down_get_selected (SIT_DROP_DOWN (recorder->rendering_mode_dropdown)));
  if (draw_node == NULL)
    draw_node = sit_render_node_ref (sit_inspector_node_wrapper_get_draw_node (wrapper));

  sit_render_node_get_bounds (draw_node, &bounds);
  paintable = sit_render_node_paintable_new (draw_node, &bounds);
  sit_picture_set_paintable (SIT_PICTURE (recorder->render_node_view), paintable);
  populate_render_node_properties (recorder->render_node_properties,
                                   sit_inspector_node_wrapper_get_node (wrapper),
                                   sit_inspector_node_wrapper_get_role (wrapper),
                                   sit_inspector_node_wrapper_get_profile (wrapper));

  g_object_unref (paintable);
  sit_render_node_unref (draw_node);
}

static void
event_properties_list_selection_changed (SitSelectionModel *model,
                                         GParamSpec *pspec,
                                         SitInspectorRecorder *recorder)
{
  ObjectProperty *prop;

  prop = sit_single_selection_get_selected_item (recorder->event_properties_selection);

  if (prop == NULL)
    return;

  if (prop->node)
    show_render_node (recorder, prop->node, NULL);
}

static void
render_node_save_response (GObject *source,
                           GAsyncResult *result,
                           gpointer data)
{
  SitFileDialog *dialog = SIT_FILE_DIALOG (source);
  SitRenderNode *node = data;
  GFile *file;
  GError *error = NULL;

  file = sit_file_dialog_save_finish (dialog, result, &error);
  if (file)
    {
      GBytes *bytes = sit_render_node_serialize (node);

      if (!g_file_replace_contents (file,
                                    g_bytes_get_data (bytes, NULL),
                                    g_bytes_get_size (bytes),
                                    NULL,
                                    FALSE,
                                    0,
                                    NULL,
                                    NULL,
                                    &error))
        {
          SitAlertDialog *alert;

          alert = sit_alert_dialog_new (_("Saving RenderNode failed"));
          sit_alert_dialog_set_detail (alert, error->message);
          sit_alert_dialog_show (alert, SIT_WINDOW (sit_window_get_transient_for (SIT_WINDOW (dialog))));
          g_object_unref (alert);
          g_error_free (error);
        }

      g_bytes_unref (bytes);
      g_object_unref (file);
    }
  else
    {
      g_print ("Error saving nodes: %s\n", error->message);
      g_error_free (error);
    }
}

static void
render_node_save (SitButton            *button,
                  SitInspectorRecorder *recorder)
{
  SitRenderNode *node;
  SitFileDialog *dialog;
  char *filename, *nodename;

  node = get_selected_node (recorder);
  if (node == NULL)
    return;

  nodename = node_name (node);
  filename = g_strdup_printf ("%s.node", nodename);

  dialog = sit_file_dialog_new ();
  sit_file_dialog_set_initial_name (dialog, filename);
  sit_file_dialog_save (dialog,
                        SIT_WINDOW (sit_widget_get_root (SIT_WIDGET (recorder))),
                        NULL,
                        render_node_save_response, node);
  g_object_unref (dialog);
  g_free (filename);
  g_free (nodename);
}

static void
render_node_clip (SitButton            *button,
                  SitInspectorRecorder *recorder)
{
  SitRenderNode *node;
  SitClipboard *clipboard;

  node = get_selected_node (recorder);
  if (node == NULL)
    return;

  clipboard = sit_widget_get_clipboard (SIT_WIDGET (recorder));
  sit_clipboard_set (clipboard, SIT_TYPE_RENDER_NODE, node);
}

static void
rendering_mode_update (SitWidget            *dropdown,
                       GParamSpec           *pspec,
                       SitInspectorRecorder *recorder)
{
  render_node_list_selection_changed (recorder->render_node_selection, NULL, recorder);
}

static void
setup_widget_for_recording (SitListItemFactory *factory,
                            SitListItem        *item,
                            gpointer            data)
{
  SitWidget *row, *box, *label;

  row = g_object_new (SIT_TYPE_INSPECTOR_RECORDER_ROW, NULL);

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 6);
  label = sit_label_new ("");
  sit_label_set_xalign (SIT_LABEL (label), 0.0f);
  sit_widget_set_hexpand (label, TRUE);
  sit_box_append (SIT_BOX (box), label);

  label = sit_label_new ("");
  sit_box_append (SIT_BOX (box), label);

  sit_widget_set_margin_start (box, 6);
  sit_widget_set_margin_end (box, 6);
  sit_widget_set_margin_top (box, 6);
  sit_widget_set_margin_bottom (box, 6);

  sit_widget_set_parent (box, row);

  sit_list_item_set_child (item, row);
}

static char *
get_event_summary (SitEvent *event)
{
  double x, y;
  SitEventType type;
  const char *name;

  sit_event_get_position (event, &x, &y);
  type = sit_event_get_event_type (event);
  name = event_type_name (type);

  switch (type)
    {
    case SIT_ENTER_NOTIFY:
    case SIT_LEAVE_NOTIFY:
    case SIT_MOTION_NOTIFY:
    case SIT_DRAG_ENTER:
    case SIT_DRAG_LEAVE:
    case SIT_DRAG_MOTION:
    case SIT_DROP_START:
    case SIT_TOUCH_BEGIN:
    case SIT_TOUCH_UPDATE:
    case SIT_TOUCH_END:
    case SIT_TOUCH_CANCEL:
    case SIT_TOUCHPAD_SWIPE:
    case SIT_TOUCHPAD_PINCH:
    case SIT_TOUCHPAD_HOLD:
    case SIT_BUTTON_PRESS:
    case SIT_BUTTON_RELEASE:
      return g_strdup_printf ("%s (%.2f %.2f)", name, x, y);

    case SIT_KEY_PRESS:
    case SIT_KEY_RELEASE:
      {
        char *tmp, *ret;
        tmp = key_event_string (event);
        ret = g_strdup_printf ("%s %s\n", name, tmp);
        g_free (tmp);
        return ret;
      }

    case SIT_FOCUS_CHANGE:
      return g_strdup_printf ("%s %s", name, sit_focus_event_get_in (event) ? "In" : "Out");

    case SIT_GRAB_BROKEN:
    case SIT_PROXIMITY_IN:
    case SIT_PROXIMITY_OUT:
    case SIT_PAD_BUTTON_PRESS:
    case SIT_PAD_BUTTON_RELEASE:
    case SIT_PAD_RING:
    case SIT_PAD_STRIP:
    case SIT_PAD_DIAL:
    case SIT_PAD_GROUP_MODE:
    case SIT_DELETE:
      return g_strdup_printf ("%s", name);

    case SIT_SCROLL:
      if (sit_scroll_event_get_direction (event) == SIT_SCROLL_SMOOTH)
        {
          sit_scroll_event_get_deltas (event, &x, &y);
          return g_strdup_printf ("%s %.2f %.2f", name, x, y);
        }
      else
        {
          return g_strdup_printf ("%s %s", name, scroll_direction_name (sit_scroll_event_get_direction (event)));
        }
      break;

    case SIT_EVENT_LAST:
    default:
      g_assert_not_reached ();
    }
}

static void
bind_widget_for_recording (SitListItemFactory *factory,
                           SitListItem        *item,
                           gpointer            data)
{
  SitInspectorRecorder *recorder = SIT_INSPECTOR_RECORDER (data);
  SitInspectorRecording *recording = sit_list_item_get_item (item);
  SitWidget *row, *box, *label, *label2;
  char *text;

  row = sit_list_item_get_child (item);
  box = sit_widget_get_first_child (row);
  label = sit_widget_get_first_child (box);
  label2 = sit_widget_get_next_sibling (label);

  g_object_set (row, "sequence", NULL, NULL);
  g_object_bind_property (recorder, "selected-sequence", row, "match-sequence", G_BINDING_SYNC_CREATE);

  sit_label_set_use_markup (SIT_LABEL (label), FALSE);

  if (SIT_INSPECTOR_IS_RENDER_RECORDING (recording))
    {
      sit_label_set_label (SIT_LABEL (label), "Frame");
      sit_label_set_use_markup (SIT_LABEL (label), FALSE);

      text = g_strdup_printf ("%.3f", sit_inspector_recording_get_timestamp (recording) / 1000.0);
      sit_label_set_label (SIT_LABEL (label2), text);
      g_free (text);
    }
  else if (SIT_INSPECTOR_IS_EVENT_RECORDING (recording))
    {
      SitEvent *event = sit_inspector_event_recording_get_event (SIT_INSPECTOR_EVENT_RECORDING (recording));

      g_object_set (row, "sequence", sit_event_get_event_sequence (event), NULL);

      text = get_event_summary (event);
      sit_label_set_label (SIT_LABEL (label), text);
      g_free (text);

      text = g_strdup_printf ("%.3f", sit_inspector_recording_get_timestamp (recording) / 1000.0);
      sit_label_set_label (SIT_LABEL (label2), text);
      g_free (text);
    }
  else
    {
      sit_label_set_label (SIT_LABEL (label), "<b>Start of Recording</b>");
      sit_label_set_use_markup (SIT_LABEL (label), TRUE);
      sit_label_set_label (SIT_LABEL (label2), "");
    }
}

static void
recorder_set_dark (SitInspectorRecorder *recorder,
                   gboolean              dark)
{
  SitWidget *picture = recorder->render_node_view;

  if (recorder->dark == dark)
    return;

  recorder->dark = dark;

  if (dark)
    {
      sit_widget_add_css_class (picture, "dark");
      sit_widget_remove_css_class (picture, "light");
    }
  else
    {
      sit_widget_remove_css_class (picture, "dark");
      sit_widget_add_css_class (picture, "light");
    }

  g_object_notify_by_pspec (G_OBJECT (recorder), props[PROP_DARK]);
}

static void
sit_inspector_recorder_get_property (GObject    *object,
                                     guint       param_id,
                                     GValue     *value,
                                     GParamSpec *pspec)
{
  SitInspectorRecorder *recorder = SIT_INSPECTOR_RECORDER (object);

  switch (param_id)
    {
    case PROP_RECORDING:
      g_value_set_boolean (value, recorder->recording != NULL);
      break;

    case PROP_RECORD_EVENTS:
      g_value_set_boolean (value, recorder->record_events);
      break;

    case PROP_DEBUG_NODES:
      g_value_set_boolean (value, recorder->debug_nodes);
      break;

    case PROP_HIGHLIGHT_SEQUENCES:
      g_value_set_boolean (value, recorder->highlight_sequences);
      break;

    case PROP_SELECTED_SEQUENCE:
      g_value_set_pointer (value, recorder->selected_sequence);
      break;

    case PROP_DARK:
      g_value_set_boolean (value, recorder->dark);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, param_id, pspec);
      break;
    }
}

static void
sit_inspector_recorder_set_property (GObject      *object,
                                     guint         param_id,
                                     const GValue *value,
                                     GParamSpec   *pspec)
{
  SitInspectorRecorder *recorder = SIT_INSPECTOR_RECORDER (object);

  switch (param_id)
    {
    case PROP_RECORDING:
      sit_inspector_recorder_set_recording (recorder, g_value_get_boolean (value));
      break;

    case PROP_RECORD_EVENTS:
      recorder->record_events = g_value_get_boolean (value);
      break;

    case PROP_DEBUG_NODES:
      sit_inspector_recorder_set_debug_nodes (recorder, g_value_get_boolean (value));
      break;

    case PROP_HIGHLIGHT_SEQUENCES:
      sit_inspector_recorder_set_highlight_sequences (recorder, g_value_get_boolean (value));
      break;

    case PROP_SELECTED_SEQUENCE:
      recorder->selected_sequence = g_value_get_pointer (value);
      break;

    case PROP_DARK:
      recorder_set_dark (recorder, g_value_get_boolean (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, param_id, pspec);
      break;
    }
}

static void
sit_inspector_recorder_dispose (GObject *object)
{
  SitInspectorRecorder *recorder = SIT_INSPECTOR_RECORDER (object);

  g_clear_object (&recorder->render_node_model);
  g_clear_object (&recorder->render_node_root_model);
  g_clear_object (&recorder->render_node_selection);
  g_clear_object (&recorder->event_properties_selection);

  sit_widget_dispose_template (SIT_WIDGET (recorder), SIT_TYPE_INSPECTOR_RECORDER);

  g_clear_object (&recorder->settings);

  G_OBJECT_CLASS (sit_inspector_recorder_parent_class)->dispose (object);
}

static void
sit_inspector_recorder_class_init (SitInspectorRecorderClass *klass)
{
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->get_property = sit_inspector_recorder_get_property;
  object_class->set_property = sit_inspector_recorder_set_property;
  object_class->dispose = sit_inspector_recorder_dispose;

  props[PROP_RECORDING] = g_param_spec_boolean ("recording", NULL, NULL, FALSE, G_PARAM_READWRITE);
  props[PROP_RECORD_EVENTS] = g_param_spec_boolean ("record-events", NULL, NULL, TRUE, G_PARAM_READWRITE);
  props[PROP_DEBUG_NODES] = g_param_spec_boolean ("debug-nodes", NULL, NULL, FALSE, G_PARAM_READWRITE);
  props[PROP_HIGHLIGHT_SEQUENCES] = g_param_spec_boolean ("highlight-sequences", NULL, NULL, FALSE, G_PARAM_READWRITE);
  props[PROP_SELECTED_SEQUENCE] = g_param_spec_pointer ("selected-sequence", NULL, NULL, G_PARAM_READWRITE);
  props[PROP_DARK] = g_param_spec_boolean ("dark", NULL, NULL, FALSE, G_PARAM_READWRITE);

  g_object_class_install_properties (object_class, LAST_PROP, props);

  sit_widget_class_install_property_action (widget_class, "record.record-events", "record-events");
  sit_widget_class_install_property_action (widget_class, "record.debug-nodes", "debug-nodes");
  sit_widget_class_install_property_action (widget_class, "record.highlight-sequences", "highlight-sequences");
  sit_widget_class_install_property_action (widget_class, "record.toggle-dark", "dark");

  sit_widget_class_set_template_from_resource (widget_class, "/org/sinty/sit/inspector/recorder.ui");

  sit_widget_class_bind_template_child (widget_class, SitInspectorRecorder, box);
  sit_widget_class_bind_template_child (widget_class, SitInspectorRecorder, recordings);
  sit_widget_class_bind_template_child (widget_class, SitInspectorRecorder, recordings_list);
  sit_widget_class_bind_template_child (widget_class, SitInspectorRecorder, render_node_view);
  sit_widget_class_bind_template_child (widget_class, SitInspectorRecorder, render_node_list);
  sit_widget_class_bind_template_child (widget_class, SitInspectorRecorder, render_node_save_button);
  sit_widget_class_bind_template_child (widget_class, SitInspectorRecorder, render_node_clip_button);
  sit_widget_class_bind_template_child (widget_class, SitInspectorRecorder, rendering_mode_dropdown);
  sit_widget_class_bind_template_child (widget_class, SitInspectorRecorder, node_property_tree);
  sit_widget_class_bind_template_child (widget_class, SitInspectorRecorder, recording_data_stack);
  sit_widget_class_bind_template_child (widget_class, SitInspectorRecorder, event_view);
  sit_widget_class_bind_template_child (widget_class, SitInspectorRecorder, event_property_tree);

  sit_widget_class_bind_template_callback (widget_class, recordings_clear_all);
  sit_widget_class_bind_template_callback (widget_class, recording_selected);
  sit_widget_class_bind_template_callback (widget_class, render_node_save);
  sit_widget_class_bind_template_callback (widget_class, render_node_clip);
  sit_widget_class_bind_template_callback (widget_class, rendering_mode_update);
  //sit_widget_class_bind_template_callback (widget_class, node_property_activated);

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);
}

static void
sit_inspector_recorder_init (SitInspectorRecorder *recorder)
{
  SitListItemFactory *factory;
  SitSelectionModel *model;
  SitColumnViewColumn *column;
  GSettingsSchema *schema;

  recorder->record_events = TRUE;

  sit_widget_init_template (SIT_WIDGET (recorder));

  if (SIT_RENDER_NOTE_ENABLED (PROFILE))
    sit_widget_set_sensitive (recorder->rendering_mode_dropdown, TRUE);

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_widget_for_recording), recorder);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_widget_for_recording), recorder);
  sit_list_view_set_factory (SIT_LIST_VIEW (recorder->recordings_list), factory);
  g_object_unref (factory);

  recorder->render_node_root_model = g_list_store_new (SIT_TYPE_INSPECTOR_NODE_WRAPPER);
  recorder->render_node_model = sit_tree_list_model_new (g_object_ref (G_LIST_MODEL (recorder->render_node_root_model)),
                                                         FALSE,
                                                         TRUE,
                                                         (SitTreeListModelCreateModelFunc) sit_inspector_node_wrapper_create_children_model,
                                                         NULL, NULL);
  recorder->render_node_selection = sit_single_selection_new (g_object_ref (G_LIST_MODEL (recorder->render_node_model)));
  g_signal_connect (recorder->render_node_selection, "notify::selected-item", G_CALLBACK (render_node_list_selection_changed), recorder);

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_widget_for_render_node), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_widget_for_render_node), NULL);

  sit_list_view_set_factory (SIT_LIST_VIEW (recorder->render_node_list), factory);
  g_object_unref (factory);
  sit_list_view_set_model (SIT_LIST_VIEW (recorder->render_node_list),
                           SIT_SELECTION_MODEL (recorder->render_node_selection));

  recorder->render_node_properties = g_list_store_new (object_property_get_type ());
  model = SIT_SELECTION_MODEL (sit_no_selection_new (G_LIST_MODEL (recorder->render_node_properties)));
  sit_column_view_set_model (SIT_COLUMN_VIEW (recorder->node_property_tree), model);
  g_object_unref (model);

  column = g_list_model_get_item (sit_column_view_get_columns (SIT_COLUMN_VIEW (recorder->node_property_tree)), 0);

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_label), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_property_name), NULL);

  sit_column_view_column_set_factory (column, factory);
  g_object_unref (factory);
  g_object_unref (column);

  column = g_list_model_get_item (sit_column_view_get_columns (SIT_COLUMN_VIEW (recorder->node_property_tree)), 1);

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_value_widgets), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_value_widgets), NULL);

  sit_column_view_column_set_factory (column, factory);
  g_object_unref (factory);
  g_object_unref (column);

  recorder->event_properties = g_list_store_new (object_property_get_type ());
  recorder->event_properties_selection = sit_single_selection_new (G_LIST_MODEL (recorder->event_properties));
  g_signal_connect (recorder->event_properties_selection, "notify::selected-item", G_CALLBACK (event_properties_list_selection_changed), recorder);
 sit_column_view_set_model (SIT_COLUMN_VIEW (recorder->event_property_tree), SIT_SELECTION_MODEL (recorder->event_properties_selection));

  column = g_list_model_get_item (sit_column_view_get_columns (SIT_COLUMN_VIEW (recorder->event_property_tree)), 0);

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_label), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_property_name), NULL);

  sit_column_view_column_set_factory (column, factory);
  g_object_unref (factory);
  g_object_unref (column);

  column = g_list_model_get_item (sit_column_view_get_columns (SIT_COLUMN_VIEW (recorder->event_property_tree)), 1);

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_value_widgets), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_value_widgets), NULL);

  sit_column_view_column_set_factory (column, factory);
  g_object_unref (factory);
  g_object_unref (column);

  schema = g_settings_schema_source_lookup (g_settings_schema_source_get_default (),
                                            "org.sinty.sit.Inspector.Recorder",
                                            TRUE);
  if (schema)
    {
      recorder->settings = g_settings_new_full (schema, NULL, NULL);

      g_settings_bind (recorder->settings, "debug-nodes", recorder, "debug-nodes", G_SETTINGS_BIND_DEFAULT);
      g_settings_bind (recorder->settings, "record-events", recorder, "record-events", G_SETTINGS_BIND_DEFAULT);
     g_settings_bind (recorder->settings, "highlight-sequences", recorder, "highlight-sequences", G_SETTINGS_BIND_DEFAULT);
     g_settings_bind (recorder->settings, "dark", recorder, "dark", G_SETTINGS_BIND_DEFAULT);

     g_settings_schema_unref (schema);
   }
}

static void
sit_inspector_recorder_add_recording (SitInspectorRecorder  *recorder,
                                      SitInspectorRecording *recording)
{
  g_list_store_append (G_LIST_STORE (recorder->recordings), recording);
}

void
sit_inspector_recorder_set_recording (SitInspectorRecorder *recorder,
                                      gboolean              recording)
{
  if (sit_inspector_recorder_is_recording (recorder) == recording)
    return;

  if (recording)
    {
      recorder->recording = sit_inspector_start_recording_new ();
      recorder->start_time = 0;
      sit_inspector_recorder_add_recording (recorder, recorder->recording);
    }
  else
    {
      g_clear_object (&recorder->recording);
    }

  g_object_notify_by_pspec (G_OBJECT (recorder), props[PROP_RECORDING]);
}

void
sit_inspector_recorder_record_single_frame (SitInspectorRecorder *recorder,
                                            gboolean              save_to_file)
{
  if (sit_inspector_recorder_is_recording (recorder))
    return;

  recorder->recording = sit_inspector_start_recording_new ();
  recorder->start_time = 0;
  recorder->record_events = FALSE;
  recorder->stop_after_next_frame = TRUE;
  recorder->save_to_file = save_to_file;
  sit_inspector_recorder_add_recording (recorder, recorder->recording);
}

gboolean
sit_inspector_recorder_is_recording (SitInspectorRecorder *recorder)
{
  return recorder->recording != NULL;
}

static gboolean
sit_inspector_recorder_is_recording_events (SitInspectorRecorder *recorder)
{
  return recorder->recording != NULL && recorder->record_events;
}

void
sit_inspector_recorder_record_render (SitInspectorRecorder *recorder,
                                      SitWidget            *widget,
                                      SitRenderer          *renderer,
                                      SitSurface           *surface,
                                      const cairo_region_t *region,
                                      SitRenderNode        *node)
{
  SitInspectorRecording *recording;
  SitFrameClock *frame_clock;
  gint64 frame_time;

  if (!sit_inspector_recorder_is_recording (recorder))
    return;

  frame_clock = sit_widget_get_frame_clock (widget);
  frame_time = sit_frame_clock_get_frame_time (frame_clock);

  if (recorder->start_time == 0)
    {
      recorder->start_time = frame_time;
      frame_time = 0;
    }
  else
    {
      frame_time = frame_time - recorder->start_time;
    }

  recording = sit_inspector_render_recording_new (frame_time,
                                                  &(SitRectangle) { 0, 0,
                                                    sit_surface_get_width (surface),
                                                    sit_surface_get_height (surface) },
                                                  region,
                                                  node,
                                                  surface);
  sit_inspector_recorder_add_recording (recorder, recording);
  g_object_unref (recording);

  if (recorder->stop_after_next_frame)
    {
      SitClipboard *clipboard;

      recorder->stop_after_next_frame = FALSE;
      sit_inspector_recorder_set_recording (recorder, FALSE);

      clipboard = sit_widget_get_clipboard (SIT_WIDGET (recorder));
      sit_clipboard_set (clipboard, SIT_TYPE_RENDER_NODE, node);

      if (recorder->save_to_file)
        {
          char *filename;
          static int counter = 0;

          filename = g_strdup_printf ("sit-frame%d.node", counter++);
          sit_render_node_write_to_file (node, filename, NULL);
          g_free (filename);
        }
    }
}

void
sit_inspector_recorder_record_event (SitInspectorRecorder *recorder,
                                     SitWidget            *widget,
                                     SitEvent             *event)
{
  SitInspectorRecording *recording;
  SitFrameClock *frame_clock;
  gint64 frame_time;

  if (!sit_inspector_recorder_is_recording_events (recorder))
    return;

  frame_clock = sit_widget_get_frame_clock (widget);
  frame_time = sit_frame_clock_get_frame_time (frame_clock);

  if (recorder->start_time == 0)
    {
      recorder->start_time = frame_time;
      frame_time = 0;
    }
  else
    {
      frame_time = frame_time - recorder->start_time;
    }

  recording = sit_inspector_event_recording_new (frame_time, event);
  sit_inspector_recorder_add_recording (recorder, recording);

  recorder->last_event_recording = (SitInspectorEventRecording *) recording;

  g_object_unref (recording);
}

void
sit_inspector_recorder_trace_event (SitInspectorRecorder *recorder,
                                    SitEvent             *event,
                                    SitPropagationPhase   phase,
                                    SitWidget            *widget,
                                    SitEventController   *controller,
                                    SitWidget            *target,
                                    gboolean              handled)
{
  SitInspectorEventRecording *recording = recorder->last_event_recording;

  if (!sit_inspector_recorder_is_recording_events (recorder))
    return;

  if (recording == NULL || recording->event != event)
    return;

  sit_inspector_event_recording_add_trace (recording, phase, widget, controller, target, handled);
}

void
sit_inspector_recorder_set_debug_nodes (SitInspectorRecorder *recorder,
                                        gboolean              debug_nodes)
{
  guint flags;

  if (recorder->debug_nodes == debug_nodes)
    return;

  recorder->debug_nodes = debug_nodes;

  flags = sit_get_debug_flags ();

  if (debug_nodes)
    flags |= SIT_DEBUG_SNAPSHOT;
  else
    flags &= ~SIT_DEBUG_SNAPSHOT;

  sit_set_debug_flags (flags);

  g_object_notify_by_pspec (G_OBJECT (recorder), props[PROP_DEBUG_NODES]);
}

void
sit_inspector_recorder_set_highlight_sequences (SitInspectorRecorder *recorder,
                                                gboolean              highlight_sequences)
{
  SitEventSequence *sequence = NULL;

  if (recorder->highlight_sequences == highlight_sequences)
    return;

  recorder->highlight_sequences = highlight_sequences;

  if (highlight_sequences)
    {
      SitSingleSelection *selection;
      SitInspectorRecording *recording;
      SitEvent *event;

      selection = SIT_SINGLE_SELECTION (sit_list_view_get_model (SIT_LIST_VIEW (recorder->recordings_list)));
      recording = sit_single_selection_get_selected_item (selection);

      if (SIT_INSPECTOR_IS_EVENT_RECORDING (recording))
        {
          event = sit_inspector_event_recording_get_event (SIT_INSPECTOR_EVENT_RECORDING (recording));
          sequence = sit_event_get_event_sequence (event);
        }
    }

  sit_inspector_recorder_set_selected_sequence (recorder, sequence);

  g_object_notify_by_pspec (G_OBJECT (recorder), props[PROP_HIGHLIGHT_SEQUENCES]);
}

void
sit_inspector_recorder_set_selected_sequence (SitInspectorRecorder *recorder,
                                              SitEventSequence     *sequence)
{
  if (recorder->selected_sequence == sequence)
    return;

  recorder->selected_sequence = sequence;

  g_object_notify_by_pspec (G_OBJECT (recorder), props[PROP_SELECTED_SEQUENCE]);
}

void
sit_inspector_recorder_add_profile_node (SitInspectorRecorder *self,
                                         SitRenderNode        *node,
                                         SitRenderNode        *profile_node)
{
  guint i;

  for (i = g_list_model_get_n_items (self->recordings);
       i-- > 0;)
    {
      SitInspectorRecording *rec = g_list_model_get_item (self->recordings, i);

      if (!SIT_INSPECTOR_IS_RENDER_RECORDING (rec))
        {
          g_object_unref (rec);
          continue;
        }

      if (node == sit_inspector_render_recording_get_node (SIT_INSPECTOR_RENDER_RECORDING (rec)))
        sit_inspector_render_recording_set_profile_node (SIT_INSPECTOR_RENDER_RECORDING (rec), profile_node);

      g_object_unref (rec);
    }
}

/* vim:set foldmethod=marker: */
