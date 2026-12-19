/*
 * Hatched Spectrum for fooyin
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "hatchedsettings.h"

#include <core/engine/enginedefs.h>
#include <core/engine/visualisationservice.h>
#include <gui/frametimer.h>
#include <gui/fywidget.h>

#include <QElapsedTimer>
#include <QImage>

#include <vector>

namespace Fooyin {
class EngineController;

namespace HatchedSpectrum {
class HatchedSpectrumWidget : public FyWidget
{
    Q_OBJECT

public:
    explicit HatchedSpectrumWidget(EngineController* engine, QWidget* parent = nullptr);

    [[nodiscard]] QString name() const override;
    [[nodiscard]] QString layoutName() const override;

    void saveLayoutData(QJsonObject& layout) override;
    void loadLayoutData(const QJsonObject& layout) override;
    void populateContextMenu(QMenu* menu) override;

    [[nodiscard]] const Config& config() const;
    void setConfig(const Config& config);

    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void timerEvent(QTimerEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;
    void openConfigDialog() override;

private:
    void engineStateChanged(Engine::PlaybackState state);
    void restartTimer();
    void tick();
    void clear();

    [[nodiscard]] QColor foregroundColour() const;
    [[nodiscard]] QColor backgroundColour() const;
    [[nodiscard]] int columnCount() const;

    VisualisationSessionPtr m_session;
    Config m_config;
    Gui::FrameTimer m_timer;
    QElapsedTimer m_clock;

    std::vector<float> m_target;  // latest FFT levels per column
    std::vector<float> m_display; // what's drawn, after falloff
    QImage m_frame;

    bool m_playing{false};
};
} // namespace HatchedSpectrum
} // namespace Fooyin
