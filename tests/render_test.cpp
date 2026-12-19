/*
 * Offscreen render test for the hatched spectrum renderer.
 *
 * Synthesises a frame of "music" (pink-ish noise with a falling bass line and
 * a few harmonics), runs an FFT, and draws it with the default settings into
 * a PNG. Usage: hatched_render_test out.png [width height]
 */

#include "hatchedrenderer.h"

#include <QGuiApplication>
#include <QImage>

#include <cmath>
#include <complex>
#include <cstdio>
#include <numbers>
#include <random>
#include <vector>

using Fooyin::HatchedSpectrum::Config;

namespace {
void fft(std::vector<std::complex<double>>& a)
{
    const size_t n = a.size();
    for(size_t i{1}, j{0}; i < n; ++i) {
        size_t bit = n >> 1;
        for(; j & bit; bit >>= 1) {
            j ^= bit;
        }
        j ^= bit;
        if(i < j) {
            std::swap(a[i], a[j]);
        }
    }
    for(size_t len{2}; len <= n; len <<= 1) {
        const double angle = -2.0 * std::numbers::pi / static_cast<double>(len);
        const std::complex<double> wlen{std::cos(angle), std::sin(angle)};
        for(size_t i{0}; i < n; i += len) {
            std::complex<double> w{1.0};
            for(size_t j{0}; j < len / 2; ++j) {
                const auto u = a[i + j];
                const auto v = a[i + j + (len / 2)] * w;
                a[i + j]               = u + v;
                a[i + j + (len / 2)]   = u - v;
                w *= wlen;
            }
        }
    }
}

std::vector<float> synthesiseSpectrum(int sampleRate, int n)
{
    std::mt19937 rng{1234};
    std::normal_distribution<double> noise{0.0, 1.0};

    // Pink-ish noise via a simple 1/f filter (Paul Kellet's economy version)
    double b0{0}, b1{0}, b2{0};
    std::vector<double> x(static_cast<size_t>(n));
    for(int i{0}; i < n; ++i) {
        const double white = noise(rng);
        b0                 = (0.99765 * b0) + (white * 0.0990460);
        b1                 = (0.96300 * b1) + (white * 0.2965164);
        b2                 = (0.57000 * b2) + (white * 1.0526913);
        double s           = (b0 + b1 + b2 + (white * 0.1848)) * 0.02;

        const double t = static_cast<double>(i) / sampleRate;
        for(const auto [freq, amp] : {std::pair{55.0, 0.35}, {110.0, 0.20}, {220.0, 0.12}, {330.0, 0.08},
                                       {440.0, 0.10}, {880.0, 0.04}, {1760.0, 0.02}, {3520.0, 0.01}}) {
            s += amp * std::sin(2.0 * std::numbers::pi * freq * t);
        }
        x[static_cast<size_t>(i)] = s;
    }

    // Blackman-Harris window, normalised so a full-scale sine reads 0 dB
    std::vector<std::complex<double>> buf(static_cast<size_t>(n));
    double gain{0};
    for(int i{0}; i < n; ++i) {
        const double p = 2.0 * std::numbers::pi * i / (n - 1);
        const double w = 0.35875 - (0.48829 * std::cos(p)) + (0.14128 * std::cos(2 * p)) - (0.01168 * std::cos(3 * p));
        gain += w;
        buf[static_cast<size_t>(i)] = x[static_cast<size_t>(i)] * w;
    }
    fft(buf);

    std::vector<float> mags(static_cast<size_t>((n / 2) + 1));
    for(size_t k{0}; k < mags.size(); ++k) {
        mags[k] = static_cast<float>(2.0 * std::abs(buf[k]) / gain);
    }
    return mags;
}
} // namespace

int main(int argc, char** argv)
{
    QGuiApplication app{argc, argv};

    const char* out = argc > 1 ? argv[1] : "hatched.png";
    const int width  = argc > 3 ? std::atoi(argv[2]) : 882;
    const int height = argc > 3 ? std::atoi(argv[3]) : 79;

    const Config config;
    const int sampleRate = 48000;
    const auto bins      = synthesiseSpectrum(sampleRate, config.fftSize);

    QImage image{width, height, QImage::Format_ARGB32_Premultiplied};
    const auto grid = Fooyin::HatchedSpectrum::gridFor(width, height, config);

    std::vector<float> levels;
    Fooyin::HatchedSpectrum::columnLevels(bins, sampleRate, config.fftSize, config, grid.columns, levels);
    Fooyin::HatchedSpectrum::renderHatched(image, levels, config, Qt::black, Qt::white);

    std::printf("grid: %d columns x %d rows\n", grid.columns, grid.rows);
    return image.save(QString::fromLocal8Bit(out)) ? 0 : 1;
}
