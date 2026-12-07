#pragma once

#include <sit/sit.h>

#define GRAPH_TYPE_WIDGET (graph_widget_get_type ())
G_DECLARE_FINAL_TYPE (GraphWidget, graph_widget, GRAPH, WIDGET, SitWidget)

SitWidget * graph_widget_new       (void);
