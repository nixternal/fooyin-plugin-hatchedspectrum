/*
 * Hatched Spectrum for fooyin
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "hatchedsettings.h"

#include <QDialog>

class QCheckBox;
class QComboBox;
class QPushButton;
class QSpinBox;

namespace Fooyin::HatchedSpectrum {
class HatchedSpectrumWidget;

class HatchedConfigDialog : public QDialog
{
    Q_OBJECT

public:
    HatchedConfigDialog(HatchedSpectrumWidget* spectrum, QWidget* parent = nullptr);

private:
    void load(const Config& config);
    [[nodiscard]] Config current() const;
    void apply();
    void pickColour(QPushButton* button, QColor& colour);

    HatchedSpectrumWidget* m_spectrum;

    QSpinBox* m_dotWidth;
    QSpinBox* m_dotHeight;
    QSpinBox* m_gapX;
    QSpinBox* m_gapY;
    QSpinBox* m_minFreq;
    QSpinBox* m_maxFreq;
    QSpinBox* m_minDb;
    QSpinBox* m_maxDb;
    QComboBox* m_fftSize;
    QSpinBox* m_fps;
    QSpinBox* m_fall;
    QCheckBox* m_customColours;
    QPushButton* m_fgButton;
    QPushButton* m_bgButton;

    QColor m_fg;
    QColor m_bg;
};
} // namespace Fooyin::HatchedSpectrum
