// SPDX-License-Identifier: LicenseRef-MITNC-1.0
#include "ClientWindow.h"
#include "AnimatedStack.h"
#include "PageControls.h"
#include <QComboBox>
#include <QDialog>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QScrollBar>
#include <QScroller>
#include <QTimer>

namespace Wenku8::Reader
{
    int ClientWindow::LibraryFilter::count() const
    {
        return int(!m_strAuthor.isEmpty()) + int(m_eStatus != LibraryStatus::Any) +
               int(m_eRead != LibraryRead::Any);
    }

    int ClientWindow::libraryFilterIndex() const
    {
        return m_strActiveSearch.isEmpty() ? m_nSection : int(m_vLibraryFilters.size()) - 1;
    }

    const ClientWindow::LibraryFilter& ClientWindow::libraryFilter() const
    {
        return m_vLibraryFilters[libraryFilterIndex()];
    }

    bool ClientWindow::matchesLibraryFilter(const QListWidgetItem& oItem, const QDateTime& oNow) const
    {
        const auto& oFilter = libraryFilter();
        if (!oFilter.m_strAuthor.isEmpty() &&
            !oItem.data(Qt::UserRole + 1).toString().contains(oFilter.m_strAuthor, Qt::CaseInsensitive))
        {
            return false;
        }
        if (oFilter.m_eStatus != LibraryStatus::Any &&
            oItem.data(nLibraryStatusRole).toInt() != int(oFilter.m_eStatus))
        {
            return false;
        }
        if (oFilter.m_eRead == LibraryRead::Any)
        {
            return true;
        }
        const auto oSavedRead = oItem.data(nLibraryLastReadRole);
        if (oFilter.m_eRead == LibraryRead::Unread)
        {
            return !oSavedRead.isValid();
        }
        const auto oLastRead = oSavedRead.toDateTime();
        const int nDays = oFilter.m_eRead == LibraryRead::Week ? 7 : 30;
        return oLastRead.isValid() && oLastRead >= oNow.addDays(-nDays);
    }

    int ClientWindow::visibleLibraryBookCount() const
    {
        if (!libraryFilter().count())
        {
            return m_pCards->count();
        }
        int nVisible = 0;
        for (int nRow = 0; nRow < m_pCards->count(); ++nRow)
        {
            nVisible += !m_pCards->item(nRow)->isHidden();
        }
        return nVisible;
    }

    void ClientWindow::applyLibraryFilters(bool bScrollToTop)
    {
        if (bScrollToTop)
        {
            QScroller::scroller(m_pCards->viewport())->stop();
        }
        const auto oNow = QDateTime::currentDateTime();
        const bool bUpdates = m_pCards->updatesEnabled();
        m_pCards->setUpdatesEnabled(false);
        for (int nRow = 0; nRow < m_pCards->count(); ++nRow)
        {
            auto* pItem = m_pCards->item(nRow);
            pItem->setHidden(!matchesLibraryFilter(*pItem, oNow));
        }
        if (auto* pCurrent = m_pCards->currentItem(); pCurrent && pCurrent->isHidden())
        {
            m_pCards->setCurrentRow(-1);
        }
        m_pCards->doItemsLayout();
        m_pCards->horizontalScrollBar()->setValue(0);
        if (bScrollToTop)
        {
            m_pCards->scrollToTop();
        }
        m_pCards->setUpdatesEnabled(bUpdates);
        m_pDiscoveryLoadTimer->stop();
        updateLibraryCount();
        updateMobileLibraryLayout();
    }

    void ClientWindow::buildLibraryFilters(QHBoxLayout* pBar, QVBoxLayout* pLibrary)
    {
        m_pLibraryFilterButton = new QPushButton("筛选");
        m_pLibraryFilterButton->setObjectName("libraryFilters");
        m_pLibraryFilterButton->setProperty("controlAction", true);
        m_pLibraryFilterButton->setCursor(Qt::PointingHandCursor);
        m_pLibraryFilterButton->setToolTip("筛选已加载的书目");
        connect(m_pLibraryFilterButton, &QPushButton::clicked, this, &ClientWindow::showLibraryFilters);
        pBar->insertWidget(1, m_pLibraryFilterButton);

        m_pLibraryLoadMore = new QPushButton("加载更多");
        m_pLibraryLoadMore->setObjectName("libraryFilteredLoadMore");
        m_pLibraryLoadMore->setProperty("controlAction", true);
        m_pLibraryLoadMore->setCursor(Qt::PointingHandCursor);
        connect(m_pLibraryLoadMore, &QPushButton::clicked, this, [this]
        {
            loadMoreDiscovery(m_bDiscoveryAppendFailed, true);
        });
        pLibrary->addWidget(m_pLibraryLoadMore, 0, Qt::AlignHCenter);
        m_pLibraryLoadMore->hide();
    }

    void ClientWindow::updateLibraryFilterControls()
    {
        const int nFilters = libraryFilter().count();
        m_pLibraryFilterButton->setText(nFilters ? QString("筛选·%1").arg(nFilters) : QString("筛选"));
        m_pLibraryFilterButton->setEnabled(!m_bLoadingBusy);
        const bool bMore = nFilters > 0 && isDiscoveryFeed() && m_nDiscoveryPage > 0 &&
                           m_nDiscoveryPage < m_nDiscoveryLastPage;
        m_pLibraryLoadMore->setVisible(bMore);
        m_pLibraryLoadMore->setEnabled(bMore && !m_bLoadingBusy && m_nDiscoveryPendingPage == 0);
        m_pLibraryLoadMore->setText(m_nDiscoveryPendingPage > 0 ? "正在加载…"
                                      : m_bDiscoveryAppendFailed ? "重试加载更多" : "加载更多");
    }

    void ClientWindow::buildLibraryFilterForm(QVBoxLayout* pLayout, bool bMobile,
                                              std::function<void(LibraryFilter)> fnApply)
    {
        const auto& oFilter = libraryFilter();
        auto* pGroup = PageControls::settingsGroup(pLayout, "筛选条件", "筛选范围为当前已加载的书目。");
        auto* pAuthor = new QLineEdit(oFilter.m_strAuthor);
        pAuthor->setObjectName("libraryFilterAuthor");
        pAuthor->setPlaceholderText("输入作者名称");
        pAuthor->setClearButtonEnabled(true);
        const bool bHistory = m_nSection == 3 && m_strActiveSearch.isEmpty();
        auto* pStatus = bHistory ? nullptr : new QComboBox;
        auto* pRead = new QComboBox;
        pRead->setObjectName("libraryFilterReadTime");
        pRead->addItems({"不限", "最近 7 天", "最近 30 天"});
        if (!bHistory)
        {
            pRead->addItem("从未阅读");
        }
        pRead->setCurrentIndex(int(oFilter.m_eRead));
        auto fnAddField = [pGroup, bMobile](const QString& strLabel, QWidget* pInput)
        {
            auto* pLabel = PageControls::paragraph(strLabel, "controlLabel");
            pLabel->setBuddy(pInput);
            pInput->setAccessibleName(strLabel);
            pInput->setMinimumHeight(bMobile ? 48 : 38);
            pGroup->addWidget(pLabel);
            pGroup->addWidget(pInput);
        };
        fnAddField("作者", pAuthor);
        if (pStatus)
        {
            pStatus->setObjectName("libraryFilterStatus");
            pStatus->addItems({"全部", "连载中", "已完结", "其他或未知"});
            pStatus->setCurrentIndex(int(oFilter.m_eStatus));
            fnAddField("连载状态", pStatus);
        }
        fnAddField("阅读时间", pRead);

        auto* pActions = new QHBoxLayout;
        auto* pReset = new QPushButton("重置");
        pReset->setObjectName("resetLibraryFilters");
        pReset->setProperty("controlAction", true);
        auto* pApply = new QPushButton("应用筛选");
        pApply->setObjectName("applyLibraryFilters");
        pApply->setProperty("primary", true);
        pActions->addWidget(pReset, 1);
        pActions->addWidget(pApply, 1);
        pLayout->addLayout(pActions);
        pLayout->addStretch();
        connect(pReset, &QPushButton::clicked, pGroup, [pAuthor, pStatus, pRead]
        {
            pAuthor->clear();
            if (pStatus)
            {
                pStatus->setCurrentIndex(0);
            }
            pRead->setCurrentIndex(0);
        });
        auto fnConfirm = [pAuthor, pStatus, pRead, fnApply = std::move(fnApply)]
        {
            fnApply({pAuthor->text().simplified(),
                     pStatus ? LibraryStatus(pStatus->currentIndex()) : LibraryStatus::Any,
                     LibraryRead(pRead->currentIndex())});
        };
        connect(pApply, &QPushButton::clicked, pGroup, fnConfirm);
        connect(pAuthor, &QLineEdit::returnPressed, pGroup, fnConfirm);
    }

    void ClientWindow::showLibraryFilters()
    {
        if (m_bLoadingBusy || m_pPages->currentIndex() != 1)
        {
            return;
        }
        m_pDiscoveryLoadTimer->stop();
        const int nView = libraryFilterIndex();
        auto fnApply = [this, nView](LibraryFilter oFilter)
        {
            m_vLibraryFilters[nView] = std::move(oFilter);
            applyLibraryFilters(true);
        };
        if (mobileMode())
        {
            QVBoxLayout* pLayout;
            auto* pPage = PageControls::scrollPage(pLayout);
            pPage->setObjectName("mobileLibraryFilterPage");
            buildLibraryFilterForm(pLayout, true, [this, fnApply](LibraryFilter oFilter)
            {
                popMobilePage(false);
                fnApply(std::move(oFilter));
            });
            pushMobilePage(pPage, "书目筛选");
            return;
        }
        QDialog oDialog(this);
        oDialog.setWindowTitle("书目筛选");
        oDialog.setMinimumWidth(360);
        auto* pLayout = new QVBoxLayout(&oDialog);
        std::optional<LibraryFilter> oSelected;
        buildLibraryFilterForm(pLayout, false, [&oDialog, &oSelected](LibraryFilter oFilter)
        {
            oSelected = std::move(oFilter);
            oDialog.accept();
        });
        applyTheme(&oDialog, m_eTheme);
        if (oDialog.exec() == QDialog::Accepted && oSelected)
        {
            fnApply(std::move(*oSelected));
        }
    }
} // namespace Wenku8::Reader
