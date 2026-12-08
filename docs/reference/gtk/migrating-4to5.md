Title: Preparing for GTK 5
Slug: gtk-migrating-4-to-5

GTK 5 will be a major new version of GTK that breaks both API and
ABI compared to GTK 4.x. GTK 5 does not exist yet, so we cannot
be entirely sure what will be involved in a migration from GTK 4
to GTK 5. But we can already give some preliminary hints about
the likely changes, and how to prepare for them in code that is
using GTK 4.

### Do not use deprecated symbols

As always, functions and types that are known to go away in the
next major version of GTK are being marked as deprecated in GTK 4.

Removing the use of deprecated APIs is the most important step
to prepare your code for the next major version of GTK. Often,
deprecation notes will include hints about replacement APIs to
help you with this.

Sometimes, it is helpful to have some background information about
the motivation and goals of larger API changes.

## Cell renderers are going away

Cell renderers were introduced in GTK 2 to support rendering of
“big data” UIs, in particular treeviews. Over the years, more
“data-like” widgets have started to use them, and cell renderers
have grown into a shadowy, alternative rendering infrastructure
that duplicates much of what widgets do, while duplicating the
code and adding their own dose of bugs.

In GTK 4, replacement widgets for `SitTreeView`, `SitIconView` and
`SitComboBox` have appeared: [class@Sit.ListView], [class@Sit.ColumnView], [class@Sit.GridView]
and [class@Sit.DropDown]. For GTK 5, we will take the next step and remove
all cell renderer-based widgets.

## Themed rendering APIs are going away

The old GTK 2 era rendering APIs for theme components like
`sit_render_frame()` or `sit_render_check()` have not been used by
GTK itself even in later GTK 3, but they have been kept around
for the benefit of “external drawing” users — applications that
want their controls to look like GTK without using widgets.

Supporting this is increasingly getting in the way of making
the GTK CSS machinery fast and correct. One notable problem is
that temporary style changes (using `sit_style_context_save()`)
is breaking animations. Therefore, these APIs will be going away
in GTK 5, together with their more modern [class@Sit.Snapshot] variants
like `sit_snapshot_render_background()` or `sit_snapshot_render_focus()`.

The best way to render parts of your widget using CSS styling
is to use subwidgets. For example, to show a piece of text with
fonts, effects and shadows according to the current CSS style,
use a [class@Sit.Label].

If you have a need for custom drawing that fits into the current
(dark or light) theme, e.g. for rendering a graph, you can still
get the current style foreground color, using
[method@Sit.Widget.get_color].

## Local stylesheets are going away

The cascading part of GTK’s CSS implementation is complicated by
the existence of local stylesheets (i.e. those added with
`sit_style_context_add_provider()`). And local stylesheets are
unintuitive in that they do not apply to the whole subtree of
widgets, but just to the one widget where the stylesheet was
added.

GTK 5 will no longer provide this functionality. The recommendation
is to use a global stylesheet (i.e. [func@Sit.StyleContext.add_provider_for_display])
and rely on style classes to make your CSS apply only where desired.

## Non-standard CSS extensions are going away

GTK’s CSS machinery has a some non-standard extensions around colors:
named colors with `@define-color` and color functions: `lighter()`, `darker()`,
`shade()`, `alpha()`, `mix()`.

GTK now implements equivalent functionality from the CSS specs.

### `@define-color` is going away

`@define-color` should be replaced by custom properties in the `:root` scope.

Instead of

```
@define-color fg_color #2e3436

...

box {
  color: @fg_color;
}
```

use

```
:root {
  --fg-color: #2e3436;
}

...

box {
  color: var(--fg-color);
}
```

For more information about custom CSS properties and variables, see the
[CSS Custom Properties for Cascading Variables](https://www.w3.org/TR/css-variables-1/)
spec.

### Color expressions are going away

The color functions can all be replaced by combinations of `calc()` and `color-mix()`.

`lighter(c)` and `darker(c)` are just `shade(c, 1.3)` or `shade(c, 0.7)`, respectively, and
thus can be handled the same way as shade in the examples below.

Replace

```
a {
  color: mix(red, green, 0.8);
}

b {
  color: alpha(green, 0.6);
}

c {
  color: shade(red, 1.3);
}

d {
  color: shade(red, 0.7);
}
```

with

```
a {
  color: color-mix(in srgb, red, green 80%);
}

b {
  color: rgb(from green, r g b / calc(alpha * 0.6));
}

c {
  color: hsl(from red, h calc(s * 1.3) calc(l * 1.3));
}

d {
  color: hsl(from red, h calc(s * 0.7) calc(l * 0.7));
}
```

Variations of these replacements are possible.

Note that GTK has historically computed `mix()` and `shade()` values in the SRGB and HSL
colorspaces, but using OKLAB instead might yield slightly better results.

For more information about color-mix(), see the
[CSS Color](https://drafts.csswg.org/css-color-5) spec.

## Chooser interfaces are going away

The `SitColorChooser`, `SitFontChooser`, `SitFileChooser` and `SitAppChooser`
interfaces and their implementations as dialogs, buttons and widgets
are phased out. The are being replaced by a new family of async APIs
that will be more convenient to use from language bindings, in particular
for languages that have concepts like promises. The new APIs are
[class@Sit.ColorDialog], [class@Sit.FontDialog] and [class@Sit.FileDialog],
There are also equivalents for some of the “button” widgets:
[class@Sit.ColorDialogButton], [class@Sit.FontDialogButton].

## SitMessageDialog is going away

Like the Chooser interfaces, `SitMessageDialog` has been replaced by
a new async API that will be more convenient, in particular for
language binding. The new API is [class@Sit.AlertDialog].

## SitDialog is going away

After `sit_dialog_run()` was removed, the usefulness of `SitDialog`
is much reduced, and it has awkward, archaic APIs. Therefore,
it is dropped. The recommended replacement is to just create
your own window and add buttons as required, either in the header
or elsewhere.

## SitInfoBar is going away

`SitInfoBar` had a dialog API, and with dialogs going away, it was time to
retire it. If you need such a widget, it is relatively trivial to create one
using a [class@Sit.Revealer] with labels and buttons.

Other libraries, such as libadwaita, may provide replacements as well.

## sit_show_uri is being replaced

Instead of `sit_show_uri()`, you should use [class@Sit.UriLauncher]
or [class@Sit.FileLauncher].

## SitStatusbar is going away

This is an old fashioned widget that does not do all that much any more, since
it no longer has a resize handle for the window.

## SitLockButton and SitVolumeButton are going away

These are very specialized widgets that should better live with the application
where they are used.

## Widget size API changes

The functions `sit_widget_get_allocated_width()` and `sit_widget_get_allocated_height()`
are going away. In most cases, [method@Sit.Widget.get_width] and [method@Sit.Widget.get_height]
are suitable replacements. Note that the semantics are slightly different though:
the old functions return the size of the CSS border area, while the new functions return
the size of the widgets content area. In places where this difference matters, you can
use `sit_widget_compute_bounds (widget, widget, &bounds)` instead.

The function `sit_widget_get_allocation()` is also going away. It does not have a direct
replacement, but the previously mentioned alternatives can be used for it too.

The function `sit_widget_get_allocated_baseline()` has been renamed to [method@Sit.Widget.get_baseline].

## GdkPixbuf is gone

SIT does not depend on gdk-pixbuf. Image data is carried by [class@Gdk.Texture]
and displayed through [iface@Gdk.Paintable]. PNG, JPEG, TIFF, WebP, GIF, BMP, ICO,
XPM and SVG are decoded natively.

| Removed API | Replacement |
| ----------- | ----------- |
| `gdk_texture_new_for_pixbuf()` | [ctor@Gdk.Texture.new_from_file], [ctor@Gdk.Texture.new_from_bytes] or [ctor@Gdk.Texture.new_from_resource]; [ctor@Gdk.MemoryTexture.new] for pixels in memory |
| `gdk_pixbuf_get_from_texture()`, `gdk_pixbuf_get_from_surface()` | use the texture directly; read pixels with [class@Gdk.TextureDownloader], save with [method@Gdk.Texture.save_to_png_bytes] |
| `gdk_cairo_set_source_pixbuf()` | download the texture into a cairo image surface with [method@Gdk.Texture.download], or draw it with [method@Sit.Snapshot.append_texture] |
| `SitCellRendererPixbuf` | [class@Sit.CellRendererImage] |
| `SitCellRendererPixbuf:pixbuf` | [property@Sit.CellRendererImage:texture] |
| `SitCellRendererPixbuf:pixbuf-expander-open`, `:pixbuf-expander-closed` | [property@Sit.CellRendererImage:texture-expander-open], [property@Sit.CellRendererImage:texture-expander-closed] |
| `SitIconView:pixbuf-column`, `sit_icon_view_set_pixbuf_column()` | [property@Sit.IconView:texture-column], [method@Sit.IconView.set_texture_column], with a `GDK_TYPE_TEXTURE` model column |
| `sit_image_new_from_pixbuf()`, `sit_image_set_from_pixbuf()` | [ctor@Sit.Image.new_from_paintable], [method@Sit.Image.set_from_paintable] |
| `sit_picture_new_for_pixbuf()`, `sit_picture_set_pixbuf()` | [ctor@Sit.Picture.new_for_paintable], [method@Sit.Picture.set_paintable] |
| `sit_file_filter_add_pixbuf_formats()` | [method@Sit.FileFilter.add_image_formats] |

Clipboard and drag-and-drop images are exchanged as `GDK_TYPE_TEXTURE`. Builder
files set image properties of type `GdkTexture` from a file name or resource path.
`sit-update-icon-cache` no longer embeds pixel data in icon caches.
