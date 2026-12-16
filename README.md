# Enjoer 0.1


The **Права** tab opens Android's application, special access, and device
administrator settings. Choose each app and approve permissions in Android.
Enjoer cannot grant permissions or administrator status to other apps itself.
Settings availability depends on the device.

An offline internet-speed tester implemented in C; the page layout follows
Yandex's Интернетометр. Android draws the interface with Vulkan; PC uses a
software renderer. The UI is a single navy-tinted dark page (dark by default,
with a sun/moon toggle in the header for a light variant): icon rows for
«Данные о пользователе», a glowing yellow «Измерить» button, coloured result
cards for download/upload/ping with sparklines, a 5-point verdict with a
video-quality recommendation, a two-series speed chart with area fills, and
a «Техническая информация» table.

Tap «Измерить» to run the simulated test (ping → download → upload); values
fill in live and a verdict appears when it finishes. Tap again to re-test,
back cancels a running test, drag anywhere to scroll the page. Measurements
are simulated locally: no network is used and nothing leaves the device.
Glyphs are sampled bilinearly (Vulkan LINEAR font sampler, bilinear software
rasterizer) so scaled text stays soft instead of jagged. The interface uses
Roboto and keeps neutral surfaces strictly grayscale.

## Build

- Android: GitHub Actions builds the APK. Vulkan 1.0 is required.
- Linux test: `cc -std=gnu99 -O1 -D_POSIX_C_SOURCE=200809L -DCB_PC -Isrc/platform/pc/shim -Isrc -I. src/platform/pc/pc_main.c src/game/game.c src/engine/runtime.c src/game/scene3d/corridor.c -lm -lpthread -o cb4_headless`, then `./cb4_headless --headless --assets <assets-dir> --frames 60 --size 1920x1080`.

The Android package `com.enjoer` installs separately from the old app; old
local data is not migrated.

See [LICENSE](LICENSE) and [third-party notices](THIRD_PARTY_NOTICES.md).
