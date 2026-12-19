# Tesla Skin

Tesla-inspired styling for the stock DASH interface. The installed dashboard
build determines which artwork and styling are available. Light and dark
palettes follow **Settings → Configuration → Display theme**.

Enable **Tesla Skin** in Dashborne's boot menu, then continue booting. Theme
changes take effect when you leave stock Settings; reopen Settings to see its
matching palette. Disable the extension and restart to return to the stock style.

## December 10, 2026 dashboard

This build uses the stock theme switch and Dashborne's managed read-only
overlays. The skin changes 46 PNGs across the two modes, including the
1×1, 1×2, 2×1 and combined-value card backgrounds, digital clock background
and media buttons. It retains the factory fonts, layout, gauges, gear and
warning indicators, data bindings and settings pages. The 6.11.4 theme
adapter and its custom power bars do not run on this build.

The extension verifies the app, FlyThings runtime, dashboard and widget editor
layouts, and every stock and bundled image in `december.inc` before requesting
any overlay. A mismatch stops activation. The extension engine cleans up the
mounts on rollback or exit. Use the packaged artwork for this profile. The
older layout compiler below is specific to 6.11.4.

Run the host checks with an optional local copy of the December UI directory
containing the layouts and both image trees.

```sh
TESLA_SKIN_DECEMBER_CAPTURE=/path/to/december-ui sh extensions/tesla-skin/test.sh
```

## Stock 6.11.4 appearance

- Neutral dashboard cards, larger digital speed and thin white circular gauges.
- Digital A/D power bars: green regeneration to the left, gray consumption to
  the right, using the stock electrical-power reading.
- A red navigation pointer follows the native trip-progress value.
- Matching Settings, widget picker, page editor, dialogs and keyboard.
- Inter for ordinary interface text. Native fonts remain in data labels that use
  special unit glyphs.
- Existing warnings, vehicle indicators and action symbols retain their meaning.

The skin adapts the Model 3/Y visual style to the DASH's wide display, using
Inter and original artwork. The dashboard layout remains the stock DASH layout.

## Stock 6.11.4 theme framework

Colors, typography and per-control overrides live in [`theme.json`](theme.json).
The engine supports authored PNG overrides and derives matching neutral colors
from installed images when a replacement is absent. See [Building themes](THEMES.md)
for the schema, build steps and device validation.

## Stock 6.11.4 implementation

The theme engine targets stock OS **6.11.4** and its verified FlyThings runtime.
Binary and layout fingerprints reject other builds. It compiles small layout
deltas against the installed resources at startup, then redirects layout reads
and theme pointers in the UI process. Shared picker and navigation artwork uses
a theme-aware image loader in the same process. Activity names, control IDs, callbacks and
vehicle-data sources stay native.

`generate.py` draws the PNG resources from the palette and geometry definitions.
`prepare.py` builds the deltas from a fresh ADB capture of the twelve stock `.ftu`
layouts. Run these from the repository root:

```sh
python3 extensions/tesla-skin/generate.py  # requires Pillow
python3 extensions/tesla-skin/prepare.py /path/to/adb-layout-capture
sh extensions/tesla-skin/test.sh
```

To also check the generated deltas against your captured layouts:

```sh
TESLA_SKIN_CAPTURE=/path/to/adb-layout-capture sh extensions/tesla-skin/test.sh
```

## Design references

The palette, spacing and control treatment draw on the supplied Model 3 UI
component sheets by Namig Oeku, the [Model 3 touchscreen manual](https://www.tesla.com/ownersmanual/model3/en_us/GUID-518C51C1-E9AC-4A68-AE12-07F4FF8C881E.html),
and [recent Model 3 screen footage](https://www.youtube.com/watch?v=hhyQ7-8KMmE).
The bundled [Inter font](https://github.com/rsms/inter) uses the
[SIL Open Font License](assets/LICENSE.txt).
