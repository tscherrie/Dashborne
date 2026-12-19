# AirPlay Tile

One **4×2** tile shows an upright phone, a landscape phone or a widescreen
video alongside the other dashboard widgets. It shares the receiver and
hardware decoder with [Screen Mirroring](../screen-mirroring).

1. Enable **Screen Mirroring** and **AirPlay Tile** in Dashborne. Continue
   booting and open the stock layout editor.
2. Choose **Special → Gauges → AirPlay**. Leave four adjacent columns free
   in both rows. Save the layout. Older placements keep their original cells
   until you replace them in the editor.
3. Tap the large **Start** button. Join the DASH hotspot on your iPhone,
   open Control Center → Screen Mirroring and select the DASH. Choose
   **Cancel** on the tile to leave before connecting.
4. The controls disappear when the picture arrives. Rotate the phone in an
   app that supports landscape. The tile follows changes in the decoded
   picture when the display driver exposes its source dimensions. If it
   stays in the wrong orientation, tap the picture to switch phone fits.
5. Choose **Stop Mirroring** on the iPhone. Start returns after a short
   disconnect delay. You can also leave the dashboard page to stop.

Test while stationary. Keep the stock projection widget on another page
to avoid competing requests. The tile does not send touches to the phone.
A portrait-only app stays in portrait, even with the phone on its side.

## Picture size

The 1030×458 tile uses its whole area for playback. The iPhone 15 Pro Max
presets retain the entire picture, centered with even decoder coordinates.
In landscape, the phone fills the usable height and leaves about 21 pixels
on each side. An odd starting coordinate costs up to two pixels on that axis.

| Source | Example picture in the tile |
| --- | --- |
| Portrait iPhone | 210×456 |
| Landscape iPhone | 988×456 |
| 16:9 video | 810×456 |

The receiver can report a fixed 1888×384 connection in either orientation.
The widget checks the Allwinner display driver's read-only layer status at
most five times per second. It matches the video layer to the tile by its
destination rectangle, accounts for panel rotation, and uses two consistent
source readings before resizing. A change updates the native video opening
and the existing decoder together. The log contains dimensions and state
changes only. No phone images are captured. Devices without suitable layer
metadata retain the manual fit control.

Moving off the active page, editing, hiding the tile, losing valid bounds
or reassigning its view stops playback. A second placement cannot take over.
A brief link interruption allows reconnection. A sustained disconnect releases
the receiver and restores stock projection. Manual screen-off takes priority.

Run `sh extensions/airplay-tile/test.sh`, `sh extensions/screen-mirroring/test.sh`
and `sh dashborne/core/widget-runtime/test.sh`. These tests simulate the layer
metadata and the native UI. Check rotation, page swipes, stop and resume on
the target display before relying on automatic fitting.
