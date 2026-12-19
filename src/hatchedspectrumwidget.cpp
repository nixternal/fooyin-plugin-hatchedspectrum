/*
 * Hatched Spectrum for fooyin
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "hatchedspectrumwidget.h"

#include "hatchedconfigdialog.h"
#include "hatchedrenderer.h"

#include <core/engine/enginecontroller.h>

#include <QAction>
#include <QActionGroup>
#include <QContextMenuEvent>
#include <QJsonObject>
#include <QMenu>
#include <QPainter>

#include <algorithm>
#include <cmath>

using namespace Qt::StringLiterals;

namespace Fooyin::HatchedSpectrum {
namespace {
struct DotPreset
{
    const char* label;
    int dotWidth;
    int dotHeight;
    int gapX;
    int gapY;
};

// The first entry is foobar2000's look.
constexpr DotPreset DotPresets[] = {
    {"2×1, 1 px gap (foobar2000)", 2, 1, 1, 1},
    {"1×1, 1 px gap", 1, 1, 1, 1},
    {"2×2, 1 px gap", 2, 2, 1, 1},
    {"3×2, 1 px gap", 3, 2, 1, 1},
    {"4×2, 2 px gap", 4, 2, 2, 2},
};

constexpr int FftSizes[] = {2048, 4096, 8192, 16384};
} // namespace

HatchedSpectrumWidget::HatchedSpectrumWidget(EngineController* engine, QWidget* parent)
    : FyWidget{parent}
    , m_session{engine->visualisationService()->createSession()}
{
    setAttribute(Qt::WA_OpaquePaintEvent);
    m_session->requestBacklog(1000);

    engineStateChanged(engine->engineState());
    QObject::connect(engine, &EngineController::engineStateChanged, this,
                     &HatchedSpectrumWidget::engineStateChanged);
}

QString HatchedSpectrumWidget::name() const
{
    return tr("Hatched Spectrum");
}

QString HatchedSpectrumWidget::layoutName() const
{
    return u"HatchedSpectrum"_s;
}

void HatchedSpectrumWidget::saveLayoutData(QJsonObject& layout)
{
    layout["DotWidth"_L1]       = m_config.dotWidth;
    layout["DotHeight"_L1]      = m_config.dotHeight;
    layout["GapX"_L1]           = m_config.gapX;
    layout["GapY"_L1]           = m_config.gapY;
    layout["MinFrequencyHz"_L1] = m_config.minFrequencyHz;
    layout["MaxFrequencyHz"_L1] = m_config.maxFrequencyHz;
    layout["MinDb"_L1]          = m_config.minDb;
    layout["MaxDb"_L1]          = m_config.maxDb;
    layout["FftSize"_L1]        = m_config.fftSize;
    layout["UpdateFps"_L1]      = m_config.updateFps;
    layout["FallDbPerSec"_L1]   = m_config.fallDbPerSec;
    layout["CustomColours"_L1]  = m_config.customColours;
    layout["Foreground"_L1]     = m_config.foreground.name(QColor::HexArgb);
    layout["Background"_L1]     = m_config.background.name(QColor::HexArgb);
}

void HatchedSpectrumWidget::loadLayoutData(const QJsonObject& layout)
{
    Config c;
    c.dotWidth       = layout.value("DotWidth"_L1).toInt(c.dotWidth);
    c.dotHeight      = layout.value("DotHeight"_L1).toInt(c.dotHeight);
    c.gapX           = layout.value("GapX"_L1).toInt(c.gapX);
    c.gapY           = layout.value("GapY"_L1).toInt(c.gapY);
    c.minFrequencyHz = layout.value("MinFrequencyHz"_L1).toInt(c.minFrequencyHz);
    c.maxFrequencyHz = layout.value("MaxFrequencyHz"_L1).toInt(c.maxFrequencyHz);
    c.minDb          = layout.value("MinDb"_L1).toInt(c.minDb);
    c.maxDb          = layout.value("MaxDb"_L1).toInt(c.maxDb);
    c.fftSize        = layout.value("FftSize"_L1).toInt(c.fftSize);
    c.updateFps      = layout.value("UpdateFps"_L1).toInt(c.updateFps);
    c.fallDbPerSec   = layout.value("FallDbPerSec"_L1).toInt(c.fallDbPerSec);
    c.customColours  = layout.value("CustomColours"_L1).toBool(c.customColours);

    const QColor fg{layout.value("Foreground"_L1).toString()};
    const QColor bg{layout.value("Background"_L1).toString()};
    if(fg.isValid()) {
        c.foreground = fg;
    }
    if(bg.isValid()) {
        c.background = bg;
    }

    setConfig(c);
}

void HatchedSpectrumWidget::populateContextMenu(QMenu* menu)
{
    auto* dotMenu  = new QMenu(tr("Dot size"), menu);
    auto* dotGroup = new QActionGroup(dotMenu);

    for(const DotPreset& preset : DotPresets) {
        auto* action = new QAction(QString::fromUtf8(preset.label), dotGroup);
        action->setCheckable(true);
        action->setChecked(m_config.dotWidth == preset.dotWidth && m_config.dotHeight == preset.dotHeight
                           && m_config.gapX == preset.gapX && m_config.gapY == preset.gapY);
        QObject::connect(action, &QAction::triggered, this, [this, preset]() {
            Config c    = m_config;
            c.dotWidth  = preset.dotWidth;
            c.dotHeight = preset.dotHeight;
            c.gapX      = preset.gapX;
            c.gapY      = preset.gapY;
            setConfig(c);
        });
        dotMenu->addAction(action);
    }

    auto* fftMenu  = new QMenu(tr("FFT size"), menu);
    auto* fftGroup = new QActionGroup(fftMenu);

    for(const int size : FftSizes) {
        auto* action = new QAction(QString::number(size), fftGroup);
        action->setCheckable(true);
        action->setChecked(m_config.fftSize == size);
        QObject::connect(action, &QAction::triggered, this, [this, size]() {
            Config c  = m_config;
            c.fftSize = size;
            setConfig(c);
        });
        fftMenu->addAction(action);
    }

    menu->addMenu(dotMenu);
    menu->addMenu(fftMenu);
    addConfigureAction(menu);
}

const Config& HatchedSpectrumWidget::config() const
{
    return m_config;
}

void HatchedSpectrumWidget::setConfig(const Config& config)
{
    const Config next = clampConfig(config);
    const bool fpsChanged{next.updateFps != m_config.updateFps};

    m_config = next;
    m_target.clear();
    m_display.clear();

    if(fpsChanged && m_timer.isActive()) {
        restartTimer();
    }

    update();
}

QSize HatchedSpectrumWidget::sizeHint() const
{
    return {300, 80};
}

QSize HatchedSpectrumWidget::minimumSizeHint() const
{
    return {20, 10};
}

void HatchedSpectrumWidget::paintEvent(QPaintEvent* /*event*/)
{
    const qreal dpr   = devicePixelRatioF();
    const QSize pxSize = (QSizeF{size()} * dpr).toSize();

    if(m_frame.size() != pxSize) {
        m_frame = QImage{pxSize, QImage::Format_ARGB32_Premultiplied};
    }

    // Work in device pixels so the dots stay crisp at any display scaling,
    // the same way foobar2000 draws them.
    renderHatched(m_frame, m_display, m_config, foregroundColour(), backgroundColour());
    m_frame.setDevicePixelRatio(dpr);

    QPainter painter{this};
    painter.drawImage(QPointF{0, 0}, m_frame);
}

void HatchedSpectrumWidget::resizeEvent(QResizeEvent* event)
{
    FyWidget::resizeEvent(event);
    m_target.clear();
    m_display.clear();
    update();
}

void HatchedSpectrumWidget::timerEvent(QTimerEvent* event)
{
    if(event->timerId() == m_timer.timerId()) {
        tick();
        m_timer.scheduleNext(this);
        return;
    }

    FyWidget::timerEvent(event);
}

void HatchedSpectrumWidget::contextMenuEvent(QContextMenuEvent* event)
{
    auto* menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    populateContextMenu(menu);
    menu->popup(event->globalPos());
}

void HatchedSpectrumWidget::openConfigDialog()
{
    showConfigDialog(new HatchedConfigDialog(this, this), Qt::NonModal);
}

void HatchedSpectrumWidget::engineStateChanged(Engine::PlaybackState state)
{
    m_playing = state == Engine::PlaybackState::Playing;

    const bool stopped = state == Engine::PlaybackState::Stopped || state == Engine::PlaybackState::Error;
    if(stopped) {
        clear();
    }

    // Keep ticking while paused only if there's a falloff to animate.
    if(m_playing || (m_config.fallDbPerSec > 0 && !stopped)) {
        restartTimer();
    }
    else {
        m_timer.stop();
    }
}

void HatchedSpectrumWidget::restartTimer()
{
    m_clock.restart();
    m_timer.start(m_config.updateFps, this);
}

void HatchedSpectrumWidget::clear()
{
    std::ranges::fill(m_target, 0.0F);
    std::ranges::fill(m_display, 0.0F);
    update();
}

int HatchedSpectrumWidget::columnCount() const
{
    const QSize pxSize = (QSizeF{size()} * devicePixelRatioF()).toSize();
    return gridFor(pxSize.width(), pxSize.height(), m_config).columns;
}

void HatchedSpectrumWidget::tick()
{
    const double elapsedMs = m_clock.isValid() ? static_cast<double>(m_clock.nsecsElapsed()) / 1.0e6 : 0.0;
    m_clock.restart();

    const int columns = columnCount();
    if(m_display.size() != static_cast<size_t>(columns)) {
        m_display.assign(static_cast<size_t>(columns), 0.0F);
    }

    if(m_playing) {
        VisualisationSession::SpectrumWindow spectrum;
        const uint64_t nowMs = m_session->currentTimeMs();
        if(nowMs > 0 && m_session->getSpectrumWindow(spectrum, nowMs, m_config.fftSize) && spectrum.isValid()) {
            columnLevels(spectrum.bins(), spectrum.sampleRate, spectrum.fftSize, m_config, columns, m_target);
        }
    }
    else {
        std::ranges::fill(m_target, 0.0F);
    }

    if(m_target.size() != m_display.size()) {
        m_target.assign(m_display.size(), 0.0F);
    }

    bool changed{false};
    const float dbRange = static_cast<float>(m_config.maxDb - m_config.minDb);
    const float fall    = m_config.fallDbPerSec > 0
                            ? static_cast<float>(m_config.fallDbPerSec * elapsedMs / 1000.0) / dbRange
                            : 1.0F; // no smoothing: drop straight to the new value

    for(size_t i{0}; i < m_display.size(); ++i) {
        const float next = std::max(m_target[i], m_display[i] - fall);
        if(next != m_display[i]) {
            m_display[i] = next;
            changed      = true;
        }
    }

    if(changed) {
        update();
    }

    if(!m_playing && std::ranges::all_of(m_display, [](float v) { return v <= 0.0F; })) {
        m_timer.stop();
    }
}

QColor HatchedSpectrumWidget::foregroundColour() const
{
    return m_config.customColours ? m_config.foreground : palette().color(QPalette::WindowText);
}

QColor HatchedSpectrumWidget::backgroundColour() const
{
    return m_config.customColours ? m_config.background : palette().color(QPalette::Base);
}
} // namespace Fooyin::HatchedSpectrum

#include "moc_hatchedspectrumwidget.cpp"
