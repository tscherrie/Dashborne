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
   Add one 4×2 AirPlay tile in Special → Gauges. Tap Start and mirror Photos.
   Rotate upright, sideways and upright again. Check that controls disappear
   over video and that Stop Mirroring on the phone brings Start back.
   Check adjacent gauges, page changes, editing and restored projection.
4. Check Widget Example and Tesla Model in the same picker. The December
   layout is separate because the stock Knob now occupies a formerly custom
   source ID. Confirm Knob still works and custom placements survive a reboot.
5. Check Tesla Skin in light and dark mode. It replaces only selected card,
   clock and media artwork. Check the stock warnings and instruments.
6. Development Menu opens read-only DASH diagnostics under Extra. It cannot
   unlock protected factory controls or enable persistent ADB.

The December DASH opened Extra and Better Display Controls and showed AirPlay
both fullscreen and in a dashboard tile. Portrait and landscape switched
automatically in both directions on a 3×2 tile. Check the wider 4×2 placement
and the other extensions on the device.
Test new combinations while stationary. If startup fails, power down before
removing the card. The last session in Dashborne/loader.log identifies the
failing component. A stock software warning needs a separate comparison with
the card removed.
