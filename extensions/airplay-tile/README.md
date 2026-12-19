# AirPlay Tile

This optional widget uses the receiver in **Screen Mirroring**. Enable both
extensions, continue booting and open the stock layout editor. Choose
**Special → Gauges → AirPlay**. The widget reserves its own cells.

| Placement | Fit |
| --- | --- |
| 1×2 | Upright iPhone |
| 2×2 | 16:9 video |
| 3×2 through 6×2 | Landscape iPhone |

Tap **Start**, join the DASH hotspot on the iPhone and select the DASH in
Control Center → Screen Mirroring. Tap **Stop** to return projection to the
stock system. One hardware decoder is shared with the fullscreen viewer.
Leave the stock projection widget off the test page to avoid competing
requests. There is no touch forwarding, cropping or automatic rotation.

Playback only starts on an explicit tap. Editing, moving off the active page,
pausing the dashboard, hiding the tile or reassigning its view stops playback.
A second placement cannot take over an active tile. If the viewport cannot be
validated or the receiver is unavailable, the widget leaves the other cells
alone. Reconnect from the tile after returning to the page.

Test on a stationary bench. Verify all edges, the other widgets, editing,
page swipes, screen-off and stock projection restoration. Host tests simulate
the receiver and native controls. Hardware clipping is still unverified.
