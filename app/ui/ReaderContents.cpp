// SPDX-License-Identifier: LicenseRef-MITNC-1.0
#include "ClientWindow.h"
#include "AnimatedStack.h"
#include "Icons.h"
#include "TouchScroll.h"
#include <QButtonGroup>
#include <QFont>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputMethod>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPushButton>
#include <QScroller>
#include <QTimer>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>

namespace Wenku8::Reader
{
    namespace
    {
        class ContentsHeading final : public QLabel
        {
          public:
            using QLabel::QLabel;

          protected:
            void paintEvent(QPaintEvent*) override
            {
                const auto oRect = contentsRect();
                QPainter oPainter(this);
                oPainter.setPen(palette().color(foregroundRole()));
                oPainter.setFont(font());
                oPainter.drawText(oRect, Qt::AlignVCenter | Qt::AlignLeft,
                                  fontMetrics().elidedText(text(), Qt::ElideRight, oRect.width()));
            }
        };

        class ContentsControls final : public QWidget
        {
          public:
            ContentsControls(QHBoxLayout* pSearchRow, QHBoxLayout* pScopeRow, QWidget* pParent)
                : QWidget(pParent), m_pRows(new QBoxLayout(QBoxLayout::TopToBottom, this))
            {
                setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Maximum);
                m_pRows->setContentsMargins(0, 0, 0, 0);
                m_pRows->setSpacing(8);
                m_pRows->addLayout(pSearchRow, 2);
                m_pRows->addLayout(pScopeRow, 1);
            }

          protected:
            void resizeEvent(QResizeEvent* pEvent) override
            {
                QWidget::resizeEvent(pEvent);
                const auto eDirection =
                    width() >= 520 ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom;
                if (m_pRows->direction() != eDirection)
                {
                    m_pRows->setDirection(eDirection);
                    updateGeometry();
                }
            }

          private:
            QBoxLayout* m_pRows;
        };
    } // namespace

    void ClientWindow::applyReaderContentsTheme(QTreeWidget* pTree)
    {
        const auto oColors = colors(m_eTheme);
        for (int nVolume = 0; nVolume < pTree->topLevelItemCount(); ++nVolume)
        {
            auto* pVolume = pTree->topLevelItem(nVolume);
            pVolume->setBackground(0, oColors.m_oSection);
            pVolume->setForeground(0, pVolume->data(0, Qt::UserRole + 1).toBool()
                                          ? oColors.m_oSelectionText : oColors.m_oText);
            for (int nChapter = 0; nChapter < pVolume->childCount(); ++nChapter)
            {
                auto* pChapter = pVolume->child(nChapter);
                if (!pChapter->data(0, Qt::UserRole + 1).toBool())
                {
                    continue;
                }
                pChapter->setBackground(0, oColors.m_oSelection);
                pChapter->setForeground(0, oColors.m_oSelectionText);
                if (pChapter->data(0, Qt::AccessibleDescriptionRole).isValid())
                {
                    pChapter->setIcon(0, makeIcon(Icon::Book, oColors.m_oSelectionText,
                                                  oColors.m_oDisabled, oColors.m_oSelectionText));
                }
            }
        }
    }

    void ClientWindow::showReaderContents()
    {
        if (!canReadBook() || m_bLoadingBusy || m_pPages->currentIndex() != 3 || m_vFlat.isEmpty())
        {
            return;
        }

        const int nBook = m_oBook.m_nId;
        const int nCurrentChapter = m_nChapter;
        const bool bHasCurrentChapter = nCurrentChapter >= 0 && nCurrentChapter < m_vFlat.size();
        const bool bMobile = mobileMode();
        if (!bMobile && revealDesktopReaderPanel("目录"))
        {
            return;
        }
        auto* pPage = new QWidget;
        pPage->setObjectName("readerContentsPage");
        pPage->setProperty("readerContents", true);
        auto* pLayout = new QVBoxLayout(pPage);
        pLayout->setContentsMargins(bMobile ? 12 : 4, bMobile ? 12 : 4, bMobile ? 12 : 4,
                                    bMobile ? 12 : 4);
        pLayout->setSpacing(bMobile ? 8 : 10);

        auto* pHeadingLayout = pLayout;
        if (bMobile)
        {
            auto* pHeading = new QWidget(pPage);
            pHeading->setObjectName("controlGroup");
            pHeadingLayout = new QVBoxLayout(pHeading);
            pHeadingLayout->setContentsMargins(12, 8, 12, 8);
            pHeadingLayout->setSpacing(2);
            pLayout->addWidget(pHeading);
        }
        const auto strBook = QString::fromStdString(m_oBook.m_strTitle);
        auto* pTitle = bMobile ? new ContentsHeading(strBook) : new QLabel(strBook);
        pTitle->setObjectName(bMobile ? "settingsSectionTitle" : "controlLabel");
        pTitle->setTextFormat(Qt::PlainText);
        pTitle->setWordWrap(!bMobile);
        pHeadingLayout->addWidget(pTitle);

        QString strCurrent = "选择章节，继续阅读";
        if (bHasCurrentChapter)
        {
            const auto strChapter = QString::fromStdString(m_vFlat[nCurrentChapter].m_strTitle);
            strCurrent = bMobile ? QString("第 %1 / %2 章 · %3")
                                       .arg(nCurrentChapter + 1)
                                       .arg(m_vFlat.size())
                                       .arg(strChapter)
                                 : "正在阅读 · " + strChapter;
        }
        auto* pCurrent = bMobile ? new ContentsHeading(strCurrent) : new QLabel(strCurrent);
        pCurrent->setObjectName("muted");
        pCurrent->setTextFormat(Qt::PlainText);
        pCurrent->setWordWrap(!bMobile);
        pHeadingLayout->addWidget(pCurrent);
        if (bMobile)
        {
            pTitle->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
            pTitle->setToolTip(strBook.toHtmlEscaped());
            pCurrent->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
            pCurrent->setAccessibleName(strCurrent);
        }

        auto* pSearchRow = new QHBoxLayout;
        pSearchRow->setSpacing(8);
        auto* pSearch = new QLineEdit;
        pSearch->setObjectName("readerContentsSearch");
        pSearch->setAccessibleName("筛选章节目录");
        pSearch->setPlaceholderText("搜索章节或卷名");
        if (!bMobile)
        {
            pSearch->setToolTip("按 Enter 打开第一项匹配章节");
        }
        pSearch->setClearButtonEnabled(true);
        pSearch->setMinimumHeight(bMobile ? 48 : 40);
        pSearchRow->addWidget(pSearch, 1);
        auto* pLocate = new QPushButton("当前章");
        pLocate->setObjectName("readerContentsLocate");
        pLocate->setMinimumHeight(bMobile ? 48 : 40);
        pLocate->setCursor(Qt::PointingHandCursor);
        pLocate->setProperty("textAction", true);
        if (!bMobile)
        {
            setButtonIcon(pLocate, Icon::List);
        }
        pSearchRow->addWidget(pLocate);

        auto* pCount = new QLabel(QString("共 %1 章").arg(m_vFlat.size()));
        pCount->setObjectName("muted");
        pCount->setWordWrap(true);
        auto* pScopeRow = new QHBoxLayout;
        pScopeRow->setSpacing(6);
        QPushButton* pAll = nullptr;
        QPushButton* pThisVolume = nullptr;
        if (bMobile && bHasCurrentChapter && m_pToc->topLevelItemCount() > 1)
        {
            auto* pScopes = new QButtonGroup(pPage);
            pAll = new QPushButton("全部");
            pAll->setObjectName("readerContentsAll");
            pAll->setAccessibleName("全部章节");
            pThisVolume = new QPushButton("本卷");
            pThisVolume->setObjectName("readerContentsVolume");
            for (auto* pChoice : {pAll, pThisVolume})
            {
                pChoice->setCheckable(true);
                pChoice->setMinimumSize(64, 48);
                pChoice->setProperty("settingsChoice", true);
                pChoice->setCursor(Qt::PointingHandCursor);
                pScopes->addButton(pChoice);
                pScopeRow->addWidget(pChoice);
            }
            pAll->setChecked(true);
            pCount->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        }
        pScopeRow->addWidget(pCount, 1);
        if (pAll)
        {
            pLayout->addWidget(new ContentsControls(pSearchRow, pScopeRow, pPage));
        }
        else
        {
            pLayout->addLayout(pSearchRow);
            pLayout->addLayout(pScopeRow);
        }

        auto* pTree = new QTreeWidget;
        pTree->setObjectName("readerContentsTree");
        pTree->setAccessibleName("小说章节目录");
        pTree->setHeaderHidden(true);
        pTree->setColumnCount(1);
        pTree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
        pTree->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        pTree->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
        pTree->setSelectionMode(QAbstractItemView::SingleSelection);
        pTree->setMouseTracking(true);
        pTree->setIndentation(bMobile ? 16 : 24);
        pTree->setUniformRowHeights(true);
        pTree->setExpandsOnDoubleClick(false);
        pLayout->addWidget(pTree, 1);

        QWidget* pEmpty = nullptr;
        QLabel* pEmptyMessage = nullptr;
        QPushButton* pClearSearch = nullptr;
        if (bMobile)
        {
            pEmpty = new QWidget(pPage);
            pEmpty->setObjectName("readerContentsEmpty");
            auto* pEmptyLayout = new QVBoxLayout(pEmpty);
            pEmptyLayout->setContentsMargins(8, 0, 8, 0);
            pEmptyLayout->setSpacing(6);
            pEmptyLayout->addStretch(1);
            pEmptyMessage = new QLabel("没有匹配的章节", pEmpty);
            pEmptyMessage->setObjectName("controlLabel");
            pEmptyMessage->setAlignment(Qt::AlignCenter);
            pEmptyMessage->setWordWrap(true);
            pEmptyLayout->addWidget(pEmptyMessage);
            pClearSearch = new QPushButton("清除搜索", pEmpty);
            pClearSearch->setObjectName("readerContentsClearSearch");
            pClearSearch->setMinimumHeight(48);
            pClearSearch->setProperty("controlAction", true);
            pClearSearch->setCursor(Qt::PointingHandCursor);
            pEmptyLayout->addWidget(pClearSearch, 0, Qt::AlignHCenter);
            pEmptyLayout->addStretch(1);
            pEmpty->hide();
            pLayout->addWidget(pEmpty, 1);
        }

        QTreeWidgetItem* pCurrentItem = nullptr;
        for (int nVolume = 0; nVolume < m_pToc->topLevelItemCount(); ++nVolume)
        {
            const auto* pSourceVolume = m_pToc->topLevelItem(nVolume);
            auto* pVolume = new QTreeWidgetItem(pTree, {pSourceVolume->text(0)});
            pVolume->setFlags(Qt::ItemIsEnabled);
            pVolume->setSizeHint(0, QSize(0, bMobile ? 48 : 40));
            QFont oStVolumeFont = pTree->font();
            oStVolumeFont.setBold(true);
            pVolume->setFont(0, oStVolumeFont);
            for (int nChild = 0; nChild < pSourceVolume->childCount(); ++nChild)
            {
                const auto* pSourceChapter = pSourceVolume->child(nChild);
                const QVariant oVIndex = pSourceChapter->data(0, Qt::UserRole);
                const int nIndex = oVIndex.toInt();
                if (!oVIndex.isValid() || nIndex < 0 || nIndex >= m_vFlat.size())
                {
                    continue;
                }
                auto* pChapter = new QTreeWidgetItem(
                    pVolume, {QString::fromUtf8(m_vFlat[nIndex].m_strTitle.c_str())});
                pChapter->setData(0, Qt::UserRole, nIndex);
                pChapter->setSizeHint(0, QSize(0, bMobile ? 48 : 40));
                if (nIndex == nCurrentChapter)
                {
                    pCurrentItem = pChapter;
                    pChapter->setData(0, Qt::UserRole + 1, true);
                    QFont oStChapterFont = pTree->font();
                    oStChapterFont.setBold(true);
                    pChapter->setFont(0, oStChapterFont);
                    pChapter->setToolTip(0, "当前阅读章节");
                    if (bMobile)
                    {
                        pChapter->setData(0, Qt::AccessibleDescriptionRole, "当前阅读章节");
                    }
                }
            }
            pVolume->setExpanded(true);
        }
        auto* pCurrentVolume = pCurrentItem ? pCurrentItem->parent() : nullptr;
        if (bMobile && pCurrentVolume)
        {
            pCurrentVolume->setData(0, Qt::UserRole + 1, true);
            pCurrentVolume->setData(0, Qt::AccessibleDescriptionRole, "当前阅读卷");
            const auto strVolume = pCurrentVolume->text(0);
            pCurrent->setAccessibleDescription(strVolume);
            if (pThisVolume)
            {
                pThisVolume->setAccessibleName("本卷");
                pThisVolume->setAccessibleDescription(strVolume);
            }
        }
        applyReaderContentsTheme(pTree);
        if (pThisVolume && !pCurrentVolume)
        {
            pAll->hide();
            pThisVolume->hide();
        }

        auto fnActivate = [this, pPage, nBook, bMobile](QTreeWidgetItem* pItem)
        {
            // A mouse double click or an accessibility activation may follow the
            // first click. Once the page has been popped, it cannot switch twice.
            if (!pItem ||
                (bMobile ? m_pPages->currentWidget() != pPage
                         : m_pPages->currentIndex() != 3 || !pPage->isVisible()) ||
                m_bLoadingBusy || m_oBook.m_nId != nBook)
            {
                return;
            }
            const QVariant oVIndex = pItem->data(0, Qt::UserRole);
            if (!oVIndex.isValid())
            {
                pItem->setExpanded(!pItem->isExpanded());
                return;
            }
            const int nIndex = oVIndex.toInt();
            if (nIndex < 0 || nIndex >= m_vFlat.size())
            {
                return;
            }
            if (nIndex != m_nChapter)
            {
                jumpToReaderPosition(nIndex, 0);
            }
            else if (bMobile)
            {
                popMobilePage();
            }
        };
        connect(pTree, &QTreeWidget::itemClicked, pPage,
                [fnActivate](QTreeWidgetItem* pItem, int)
                {
                    fnActivate(pItem);
                });
        connect(pTree, &QTreeWidget::itemActivated, pPage,
                [fnActivate, bMobile](QTreeWidgetItem* pItem, int)
                {
                    if (bMobile || (pItem && pItem->data(0, Qt::UserRole).isValid()))
                    {
                        fnActivate(pItem);
                    }
                });
        auto* pTouch = new TouchScroll(pTree,
                                       [pTree, fnActivate](QPoint oPtPosition)
                                       {
                                           if (auto* pItem = pTree->itemAt(oPtPosition))
                                           {
                                               if (pItem->data(0, Qt::UserRole).isValid())
                                               {
                                                   pTree->setCurrentItem(pItem);
                                               }
                                               fnActivate(pItem);
                                           }
                                       });
        pTouch->setEnabled(bMobile);

        auto fnApplyFilter =
            [pTree, pCount, pSearch, pThisVolume, pCurrentVolume, pEmpty, pEmptyMessage, bMobile]
        {
            const QString strQuery = pSearch->text().trimmed();
            const bool bSearch = !strQuery.isEmpty();
            const bool bWasSearching = pTree->property("contentsFiltering").toBool();
            const bool bThisVolumeOnly = pThisVolume && pThisVolume->isChecked();
            constexpr int nExpandedBeforeSearchRole = Qt::UserRole + 2;
            if (bMobile)
            {
                QScroller::scroller(pTree->viewport())->stop();
                pSearch->setPlaceholderText(bThisVolumeOnly ? "筛选本卷章节" : "搜索章节或卷名");
            }
            int nMatches = 0;
            const bool bUpdates = pTree->updatesEnabled();
            pTree->setUpdatesEnabled(false);
            for (int nVolume = 0; nVolume < pTree->topLevelItemCount(); ++nVolume)
            {
                auto* pVolume = pTree->topLevelItem(nVolume);
                const bool bInScope = !bThisVolumeOnly || pVolume == pCurrentVolume;
                const bool bVolumeMatches =
                    pVolume->text(0).contains(strQuery, Qt::CaseInsensitive);
                bool bAnyVisible = false;
                if (bMobile && bSearch && !bWasSearching)
                {
                    pVolume->setData(0, nExpandedBeforeSearchRole, pVolume->isExpanded());
                }
                for (int nChild = 0; nChild < pVolume->childCount(); ++nChild)
                {
                    auto* pChapter = pVolume->child(nChild);
                    const bool bMatches =
                        bInScope && (bVolumeMatches ||
                                     pChapter->text(0).contains(strQuery, Qt::CaseInsensitive));
                    pChapter->setHidden(!bMatches);
                    if (bMatches)
                    {
                        ++nMatches;
                    }
                    bAnyVisible = bAnyVisible || bMatches;
                }
                pVolume->setHidden(!bAnyVisible);
                if (bSearch)
                {
                    pVolume->setExpanded(true);
                }
                else if (bMobile && bWasSearching)
                {
                    pVolume->setExpanded(pVolume->data(0, nExpandedBeforeSearchRole).toBool());
                }
            }
            pTree->setProperty("contentsFiltering", bSearch);
            pTree->setUpdatesEnabled(bUpdates);
            if (pEmpty)
            {
                const bool bEmpty = bSearch && nMatches == 0;
                pTree->setVisible(!bEmpty);
                pEmpty->setVisible(bEmpty);
                pEmptyMessage->setText(bThisVolumeOnly ? "本卷没有匹配的章节" : "没有匹配的章节");
            }
            pCount->setText(
                !bSearch        ? QString(bThisVolumeOnly ? "本卷 %1 章" : "共 %1 章").arg(nMatches)
                : bMobile       ? QString("%1 个结果").arg(nMatches)
                : nMatches == 0 ? QString("没有匹配的章节，试试其他关键词")
                                : QString("找到 %1 个章节 · Enter 打开第一项").arg(nMatches));
        };
        connect(pSearch, &QLineEdit::textChanged, pPage, fnApplyFilter);
        if (pThisVolume)
        {
            connect(pAll, &QPushButton::clicked, pPage, fnApplyFilter);
            connect(pThisVolume, &QPushButton::clicked, pPage,
                    [fnApplyFilter, pCurrentVolume]
                    {
                        fnApplyFilter();
                        if (pCurrentVolume && !pCurrentVolume->isHidden())
                        {
                            pCurrentVolume->setExpanded(true);
                        }
                    });
        }
        if (pClearSearch)
        {
            connect(pClearSearch, &QPushButton::clicked, pPage,
                    [pSearch]
                    {
                        pSearch->clear();
                        pSearch->clearFocus();
                        QGuiApplication::inputMethod()->hide();
                    });
        }
        if (!bMobile)
        {
            connect(pSearch, &QLineEdit::returnPressed, pPage,
                    [pTree, pSearch, fnActivate]
                    {
                        if (pSearch->text().trimmed().isEmpty())
                        {
                            return;
                        }
                        QTreeWidgetItemIterator oItem(pTree,
                                                      QTreeWidgetItemIterator::NotHidden |
                                                          QTreeWidgetItemIterator::NoChildren);
                        while (*oItem && !(*oItem)->data(0, Qt::UserRole).isValid())
                        {
                            ++oItem;
                        }
                        if (*oItem)
                        {
                            fnActivate(*oItem);
                        }
                    });
        }
        auto fnLocate = [pTree, pSearch, pCurrentItem, bMobile]
        {
            if (!pCurrentItem)
            {
                return;
            }
            pSearch->clear();
            if (bMobile)
            {
                QScroller::scroller(pTree->viewport())->stop();
                pSearch->clearFocus();
                QGuiApplication::inputMethod()->hide();
            }
            if (pCurrentItem->parent())
            {
                pCurrentItem->parent()->setExpanded(true);
            }
            pTree->setCurrentItem(pCurrentItem);
            pTree->scrollToItem(pCurrentItem, QAbstractItemView::PositionAtCenter);
        };
        pLocate->setEnabled(pCurrentItem != nullptr);
        connect(pLocate, &QPushButton::clicked, pPage, fnLocate);

        if (bMobile)
        {
            pushMobilePage(pPage, "目录");
        }
        else
        {
            showReaderPanel(pPage, "目录");
        }
        QTimer::singleShot(0, pPage, fnLocate);
    }
} // namespace Wenku8::Reader
