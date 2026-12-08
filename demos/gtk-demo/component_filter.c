#include "component_filter.h"
#include "minigraph.h"

typedef enum {
  IDENTITY,
  LEVELS,
  LINEAR,
  GAMMA,
  DISCRETE,
  TABLE,
} FilterKind;

struct _ComponentFilter
{
  SitWidget parent_instance;

  SitDropDown *box;
  SitDropDown *kind;
  SitStack *stack;
  SitSpinButton *levels;
  SitSpinButton *linear_m;
  SitSpinButton *linear_b;
  SitSpinButton *gamma_amp;
  SitSpinButton *gamma_exp;
  SitSpinButton *gamma_ofs;
  SitSpinButton *discrete_size;
  union {
    SitSpinButton *discrete_values[6];
    struct {
      SitSpinButton *discrete_value0;
      SitSpinButton *discrete_value1;
      SitSpinButton *discrete_value2;
      SitSpinButton *discrete_value3;
      SitSpinButton *discrete_value4;
      SitSpinButton *discrete_value5;
    };
  };
  MiniGraph *graph;

  FilterKind filter_kind;

  GskComponentTransfer *component_transfer;
};

struct _ComponentFilterClass
{
  SitWidgetClass parent_class;
};

enum {
  PROP_TRANSFER = 1,
  NUM_PROPERTIES,
};

G_DEFINE_TYPE (ComponentFilter, component_filter, SIT_TYPE_WIDGET)

static void
component_filter_init (ComponentFilter *self)
{
  sit_widget_init_template (SIT_WIDGET (self));

  self->component_transfer = gsk_component_transfer_new_identity ();
}

static void
component_filter_dispose (GObject *object)
{
  ComponentFilter *self = COMPONENT_FILTER (object);

  sit_widget_dispose_template (SIT_WIDGET (self), component_filter_get_type ());

  G_OBJECT_CLASS (component_filter_parent_class)->dispose (object);
}

static void
component_filter_finalize (GObject *object)
{
  ComponentFilter *self = COMPONENT_FILTER (object);

  gsk_component_transfer_free (self->component_transfer);

  G_OBJECT_CLASS (component_filter_parent_class)->finalize (object);
}

static void
update_component_transfer (ComponentFilter *self)
{
  const char *page[] = { "identity", "levels", "linear", "gamma", "discrete", "discrete" };

  self->filter_kind = sit_drop_down_get_selected (self->kind);
  sit_stack_set_visible_child_name (self->stack, page[self->filter_kind]);

  gsk_component_transfer_free (self->component_transfer);

  switch (self->filter_kind)
    {
    case IDENTITY:
      self->component_transfer = gsk_component_transfer_new_identity ();
      mini_graph_set_identity (self->graph);
      break;
    case LEVELS:
      {
        guint n = sit_spin_button_get_value_as_int (self->levels);
        self->component_transfer = gsk_component_transfer_new_levels (n);
        mini_graph_set_levels (self->graph, n);
      }
      break;
    case LINEAR:
      {
        float m = sit_spin_button_get_value (self->linear_m);
        float b = sit_spin_button_get_value (self->linear_b);
        self->component_transfer = gsk_component_transfer_new_linear (m, b);
        mini_graph_set_linear (self->graph, m, b);
      }
      break;
    case GAMMA:
      {
        float amp = sit_spin_button_get_value (self->gamma_amp);
        float exp = sit_spin_button_get_value (self->gamma_exp);
        float ofs = sit_spin_button_get_value (self->gamma_ofs);
        self->component_transfer = gsk_component_transfer_new_gamma (amp, exp, ofs);
        mini_graph_set_gamma (self->graph, amp, exp, ofs);
      }
      break;
    case DISCRETE:
      {
        guint n = sit_spin_button_get_value_as_int (self->discrete_size);
        float values[6];
        for (guint i = 0; i < 6; i++)
          {
            sit_widget_set_visible (SIT_WIDGET (self->discrete_values[i]), i < n);
            values[i] = sit_spin_button_get_value (self->discrete_values[i]);
          }
        self->component_transfer = gsk_component_transfer_new_discrete (n, values);
        mini_graph_set_discrete (self->graph, n, values);
      }
      break;
    case TABLE:
      {
        guint n = sit_spin_button_get_value_as_int (self->discrete_size);
        float values[6];
        for (guint i = 0; i < 6; i++)
          {
            sit_widget_set_visible (SIT_WIDGET (self->discrete_values[i]), i < n);
            values[i] = sit_spin_button_get_value (self->discrete_values[i]);
          }
        self->component_transfer = gsk_component_transfer_new_table (n, values);
        mini_graph_set_table (self->graph, n, values);
      }
      break;
    default:
      g_assert_not_reached ();
    }

  g_object_notify (G_OBJECT (self), "transfer");
}

static void
component_filter_get_property (GObject      *object,
                               guint         prop_id,
                               GValue       *value,
                               GParamSpec   *pspec)
{
  ComponentFilter *self = COMPONENT_FILTER (object);

  switch (prop_id)
    {
    case PROP_TRANSFER:
      g_value_set_boxed (value, self->component_transfer);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
component_filter_class_init (ComponentFilterClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);

  g_type_ensure (mini_graph_get_type ());

  object_class->dispose = component_filter_dispose;
  object_class->finalize = component_filter_finalize;
  object_class->get_property = component_filter_get_property;

  g_object_class_install_property (object_class,
                                   PROP_TRANSFER,
                                   g_param_spec_boxed ("transfer", NULL, NULL,
                                                       GSK_TYPE_COMPONENT_TRANSFER,
                                                       G_PARAM_READABLE));

  sit_widget_class_set_template_from_resource (widget_class, "/image_filter/component_filter.ui");

  sit_widget_class_bind_template_child (widget_class, ComponentFilter, box);
  sit_widget_class_bind_template_child (widget_class, ComponentFilter, kind);
  sit_widget_class_bind_template_child (widget_class, ComponentFilter, stack);
  sit_widget_class_bind_template_child (widget_class, ComponentFilter, levels);
  sit_widget_class_bind_template_child (widget_class, ComponentFilter, linear_m);
  sit_widget_class_bind_template_child (widget_class, ComponentFilter, linear_b);
  sit_widget_class_bind_template_child (widget_class, ComponentFilter, gamma_amp);
  sit_widget_class_bind_template_child (widget_class, ComponentFilter, gamma_exp);
  sit_widget_class_bind_template_child (widget_class, ComponentFilter, gamma_ofs);
  sit_widget_class_bind_template_child (widget_class, ComponentFilter, discrete_size);
  sit_widget_class_bind_template_child (widget_class, ComponentFilter, discrete_value0);
  sit_widget_class_bind_template_child (widget_class, ComponentFilter, discrete_value1);
  sit_widget_class_bind_template_child (widget_class, ComponentFilter, discrete_value2);
  sit_widget_class_bind_template_child (widget_class, ComponentFilter, discrete_value3);
  sit_widget_class_bind_template_child (widget_class, ComponentFilter, discrete_value4);
  sit_widget_class_bind_template_child (widget_class, ComponentFilter, discrete_value5);
  sit_widget_class_bind_template_child (widget_class, ComponentFilter, graph);
  sit_widget_class_bind_template_callback (widget_class, update_component_transfer);

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);
}

SitWidget *
component_filter_new (void)
{
  return g_object_new (component_filter_get_type (), NULL);
}

GskComponentTransfer *
component_filter_get_component_transfer (ComponentFilter *self)
{
  return self->component_transfer;
}
