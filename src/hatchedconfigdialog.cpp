/*
 * Hatched Spectrum for fooyin
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "hatchedconfigdialog.h"

#include "hatchedspectrumwidget.h"

#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

namespace Fooyin::HatchedSpectrum {
namespace {
QSpinBox* spinBox(int min, int max, const QString& suffix, QWidget* parent)
{
    auto* box = new QSpinBox(parent);
    box->setRange(min, max);
    box->setSuffix(suffix);
    return box;
}

void setSwatch(QPushButton* button, const QColor& colour)
{
    button->setText(colour.name(QColor::HexRgb));
    button->setStyleSheet(QStringLiteral("background-color: %1; color: %2;")
                              .arg(colour.name(), colour.lightness() > 127 ? QStringLiteral("black")
                                                                           : QStringLiteral("white")));
}
} // namespace

HatchedConfigDialog::HatchedConfigDialog(HatchedSpectrumWidget* spectrum, QWidget* parent)
    : QDialog{parent}
    , m_spectrum{spectrum}
    , m_dotWidth{spinBox(MinDotSize, MaxDotSize, tr(" px"), this)}
    , m_dotHeight{spinBox(MinDotSize, MaxDotSize, tr(" px"), this)}
    , m_gapX{spinBox(MinGap, MaxGap, tr(" px"), this)}
    , m_gapY{spinBox(MinGap, MaxGap, tr(" px"), this)}
    , m_minFreq{spinBox(MinFrequencyHz, MaxFrequencyHz, tr(" Hz"), this)}
    , m_maxFreq{spinBox(0, MaxFrequencyHz, tr(" Hz"), this)}
    , m_minDb{spinBox(MinDb, MaxDb, tr(" dB"), this)}
    , m_maxDb{spinBox(MinDb, MaxDb, tr(" dB"), this)}
    , m_fftSize{new QComboBox(this)}
    , m_fps{spinBox(MinFps, MaxFps, tr(" fps"), this)}
    , m_fall{spinBox(MinFallDbPerSec, MaxFallDbPerSec, tr(" dB/s"), this)}
    , m_customColours{new QCheckBox(tr("Use custom colours"), this)}
    , m_fgButton{new QPushButton(this)}
    , m_bgButton{new QPushButton(this)}
{
    setWindowTitle(tr("Hatched Spectrum Settings"));

    // FyWidget tracks the open dialog with a QPointer, which only clears when
    // the dialog is destroyed. Without this, OK/Cancel just hides the dialog
    // and every later "Configure…" raises the hidden one instead.
    setAttribute(Qt::WA_DeleteOnClose);

    m_maxFreq->setSpecialValueText(tr("Nyquist"));
    m_fall->setSpecialValueText(tr("Off"));
    for(const int size : {2048, 4096, 8192, 16384}) {
        m_fftSize->addItem(QString::number(size), size);
    }

    auto* dots       = new QGroupBox(tr("Dots"), this);
    auto* dotsLayout = new QFormLayout(dots);
    dotsLayout->addRow(tr("Dot width:"), m_dotWidth);
    dotsLayout->addRow(tr("Dot height:"), m_dotHeight);
    dotsLayout->addRow(tr("Horizontal gap:"), m_gapX);
    dotsLayout->addRow(tr("Vertical gap:"), m_gapY);

    auto* range       = new QGroupBox(tr("Range"), this);
    auto* rangeLayout = new QFormLayout(range);
    rangeLayout->addRow(tr("Lowest frequency:"), m_minFreq);
    rangeLayout->addRow(tr("Highest frequency:"), m_maxFreq);
    rangeLayout->addRow(tr("Floor:"), m_minDb);
    rangeLayout->addRow(tr("Ceiling:"), m_maxDb);

    auto* analysis       = new QGroupBox(tr("Analysis"), this);
    auto* analysisLayout = new QFormLayout(analysis);
    analysisLayout->addRow(tr("FFT size:"), m_fftSize);
    analysisLayout->addRow(tr("Update rate:"), m_fps);
    analysisLayout->addRow(tr("Fall speed:"), m_fall);

    auto* colours       = new QGroupBox(tr("Colours"), this);
    auto* coloursLayout = new QFormLayout(colours);
    coloursLayout->addRow(m_customColours);
    coloursLayout->addRow(tr("Dots:"), m_fgButton);
    coloursLayout->addRow(tr("Background:"), m_bgButton);

    auto* buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Apply | QDialogButtonBox::Cancel | QDialogButtonBox::RestoreDefaults,
        this);

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(dots);
    layout->addWidget(range);
    layout->addWidget(analysis);
    layout->addWidget(colours);
    layout->addWidget(buttons);

    QObject::connect(m_customColours, &QCheckBox::toggled, m_fgButton, &QWidget::setEnabled);
    QObject::connect(m_customColours, &QCheckBox::toggled, m_bgButton, &QWidget::setEnabled);
    QObject::connect(m_fgButton, &QPushButton::clicked, this, [this]() { pickColour(m_fgButton, m_fg); });
    QObject::connect(m_bgButton, &QPushButton::clicked, this, [this]() { pickColour(m_bgButton, m_bg); });

    QObject::connect(buttons, &QDialogButtonBox::accepted, this, [this]() {
        apply();
        accept();
    });
    QObject::connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    QObject::connect(buttons->button(QDialogButtonBox::Apply), &QPushButton::clicked, this,
                     &HatchedConfigDialog::apply);
    QObject::connect(buttons->button(QDialogButtonBox::RestoreDefaults), &QPushButton::clicked, this,
                     [this]() { load(Config{}); });

    load(m_spectrum->config());
}

void HatchedConfigDialog::load(const Config& config)
{
    m_dotWidth->setValue(config.dotWidth);
    m_dotHeight->setValue(config.dotHeight);
    m_gapX->setValue(config.gapX);
    m_gapY->setValue(config.gapY);
    m_minFreq->setValue(config.minFrequencyHz);
    m_maxFreq->setValue(config.maxFrequencyHz);
    m_minDb->setValue(config.minDb);
    m_maxDb->setValue(config.maxDb);
    m_fftSize->setCurrentIndex(std::max(0, m_fftSize->findData(config.fftSize)));
    m_fps->setValue(config.updateFps);
    m_fall->setValue(config.fallDbPerSec);
    m_customColours->setChecked(config.customColours);
    m_fgButton->setEnabled(config.customColours);
    m_bgButton->setEnabled(config.customColours);

    m_fg = config.foreground;
    m_bg = config.background;
    setSwatch(m_fgButton, m_fg);
    setSwatch(m_bgButton, m_bg);
}

Config HatchedConfigDialog::current() const
{
    Config c;
    c.dotWidth       = m_dotWidth->value();
    c.dotHeight      = m_dotHeight->value();
    c.gapX           = m_gapX->value();
    c.gapY           = m_gapY->value();
    c.minFrequencyHz = m_minFreq->value();
    c.maxFrequencyHz = m_maxFreq->value();
    c.minDb          = m_minDb->value();
    c.maxDb          = m_maxDb->value();
    c.fftSize        = m_fftSize->currentData().toInt();
    c.updateFps      = m_fps->value();
    c.fallDbPerSec   = m_fall->value();
    c.customColours  = m_customColours->isChecked();
    c.foreground     = m_fg;
    c.background     = m_bg;
    return c;
}

void HatchedConfigDialog::apply()
{
    m_spectrum->setConfig(current());
    load(m_spectrum->config()); // show any values that were clamped
}

void HatchedConfigDialog::pickColour(QPushButton* button, QColor& colour)
{
    const QColor picked = QColorDialog::getColor(colour, this, tr("Select Colour"), QColorDialog::ShowAlphaChannel);
    if(picked.isValid()) {
        colour = picked;
        setSwatch(button, colour);
    }
}
} // namespace Fooyin::HatchedSpectrum

#include "moc_hatchedconfigdialog.cpp"
