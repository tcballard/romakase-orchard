# iPad mini 4 hardware run

29 December 2026 · Wi-Fi J96 · Apple A8 · 2 GB · Orchard Linux with Omarchy A

The v0.0.1 ZIP, inner archive and internal file manifest verified. The installed UI, artwork, LÖVE runtime and 26 games are from that release. The wrapper, installer and two SDL hooks include later Orchard branch changes. The release ZIP alone does **not** include the compatibility fixes.

The initial desktop GL context in LÖVE could not compile the touch overlay. The GLES 3.1 path worked on PowerVR through Zink. For b2d, the A8 driver rejected gradient sampling and rendered missing geometry. Koi hit a device loss during a development test. The desktop survived without a session restart. Use the compact profile on this hardware. It runs b2d through the existing Mesa software renderer, which costs considerable performance. Neither the system driver nor the display configuration was changed.

## Short runs on the installed games

Each game used the existing Wayland desktop, a separate test data root, the installed touch hook and a second test hook. The latter sent A taps followed by simultaneous Right and A, observed both controller events and release, captured a frame, then double-tapped Exit. All 26 exited successfully. Each sent nonzero PCM to the speaker sink, including Dunes on a longer retry. PCM peaks do not establish speaker quality or absence of clipping. Ice Fishing needed a later frame to see gameplay.

Each row covers 69 inter-frame intervals after the first 15 presentations, before capture. Times include frame pacing and may include shader compilation and menu transitions. RSS is the game process high-water mark at sampling time. Available system memory stayed above 900 MiB at the sample points. In a separate launcher run with Drift, the waiting launcher used about 77 MiB RSS and the game about 145 MiB. These short samples do not measure sustained play, heat or input latency.

| Game | Engine | Mean FPS | Median ms | p95 ms | Peak RSS MiB |
| --- | --- | ---: | ---: | ---: | ---: |
| Omarchy Dash | LÖVE | 56.9 | 17.1 | 21.1 | 91.8 |
| Drift | b2d | 21.6 | 45.6 | 57.9 | 136.5 |
| Koi | b2d | 10.7 | 90.7 | 117.0 | 128.7 |
| Lava Chicken | LÖVE | 49.6 | 20.1 | 23.5 | 102.8 |
| Curling Night | b2d | 13.0 | 68.0 | 76.1 | 183.7 |
| Duel Tanks | LÖVE | 57.4 | 16.5 | 28.0 | 92.5 |
| Dunes | b2d | 24.9 | 39.3 | 44.6 | 124.1 |
| Firefly Jar | b2d | 10.0 | 76.4 | 170.5 | 214.6 |
| Ice Fishing | b2d | 14.2 | 60.6 | 95.6 | 181.3 |
| Gems | b2d | 26.2 | 36.1 | 61.0 | 121.7 |
| Goat Football | b2d | 16.3 | 59.9 | 70.9 | 161.4 |
| Nine Holes | b2d | 12.8 | 47.5 | 128.6 | 164.9 |
| Graveyard Shift | b2d | 8.1 | 72.7 | 183.6 | 218.8 |
| Grudge Monsters | b2d | 7.5 | 92.0 | 106.7 | 232.0 |
| Hop | b2d | 15.7 | 43.8 | 71.5 | 127.8 |
| Horde | b2d | 22.6 | 39.6 | 58.6 | 127.0 |
| Hyper Zero | LÖVE | 44.1 | 21.4 | 31.6 | 93.4 |
| Maki Stack | LÖVE | 56.4 | 16.9 | 28.5 | 91.4 |
| Neon Drift | LÖVE | 56.5 | 16.7 | 28.5 | 91.5 |
| Midnight Pinball | b2d | 7.0 | 71.4 | 82.4 | 210.9 |
| Powder Panic | b2d | 25.3 | 41.6 | 48.8 | 156.7 |
| Pulse | b2d | 6.6 | 69.9 | 78.1 | 171.0 |
| Siege | b2d | 31.4 | 29.8 | 42.1 | 117.9 |
| Sumo Slimes | b2d | 22.6 | 44.8 | 52.8 | 137.7 |
| Swarm | b2d | 11.4 | 86.6 | 94.7 | 158.4 |
| Cavern | b2d | 4.9 | 204.3 | 220.6 | 153.8 |

## Scope

- The six LÖVE titles averaged 44–57 FPS in these samples. Several b2d games fell below 10 FPS. Cavern in particular needs more work. Treat the collection as experimental.
- In a temporary profile, Omarchy Dash, Hyper Zero, Curling Night, Ice Fishing, Firefly Jar and Goat Football wrote files that the corresponding games read again after relaunch. Other titles may require a record or a completed stage. Full progress restoration across the collection remains unverified.
- The installed launcher started Drift, regained focus after the game closed, recorded a play and quit through Menu → System → Quit launcher. The Romakase icon was visible on the original desktop.
- A separate SDL replay in Dash, Drift and Koi released A while holding Right, then released Right. Frame captures showed the hidden deck, the restored deck and the Exit confirmation.
- Input replay begins at SDL. Physical contact, independent finger tracking, speaker listening, rotation, Bluetooth and long-session behaviour need hands-on confirmation. No emulator core was installed or tested.
