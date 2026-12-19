/*
 * Hatched Spectrum for fooyin
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "hatchedspectrumplugin.h"

#include "hatchedspectrumwidget.h"

#include <gui/widgetprovider.h>

using namespace Qt::StringLiterals;

namespace Fooyin::HatchedSpectrum {
void HatchedSpectrumPlugin::initialise(const CorePluginContext& context)
{
    m_engine = context.engine;
}

void HatchedSpectrumPlugin::initialise(const GuiPluginContext& context)
{
    auto* provider = context.widgetProvider;

    provider->registerWidget(u"HatchedSpectrum"_s, [this]() { return new HatchedSpectrumWidget(m_engine); },
                             tr("Hatched Spectrum"), {.supportsToolbar = true});
    provider->setSubMenus(u"HatchedSpectrum"_s, {tr("Visualisations")});
}
} // namespace Fooyin::HatchedSpectrum

#include "moc_hatchedspectrumplugin.cpp"
