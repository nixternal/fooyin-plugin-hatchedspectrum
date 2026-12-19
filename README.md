# Hatched Spectrum for fooyin

A spectrum visualisation for [fooyin](https://github.com/fooyin/fooyin) that mimics
foobar2000's built-in **"Hatched bars"** style: a grid of tiny dots, with no smoothing
and no anti-aliasing.

The defaults were measured from a foobar2000 screenshot:

| | |
|---|---|
| Dot | 2 px wide × 1 px tall |
| Gap | 1 px to the left of and below each dot (a 3 × 2 px grid) |
| Frequency axis | logarithmic, 45 Hz – 22,050 Hz |
| FFT | 4096 points, Blackman-Harris window |
| Mapping | each dot column shows the FFT bin nearest its centre frequency, or the loudest bin when it covers several |
| Level | –60 dB to 0 dB, rounded to whole dots |

The nearest-bin mapping is what produces foobar's wide, flat steps at the bass end.
With a 4096-point FFT at 48 kHz, one bin is 11.7 Hz wide, so the lowest bins each
cover 8–10 dot columns.

## Installing

1. Download the `.fyplugin` file from the
   [latest release](https://github.com/nixternal/fooyin-plugin-hatchedspectrum/releases/latest).
2. In fooyin, open **Settings → Plugins** and install the file.
3. Restart fooyin.

Each release is built for one fooyin version, which is listed in its release notes.
Version 0.1.1 is for fooyin 0.16.2 on 64-bit x86 Linux with Qt 6.4 or newer, and it works
with the Flatpak. For anything else, [build it yourself](#building).

## Using it

After the plugin is installed, add **Hatched Spectrum** to your layout. It's under
*Visualisations* in the layout editor, and it also works in a toolbar.

Right-click the widget for:

- **Dot size**, with presets. The first one is foobar2000's look.
- **FFT size**: 2048, 4096, 8192 or 16384.
- **Configure…**: dot and gap sizes, frequency range, dB floor and ceiling, update
  rate, fall speed, and custom colours.

Settings are saved per widget in the layout. Unless you turn on custom colours, the dots
use the theme's text colour and the background uses its base colour, which is black on
white in a light theme, the same as foobar2000.

**Fall speed** is off by default, so the bars follow the FFT directly as foobar's do.
Set it to around 200–400 dB/s for a smoother, falling decay.

## Building

The plugin has to be built against the same fooyin version you run. fooyin only loads
plugins whose IID matches (`org.fooyin.fooyin.plugin/2` as of v0.16.2), and the SDK
headers can change between releases.

The Qt you build with also can't be newer than the Qt fooyin runs on, because Qt refuses
to load plugins built against a newer version. If you use the Flatpak, follow
[Option 3](#option-3-for-the-flatpak).

### Option 1: with the SDK from the fooyin release page

```sh
# Pick the SDK archive for your fooyin version from
# https://github.com/fooyin/fooyin/releases
mkdir fooyin-sdk
tar -xJf fooyin-sdk-*.tar.xz -C fooyin-sdk --strip-components=1

cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_PREFIX_PATH="$PWD/fooyin-sdk"
cmake --build build
```

### Option 2: build the SDK from fooyin's source

```sh
git clone https://github.com/fooyin/fooyin && cd fooyin
git checkout v0.16.2            # match your installed version
cmake -S . -B build-sdk -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_INSTALL_LIBDIR=lib -DBUILD_SHARED_LIBS=ON -DBUILD_PLUGINS=OFF \
      -DBUILD_TRANSLATIONS=OFF -DINSTALL_HEADERS=ON -DBUILD_TESTING=OFF
cmake --build build-sdk --target package_sdk
# The archive is written to build-sdk/sdk/
```

On Ubuntu 24.04 the dependencies are:

```sh
sudo apt install build-essential cmake ninja-build pkg-config \
  qt6-base-dev qt6-svg-dev qt6-tools-dev qtkeychain-qt6-dev qcoro-qt6-dev \
  libicu-dev libtag1-dev zlib1g-dev libarchive-dev \
  libavcodec-dev libavfilter-dev libavformat-dev libavutil-dev libswresample-dev
```

### Option 3: for the Flatpak

The Flatpak brings its own Qt, which may be older than your system's, so build inside the
matching KDE SDK. Check which fooyin version and KDE runtime you have:

```sh
flatpak info org.fooyin.fooyin    # see "Version" and "Runtime"
```

The commands below are for fooyin 0.16.2 on the KDE 6.11 runtime. Run them from the root
of this repo, and change the versions if yours differ.

```sh
# Once: the KDE SDK (about 1.2 GB to download) and the fooyin SDK
flatpak install flathub org.kde.Sdk//6.11
curl -LO https://github.com/fooyin/fooyin/releases/download/v0.16.2/fooyin-sdk-0.16.2-linux-x64-qt6.4.tar.xz
mkdir fooyin-sdk
tar -xJf fooyin-sdk-0.16.2-linux-x64-qt6.4.tar.xz -C fooyin-sdk --strip-components=1

# Build the plugin and the .fyplugin bundle
flatpak run --unset-env=LD_PRELOAD --filesystem="$PWD" --cwd="$PWD" --command=sh org.kde.Sdk//6.11 -c '
  cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_PREFIX_PATH="$PWD/fooyin-sdk" &&
  cmake --build build --target all package_plugin'
```

The fooyin SDK's `qt6.4` label is fine here, because newer Qt 6 releases can use libraries
built against 6.4. After a fooyin or runtime update, get the matching SDKs and delete
`build/` before rebuilding.

### Installing your own build

Either:

- copy `build/fyplugin_hatchedspectrum.so` to `~/.local/lib/fooyin/plugins/`
  (for Flatpak, use `~/.var/app/org.fooyin.fooyin/.local/lib/fooyin/plugins/`), or
- build the bundle with `cmake --build build --target package_plugin` and install the
  `.fyplugin` file from **Settings → Plugins**.

Quit fooyin before replacing a copy that's already installed, then start it again.

## Render test

`tests/render_test.cpp` draws one frame from a synthetic signal to a PNG, without needing
fooyin running. It's handy for checking dot geometry:

```sh
cmake -S . -B build -DHATCHED_BUILD_RENDER_TEST=ON ... && cmake --build build
QT_QPA_PLATFORM=offscreen build/hatched_render_test out.png 922 113
```

## Licence

GPL-3.0-or-later, the same as fooyin, since the plugin links against fooyin's libraries.
