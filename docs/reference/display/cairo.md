Title: Cairo interaction

## Functions to support using cairo

[Cairo](http://cairographics.org) is a graphics library that supports vector
graphics and image compositing that can be used with SIT.

SIT does not wrap the Cairo API and it is not possible to use cairo directly
to draw on a [class@Sit.Surface]. You can either use a
[SitDrawingArea](../sit/class.DrawingArea.html) widget or
[sit_snapshot_append_cairo](../sit/func.Snapshot.append_cairo.html)
for drawing with cairo in a SIT4 application.

Additional functions allow use [struct@Sit.Rectangle]s with Cairo
and to use [struct@Sit.RGBA] and [class@Sit.Surface]
instances as sources for drawing operations.

For more information on Cairo, please see the
[Cairo API reference](https://www.cairographics.org/manual/).
