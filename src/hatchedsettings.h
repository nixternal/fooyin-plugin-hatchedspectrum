/*
 * Hatched Spectrum for fooyin
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <QColor>

namespace Fooyin::HatchedSpectrum {
// Ranges used by the config dialog and when loading layout data.
constexpr int MinDotSize = 1;
constexpr int MaxDotSize = 16;
constexpr int MinGap     = 0;
constexpr int MaxGap     = 16;

constexpr int MinFrequencyHz = 10;
constexpr int MaxFrequencyHz = 96000;

constexpr int MinDb = -150;
constexpr int MaxDb = 24;

constexpr int MinFps = 10;
constexpr int MaxFps = 240;

constexpr int MinFallDbPerSec = 0;
constexpr int MaxFallDbPerSec = 2000;

// Everything one widget instance needs. Saved per instance in the layout.
// The defaults reproduce foobar2000's built-in "Hatched bars": 2x1 px dots
// with a 1 px gap each way on a log frequency axis. The FFT size and range
// were fitted to the step widths in a foobar2000 screenshot.
struct Config
{
    int dotWidth{2};
    int dotHeight{1};
    int gapX{1};
    int gapY{1};

    int minFrequencyHz{45};
    int maxFrequencyHz{22050}; // 0 = up to Nyquist (half the sample rate)

    int minDb{-60};
    int maxDb{0};

    int fftSize{4096};
    int updateFps{60};
    int fallDbPerSec{0}; // 0 = no smoothing, bars follow the FFT directly

    bool customColours{false};
    QColor foreground{Qt::black};
    QColor background{Qt::white};

    bool operator==(const Config&) const = default;
};

[[nodiscard]] inline Config clampConfig(Config c)
{
    const auto clampInt = [](int v, int lo, int hi) {
        return v < lo ? lo : (v > hi ? hi : v);
    };

    c.dotWidth       = clampInt(c.dotWidth, MinDotSize, MaxDotSize);
    c.dotHeight      = clampInt(c.dotHeight, MinDotSize, MaxDotSize);
    c.gapX           = clampInt(c.gapX, MinGap, MaxGap);
    c.gapY           = clampInt(c.gapY, MinGap, MaxGap);
    c.minFrequencyHz = clampInt(c.minFrequencyHz, MinFrequencyHz, MaxFrequencyHz);
    if(c.maxFrequencyHz != 0) {
        c.maxFrequencyHz = clampInt(c.maxFrequencyHz, c.minFrequencyHz + 1, MaxFrequencyHz);
    }
    c.minDb        = clampInt(c.minDb, MinDb, MaxDb - 1);
    c.maxDb        = clampInt(c.maxDb, c.minDb + 1, MaxDb);
    c.updateFps    = clampInt(c.updateFps, MinFps, MaxFps);
    c.fallDbPerSec = clampInt(c.fallDbPerSec, MinFallDbPerSec, MaxFallDbPerSec);

    // FFT size must be a power of two the backend accepts.
    int fft{256};
    while(fft < c.fftSize && fft < 32768) {
        fft <<= 1;
    }
    c.fftSize = fft;

    return c;
}
} // namespace Fooyin::HatchedSpectrum
