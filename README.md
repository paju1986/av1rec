# av1rec — AV1 screen recorder for Wayland/KDE

Records a screen region (or the whole desktop) in **AV1 (SVT-AV1)** with
**desktop audio** (ffmpeg backend) on a KDE Plasma Wayland session.

![Record button](screenshot.png)

## Features

- **Region selection** with a drag overlay (clamped to the monitor where the
  drag started, even dimensions as required by YUV420), or **record the whole
  desktop** with one button.
- **AV1 video** (SVT-AV1) with adjustable CRF and FPS (15/24/30/60).
- **Desktop audio** captured from the default sink monitor (PipeWire /
  pipewire-pulse) and encoded to Opus.
- **Live preview** of exactly what is being recorded.
- **Multi-language UI**: English (fallback), Spanish, Chinese, Russian,
  German, Japanese, Portuguese, French, Polish, Italian and Romanian. The app
  starts in the system language when a translation exists.

## Requirements

- Qt 6.12+ with the Multimedia and Widgets modules (`qt6-multimedia`,
  `qt6-base`)
- `ffmpeg` with `libsvtav1`, `libopus` and Pulse support (`pipewire-pulse`)
- `xdg-desktop-portal` + `xdg-desktop-portal-kde` (screen capture on Wayland
  goes through the portal)

## Build

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```

The binary is `build/av1rec`.

Tests:

```sh
QT_QPA_PLATFORM=offscreen ./build/overlaytest   # region-selection logic
./build/capturetest                             # portal capture probe
```

## Usage

1. Run `build/av1rec`.
2. Press **Record region…** and drag over the monitor you want to record
   (`Enter` accepts, `Esc` cancels; the bar shows the size live), or press
   **Record full desktop** for the whole screen.
3. Configure FPS, the SVT-AV1 CRF (lower = better quality, bigger file) and
   enable/disable desktop audio.
4. Press **Record** and pick a destination (default:
   `~/Videos/recording_<date>.webm`).
5. The first time, KDE shows the portal screen-sharing dialog: pick the screen
   and accept. The choice is remembered afterwards.
6. Press **Stop** to finish; the file is finalized correctly.

## Flatpak

Packaged with `io.github.paju1986.av1rec.yml` (KDE runtime 6.11; the bundle
compiles SVT-AV1 and ffmpeg inside the sandbox, so the app carries its own
encoder). Build and install:

```sh
flatpak-builder --user --force-clean --repo=flatpak-repo build-fp io.github.paju1986.av1rec.yml
flatpak remote-add --user --no-gpg-verify av1rec-local "$PWD/flatpak-repo"
flatpak install -y --user av1rec-local io.github.paju1986.av1rec
flatpak run io.github.paju1986.av1rec
```

## Translations

Source strings live in `translations/*.ts`. After changing UI text:

```sh
lupdate src/*.cpp -ts translations/av1rec_*.ts
python3 translations/fill_i18n.py     # apply the translation table
lrelease translations/av1rec_*.ts
cmake --build build
```

## Technical details

- Video: `QScreenCapture` (xdg-desktop-portal on Wayland) → RGBA frames →
  rawvideo FIFO → `ffmpeg -c:v libsvtav1 -preset 8 -crf <N> -pix_fmt yuv420p`.
- Audio: the default sink is resolved at runtime with `pactl info` and its
  monitor source is recorded (`ffmpeg -f pulse -i <sink>.monitor`) →
  `libopus 160k`.
- Container: WebM (AV1 + Opus) by default; MKV also available in the save
  dialog.
- A region crossing monitors is clamped to the monitor where the drag started.
- The video rate is assumed constant at the chosen FPS (`-framerate N`).
- Stop closes the FIFO first (real EOF for ffmpeg) and then sends `SIGTERM`,
  so the muxer always writes the file trailer.

## License

GPL-3.0-or-later. See [LICENSE](LICENSE).