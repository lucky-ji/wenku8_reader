// SPDX-License-Identifier: LicenseRef-MITNC-1.0
#pragma once
#include <QColor>
#include <QWidget>
namespace Wenku8::Reader
{
    enum class Theme
    {
        Light,
        Dark,
        EyeCare
    };
    struct Colors
    {
        QColor m_oBackground, m_oSidebar, m_oPanel, m_oText, m_oMuted, m_oBorder, m_oHover,
            m_oAccent, m_oAccentText, m_oPaper, m_oSelection, m_oSelectionText, m_oDisabled,
            m_oSection, m_oControl, m_oControlBorder;
    };
    Colors colors(Theme);
    QString scrollBarStyle(Theme);
    void applyTheme(QWidget*, Theme);
} // namespace Wenku8::Reader
