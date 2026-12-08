/* Lists/Clocks
 * #Keywords: SitGridView, SitListItemFactory, GListModel
 *
 * This demo displays the time in different timezones.
 *
 * The goal is to show how to set up expressions that track changes
 * in objects and make them update widgets. For that, we create a
 * clock object that updates its time every second and then use
 * various ways to display that time.
 *
 * Typically, this will be done using SitBuilder .ui files with the
 * help of the <binding> tag, but this demo shows the code that runs
 * behind that.
 */

#include <sit/sit.h>

#define SIT_TYPE_CLOCK (sit_clock_get_type ())
G_DECLARE_FINAL_TYPE (SitClock, sit_clock, SIT, CLOCK, GObject)

/* This is our object. It's just a timezone */
typedef struct _SitClock SitClock;
struct _SitClock
{
  GObject parent_instance;

  /* We allow this to be NULL for the local timezone */
  GTimeZone *timezone;
  /* Name of the location we're displaying time for */
  char *location;
};

enum {
  PROP_0,
  PROP_LOCATION,
  PROP_TIME,
  PROP_TIMEZONE,

  N_PROPS
};

/* This function returns the current time in the clock's timezone.
 * Note that this returns a new object every time, so we need to
 * remember to unref it after use.
 */
static GDateTime *
sit_clock_get_time (SitClock *clock)
{
  if (clock->timezone)
    return g_date_time_new_now (clock->timezone);
  else
    return g_date_time_new_now_local ();
}

/* Here, we implement the functionality required by the SitPaintable
 * interface. This way we have a trivial way to display an analog clock.
 * It also allows demonstrating how to directly use objects in the
 * listview later by making this object do something interesting.
 */
static void
sit_clock_snapshot (SitPaintable *paintable,
                    SitSnapshotBase  *snapshot,
                    double        width,
                    double        height)
{
  SitClock *self = SIT_CLOCK (paintable);
  GDateTime *time;
  SitRoundedRect outline;

#define BLACK ((SitRGBA) { 0, 0, 0, 1 })

  /* save/restore() is necessary so we can undo the transforms we start
   * out with.
   */
  sit_snapshot_save (snapshot);

  /* First, we move the (0, 0) point to the center of the area so
   * we can draw everything relative to it.
   */
  sit_snapshot_translate (snapshot, &GRAPHENE_POINT_INIT (width / 2, height / 2));

  /* Next we scale it, so that we can pretend that the clock is
   * 100px in size. That way, we don't need to do any complicated
   * math later. We use MIN() here so that we use the smaller
   * dimension for sizing. That way we don't overdraw but keep
   * the aspect ratio.
   */
  sit_snapshot_scale (snapshot, MIN (width, height) / 100.0, MIN (width, height) / 100.0);

  /* Now we have a circle with diameter 100px (and radius 50px) that
   * has its (0, 0) point at the center. Let's draw a simple clock into it.
   */
  time = sit_clock_get_time (self);

  /* First, draw a circle. This is a neat little trick to draw a circle
   * without requiring Cairo.
   */
  sit_rounded_rect_init_from_rect (&outline, &GRAPHENE_RECT_INIT(-50, -50, 100, 100), 50);
  sit_snapshot_append_border (snapshot,
                              &outline,
                              (float[4]) { 4, 4, 4, 4 },
                              (SitRGBA [4]) { BLACK, BLACK, BLACK, BLACK });

  /* Next, draw the hour hand.
   * We do this using transforms again: Instead of computing where the angle
   * points to, we just rotate everything and then draw the hand as if it
   * was :00. We don't even need to care about am/pm here because rotations
   * just work.
   */
  sit_snapshot_save (snapshot);
  sit_snapshot_rotate (snapshot, 30 * g_date_time_get_hour (time) + 0.5 * g_date_time_get_minute (time));
  sit_rounded_rect_init_from_rect (&outline, &GRAPHENE_RECT_INIT(-2, -23, 4, 25), 2);
  sit_snapshot_push_rounded_clip (snapshot, &outline);
  sit_snapshot_append_color (snapshot, &BLACK, &outline.bounds);
  sit_snapshot_pop (snapshot);
  sit_snapshot_restore (snapshot);

  /* And the same as above for the minute hand. Just make this one longer
   * so people can tell the hands apart.
   */
  sit_snapshot_save (snapshot);
  sit_snapshot_rotate (snapshot, 6 * g_date_time_get_minute (time));
  sit_rounded_rect_init_from_rect (&outline, &GRAPHENE_RECT_INIT(-2, -43, 4, 45), 2);
  sit_snapshot_push_rounded_clip (snapshot, &outline);
  sit_snapshot_append_color (snapshot, &BLACK, &outline.bounds);
  sit_snapshot_pop (snapshot);
  sit_snapshot_restore (snapshot);

  /* and finally, the second indicator. */
  sit_snapshot_save (snapshot);
  sit_snapshot_rotate (snapshot, 6 * g_date_time_get_second (time));
  sit_rounded_rect_init_from_rect (&outline, &GRAPHENE_RECT_INIT(-2, -43, 4, 10), 2);
  sit_snapshot_push_rounded_clip (snapshot, &outline);
  sit_snapshot_append_color (snapshot, &BLACK, &outline.bounds);
  sit_snapshot_pop (snapshot);
  sit_snapshot_restore (snapshot);

  /* And finally, don't forget to restore the initial save() that
   * we did for the initial transformations.
   */
  sit_snapshot_restore (snapshot);

  g_date_time_unref (time);
}

/* Our desired size is 100px. That sounds okay for an analog clock */
static int
sit_clock_get_intrinsic_width (SitPaintable *paintable)
{
  return 100;
}

static int
sit_clock_get_intrinsic_height (SitPaintable *paintable)
{
  return 100;
}

/* Initialize the paintable interface. This way we turn our clocks
 * into objects that can be drawn. There are more functions to this
 * interface to define desired size, but this is enough.
 */
static void
sit_clock_paintable_init (SitPaintableInterface *iface)
{
  iface->snapshot = sit_clock_snapshot;
  iface->get_intrinsic_width = sit_clock_get_intrinsic_width;
  iface->get_intrinsic_height = sit_clock_get_intrinsic_height;
}

/* Finally, we define the type. The important part is adding the
 * paintable interface, so SIT knows that this object can indeed
 * be drawn.
 */
G_DEFINE_TYPE_WITH_CODE (SitClock, sit_clock, G_TYPE_OBJECT,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_PAINTABLE,
                                                sit_clock_paintable_init))

static GParamSpec *properties[N_PROPS] = { NULL, };

static void
sit_clock_get_property (GObject    *object,
                        guint       property_id,
                        GValue     *value,
                        GParamSpec *pspec)
{
  SitClock *self = SIT_CLOCK (object);

  switch (property_id)
    {
    case PROP_LOCATION:
      g_value_set_string (value, self->location);
      break;

    case PROP_TIME:
      g_value_take_boxed (value, sit_clock_get_time (self));
      break;

    case PROP_TIMEZONE:
      g_value_set_boxed (value, self->timezone);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_clock_set_property (GObject      *object,
                        guint         property_id,
                        const GValue *value,
                        GParamSpec   *pspec)
{
  SitClock *self = SIT_CLOCK (object);

  switch (property_id)
    {
    case PROP_LOCATION:
      self->location = g_value_dup_string (value);
      break;

    case PROP_TIMEZONE:
      self->timezone = g_value_dup_boxed (value);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

/* This is the list of all the ticking clocks */
static GSList *ticking_clocks = NULL;

/* This is the ID of the timeout source that is updating all
 * ticking clocks.
 */
static guint ticking_clock_id = 0;

/* Every second, this function is called to tell everybody that
 * the clocks are ticking.
 */
static gboolean
sit_clock_tick (gpointer unused)
{
  GSList *l;

  for (l = ticking_clocks; l; l = l->next)
    {
      SitClock *clock = l->data;

      /* We will now return a different value for the time property,
       * so notify about that.
       */
      g_object_notify_by_pspec (G_OBJECT (clock), properties[PROP_TIME]);

      /* We will also draw the hands of the clock differently.
       * So notify about that, too.
       */
      sit_paintable_invalidate_contents (SIT_PAINTABLE (clock));
    }

  return G_SOURCE_CONTINUE;
}

static void
sit_clock_stop_ticking (SitClock *self)
{
  ticking_clocks = g_slist_remove (ticking_clocks, self);

  /* If no clock is remaining, stop running the tick updates */
  if (ticking_clocks == NULL && ticking_clock_id != 0)
    g_clear_handle_id (&ticking_clock_id, g_source_remove);
}

static void
sit_clock_start_ticking (SitClock *self)
{
  /* if no clock is ticking yet, start */
  if (ticking_clock_id == 0)
    ticking_clock_id = g_timeout_add_seconds (1, sit_clock_tick, NULL);

  ticking_clocks = g_slist_prepend (ticking_clocks, self);
}

static void
sit_clock_finalize (GObject *object)
{
  SitClock *self = SIT_CLOCK (object);

  sit_clock_stop_ticking (self);

  g_free (self->location);
  g_clear_pointer (&self->timezone, g_time_zone_unref);

  G_OBJECT_CLASS (sit_clock_parent_class)->finalize (object);
}

static void
sit_clock_class_init (SitClockClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  gobject_class->get_property = sit_clock_get_property;
  gobject_class->set_property = sit_clock_set_property;
  gobject_class->finalize = sit_clock_finalize;

  properties[PROP_LOCATION] =
    g_param_spec_string ("location", NULL, NULL, NULL, G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY);
  properties[PROP_TIME] =
    g_param_spec_boxed ("time", NULL, NULL, G_TYPE_DATE_TIME, G_PARAM_READABLE);
  properties[PROP_TIMEZONE] =
    g_param_spec_boxed ("timezone", NULL, NULL, G_TYPE_TIME_ZONE, G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY);

  g_object_class_install_properties (gobject_class, N_PROPS, properties);
}

static void
sit_clock_init (SitClock *self)
{
  sit_clock_start_ticking (self);
}

static SitClock *
sit_clock_new (const char *location,
               GTimeZone  *_tz)
{
  SitClock *result;

  result = g_object_new (SIT_TYPE_CLOCK,
                         "location", location,
                         "timezone", _tz,
                         NULL);

  g_clear_pointer (&_tz, g_time_zone_unref);

  return result;
}

static GListModel *
create_clocks_model (void)
{
  GListStore *result;
  SitClock *clock;

  result = g_list_store_new (SIT_TYPE_CLOCK);

  /* local time */
  clock = sit_clock_new ("local", NULL);
  g_list_store_append (result, clock);
  g_object_unref (clock);
  /* UTC time */
  clock = sit_clock_new ("UTC", g_time_zone_new_utc ());
  g_list_store_append (result, clock);
  g_object_unref (clock);
  /* A bunch of timezones with SIT hackers */
  clock = sit_clock_new ("San Francisco", g_time_zone_new_identifier ("America/Los_Angeles"));
  g_list_store_append (result, clock);
  g_object_unref (clock);
  clock = sit_clock_new ("Xalapa", g_time_zone_new_identifier ("America/Mexico_City"));
  g_list_store_append (result, clock);
  g_object_unref (clock);
  clock = sit_clock_new ("Boston", g_time_zone_new_identifier ("America/New_York"));
  g_list_store_append (result, clock);
  g_object_unref (clock);
  clock = sit_clock_new ("London", g_time_zone_new_identifier ("Europe/London"));
  g_list_store_append (result, clock);
  g_object_unref (clock);
  clock = sit_clock_new ("Berlin", g_time_zone_new_identifier ("Europe/Berlin"));
  g_list_store_append (result, clock);
  g_object_unref (clock);
  clock = sit_clock_new ("Moscow", g_time_zone_new_identifier ("Europe/Moscow"));
  g_list_store_append (result, clock);
  g_object_unref (clock);
  clock = sit_clock_new ("New Delhi", g_time_zone_new_identifier ("Asia/Kolkata"));
  g_list_store_append (result, clock);
  g_object_unref (clock);
  clock = sit_clock_new ("Shanghai", g_time_zone_new_identifier ("Asia/Shanghai"));
  g_list_store_append (result, clock);
  g_object_unref (clock);

  return G_LIST_MODEL (result);
}

static char *
convert_time_to_string (GObject   *image,
                        GDateTime *time,
                        gpointer   unused)
{
  return g_date_time_format (time, "%x\n%X");
}

/* And this function is the crux for this whole demo.
 * It shows how to use expressions to set up bindings.
 */
static void
setup_listitem_cb (SitListItemFactory *factory,
                   SitListItem        *list_item)
{
  SitWidget *box, *picture, *location_label, *time_label;
  SitExpression *clock_expression, *expression;

  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_list_item_set_child (list_item, box);

  /* First, we create an expression that gets us the clock from the listitem:
   * 1. Create an expression that gets the list item.
   * 2. Use that expression's "item" property to get the clock
   */
  expression = sit_constant_expression_new (SIT_TYPE_LIST_ITEM, list_item);
  clock_expression = sit_property_expression_new (SIT_TYPE_LIST_ITEM, expression, "item");

  /* Bind the clock's location to a label.
   * This is easy: We just get the "location" property of the clock.
   */
  expression = sit_property_expression_new (SIT_TYPE_CLOCK,
                                            sit_expression_ref (clock_expression),
                                            "location");
  /* Now create the label and bind the expression to it. */
  location_label = sit_label_new (NULL);
  sit_expression_bind (expression, location_label, "label", location_label);
  sit_box_append (SIT_BOX (box), location_label);


  /* Here we bind the item itself to a SitPicture.
   * This is simply done by using the clock expression itself.
   */
  expression = sit_expression_ref (clock_expression);
  /* Now create the widget and bind the expression to it. */
  picture = sit_picture_new ();
  sit_expression_bind (expression, picture, "paintable", picture);
  sit_box_append (SIT_BOX (box), picture);
  sit_accessible_update_relation (SIT_ACCESSIBLE (picture),
                                  SIT_ACCESSIBLE_RELATION_LABELLED_BY, location_label, NULL,
                                  -1);


  /* And finally, everything comes together.
   * We create a label for displaying the time as text.
   * For that, we need to transform the "GDateTime" of the
   * time property into a string so that the label can display it.
   */
  expression = sit_property_expression_new (SIT_TYPE_CLOCK,
                                            sit_expression_ref (clock_expression),
                                            "time");
  expression = sit_cclosure_expression_new (G_TYPE_STRING,
                                            NULL,
                                            1, (SitExpression *[1]) { expression },
                                            G_CALLBACK (convert_time_to_string),
                                            NULL, NULL);
  /* Now create the label and bind the expression to it. */
  time_label = sit_label_new (NULL);
  sit_expression_bind (expression, time_label, "label", time_label);
  sit_box_append (SIT_BOX (box), time_label);

  sit_expression_unref (clock_expression);
}

static SitWidget *window = NULL;

SitWidget *
do_listview_clocks (SitWidget *do_widget)
{
  if (window == NULL)
    {
      SitWidget *gridview, *sw;
      SitListItemFactory *factory;
      SitSelectionModel *model;

      /* This is the normal window setup code every demo does */
      window = sit_window_new ();
      sit_window_set_title (SIT_WINDOW (window), "Clocks");
      sit_window_set_default_size (SIT_WINDOW (window), 600, 400);
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *) &window);

      /* List widgets go into a scrolled window. Always. */
      sw = sit_scrolled_window_new ();
      sit_window_set_child (SIT_WINDOW (window), sw);

      /* Create the factory that creates the listitems. Because we
       * used bindings above during setup, we only need to connect
       * to the setup signal.
       * The bindings take care of the bind step.
       */
      factory = sit_signal_list_item_factory_new ();
      g_signal_connect (factory, "setup", G_CALLBACK (setup_listitem_cb), NULL);

      model = SIT_SELECTION_MODEL (sit_no_selection_new (create_clocks_model ()));
      gridview = sit_grid_view_new (model, factory);
      sit_accessible_update_property (SIT_ACCESSIBLE (gridview),
                                      SIT_ACCESSIBLE_PROPERTY_LABEL, "Clocks",
                                      -1);
      sit_scrollable_set_hscroll_policy (SIT_SCROLLABLE (gridview), SIT_SCROLL_NATURAL);
      sit_scrollable_set_vscroll_policy (SIT_SCROLLABLE (gridview), SIT_SCROLL_NATURAL);

      sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), gridview);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
