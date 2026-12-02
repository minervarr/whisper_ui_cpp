# whisper_destilado

Cross-platform (Linux + Windows + Android) voice transcription app on
[whisper.cpp](https://github.com/ggml-org/whisper.cpp) with a Vulkan UI
(vk_canvas). Record from a real device, transcribe locally (GPU via Vulkan,
CPU fallback), inspect confidence, save as txt/srt/vtt/json.

## Build

**Linux** (Wayland session, Vulkan driver, `jack2` dev headers — *never*
pipewire-jack —, `alsa-lib`, `wayland-client`/`xkbcommon`, slangc):

```
scripts/linux/build.sh          # -> build/linux/
```

**Windows** (MSVC BuildTools + Vulkan SDK):

```
scripts\windows\build.bat       # -> build\windows\
```

**Android** (JDK + Android SDK platform 36 + NDK 29.0.14206865):

```
scripts/android/build.sh        # -> android/app/build/outputs/apk/release/
```

`--abi arm64-v8a` builds a single ABI instead of all three, `debug`
selects `assembleDebug`, `--clean` wipes the Gradle and native build trees.
The Android build is standalone: its CMake builds the
`ui_min_text_size.gen.h` generator with the host compiler when no desktop
build tree exists, so no Linux/Windows build is needed first. Release APKs
are unsigned (there is no signing config in `android/app/build.gradle`);
`debug` produces a debug-signed APK you can install directly.

## Model

Default: put one whisper model (`.bin` or `.gguf`, e.g. `ggml-large-v3.bin`)
into `models/` next to the executable (`build/linux/models/`). First one in
alphabetical order wins.

To keep models somewhere else instead (e.g. a package install where
`<exe_dir>/models` is root-owned, or just a shared `~/Models` folder), set
one of these before starting the app — checked in this order, both bypass
`<exe_dir>/models` entirely:

- `WHISPER_MODEL_PATH=/path/to/exact-model.bin` — use exactly this file.
- `WHISPER_MODEL_DIR=/path/to/folder` — scan this folder instead (same
  alphabetical-first rule).

### Optional: embed the model into the binaries (no `models/` folder needed)

`-DWHISPER_EMBED_MODEL=ON` bakes a model into every executable — the app then
works out of the box on any machine, no model file to ship or resolve. With it:

```sh
cmake -S . -B build/linux_native \
    -DWHISPER_EMBED_MODEL=ON \
    -DWHISPER_EMBED_MODEL_PATH=/path/to/ggml-large-v3.bin
```

If `WHISPER_EMBED_MODEL_PATH` is left empty, the first `models/*.bin|*.gguf`
(of the project, not the build dir) is used. Trade-offs:

- each binary grows by the model size (large-v3 ≈ 3 GB) and link time goes up;
- an explicit `-m/--model` still wins and loads a real file;
- GNU linkers only (Linux/Android native): `ld -r -b binary` + `llvm-objcopy`;
  on Windows configure aborts with a clear message (keep using `models/` there).
  Default is `OFF` (the resolution rules above apply).

## Binaries

| Binary | What |
|---|---|
| `whisper_destilado` | the GUI (raw Wayland / raw Win32 hosts, vk_canvas rendering) |
| `whisper_destilado_cli` | headless: `<audio.(wav|mp3|flac)> [-l lang]`, `--capture <n> --seconds N`, `--list-devices` |
| `whisper_tests` | unit tests (stdlib harness) |

`whisper_destilado --selftest` runs the headless model+pipeline proof.

### CLI output

Transcribing a file with no output flags writes **all** formats into a folder
beside it: `My Talk.wav` → `myTalkWAV/` containing
`myTalkWAV.txt|srt|vtt|lrc|csv|tsv|json|json-full`. The folder name is the
file stem in lowerCamelCase with the original extension uppercased and
appended. An existing folder is reused and its transcript files overwritten.

`-o<fmt>` writes only the chosen formats into the same folder; `--output <fmt>`
keeps the old single-format-to-stdout behavior for pipes.

## Capture backends

| Backend | OS | Path to the hardware |
|---|---|---|
| ALSA | Linux | direct `hw:` device, no sound server (Audacity-style) |
| JACK2 | Linux | client of the running `jackd` you started (e.g. qjackctl); real libjack only, **never pipewire-jack** |
| USB DAC | both | libusb straight to the device (UAC1/UAC2) via first_party/audio_engine |
| WASAPI | Windows | shared-mode event-driven, AUTOCONVERTPCM to 16 kHz mono float |

## Layout

```
core/         portable app core (settings, inference, capture seam, formats)
cli/  gui/    headless proof · vk_canvas app (hosts in gui/os/)
framework/    vk_canvas (THE UI framework, submodule)
first_party/  audio_engine (minervarr, modifiable, submodule)
third_party/  whisper.cpp · soxr (submodules) · dr_libs (vendored, read-only)
scripts/      per-OS cmake build entries
tests/        unit tests
```

Commits/pushes go through `./git_wrapper` — never plain `git commit`.
