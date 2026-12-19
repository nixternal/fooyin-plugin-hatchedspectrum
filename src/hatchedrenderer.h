/*
 * Hatched Spectrum for fooyin
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Plain functions with no fooyin dependency, so the render test can use them.
 */

#pragma once

#include "hatchedsettings.h"

#include <QImage>

#include <span>
#include <vector>

namespace Fooyin::HatchedSpectrum {
struct Grid
{
    int columns{0};
    int rows{0};
};

// How many whole dots fit in an image of the given size (device pixels).
[[nodiscard]] Grid gridFor(int widthPx, int heightPx, const Config& config);

// Maps FFT bins to one level (0..1) per dot column on a log frequency axis.
// A column shows the bin nearest its centre frequency, or the loudest bin it
// covers when it spans several. Sharing bins is what gives the wide flat steps
// at low frequencies.
void columnLevels(std::span<const float> bins, int sampleRate, int fftSize, const Config& config, int columns,
                  std::vector<float>& out);

// Draws the dot grid. Levels are 0..1 per column; the image must already be
// sized. Each dot has its gap on its left and below it.
void renderHatched(QImage& image, const std::vector<float>& levels, const Config& config, QColor foreground,
                   QColor background);
} // namespace Fooyin::HatchedSpectrum
