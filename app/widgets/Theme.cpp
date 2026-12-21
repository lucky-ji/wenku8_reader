// SPDX-License-Identifier: LicenseRef-MITNC-1.0
#include "Theme.h"
#include "ThemeSelector.h"
#include "Icons.h"
#include "DownloadOption.h"
#include <QCheckBox>
#include <QComboBox>
#include <QPalette>
#include <QApplication>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QSlider>
#include <QProgressBar>
#include <QTextBrowser>
#include <QListWidget>
#include <QLabel>
namespace Wenku8::Reader
{
    namespace
    {
        void setWidgetStyle(QWidget* pWidget, const QString& strStyle)
        {
            if (pWidget->styleSheet() != strStyle)
            {
                pWidget->setStyleSheet(strStyle);
            }
        }
    }

    Colors colors(Theme eTheme)
    {
        if (eTheme == Theme::Dark)
        {
            return {"#101723", "#203048", "#1e293a", "#eaf1fa", "#b1c2d8", "#576d89", "#354d6d",
                    "#7edcc0", "#09291f", "#232a32", "#365c86", "#f0f7ff", "#8796ad",
                    "#2f4057", "#2a3a50", "#7893b0"};
        }
        if (eTheme == Theme::EyeCare)
        {
            return {"#e9e0cc", "#d9cba8", "#fbf6e8", "#333d30", "#505944", "#a79b7e", "#e3e9d2",
                    "#426544", "#ffffff", "#f6efda", "#d0dfb8", "#2d4a29", "#77765e",
                    "#e5dac0", "#ece2cb", "#7b6b4f"};
        }
        return {"#e8eef5", "#d7e3f0", "#ffffff", "#18293e", "#4c5e74", "#adbed2", "#d5ebe9",
                "#126557", "#ffffff", "#ffffff", "#c9dff8", "#123f73", "#748499",
                "#dce6f1", "#e2ecf6", "#687e9b"};
    }
    QString scrollBarStyle(Theme eTheme)
    {
        const auto oC = colors(eTheme);
        const QString strThumb = eTheme == Theme::Dark      ? "#63748c"
                                 : eTheme == Theme::EyeCare ? "#a19b7d"
                                                            : "#9aa8bb";
        const QString strHover = eTheme == Theme::Dark      ? "#91aecf"
                                 : eTheme == Theme::EyeCare ? "#7d8d62"
                                                            : "#6f85a4";
        const QString strPressed = eTheme == Theme::Dark      ? "#b9d7f3"
                                   : eTheme == Theme::EyeCare ? "#496744"
                                                              : "#436c9d";
        // Keep the hit area stable; only the painted thumb expands on hover.
        return QString(R"(
        QScrollBar:vertical { background:transparent; width:14px; margin:6px 1px; border:0; border-radius:6px; }
        QScrollBar:horizontal { background:transparent; height:14px; margin:1px 6px; border:0; border-radius:6px; }
        QScrollBar:vertical:hover, QScrollBar:horizontal:hover { background:%1; }
        QScrollBar::handle:vertical { background:%2; margin:0px 3px; border:0; min-height:48px; border-radius:3px; }
        QScrollBar::handle:horizontal { background:%2; margin:3px 0px; border:0; min-width:48px; border-radius:3px; }
        QScrollBar::handle:vertical:hover { background:%3; margin:0px 2px; border-radius:4px; }
        QScrollBar::handle:horizontal:hover { background:%3; margin:2px 0px; border-radius:4px; }
        QScrollBar::handle:vertical:pressed, QScrollBar::handle:horizontal:pressed { background:%4; }
        QScrollBar::handle:vertical:disabled, QScrollBar::handle:horizontal:disabled { background:%5; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height:0px; border:0; background:transparent; subcontrol-origin:margin; }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width:0px; border:0; background:transparent; subcontrol-origin:margin; }
        QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical,
        QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal { background:transparent; border:0; }
        QScrollBar::up-arrow, QScrollBar::down-arrow, QScrollBar::left-arrow, QScrollBar::right-arrow { width:0; height:0; image:none; }
        QAbstractScrollArea::corner { background:transparent; border:0; }
    )")
            .arg(oC.m_oSection.name(), strThumb, strHover, strPressed, oC.m_oBorder.name());
    }
    void applyTheme(QWidget* pWidget, Theme eTheme)
    {
        const auto oC = colors(eTheme);
        QPalette oP;
        oP.setColor(QPalette::Window, oC.m_oBackground);
        oP.setColor(QPalette::WindowText, oC.m_oText);
        oP.setColor(QPalette::Base, oC.m_oPanel);
        oP.setColor(QPalette::AlternateBase, oC.m_oSection);
        oP.setColor(QPalette::Text, oC.m_oText);
        oP.setColor(QPalette::Button, oC.m_oControl);
        oP.setColor(QPalette::ButtonText, oC.m_oText);
        oP.setColor(QPalette::Highlight, oC.m_oSelection);
        oP.setColor(QPalette::HighlightedText, oC.m_oSelectionText);
        oP.setColor(QPalette::PlaceholderText, oC.m_oMuted);
        oP.setColor(QPalette::Disabled, QPalette::Text, oC.m_oDisabled);
        oP.setColor(QPalette::Disabled, QPalette::ButtonText, oC.m_oDisabled);
        // Creating a secondary page must not repolish every window and the reader.
        if (qApp->palette() != oP)
        {
            qApp->setPalette(oP);
        }
        if (pWidget->palette() != oP)
        {
            pWidget->setPalette(oP);
        }
        QString strSheet =
            QString(R"(
        QWidget { color:%1; font-size:13px; }
        QMainWindow, QDialog, QWidget#shell { background:%2; }
        QFrame#sidebar { background:%3; border-right:1px solid %4; }
        QFrame#surface, QFrame#guestLibraryGate { background:%5; border:1px solid %4; border-radius:16px; }
        QWidget#readerTop, QWidget#readerFooter { background:%3; border:1px solid %4; border-radius:10px; }
        QDockWidget { color:%1; background:%5; }
        QDockWidget::title { background:%3; padding:9px; border-bottom:1px solid %4; }
        QMainWindow::separator { background:%4; width:5px; height:5px; }
        QMainWindow::separator:hover { background:%8; }
        QLabel { background:transparent; }
        QLabel#brand { font-size:22px; font-weight:700; letter-spacing:1px; }
        QLabel#pageTitle { font-size:28px; font-weight:600; }
        QLabel#sectionTitle { color:%6; font-size:12px; font-weight:600; padding:6px 2px; }
        QWidget#controlGroup, QWidget[controlGroup="true"] { background:%5; border:1px solid %4; border-radius:14px; }
        QLabel#controlLabel { color:%1; font-size:14px; font-weight:500; }
        QLabel#readerProgress { color:%6; font-size:11px; padding:2px 8px; }
        QWidget#downloadTaskRow { background:%5; border:1px solid %4; border-radius:12px; }
        QLabel#taskTitle { font-weight:600; }
        QLabel#taskMeta { color:%6; font-size:12px; }
        QMenuBar { background:%3; color:%1; padding:3px 8px; border-bottom:1px solid %4; }
        QMenuBar::item { background:transparent; padding:5px 12px; border-radius:6px; }
        QMenuBar::item:selected { background:%7; color:%1; }
        QMenu { background:%5; color:%1; border:1px solid %4; border-radius:10px; padding:6px; }
        QMenu::item { padding:9px 24px 9px 14px; border-radius:6px; }
        QMenu::item:selected { background:%10; color:%11; }
        QMenu::item:disabled { color:%12; }
        QMenu::separator { height:1px; background:%4; margin:5px 8px; }
        QLabel#bookTitle { font-size:25px; font-weight:600; }
        QLabel#eyebrow { color:%6; font-size:11px; letter-spacing:2px; }
        QLabel#subtitle, QLabel#muted, QLabel#status, QLabel#listCount { color:%6; }
        QLabel#intro { font-size:14px; }
        QLabel#coverImage { background:%13; border:1px solid %4; border-radius:10px; color:%6; }
        QPushButton { background:%14; border:1px solid %15; border-radius:9px; padding:9px 14px; }
        QPushButton:hover { background:%7; }
        QPushButton:pressed { border-color:%8; }
        QPushButton:disabled { background:%13; border-color:%4; color:%12; }
        QPushButton#primary, QPushButton#openMyPage { background:%8; color:%9; border:0; font-weight:600; }
        QPushButton#nav, QPushButton#desktopMyPage { text-align:left; background:transparent; border:0; padding:12px 14px; border-radius:9px; }
        QPushButton#nav:hover, QPushButton#nav:checked, QPushButton#desktopMyPage:hover,
        QPushButton#desktopMyPage:checked { background:%7; }
        QPushButton#nav:checked, QPushButton#desktopMyPage:checked { font-weight:600; }
        QPushButton#quiet { background:transparent; border:0; color:%6; }
        QLineEdit, QComboBox { color:%1; background:%14; border:1px solid %15; border-radius:9px; padding:10px 12px; selection-background-color:%10; selection-color:%11; }
        QLineEdit:focus, QComboBox:focus { border-color:%8; }
        QPlainTextEdit#readerNoteText { color:%1; background:%5; border:1px solid %15; border-radius:9px; padding:8px; selection-background-color:%10; selection-color:%11; }
        QPlainTextEdit#readerNoteText:focus { border-color:%8; }
        QComboBox:hover { border-color:%11; background:%7; }
        QComboBox::drop-down { border:0; width:24px; }
        QComboBox QAbstractItemView { background:%5; color:%1; selection-background-color:%10; selection-color:%11; border:1px solid %4; padding:6px; }
        QListWidget#cards { background:transparent; border:0; outline:0; }
        QTreeWidget { background:transparent; border:0; outline:0; }
        QTreeWidget#readerContentsTree { background:%5; border:1px solid %4; border-radius:10px; }
        QTreeWidget#chapterTree::item { padding:10px 6px; border-radius:6px; }
        QTreeWidget#chapterTree::item:selected { background:%10; color:%11; }
        QListWidget:not(#cards) { background:%5; border:1px solid %4; border-radius:10px; padding:6px; }
        QListWidget:not(#cards)::item { padding:10px; border-bottom:1px solid %4; border-radius:6px; }
        QListWidget:not(#cards)::item:hover { background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 %7,stop:1 %5); }
        QListWidget:not(#cards)::item:selected { background:%10; color:%11; }
        QCheckBox { padding:7px; spacing:10px; }
        QCheckBox::indicator { width:18px; height:18px; }
        QCheckBox:hover { color:%11; background:%7; border-radius:6px; }
        QCheckBox:disabled { color:%12; background:transparent; }
        QTextBrowser { border:0; }
        QSplitter::handle { background:%4; width:1px; }
        QProgressBar { background:%7; border:0; height:4px; border-radius:2px; color:transparent; }
        QProgressBar::chunk { background:%8; border-radius:2px; }
        QToolTip { background:%5; color:%1; border:1px solid %4; padding:6px; }
    )")
                .arg(oC.m_oText.name(), oC.m_oBackground.name(), oC.m_oSidebar.name(),
                     oC.m_oBorder.name(), oC.m_oPanel.name(), oC.m_oMuted.name(),
                     oC.m_oHover.name(), oC.m_oAccent.name(), oC.m_oAccentText.name())
                .arg(oC.m_oSelection.name(), oC.m_oSelectionText.name(), oC.m_oDisabled.name(),
                     oC.m_oSection.name(), oC.m_oControl.name(), oC.m_oControlBorder.name());
        const auto oCheckFill = eTheme == Theme::Dark ? oC.m_oAccent.darker(230) : oC.m_oAccent;
        const QString strCheckStyle = QString(
                        "QCheckBox::indicator { background:%1; border:1px solid %2; "
                        "border-radius:5px; image:none; } QCheckBox::indicator:hover { "
                        "border-color:%3; } QCheckBox::indicator:checked { background:%3; "
                        "border-color:%3; image:url(:/wenku8/icons/check.svg); } "
                        "QCheckBox::indicator:disabled { background:%4; border-color:%2; } "
                        "QCheckBox::indicator:checked:disabled { background:%5; border-color:%5; }")
                        .arg(oC.m_oPanel.name(), oC.m_oControlBorder.name(), oCheckFill.name(),
                             oC.m_oSection.name(), oC.m_oDisabled.darker(120).name());
        strSheet += strCheckStyle;
        if (pWidget->property("touchUi").toBool())
        {
            strSheet +=
                QString(
                    "QWidget#mobileNavigation { background:%1; border:1px solid %2; "
                    "border-radius:16px; } QWidget#readerFooter { background:%1; "
                    "border:0; border-top:1px solid %2; border-radius:0; } "
                    "QWidget#readerTop { background:%1; border:0; border-bottom:1px solid %2; "
                    "border-radius:0; } QLabel#status { background:%3; "
                    "color:%4; border-radius:8px; padding:6px 8px; font-size:11px; }")
                    .arg(oC.m_oSidebar.name(), oC.m_oBorder.name(), oC.m_oSection.name(),
                         oC.m_oMuted.name());
            strSheet += "QCheckBox::indicator { width:20px; height:20px; }";
            // Dynamic task actions inherit this role before the next theme application.
            strSheet += QString(
                            "QPushButton[textAction=\"true\"] { background:transparent; "
                            "color:%1; border:0; border-radius:10px; padding:12px 14px; "
                            "font-size:14px; } QPushButton[textAction=\"true\"]:hover, "
                            "QPushButton[textAction=\"true\"]:focus { background:transparent; "
                            "border:0; } QPushButton[textAction=\"true\"]:pressed { "
                            "background:%2; } QPushButton[textAction=\"true\"]:disabled { "
                            "background:transparent; color:%3; }")
                            .arg(oC.m_oSelectionText.name(), oC.m_oSelection.name(), oC.m_oDisabled.name());
            strSheet += QString(
                            "QPushButton[controlAction=\"true\"] { background:%1; color:%2; "
                            "border:1px solid %3; border-radius:12px; padding:11px 13px; "
                            "font-size:14px; } QPushButton[controlAction=\"true\"]:hover, "
                            "QPushButton[controlAction=\"true\"]:focus { background:%1; "
                            "border:1px solid %3; padding:11px 13px; } "
                            "QPushButton[controlAction=\"true\"]:pressed { background:%4; } "
                            "QPushButton[controlAction=\"true\"]:disabled { color:%5; } "
                            "QPushButton[groupRow=\"true\"] { background:transparent; "
                            "color:%2; border:0; border-radius:8px; text-align:left; "
                            "padding:14px 16px; font-size:14px; } "
                            "QPushButton[groupRow=\"true\"]:hover, "
                            "QPushButton[groupRow=\"true\"]:focus { background:transparent; "
                            "border:0; padding:14px 16px; } "
                            "QPushButton[groupRow=\"true\"]:pressed { background:%4; } "
                            "QPushButton[groupRow=\"true\"]:disabled { color:%5; }")
                            .arg(oC.m_oControl.name(), oC.m_oText.name(), oC.m_oControlBorder.name(),
                                 oC.m_oSelection.name(), oC.m_oDisabled.name());
        }
        else
        {
            strSheet += QString("QTreeWidget#readerContentsTree::item:hover:!selected { background:%1; }")
                            .arg(oC.m_oHover.name());
        }
#if !defined(Q_OS_ANDROID) && !defined(Q_OS_IOS)
        strSheet += "QPushButton, QToolButton { outline:0; }";
#endif
        setWidgetStyle(pWidget, strSheet + scrollBarStyle(eTheme));
        for (auto pLabel : pWidget->findChildren<QLabel*>())
        {
            if (pLabel->objectName() == "muted" || pLabel->objectName() == "subtitle" ||
                pLabel->objectName() == "eyebrow")
                setWidgetStyle(pLabel, "QLabel { color:" + oC.m_oMuted.name() + "; }");
            else if (pLabel->objectName() == "settingsSectionTitle")
            {
                setWidgetStyle(pLabel, "QLabel { color:" + oC.m_oText.name() +
                    "; font-size:15px; font-weight:600; padding:0 0 2px; }");
            }
            else if (pLabel->objectName() == "settingsHint")
            {
                setWidgetStyle(pLabel, "QLabel { color:" + oC.m_oMuted.name() +
                    "; font-size:12px; background:transparent; }");
            }
            else if (pLabel->property("settingsValue").toBool())
            {
                setWidgetStyle(pLabel, "QLabel { color:" + oC.m_oAccent.name() +
                    "; font-size:14px; font-weight:600; background:transparent; }");
            }
            else if (pLabel->property("settingsStatus").toBool())
            {
                setWidgetStyle(pLabel, QString("QLabel { color:%1; background:%2; "
                    "font-size:16px; font-weight:600; padding:10px 12px; border-radius:10px; }")
                        .arg(oC.m_oSelectionText.name(), oC.m_oSelection.name()));
            }
        }
        for (auto pGroup : pWidget->findChildren<QWidget*>())
        {
            if (pGroup->objectName() == "controlGroup" || pGroup->property("controlGroup").toBool())
            {
                pGroup->setAttribute(Qt::WA_StyledBackground, true);
                setWidgetStyle(pGroup,
                    QString("QWidget#controlGroup, QWidget[controlGroup=\"true\"] { "
                            "background:%1; border:1px solid %2; border-radius:14px; }")
                        .arg(oC.m_oPanel.name(), oC.m_oBorder.name()));
            }
            else if (pGroup->property("settingsStepper").toBool())
            {
                pGroup->setAttribute(Qt::WA_StyledBackground, true);
                setWidgetStyle(pGroup, QString("QWidget[settingsStepper=\"true\"] { "
                    "background:%1; border:0; border-radius:10px; }").arg(oC.m_oSection.name()));
            }
        }
        for (auto* pPreview : pWidget->findChildren<QTextBrowser*>("readerTypographyPreview"))
        {
            setWidgetStyle(pPreview, QString("QTextBrowser { background:%1; color:%2; "
                "border:1px solid %3; border-radius:10px; padding:6px; }")
                    .arg(oC.m_oPaper.name(), oC.m_oText.name(), oC.m_oBorder.name()));
        }
        // Qt 5 caches inherited palettes on reparented/polished mobile controls.
        // Give the fixed chrome an explicit surface and text color in each theme.
        if (pWidget->property("touchUi").toBool())
        {
            if (auto pNavigation = pWidget->findChild<QWidget*>("mobileNavigation"))
                setWidgetStyle(pNavigation,
                    QString("QWidget#mobileNavigation { background:%1; border:1px solid %2; "
                            "border-radius:16px; }")
                        .arg(oC.m_oSidebar.name(), oC.m_oBorder.name()));
            if (auto pFooter = pWidget->findChild<QWidget*>("readerFooter"))
                setWidgetStyle(pFooter, QString("QWidget#readerFooter { background:%1; "
                                               "border:0; border-top:1px solid %2; border-radius:0; }")
                                           .arg(oC.m_oSidebar.name(), oC.m_oBorder.name()));
            if (auto pReaderTop = pWidget->findChild<QWidget*>("readerTop"))
                setWidgetStyle(pReaderTop, QString("QWidget#readerTop { background:%1; "
                                                  "border:0; border-bottom:1px solid %2; border-radius:0; }")
                                              .arg(oC.m_oSidebar.name(), oC.m_oBorder.name()));
            if (auto pStatus = pWidget->findChild<QLabel*>("status"))
                setWidgetStyle(pStatus,
                    QString("QLabel { color:%1; background:%2; border-radius:8px; padding:6px 8px; "
                            "font-size:11px; }")
                        .arg(oC.m_oMuted.name(), oC.m_oSection.name()));
            if (auto pHeading = pWidget->findChild<QWidget*>("mobileHeader"))
                for (auto pLabel : pHeading->findChildren<QLabel*>())
                    setWidgetStyle(pLabel, "QLabel { color:" + oC.m_oText.name() + "; }");
        }
        else
        {
            if (auto pStatus = pWidget->findChild<QLabel*>("status"))
            {
                setWidgetStyle(pStatus, QString());
            }
            if (auto pHeading = pWidget->findChild<QWidget*>("mobileHeader"))
            {
                for (auto pLabel : pHeading->findChildren<QLabel*>())
                {
                    setWidgetStyle(pLabel, QString());
                }
            }
            for (const auto& strName : {QStringLiteral("readerTop"), QStringLiteral("readerFooter")})
            {
                if (auto pChrome = pWidget->findChild<QWidget*>(strName))
                {
                    setWidgetStyle(pChrome, QString());
                }
            }
        }
        for (auto* pCheck : pWidget->findChildren<QCheckBox*>())
        {
            if (dynamic_cast<DownloadOption*>(pCheck))
            {
                continue;
            }
            // Reparented secondary pages can retain Qt 5's native indicator cache.
            setWidgetStyle(pCheck, strCheckStyle +
                QString("QCheckBox { padding:7px; spacing:10px; color:%1; } "
                        "QCheckBox::indicator { width:%2px; height:%2px; } "
                        "QCheckBox:disabled { color:%3; }")
                    .arg(oC.m_oText.name())
                    .arg(pWidget->property("touchUi").toBool() ? 20 : 18)
                    .arg(oC.m_oDisabled.name()));
        }
        for (auto pBar : pWidget->findChildren<QScrollBar*>())
            setWidgetStyle(pBar, scrollBarStyle(eTheme));
        for (auto* pList : pWidget->findChildren<QListWidget*>())
        {
            if (pList->objectName() != "mobileBookmarkItems" &&
                pList->objectName() != "bookmarkItems" &&
                pList->objectName() != "readerBookSearchResults" &&
                pList->objectName() != "readerNoteItems")
            {
                continue;
            }
            setWidgetStyle(pList,
                QString("QListWidget { background:%1; color:%2; border:1px solid %3; "
                        "border-radius:12px; padding:6px; outline:0; } "
                        "QListWidget::item { padding:8px; border-bottom:1px solid %3; } "
                        "QListWidget::item:selected { background:%4; color:%5; border-radius:8px; } "
                        "QListWidget::item:hover { background:%6; } "
                        "QListWidget::item:selected:hover { background:%4; }")
                    .arg(oC.m_oPanel.name(), oC.m_oText.name(), oC.m_oBorder.name(),
                         oC.m_oSelection.name(), oC.m_oSelectionText.name(), oC.m_oHover.name()));
        }
        for (auto* pProgress : pWidget->findChildren<QProgressBar*>("readAloudProgress"))
        {
            setWidgetStyle(pProgress,
                QString("QProgressBar { background:%1; border:0; border-radius:2px; "
                        "padding:0; color:transparent; } QProgressBar::chunk { "
                        "background:%2; border:0; border-radius:2px; }")
                    .arg(oC.m_oBorder.name(), oC.m_oAccent.name()));
        }
        for (auto pSlider : pWidget->findChildren<QSlider*>())
        {
            if (pSlider->objectName() != "readerProgressSlider" &&
                !pSlider->property("speechControlSlider").toBool())
            {
                continue;
            }
            // The 48px widget owns the touch target. Paint a quiet track and leave enough
            // inset for the handle at both ends without changing its size on interaction.
            setWidgetStyle(pSlider,
                QString(
                    "QSlider { background:transparent; border:0; } "
                    "QSlider::groove:horizontal { background:%1; "
                    "height:4px; border:0; border-radius:2px; margin:0 12px; } "
                    "QSlider::sub-page:horizontal { background:%2; "
                    "border:0; border-radius:2px; } "
                    "QSlider::add-page:horizontal { background:%1; "
                    "border:0; border-radius:2px; } "
                    "QSlider::handle:horizontal { background:%3; "
                    "width:18px; border:1px solid %2; border-radius:10px; margin:-8px 0; } "
                    "QSlider::handle:horizontal:hover { background:%4; } "
                    "QSlider::handle:horizontal:focus { border-color:%5; } "
                    "QSlider::handle:horizontal:pressed { background:%2; "
                    "border-color:%2; } "
                    "QSlider::sub-page:horizontal:disabled { background:%6; } "
                    "QSlider::handle:horizontal:disabled { background:%7; "
                    "border-color:%6; }")
                    .arg(oC.m_oBorder.name(), oC.m_oAccent.name(), oC.m_oPanel.name(),
                         oC.m_oSelection.name(), oC.m_oSelectionText.name(),
                         oC.m_oDisabled.name(), oC.m_oSection.name()));
        }
        // Local control styles avoid Qt 5 palette caching when switching an already polished
        // window.
        for (auto pInput : pWidget->findChildren<QLineEdit*>())
        {
            pInput->setPalette(oP);
            pInput->setProperty("hintColor", oC.m_oMuted);
            pInput->update();
            if (pInput->property("settingsNumberInput").toBool())
            {
                setWidgetStyle(pInput,
                    QString("QLineEdit, QLineEdit:hover { color:%1; background:transparent; "
                            "border:0; border-bottom:2px solid transparent; border-radius:0; "
                            "padding:4px 2px; font-size:20px; font-weight:600; "
                            "selection-background-color:%2; selection-color:%3; } "
                            "QLineEdit:focus { border:0; border-bottom:2px solid %4; padding:4px 2px; }")
                        .arg(oC.m_oText.name(), oC.m_oSelection.name(),
                             oC.m_oSelectionText.name(), oC.m_oAccent.name()));
                continue;
            }
            setWidgetStyle(pInput,
                QString(
                    "QLineEdit { color:%1; background:%2; border:1px solid %3; border-radius:9px; "
                    "padding:10px 12px; selection-background-color:%5; selection-color:%6; } QLineEdit:hover { "
                    "border-color:%4; } QLineEdit:focus { border:2px solid %4; padding:9px 11px; }")
                    .arg(oC.m_oText.name(), oC.m_oControl.name(), oC.m_oControlBorder.name(),
                         oC.m_oAccent.name(), oC.m_oSelection.name(), oC.m_oSelectionText.name()));
        }
        for (auto pButton : pWidget->findChildren<QPushButton*>())
        {
            const auto strRole = pButton->objectName();
            if (strRole == "loadingCancel")
                continue;
            QString strBackground = oC.m_oControl.name(), strForeground = oC.m_oText.name(),
                    strBorder = "1px solid " + oC.m_oControlBorder.name();
            if (strRole == "nav" || strRole == "quiet")
            {
                strBackground = "transparent";
                strBorder = "0";
                if (strRole == "quiet")
                    strForeground = oC.m_oMuted.name();
            }
            if (strRole == "primary" || pButton->property("primary").toBool())
            {
                strBackground = oC.m_oAccent.name();
                strForeground = oC.m_oAccentText.name();
                strBorder = "0";
            }
            const bool bPrimary = strRole == "primary" || pButton->property("primary").toBool();
            const auto oHover = bPrimary ? oC.m_oAccent.darker(112) : oC.m_oHover;
            const auto oPressed = bPrimary ? oC.m_oAccent.darker(125) : oC.m_oSelection;
            QString strStyle =
                QString(
                    "QPushButton { background:%1; color:%2; border:%3; border-radius:9px; "
                    "padding:9px 14px; } QPushButton:hover { background:%4; border:1px solid "
                    "%5; } QPushButton:pressed { background:%6; } QPushButton:disabled { color:%7; "
                    "background:%8; border:1px solid %9; }")
                    .arg(strBackground, strForeground, strBorder, oHover.name(),
                         oC.m_oSelectionText.name(), oPressed.name(), oC.m_oDisabled.name(),
                         oC.m_oSection.name(), oC.m_oBorder.name());
            if (strRole == "nav")
                strStyle +=
                    QString("QPushButton { text-align:left; padding:12px 14px; } QPushButton:hover "
                            "{ border:1px solid %1; padding:11px 13px; } QPushButton:checked { "
                            "background:%2; color:%3; border-left:3px solid %3; font-weight:600; "
                            "padding-left:11px; } QPushButton:checked:hover { background:%4; }")
                        .arg(oC.m_oBorder.name(), oC.m_oSelection.name(),
                             oC.m_oSelectionText.name(), oC.m_oSelection.lighter(106).name());
            if (strRole == "mobileNav")
                strStyle +=
                    QString("QPushButton { padding:6px 4px; font-size:12px; } QPushButton:checked "
                            "{ background:%1; color:%2; border:1px solid %2; font-weight:600; } "
                            "QPushButton:focus { padding:5px 3px; }")
                        .arg(oC.m_oSelection.name(), oC.m_oSelectionText.name());
            if (pWidget->property("touchUi").toBool())
                strStyle +=
                    QString("QPushButton { padding:12px 14px; } QPushButton:hover { background:%1; "
                            "border:%2; } QPushButton:pressed { background:%3; } QPushButton:focus "
                            "{ border:1px solid %4; padding:12px 14px; }")
                        .arg(strBackground, strBorder, oPressed.name(), oC.m_oBorder.name());
            if (strRole == "themeChoice")
                strStyle +=
                    QString("QPushButton { text-align:left; padding:16px; font-size:15px; } "
                            "QPushButton:checked, QPushButton:checked:hover { background:%1; "
                            "color:%2; border:2px solid %2; } QPushButton:focus { padding:16px; }")
                        .arg(oC.m_oSelection.name(), oC.m_oSelectionText.name());
            if (strRole == "mobileNav")
                strStyle += QString("QPushButton { padding:6px 4px; } QPushButton:checked, "
                                    "QPushButton:checked:hover { background:%1; color:%2; "
                                    "border:1px solid %2; }")
                                .arg(oC.m_oSelection.name(), oC.m_oSelectionText.name());
            if (pButton->property("mobileRow").toBool())
                strStyle += "QPushButton { text-align:left; padding:14px 16px; font-size:14px; } "
                            "QPushButton:focus { padding:14px 16px; }";
            if (pWidget->property("touchUi").toBool())
            {
                const bool bRow = pButton->property("mobileRow").toBool(),
                           bThemeChoice = strRole == "themeChoice",
                           bControlAction = pButton->property("controlAction").toBool() && !bPrimary,
                           bGroupRow = pButton->property("groupRow").toBool() && !bPrimary,
                           bTextAction = pButton->property("textAction").toBool() && !bPrimary &&
                                         !bControlAction;
                const auto oFill = bPrimary ? oC.m_oAccent : oC.m_oControl;
                const auto oInk = bPrimary ? oC.m_oAccentText
                                           : bTextAction ? oC.m_oSelectionText : oC.m_oText;
                strForeground = oInk.name();
                const QString strFill = bTextAction || bGroupRow ? QStringLiteral("transparent")
                                                                : oFill.name();
                // Touch hover often persists after release. Keep only a momentary pressed
                // surface, and never change border widths or padding when focus moves.
                strStyle =
                    QString("QPushButton { background:%1; color:%2; border:0; border-radius:10px; "
                            "padding:12px 14px; font-size:14px; } QPushButton:hover { "
                            "background:%1; } QPushButton:pressed { background:%3; } "
                            "QPushButton:disabled { background:%4; color:%5; } "
                            "QPushButton:focus { border:0; padding:12px 14px; }")
                        .arg(strFill, oInk.name(),
                             (bPrimary ? oC.m_oAccent.darker(112) : oC.m_oSelection).name(),
                             bTextAction || bGroupRow ? QStringLiteral("transparent")
                                                    : oC.m_oSection.name(),
                             oC.m_oDisabled.name());
                if (bRow)
                    strStyle += "QPushButton { text-align:left; padding:14px 16px; } "
                                "QPushButton:focus { padding:14px 16px; }";
                if (bControlAction)
                    strStyle +=
                        QString("QPushButton { border:1px solid %1; border-radius:12px; "
                                "padding:11px 13px; } QPushButton:hover, QPushButton:focus { "
                                "border:1px solid %1; padding:11px 13px; } "
                                "QPushButton:pressed { background:%2; border-color:%3; } "
                                "QPushButton:disabled { border:1px solid %1; }")
                            .arg(oC.m_oControlBorder.name(), oC.m_oSelection.name(),
                                 oC.m_oSelectionText.name());
                if (bThemeChoice)
                    strStyle +=
                        QString(
                            "QPushButton { text-align:left; padding:14px; border:2px solid "
                            "%3; } QPushButton:checked, QPushButton:checked:hover { "
                            "background:%1; color:%2; border:2px solid %2; } "
                            "QPushButton:focus { padding:14px; border:2px solid %3; } "
                            "QPushButton:checked:focus { border:2px solid %2; }")
                            .arg(oC.m_oSelection.name(), oC.m_oSelectionText.name(),
                                 oC.m_oControlBorder.name());
                if (pButton->property("toolbarAction").toBool())
                {
                    strStyle += "QPushButton, QPushButton:focus { padding:12px 4px; }";
                }
                pButton->setIconSize(pButton->property("toolbarAction").toBool()
                                         ? QSize(18, 18) : QSize(22, 22));
            }
            if (strRole == "mobileNav")
            {
                pButton->setProperty("navMuted", oC.m_oMuted);
                pButton->setProperty("navActive", oC.m_oSelectionText);
                pButton->setProperty("navSelection", oC.m_oSelection);
                pButton->setProperty("navPressed", oC.m_oHover);
                pButton->setProperty("navDisabled", oC.m_oDisabled);
                strStyle = "QPushButton, QPushButton:hover, QPushButton:checked, "
                           "QPushButton:pressed { background:transparent; border:0; padding:0; }";
            }
            if (strRole.startsWith("readerPanelTab"))
            {
                strStyle += QString("QPushButton:checked, QPushButton:checked:hover { "
                                    "background:%1; color:%2; border:1px solid %2; font-weight:600; }")
                                .arg(oC.m_oSelection.name(), oC.m_oSelectionText.name());
            }
            if (strRole == "readingModeChoice")
                strStyle += QString("QPushButton:checked, QPushButton:checked:hover { "
                                    "background:%1; color:%2; border:1px solid %2; }")
                                .arg(oC.m_oSelection.name(), oC.m_oSelectionText.name());
            if (pButton->property("settingsChoice").toBool())
            {
                strStyle = QString("QPushButton { background:%1; color:%2; border:1px solid %3; "
                    "border-radius:10px; padding:8px 3px; font-size:13px; } "
                    "QPushButton:hover { background:%4; } QPushButton:pressed { background:%5; } "
                    "QPushButton:checked, QPushButton:checked:hover { background:%5; color:%6; "
                    "border-color:%6; font-weight:600; } QPushButton:disabled { color:%7; }")
                        .arg(oC.m_oControl.name(), oC.m_oText.name(), oC.m_oControlBorder.name(),
                             (pWidget->property("touchUi").toBool() ? oC.m_oControl : oC.m_oHover).name(),
                             oC.m_oSelection.name(), oC.m_oSelectionText.name(), oC.m_oDisabled.name());
            }
            if (pButton->property("settingsCompactAction").toBool())
            {
                strStyle += "QPushButton, QPushButton:focus { padding:9px 4px; }";
                pButton->setIconSize(QSize(18, 18));
            }
            if (pButton->property("settingsStepAction").toBool())
            {
                strStyle = QString("QPushButton { background:transparent; color:%1; "
                    "border:0; border-radius:8px; padding:4px; font-size:17px; } "
                    "QPushButton:hover { background:%2; } QPushButton:pressed { background:%3; } "
                    "QPushButton:disabled { color:%4; }")
                        .arg(oC.m_oText.name(),
                             (pWidget->property("touchUi").toBool() ? oC.m_oSection : oC.m_oHover).name(),
                             oC.m_oSelection.name(), oC.m_oDisabled.name());
            }
            setWidgetStyle(pButton, strStyle);
            if (pWidget->property("touchUi").toBool() &&
                pButton->property("textAction").toBool() && !bPrimary &&
                !pButton->property("keepIcon").toBool() &&
                !pButton->property("controlAction").toBool())
            {
                // Preserve the icon identity for desktop and optional compact icon actions.
                if (!pButton->icon().isNull())
                {
                    pButton->setIcon(QIcon());
                }
            }
            else if (pButton->property("wenkuIcon").isValid())
            {
                const QColor oInk(strForeground);
                pButton->setIcon(makeIcon(Icon(pButton->property("wenkuIcon").toInt()), oInk,
                                          oC.m_oDisabled, bPrimary ? oInk : oC.m_oSelectionText));
            }
        }
        if (auto pThemes = pWidget->findChild<QComboBox*>("themeSelector"))
        {
            for (int nI = 0; nI < 3; ++nI)
                pThemes->setItemIcon(nI, makeIcon(nI == 0   ? Icon::Sun
                                                  : nI == 1 ? Icon::Moon
                                                            : Icon::Leaf,
                                                  oC.m_oText, oC.m_oMuted, oC.m_oAccent));
            if (auto pSelector = dynamic_cast<ThemeSelector*>(pThemes))
                pSelector->setTheme(eTheme);
        }
        pWidget->setWindowIcon(makeIcon(Icon::Book, oC.m_oAccent, oC.m_oMuted, oC.m_oAccent));
    }
} // namespace Wenku8::Reader
