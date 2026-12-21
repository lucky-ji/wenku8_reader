// SPDX-License-Identifier: LicenseRef-MITNC-1.0
#include "ClientWindow.h"
#include "PageControls.h"
#include "ReadAloudController.h"
#include "AnimatedStack.h"
#include <QApplication>
#include <QButtonGroup>
#include <QDockWidget>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QShortcut>
#include <QStackedWidget>
#include <QTimer>
#include <array>
#include <memory>
namespace Wenku8::Reader
{
    using namespace PageControls;

    namespace
    {
        QString readerPanelTabTitle(const QString& strTitle)
        {
            return strTitle == "全书查找" ? QStringLiteral("章内查找") : strTitle;
        }

        void focusReaderPanelContent(QDockWidget* pDock)
        {
            auto* pBody = pDock && pDock->widget()
                              ? pDock->widget()->findChild<QStackedWidget*>("readerPanelBody")
                              : nullptr;
            auto* pPage = pBody ? pBody->currentWidget() : nullptr;
            if (!pPage)
            {
                return;
            }
            for (const auto* pName : {"readerSearchInput", "readerBookSearchInput", "readerContentsSearch"})
            {
                if (auto* pSearch = pPage->findChild<QLineEdit*>(pName); pSearch && pSearch->isEnabled())
                {
                    pSearch->setFocus(Qt::ShortcutFocusReason);
                    pSearch->selectAll();
                    return;
                }
            }
            if (auto* pBookmarks = pPage->findChild<QListWidget*>("bookmarkItems"))
            {
                if (pBookmarks->isVisible() && pBookmarks->count() > 0)
                {
                    if (pBookmarks->currentRow() < 0)
                    {
                        pBookmarks->setCurrentRow(0);
                    }
                    pBookmarks->setFocus(Qt::ShortcutFocusReason);
                    return;
                }
            }
            // Prefer an actionable control over a scroll-area frame on pages
            // such as read aloud or an empty bookmark list.
            for (auto* pAction : pPage->findChildren<QPushButton*>())
            {
                if (pAction->isVisible() && pAction->isEnabled() &&
                    pAction->focusPolicy() != Qt::NoFocus)
                {
                    pAction->setFocus(Qt::ShortcutFocusReason);
                    return;
                }
            }
        }
    } // namespace

    void ClientWindow::initializeDesktopReaderPanelShortcut()
    {
#if !defined(Q_OS_ANDROID) && !defined(Q_OS_IOS)
        auto* pToggle = new QShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S), this);
        pToggle->setObjectName("readerSidebarShortcut");
        pToggle->setAutoRepeat(false);
        connect(pToggle, &QShortcut::activated, this, &ClientWindow::toggleDesktopReaderPanel);
        auto* pFocus = new QShortcut(QKeySequence(Qt::Key_F6), this);
        pFocus->setObjectName("readerPanelFocusShortcut");
        pFocus->setAutoRepeat(false);
        connect(pFocus, &QShortcut::activated, this,
                [this]
                {
                    if (mobileMode() || !canReadBook() || m_bLoadingBusy || m_bRestoring ||
                        m_pPages->currentIndex() != 3 || QApplication::activePopupWidget() ||
                        QApplication::activeModalWidget())
                    {
                        return;
                    }
                    if (m_pReaderDock && m_pReaderDock->isVisible() &&
                        m_pReaderDock->isAncestorOf(QApplication::focusWidget()))
                    {
                        m_pReader->setFocus(Qt::ShortcutFocusReason);
                        return;
                    }
                    if (!m_pReaderDock || !m_pReaderDock->isVisible())
                    {
                        toggleDesktopReaderPanel();
                    }
                    focusReaderPanelContent(m_pReaderDock);
                });
#endif
    }

    void ClientWindow::toggleDesktopReaderPanel()
    {
        if (mobileMode() || !canReadBook() || m_bLoadingBusy || m_bRestoring ||
            m_pPages->currentIndex() != 3 ||
            m_nChapter < 0 || m_nChapter >= m_vFlat.size() || QApplication::activePopupWidget())
        {
            return;
        }
        if (m_pReaderDock && m_pReaderDock->isVisible())
        {
            closeReaderPanel();
            return;
        }

        const QString strTitle = m_pReaderDock && m_pReaderDock->property("bookId").toInt() == m_oBook.m_nId
                                     ? m_pReaderDock->property("panelTitle").toString()
                                     : QString();
        if (revealDesktopReaderPanel(strTitle))
        {
            return;
        }
        if (strTitle == "章内查找")
        {
            showReaderSearch();
        }
        else if (strTitle == "全书查找")
        {
            showBookTextSearch();
        }
        else if (strTitle == "书签")
        {
            showDesktopBookmarks();
        }
        else if (strTitle == "听书")
        {
            showReadAloud();
        }
        else if (strTitle == "阅读笔记")
        {
            showReaderNotes();
        }
        else
        {
            showReaderContents();
        }
    }

    bool ClientWindow::revealDesktopReaderPanel(const QString& strTitle)
    {
        if (strTitle.isEmpty() || mobileMode() || !canReadBook() || m_bLoadingBusy ||
            m_bRestoring || m_pPages->currentIndex() != 3 || !m_pReaderDock ||
            !m_pReaderDock->widget() || m_nChapter < 0 || m_nChapter >= m_vFlat.size() ||
            m_pReaderDock->property("bookId").toInt() != m_oBook.m_nId ||
            (strTitle != "全书查找" &&
             m_pReaderDock->property("panelChapter").toInt() != m_vFlat[m_nChapter].m_nId) ||
            m_pReaderDock->property("panelTitle").toString() != strTitle)
        {
            return false;
        }
        m_bReaderDockRequested = true;
        m_pReaderDock->show();
        focusReaderPanelContent(m_pReaderDock);
        return true;
    }

    void ClientWindow::closeReaderPanel()
    {
        m_bReaderDockRequested = false;
        if (m_pReaderDock)
        {
            m_pReaderDock->hide();
        }
        if (m_pPages->currentIndex() == 3)
        {
            m_pReader->setFocus();
        }
    }
    void ClientWindow::showReaderPanel(QWidget* pPage, const QString& strTitle)
    {
        if (!pPage)
        {
            return;
        }
        if (mobileMode() || !canReadBook() || m_bLoadingBusy || m_bRestoring ||
            m_pPages->currentIndex() != 3 || m_oBook.m_nId <= 0 ||
            m_nChapter < 0 || m_nChapter >= m_vFlat.size())
        {
            pPage->deleteLater();
            return;
        }
        struct ReaderTab
        {
            QString m_strTitle, m_strLabel;
            Icon m_eIcon;
            void (ClientWindow::*m_fnOpen)();
        };
        static const std::array<ReaderTab, 5> vTabs{{
            {"目录", "目录", Icon::List, &ClientWindow::showReaderContents},
            {"章内查找", "查找", Icon::Search, &ClientWindow::showReaderSearch},
            {"书签", "书签", Icon::Bookmark, &ClientWindow::showDesktopBookmarks},
            {"听书", "听书", Icon::Headphones, &ClientWindow::showReadAloud},
            {"阅读笔记", "笔记", Icon::Book, &ClientWindow::showReaderNotes},
        }};
        const bool bFirstOpen = !m_pReaderDock;
        if (bFirstOpen)
        {
            m_pReaderDock = new QDockWidget("阅读侧栏", this);
            m_pReaderDock->setObjectName("desktopReaderDock");
            m_pReaderDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
            m_pReaderDock->setFeatures(QDockWidget::DockWidgetClosable |
                                       QDockWidget::DockWidgetMovable);
            m_pReaderDock->setMinimumWidth(292);
            const int nSavedSide = m_oSettings.value("readerDock/side", int(Qt::RightDockWidgetArea)).toInt();
            const auto eSide = nSavedSide == int(Qt::LeftDockWidgetArea)
                                   ? Qt::LeftDockWidgetArea
                                   : Qt::RightDockWidgetArea;
            addDockWidget(eSide, m_pReaderDock);
            connect(m_pReaderDock, &QDockWidget::dockLocationChanged, this,
                    [this](Qt::DockWidgetArea eArea)
                    {
                        if (eArea == Qt::LeftDockWidgetArea || eArea == Qt::RightDockWidgetArea)
                        {
                            m_oSettings.setValue("readerDock/side", int(eArea));
                        }
                    });
            connect(m_pReaderDock, &QDockWidget::visibilityChanged, this,
                    [this](bool bVisible)
                    {
                        if (!m_bAdaptingLayout && !mobileMode() && m_pPages->currentIndex() == 3 &&
                            (bVisible || m_pReaderDock->isHidden()))
                        {
                            m_bReaderDockRequested = bVisible;
                        }
                    });
            auto* pHost = new QWidget;
            auto* pLayout = new QVBoxLayout(pHost);
            pLayout->setContentsMargins(8, 8, 8, 8);
            pLayout->setSpacing(10);
            auto* pHeading = new QLabel;
            pHeading->setObjectName("settingsSectionTitle");
            pHeading->setProperty("readerPanelHeading", true);
            pHeading->setTextFormat(Qt::PlainText);
            pLayout->addWidget(pHeading);
            auto* pGroup = new QWidget;
            pGroup->setObjectName("controlGroup");
            pGroup->setAccessibleName("阅读侧栏功能");
            auto* pTabs = new QHBoxLayout(pGroup);
            pTabs->setContentsMargins(4, 4, 4, 4);
            pTabs->setSpacing(4);
            auto* pTabGroup = new QButtonGroup(pHost);
            pTabGroup->setObjectName("readerPanelTabs");
            for (int nIndex = 0; nIndex < int(vTabs.size()); ++nIndex)
            {
                const auto& oTab = vTabs[nIndex];
                auto* pAction = new QPushButton(oTab.m_strLabel);
                pAction->setObjectName("readerPanelTab" + QString::number(nIndex));
                pAction->setAccessibleName(oTab.m_strTitle);
                pAction->setToolTip(oTab.m_strTitle + QString("（侧栏中 Ctrl+Alt+%1）").arg(nIndex + 1));
                pAction->setCursor(Qt::PointingHandCursor);
                pAction->setProperty("settingsCompactAction", true);
                pAction->setCheckable(true);
                pAction->setMinimumHeight(36);
                setButtonIcon(pAction, oTab.m_eIcon);
                pTabs->addWidget(pAction, 1);
                pTabGroup->addButton(pAction, nIndex);
                connect(pAction, &QPushButton::clicked, pHost,
                        [this, pTabGroup, nIndex]
                        {
                            if (canReadBook() && !m_bLoadingBusy && !m_bRestoring && !mobileMode() &&
                                m_pPages->currentIndex() == 3 && m_pReaderDock->isVisible() &&
                                m_pReaderDock->property("bookId").toInt() == m_oBook.m_nId &&
                                m_pReaderDock->property("panelTitle") != vTabs[nIndex].m_strTitle)
                            {
                                (this->*vTabs[nIndex].m_fnOpen)();
                            }
                            // A request can become stale before its page opens. Reflect
                            // the visible page regardless of which button was pressed.
                            for (int nTab = 0; nTab < int(vTabs.size()); ++nTab)
                            {
                                if (readerPanelTabTitle(m_pReaderDock->property("panelTitle").toString()) ==
                                    vTabs[nTab].m_strTitle)
                                {
                                    pTabGroup->button(nTab)->setChecked(true);
                                    break;
                                }
                            }
                        });
                auto* pShortcut = new QShortcut(
                    QKeySequence(Qt::CTRL | Qt::ALT | (Qt::Key_1 + nIndex)), m_pReaderDock);
                pShortcut->setObjectName("readerPanelTabShortcut" + QString::number(nIndex));
                pShortcut->setContext(Qt::WidgetWithChildrenShortcut);
                pShortcut->setAutoRepeat(false);
                connect(pShortcut, &QShortcut::activated, pAction, &QPushButton::click);
            }
            pLayout->addWidget(pGroup);
            auto* pBody = new QStackedWidget;
            pBody->setObjectName("readerPanelBody");
            pLayout->addWidget(pBody, 1);
            auto* pKeyboardHint = paragraph("Ctrl+Alt+1–5 切换功能 · F6 返回正文", "settingsHint");
            pKeyboardHint->setAccessibleName("阅读侧栏键盘操作提示");
            pLayout->addWidget(pKeyboardHint);
            m_pReaderDock->setWidget(pHost);
        }
        auto* pHost = m_pReaderDock->widget();
        auto* pBody = pHost->findChild<QStackedWidget*>("readerPanelBody");
        if (auto* pOld = pBody->currentWidget())
        {
            pBody->removeWidget(pOld);
            pOld->setParent(this);
            pOld->deleteLater();
        }
        pBody->addWidget(pPage);
        m_pReaderDock->setProperty("bookId", m_oBook.m_nId);
        m_pReaderDock->setProperty("panelChapter", m_vFlat[m_nChapter].m_nId);
        m_pReaderDock->setProperty("panelTitle", strTitle);
        auto* pTabGroup = pHost->findChild<QButtonGroup*>("readerPanelTabs");
        for (int nIndex = 0; nIndex < int(vTabs.size()); ++nIndex)
        {
            if (vTabs[nIndex].m_strTitle == readerPanelTabTitle(strTitle))
            {
                pTabGroup->button(nIndex)->setChecked(true);
                break;
            }
        }
        for (auto* pLabel : pHost->findChildren<QLabel*>())
        {
            if (pLabel->property("readerPanelHeading").toBool())
            {
                pLabel->setText(strTitle);
                break;
            }
        }
        m_bReaderDockRequested = true;
        applyTheme(pHost, m_eTheme);
        m_pReaderDock->show();
        if (bFirstOpen)
        {
            resizeDocks({m_pReaderDock}, {348}, Qt::Horizontal);
        }
        focusReaderPanelContent(m_pReaderDock);
    }
    void ClientWindow::showDesktopBookmarks()
    {
        if (mobileMode() || !canReadBook() || m_bLoadingBusy || m_nChapter < 0 ||
            m_nChapter >= m_vFlat.size() || m_oBook.m_nId <= 0 || m_pPages->currentIndex() != 3)
        {
            return;
        }
        const int nBook = m_oBook.m_nId;
        auto* pPage = new QWidget;
        auto* pLayout = new QVBoxLayout(pPage);
        auto* pAdd = new QPushButton("添加当前位置（Ctrl+D）");
        pAdd->setObjectName("desktopBookmarkAdd");
        pLayout->addWidget(pAdd);
        auto* pEmpty = new QLabel("还没有书签，点击上方「添加当前位置」保存当前阅读位置。");
        pEmpty->setObjectName("desktopBookmarksEmpty");
        pEmpty->setWordWrap(true);
        pEmpty->setAlignment(Qt::AlignCenter);
        pEmpty->setMinimumHeight(96);
        pLayout->addWidget(pEmpty, 1);
        auto* pList = new QListWidget;
        pList->setObjectName("bookmarkItems");
        pList->setWordWrap(true);
        pList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        pList->setAccessibleName("本书书签");
        pList->setToolTip("双击或 Enter 阅读书签；Delete 删除选中项；" +
                          QKeySequence(QKeySequence::Undo).toString(QKeySequence::NativeText) +
                          " 撤销删除");
        pLayout->addWidget(pList, 1);
        auto* pRemove = new QPushButton("删除选中书签");
        pRemove->setToolTip("删除选中的书签（Delete）");
        pRemove->setObjectName("removeBookmark");
        auto* pUndo = new QPushButton("撤销删除");
        pUndo->setToolTip("撤销最近一次书签删除（" +
                          QKeySequence(QKeySequence::Undo).toString(QKeySequence::NativeText) + "）");
        pUndo->setObjectName("undoDesktopBookmark");
        pUndo->hide();
        pLayout->addWidget(pRemove);
        pLayout->addWidget(pUndo);
        auto pEntries = std::make_shared<QVector<BookmarkEntry>>();
        auto pDeleted = std::make_shared<std::optional<BookmarkEntry>>();
        auto* pUndoTimer = new QTimer(pPage);
        pUndoTimer->setSingleShot(true);
        auto fnCurrentPage = [this, pPage, nBook]
        {
            return canReadBook() && !m_bLoadingBusy && !m_bRestoring && !mobileMode() &&
                   m_pPages->currentIndex() == 3 && m_oBook.m_nId == nBook && m_pReaderDock &&
                   pPage->isVisible() && m_pReaderDock->isVisible() && m_pReaderDock->widget() &&
                   m_pReaderDock->widget()->isAncestorOf(pPage);
        };
        auto fnReload = [this, pEntries, pList, pEmpty, pRemove, nBook]
        {
            const int nPreviousRow = pList->currentRow();
            const QString strPreviousId = nPreviousRow >= 0 && nPreviousRow < pEntries->size()
                                              ? pEntries->at(nPreviousRow).m_strId
                                              : QString();
            *pEntries = m_pReadingState->bookmarks(nBook);
            pList->clear();
            for (const auto& oEntry : *pEntries)
            {
                auto* pItem =
                    new QListWidgetItem(oEntry.m_strTitle + "\n" + oEntry.m_strSnippet, pList);
                pItem->setSizeHint(QSize(200, 104));
            }
            pEmpty->setVisible(pEntries->isEmpty());
            pList->setVisible(!pEntries->isEmpty());
            pRemove->setEnabled(false);
            if (!pEntries->isEmpty())
            {
                int nSelectedRow = qBound(0, nPreviousRow, pEntries->size() - 1);
                for (int nRow = 0; nRow < pEntries->size(); ++nRow)
                {
                    if (pEntries->at(nRow).m_strId == strPreviousId)
                    {
                        nSelectedRow = nRow;
                        break;
                    }
                }
                pList->setCurrentRow(nSelectedRow);
            }
        };
        connect(pAdd, &QPushButton::clicked, pPage,
                [this, fnCurrentPage, fnReload]
                {
                    if (!fnCurrentPage())
                    {
                        return;
                    }
                    addBookmark();
                    fnReload();
                });
        connect(pList, &QListWidget::currentRowChanged, pRemove,
                [pRemove, pEntries, fnCurrentPage](int nRow)
                {
                    pRemove->setEnabled(fnCurrentPage() && nRow >= 0 && nRow < pEntries->size());
                });
        // Qt emits itemActivated for the desktop activation gesture and keyboard Enter.
        connect(pList, &QListWidget::itemActivated, pPage,
                [this, pEntries, pList, fnCurrentPage](QListWidgetItem* pItem)
                {
                    const int nRow = pList->row(pItem);
                    if (!fnCurrentPage() || nRow < 0 || nRow >= pEntries->size())
                    {
                        return;
                    }
                    const auto oEntry = pEntries->at(nRow);
                    for (int nIndex = 0; nIndex < m_vFlat.size(); ++nIndex)
                    {
                        if (m_vFlat[nIndex].m_nId == oEntry.m_nChapter)
                        {
                            jumpToReaderPosition(nIndex, oEntry.m_nOffset);
                            break;
                        }
                    }
                });
        connect(pRemove, &QPushButton::clicked, pPage,
                [this, pEntries, pDeleted, pList, pUndo, pUndoTimer, fnReload, fnCurrentPage, nBook]
                {
                    const int nRow = pList->currentRow();
                    if (!fnCurrentPage() || nRow < 0 || nRow >= pEntries->size())
                    {
                        return;
                    }
                    *pDeleted = pEntries->at(nRow);
                    m_pReadingState->removeBookmark(nBook, pDeleted->value().m_strId);
                    fnReload();
                    pUndo->show();
                    pUndoTimer->start(5000);
                    if (pList->isVisible())
                    {
                        pList->setFocus(Qt::ShortcutFocusReason);
                    }
                    else
                    {
                        pUndo->setFocus(Qt::ShortcutFocusReason);
                    }
                });
        connect(pUndo, &QPushButton::clicked, pPage,
                [this, pDeleted, pUndo, pUndoTimer, fnReload, fnCurrentPage, nBook]
                {
                    if (!fnCurrentPage() || !pDeleted->has_value())
                    {
                        return;
                    }
                    m_pReadingState->addBookmark(nBook, pDeleted->value());
                    pDeleted->reset();
                    pUndoTimer->stop();
                    pUndo->hide();
                    fnReload();
                });
        connect(pUndoTimer, &QTimer::timeout, pPage,
                [pDeleted, pUndo]
                {
                    pDeleted->reset();
                    pUndo->hide();
                });
        auto* pDeleteShortcut = new QShortcut(QKeySequence(Qt::Key_Delete), pList);
        pDeleteShortcut->setContext(Qt::WidgetWithChildrenShortcut);
        pDeleteShortcut->setAutoRepeat(false);
        connect(pDeleteShortcut, &QShortcut::activated, pRemove, &QPushButton::click);
        auto* pUndoShortcut = new QShortcut(QKeySequence::Undo, pPage);
        pUndoShortcut->setContext(Qt::WidgetWithChildrenShortcut);
        pUndoShortcut->setAutoRepeat(false);
        connect(pUndoShortcut, &QShortcut::activated, pPage,
                [pUndo]
                {
                    if (pUndo->isVisible() && pUndo->isEnabled())
                    {
                        pUndo->click();
                    }
                });
        fnReload();
        showReaderPanel(pPage, "书签");
        pRemove->setEnabled(fnCurrentPage() && pList->currentRow() >= 0 &&
                            pList->currentRow() < pEntries->size());
    }
} // namespace Wenku8::Reader
