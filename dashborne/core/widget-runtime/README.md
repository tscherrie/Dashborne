# Widget runtime

The widget runtime is linked into `libdashborne.so` and starts before user
extensions. It owns picker registration, card layouts and custom widget
instances. Without a registered widget, it installs no hooks.

Each custom instance is attached directly to a stock page container and occupies
cells through the stock grid. Its content moves and clips with the page. Custom
instances use their own objects, leaving the stock gauge and projection pools
available. The projection lookup excludes custom wide widgets.

The adapter checks the installed app and UI runtime before changing memory.
Registration tables and code hooks are restored after dashboard teardown. A
conflicting hook or failed restoration prevents unloading. Layout reads and
writes are redirected to RAM, with saves stored in `dashborne.conf`; teardown
loads the flash layout before restoring its write path.

Start with [widget-example](../../../extensions/widget-example) to add a custom widget.

The picker accepts an optional PNG for each supported size through
`preview_images`. Images keep their aspect ratio and sit above the native
caption in all three tabs. Missing artwork falls back to the core's size
previews; older ABI 1 descriptors remain supported. Picker rows clear custom
artwork before being reused for stock widgets. Previews do not start widget
instances or their update callbacks.

## Two-row video layout

A provider may opt in to full-tile playback from its create callback using
`use_video_layout(view)`. Check the view's struct size and all three video
callbacks before use. The idle layout centers a large action between the
value and status. A valid video rectangle hides those controls and sends
picture taps to the provider. Closing it restores the controls. Reusing the
view for an ordinary widget resets the action size, color and listeners.
The host still checks the whole tile, enclosing windows, active grid and
edit state on every update. See [AirPlay Tile](../../../extensions/airplay-tile).

## December dashboard

The adapter for the 10 December 2026 dashboard selects its own picker,
activity and widget layouts. It requires the recognized dashboard build,
the expected EasyUI runtime and matching callbacks. Missing dependencies or a
conflict stop registration. Activation does not change the dashboard in flash.

December adds **Special → Knob**. Its source ID (529) was reserved for a custom
widget on older builds. To keep the stock Knob and earlier placements separate,
the December adapter starts with the installed dashboard layout and saves its
own layout under `widgets.december.layout.*` in `dashborne.conf`. Its source
mappings use `widgets.december.source.*`. Earlier layouts and mappings remain
available for a rollback. Add your custom widgets again the first time you use
this build. The existing card configuration size limit still applies.

December verification covers static ABI checks against the local dashboard and
EasyUI binaries and host tests with synthetic UI objects. Hardware confirmation
is outstanding. With the vehicle parked, check that the original Knob still
opens, that Widget Example can be added, tapped and removed, and that the
layout survives a restart. Check page swipes, Back, day/night appearance and
projection before relying on this build.

## Verification

The size mapping, category lists, descriptor layout, page containers and native
placement calls were inspected through ADB on app 6.11.2. Automated local checks
cover:

- All eight sizes in all 25 categories, plus invalid metadata and unavailable space.
- Stock picker delegation, replacement rollback and reopening a custom placement.
- Preview bounds, stock/custom row recycling, missing images and legacy descriptors.
- Two providers with stable IDs across registration order and enable/disable.
- Three page parents, pooled view reassignment, edit-mode action gating and pause.
- Card-layout round trips, malformed configuration, failed writes and cleanup order.
- Hook conflicts, memory-protection failures and cache-flush failures.

Run `sh dashborne/core/widget-runtime/test.sh` and `sh test.sh`. The optional `DASHBORNE_WIDGET_DEVICE_TEST` build runs
`tests/device_probe.h` against native page objects; it does not save the temporary
placements. Normal release builds exclude that probe.

The hardware probe passed on app 6.11.2 with both frameworks linked into
`libdashborne.so` and their old extension directories removed:

- All eight sizes matched the native grid dimensions and control positions.
- Native button lookup and edit-mode action visibility passed at each size.
- Picker row counts matched the stock callbacks in all 25 categories, with all
  eight custom size choices found in each category.
- Multiple custom widgets coexisted with independent example state.
- Custom wide widgets were excluded from the native projection lookup.

These checks changed only live grid objects; they did not save temporary
placements. The normal build was restored afterward. Touch placement/removal,
rapid page swipes, theme changes, knob navigation and coexistence with active
projection still need confirmation on the final build before claiming complete
stock-widget parity.

The 6.11.4 device probe also passed all eight sizes, including native editor
frames, two independent instances and picker counts across all 25 categories.
The probe changes live objects only; it leaves saved layouts untouched.
