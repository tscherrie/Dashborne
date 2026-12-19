# December compatibility build

This branch identifies the 10 December 2026 dashboard using the full app
size and CRC32. The Linux system version and UI runtime alone cannot identify
that app. The upstream package metadata remains 0.1.3 / 6.11.4. This is a
local microSD build. Installing an upstream update can replace it.

## Bench checks

1. Start with Developer Mode off. Enter the boot menu and enable Better
   Display Controls. Continue, tap the dashboard and open Extra. Return
   without changing any settings.
2. Enable [Screen Mirroring](../extensions/screen-mirroring). Start AirPlay,
   mirror an upright iPhone, and check that icons are square. Switch fit for
   landscape content. Verify Back restores normal projection.
3. Enable [AirPlay Tile](../extensions/airplay-tile) alongside Screen Mirroring.
   Add a 1×2 AirPlay tile in Special → Gauges. Check Start, Stop, editing,
   page changes, adjacent gauges and returned projection. If needed, disable
   the tile separately and continue using fullscreen AirPlay.
4. Check Widget Example and Tesla Model in the same picker. The December
   layout is separate because the stock Knob now occupies a formerly custom
   source ID. Confirm Knob still works and custom placements survive a reboot.
5. Check Tesla Skin in light and dark mode. It replaces only selected card,
   clock and media artwork. Check the stock warnings and instruments.
6. Development Menu opens read-only DASH diagnostics under Extra. It cannot
   unlock protected factory controls or enable persistent ADB.

The DASH under test started Extra and Better Display Controls and displayed
AirPlay video. Treat the other results as pending until tested on hardware.
Test new combinations while stationary. If startup fails, power down before
removing the card. The last session in Dashborne/loader.log identifies the
failing component. A stock software warning needs a separate comparison with
the card removed.
