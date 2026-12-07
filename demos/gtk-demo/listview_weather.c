/* Lists/Weather
 *
 * This demo shows a few of the rarer features of SitListView and
 * how they can be used to display weather information.
 *
 * The hourly weather info uses a horizontal listview. This is easy
 * to achieve because SitListView implements the SitOrientable interface.
 * To make the items in the list stand out more, the listview uses
 * separators.
 *
 * A SitNoSelectionModel is used to make sure no item in the list can be
 * selected. All other interactions with the items is still possible.
 *
 * The dataset used here has 70 000 items.
 */

#include <sit/sit.h>

#define SIT_TYPE_WEATHER_INFO (sit_weather_info_get_type ())

G_DECLARE_FINAL_TYPE (SitWeatherInfo, sit_weather_info, SIT, WEATHER_INFO, GObject)

typedef enum {
  SIT_WEATHER_CLEAR,
  SIT_WEATHER_FEW_CLOUDS,
  SIT_WEATHER_FOG,
  SIT_WEATHER_OVERCAST,
  SIT_WEATHER_SCATTERED_SHOWERS,
  SIT_WEATHER_SHOWERS,
  SIT_WEATHER_SNOW,
  SIT_WEATHER_STORM
} SitWeatherType;

struct _SitWeatherInfo
{
  GObject parent_instance;

  gint64 timestamp;
  int temperature;
  SitWeatherType weather_type;
};

struct _SitWeatherInfoClass
{
  GObjectClass parent_class;
};

G_DEFINE_TYPE (SitWeatherInfo, sit_weather_info, G_TYPE_OBJECT)

static void
sit_weather_info_class_init (SitWeatherInfoClass *klass)
{
}

static void
sit_weather_info_init (SitWeatherInfo *self)
{
}

static SitWeatherInfo *
sit_weather_info_new (GDateTime      *timestamp,
                      SitWeatherInfo *copy_from)
{
  SitWeatherInfo *result;

  result = g_object_new (SIT_TYPE_WEATHER_INFO, NULL);

  result->timestamp = g_date_time_to_unix (timestamp);
  if (copy_from)
    {
      result->temperature = copy_from->temperature;
      result->weather_type = copy_from->weather_type;
    }

  return result;
}

static GDateTime *
parse_timestamp (const char *string,
                 GTimeZone  *_tz)
{
  char *with_seconds;
  GDateTime *result;

  with_seconds = g_strconcat (string, ":00", NULL);
  result = g_date_time_new_from_iso8601 (with_seconds, _tz);
  g_free (with_seconds);

  return result;
}

static SitWeatherType
parse_weather_type (const char     *clouds,
                    const char     *precip,
                    SitWeatherType  fallback)
{
  if (strstr (precip, "SN"))
    return SIT_WEATHER_SNOW;

  if (strstr (precip, "TS"))
    return SIT_WEATHER_STORM;

  if (strstr (precip, "DZ"))
    return SIT_WEATHER_SCATTERED_SHOWERS;

  if (strstr (precip, "SH") || strstr (precip, "RA"))
    return SIT_WEATHER_SHOWERS;

  if (strstr (precip, "FG"))
    return SIT_WEATHER_FOG;

  if (g_str_equal (clouds, "M") ||
      g_str_equal (clouds, ""))
    return fallback;

  if (strstr (clouds, "OVC") ||
      strstr (clouds, "BKN"))
    return SIT_WEATHER_OVERCAST;

  if (strstr (clouds, "BKN") ||
      strstr (clouds, "SCT"))
    return SIT_WEATHER_FEW_CLOUDS;

  if (strstr (clouds, "VV"))
    return SIT_WEATHER_FOG;

  return SIT_WEATHER_CLEAR;
}

static double
parse_temperature (const char *s,
                   double      fallback)
{
  char *endptr;
  double d;

  d = g_ascii_strtod (s, &endptr);
  if (*endptr != '\0')
    return fallback;

  return d;
}

static GListModel *
create_weather_model (void)
{
  GListStore *store;
  GTimeZone *utc;
  GDateTime *timestamp;
  SitWeatherInfo *info;
  GBytes *data;
  char **lines;
  guint i;

  store = g_list_store_new (SIT_TYPE_WEATHER_INFO);
  data = g_resources_lookup_data ("/listview_weather/listview_weather.txt", 0, NULL);
  lines = g_strsplit (g_bytes_get_data (data, NULL), "\n", 0);

  utc = g_time_zone_new_utc ();
  timestamp = g_date_time_new (utc, 2011, 1, 1, 0, 0, 0);
  info = sit_weather_info_new (timestamp, NULL);
  g_list_store_append (store, info);
  g_object_unref (info);

  for (i = 0; lines[i] != NULL && *lines[i]; i++)
    {
      char **fields;
      GDateTime *date;

      fields = g_strsplit (lines[i], ",", 0);
      date = parse_timestamp (fields[0], utc);
      while (g_date_time_difference (date, timestamp) > 30 * G_TIME_SPAN_MINUTE)
        {
          GDateTime *new_timestamp = g_date_time_add_hours (timestamp, 1);
          g_date_time_unref (timestamp);
          timestamp = new_timestamp;
          info = sit_weather_info_new (timestamp, info);
          g_list_store_append (store, info);
          g_object_unref (info);
        }

      info->temperature = parse_temperature (fields[1], info->temperature);
      info->weather_type = parse_weather_type (fields[2], fields[3], info->weather_type);
      g_date_time_unref (date);
      g_strfreev (fields);
    }

  g_date_time_unref (timestamp);
  g_strfreev (lines);
  g_bytes_unref (data);
  g_time_zone_unref (utc);

  return G_LIST_MODEL (store);
}

static void
setup_widget (SitSignalListItemFactory *factory,
              SitListItem              *list_item)
{
  SitWidget *box, *child;

  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_list_item_set_child (list_item, box);

  child = sit_label_new (NULL);
  sit_label_set_width_chars (SIT_LABEL (child), 5);
  sit_box_append (SIT_BOX (box), child);

  child = sit_image_new ();
  sit_image_set_icon_size (SIT_IMAGE (child), SIT_ICON_SIZE_LARGE);
  sit_box_append (SIT_BOX (box), child);

  child = sit_label_new (NULL);
  sit_widget_set_vexpand (child, TRUE);
  sit_widget_set_valign (child, SIT_ALIGN_END);
  sit_label_set_width_chars (SIT_LABEL (child), 4);
  sit_box_append (SIT_BOX (box), child);
}

static void
bind_widget (SitSignalListItemFactory *factory,
             SitListItem              *list_item)
{
  SitWidget *box, *child;
  SitWeatherInfo *info;
  GDateTime *timestamp;
  char *s;

  box = sit_list_item_get_child (list_item);
  info = sit_list_item_get_item (list_item);

  child = sit_widget_get_first_child (box);
  timestamp = g_date_time_new_from_unix_utc (info->timestamp);
  s = g_date_time_format (timestamp, "%R");
  sit_label_set_text (SIT_LABEL (child), s);
  g_free (s);
  g_date_time_unref (timestamp);

  child = sit_widget_get_next_sibling (child);
  switch (info->weather_type)
  {
  case SIT_WEATHER_CLEAR:
    sit_image_set_from_icon_name (SIT_IMAGE (child), "weather-clear-symbolic");
    break;
  case SIT_WEATHER_FEW_CLOUDS:
    sit_image_set_from_icon_name (SIT_IMAGE (child), "weather-few-clouds-symbolic");
    break;
  case SIT_WEATHER_FOG:
    sit_image_set_from_icon_name (SIT_IMAGE (child), "weather-fog-symbolic");
    break;
  case SIT_WEATHER_OVERCAST:
    sit_image_set_from_icon_name (SIT_IMAGE (child), "weather-overcast-symbolic");
    break;
  case SIT_WEATHER_SCATTERED_SHOWERS:
    sit_image_set_from_icon_name (SIT_IMAGE (child), "weather-showers-scattered-symbolic");
    break;
  case SIT_WEATHER_SHOWERS:
    sit_image_set_from_icon_name (SIT_IMAGE (child), "weather-showers-symbolic");
    break;
  case SIT_WEATHER_SNOW:
    sit_image_set_from_icon_name (SIT_IMAGE (child), "weather-snow-symbolic");
    break;
  case SIT_WEATHER_STORM:
    sit_image_set_from_icon_name (SIT_IMAGE (child), "weather-storm-symbolic");
    break;
  default:
    sit_image_clear (SIT_IMAGE (child));
    break;
  }


  child = sit_widget_get_next_sibling (child);
  s = g_strdup_printf ("%d°", info->temperature);
  sit_label_set_text (SIT_LABEL (child), s);
  g_free (s);
}

static SitWidget *window = NULL;

SitWidget *
create_weather_view (void)
{
  SitWidget *listview;
  SitSelectionModel *model;
  SitListItemFactory *factory;

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_widget), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_widget), NULL);
  model = SIT_SELECTION_MODEL (sit_no_selection_new (create_weather_model ()));
  listview = sit_list_view_new (model, factory);
  sit_orientable_set_orientation (SIT_ORIENTABLE (listview), SIT_ORIENTATION_HORIZONTAL);
  sit_list_view_set_show_separators (SIT_LIST_VIEW (listview), TRUE);

  return listview;
}

SitWidget *
do_listview_weather (SitWidget *do_widget)
{
  if (window == NULL)
    {
      SitWidget *listview, *sw;

      window = sit_window_new ();
      sit_window_set_default_size (SIT_WINDOW (window), 600, 400);
      sit_window_set_title (SIT_WINDOW (window), "Weather");
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_title (SIT_WINDOW (window), "Weather");
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *) &window);

      sw = sit_scrolled_window_new ();
      sit_window_set_child (SIT_WINDOW (window), sw);
      listview = create_weather_view ();
      sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), listview);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
