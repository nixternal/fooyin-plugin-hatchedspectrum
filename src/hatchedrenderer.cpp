/*
 * Hatched Spectrum for fooyin
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "hatchedrenderer.h"

#include <algorithm>
#include <cmath>

namespace Fooyin::HatchedSpectrum {
Grid gridFor(int widthPx, int heightPx, const Config& config)
{
    const int pitchX = config.dotWidth + config.gapX;
    const int pitchY = config.dotHeight + config.gapY;

    Grid grid;
    // Each dot carries its gap on the left and below, as foobar2000 does,
    // so a 922 px wide panel holds exactly 307 columns of 2+1 px.
    grid.columns = std::max(0, widthPx / pitchX);
    grid.rows    = std::max(0, heightPx / pitchY);
    return grid;
}

void columnLevels(std::span<const float> bins, int sampleRate, int fftSize, const Config& config, int columns,
                  std::vector<float>& out)
{
    out.assign(static_cast<size_t>(std::max(columns, 0)), 0.0F);
    if(columns <= 0 || bins.size() < 2 || sampleRate <= 0 || fftSize <= 0) {
        return;
    }

    const double nyquist = sampleRate / 2.0;
    const double binHz   = static_cast<double>(sampleRate) / fftSize;
    const double fMin    = std::clamp<double>(config.minFrequencyHz, 1.0, nyquist - 1.0);
    double fMax          = config.maxFrequencyHz > 0 ? config.maxFrequencyHz : nyquist;
    fMax                 = std::clamp(fMax, fMin + 1.0, nyquist);

    const double logMin   = std::log(fMin);
    const double logRange = std::log(fMax) - logMin;
    const auto lastBin    = static_cast<long>(bins.size()) - 1;

    const float minDb   = static_cast<float>(config.minDb);
    const float dbRange = static_cast<float>(config.maxDb - config.minDb);

    for(int col{0}; col < columns; ++col) {
        const double f0     = std::exp(logMin + (logRange * col / columns));
        const double f1     = std::exp(logMin + (logRange * (col + 1) / columns));
        const double centre = std::exp(logMin + (logRange * (col + 0.5) / columns));

        // The bin nearest the column's centre. Where several columns share a
        // bin this produces foobar2000's flat steps in the bass.
        float magnitude = bins[static_cast<size_t>(std::clamp(std::lround(centre / binHz), 1L, lastBin))];

        // In the treble one column can span several bins; take the loudest.
        const long b0 = std::clamp(std::lround(f0 / binHz), 1L, lastBin);
        const long b1 = std::clamp(std::lround(f1 / binHz), 1L, lastBin);
        if(b1 - b0 >= 2) {
            for(long b{b0}; b < b1; ++b) {
                magnitude = std::max(magnitude, bins[static_cast<size_t>(b)]);
            }
        }

        const float db = 20.0F * std::log10(std::max(magnitude, 1.0e-9F));
        out[static_cast<size_t>(col)] = std::clamp((db - minDb) / dbRange, 0.0F, 1.0F);
    }
}

void renderHatched(QImage& image, const std::vector<float>& levels, const Config& config, QColor foreground,
                   QColor background)
{
    image.fill(background);

    const int width  = image.width();
    const int height = image.height();
    const Grid grid  = gridFor(width, height, config);
    const int pitchX = config.dotWidth + config.gapX;
    const int pitchY = config.dotHeight + config.gapY;
    const QRgb fg    = foreground.rgba();

    // Premultiply for the ARGB32_Premultiplied image format.
    const QRgb fgPremul = qPremultiply(fg);

    const int columns = std::min(grid.columns, static_cast<int>(levels.size()));
    for(int col{0}; col < columns; ++col) {
        const int lit = std::clamp(static_cast<int>(std::lround(levels[static_cast<size_t>(col)] * grid.rows)), 0,
                                   grid.rows);
        if(lit == 0) {
            continue;
        }

        const int x0 = (col * pitchX) + config.gapX;
        const int x1 = std::min(x0 + config.dotWidth, width);

        for(int row{0}; row < lit; ++row) {
            const int yBottom = height - 1 - config.gapY - (row * pitchY);
            const int yTop    = std::max(yBottom - config.dotHeight + 1, 0);

            for(int y{yTop}; y <= yBottom; ++y) {
                auto* line = reinterpret_cast<QRgb*>(image.scanLine(y));
                std::fill(line + x0, line + x1, fgPremul);
            }
        }
    }
}
} // namespace Fooyin::HatchedSpectrum
