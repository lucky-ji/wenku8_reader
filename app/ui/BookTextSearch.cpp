// SPDX-License-Identifier: LicenseRef-MITNC-1.0
#include "ClientWindow.h"
#include "AnimatedStack.h"
#include "PageControls.h"
#include <QFutureWatcher>
#include <QGuiApplication>
#include <QHash>
#include <QInputMethod>
#include <QLineEdit>
#include <QListWidget>
#include <QTimer>
#include <QtConcurrentRun>
#include <atomic>
#include <memory>

namespace Wenku8::Reader
{
    using namespace PageControls;

    namespace
    {
        constexpr int nBookSearchResultLimit = 200;
        constexpr int nBookSearchChapterLimit = 4 * 1024 * 1024;

        struct BookSearchMatch
        {
            int m_nChapter = 0, m_nId = 0, m_nOffset = 0;
            QString m_strTitle, m_strContext;
        };

        struct BookSearchResult
        {
            QVector<BookSearchMatch> m_vMatches;
            qint64 m_nMatchCount = 0;
        };

        struct BookSearchProgress
        {
            std::atomic_bool m_bCancelled{false};
            std::atomic_int m_nScanned{0};
        };

        QString matchContext(const QString& strText, int nOffset, int nLength)
        {
            int nStart = qMax(0, nOffset - 18);
            int nEnd = qMin(strText.size(), nOffset + qMin(nLength, 34) + 18);
            if (nStart > 0 && strText[nStart].isLowSurrogate())
            {
                --nStart;
            }
            if (nEnd < strText.size() && strText[nEnd].isLowSurrogate())
            {
                ++nEnd;
            }
            QString strContext = strText.mid(nStart, nEnd - nStart);
            strContext.replace(QChar::ObjectReplacementCharacter, ' ');
            return (nStart > 0 ? QStringLiteral("…") : QString()) + strContext.simplified() +
                   (nEnd < strText.size() ? QStringLiteral("…") : QString());
        }

        BookSearchResult scanBook(const QString& strDirectory, const QString& strOrigin,
                                  int nBook, const QVector<Chapter>& vChapters,
                                  const QString& strQuery, BookSearchProgress& oProgress)
        {
            BookSearchResult oResult;
            try
            {
                auto pStore = openStore(strDirectory, strOrigin);
                QHash<int, int> vIndices;
                vIndices.reserve(vChapters.size());
                for (int nIndex = 0; nIndex < vChapters.size(); ++nIndex)
                {
                    vIndices.insert(vChapters[nIndex].m_nId, nIndex);
                }
                DownloadContentVisitor oVisitor;
                oVisitor.m_fnChapter = [&](int nId, const std::string& strBytes)
                {
                    if (oProgress.m_bCancelled.load())
                    {
                        throw Error(ErrorCode::Cancelled, "Book text search cancelled");
                    }
                    const auto oIndex = vIndices.constFind(nId);
                    if (oIndex == vIndices.cend() || strBytes.size() > nBookSearchChapterLimit)
                    {
                        return;
                    }
                    const int nChapter = oIndex.value();
                    const QString strTitle = QString::fromUtf8(vChapters[nChapter].m_strTitle.c_str());
                    const QString strChapter = QString::fromUtf8(strBytes.data(), int(strBytes.size()));
                    LocalDocument oDocument;
                    // Use the same HTML as the reader. Its line-to-block conversion preserves
                    // UTF-16 offsets and toPlainText() normalizes both separators to \n.
                    oDocument.setHtml(formatChapter(strTitle, strChapter).m_strHtml);
                    const QString strText = oDocument.toPlainText();
                    for (int nOffset = strText.indexOf(strQuery, 0, Qt::CaseInsensitive);
                         nOffset >= 0;
                         nOffset = strText.indexOf(strQuery, nOffset + strQuery.size(),
                                                   Qt::CaseInsensitive))
                    {
                        if (oProgress.m_bCancelled.load())
                        {
                            throw Error(ErrorCode::Cancelled, "Book text search cancelled");
                        }
                        if (oResult.m_vMatches.size() < nBookSearchResultLimit)
                        {
                            oResult.m_vMatches.append({nChapter, nId, nOffset, strTitle,
                                                       matchContext(strText, nOffset, strQuery.size())});
                        }
                        ++oResult.m_nMatchCount;
                    }
                    ++oProgress.m_nScanned;
                };
                pStore->visitContent(nBook, oVisitor);
            }
            catch (const std::exception&)
            {
                // Keep any validated results. The scanned/total count exposes incomplete scans.
            }
            return oResult;
        }
    } // namespace

    void ClientWindow::showBookTextSearch()
    {
        if (!canReadBook() || m_bLoadingBusy || m_bRestoring || m_nChapter < 0 ||
            m_nChapter >= m_vFlat.size() ||
            (m_pPages->currentIndex() != 3 && !m_vMobileHistory.contains(3)))
        {
            return;
        }
        const bool bMobile = mobileMode();
        if (!bMobile && revealDesktopReaderPanel("全书查找"))
        {
            return;
        }

        auto* pPage = new QWidget;
        pPage->setObjectName("readerBookSearchPage");
        auto* pLayout = new QVBoxLayout(pPage);
        pLayout->setContentsMargins(12, 12, 12, 12);
        pLayout->setSpacing(8);
        if (!bMobile)
        {
            auto* pChapterSearch = action("章内查找", "readerBookSearchChapter", Icon::Left);
            pChapterSearch->setProperty("controlAction", true);
            pLayout->addWidget(pChapterSearch);
            connect(pChapterSearch, &QPushButton::clicked, this, &ClientWindow::showReaderSearch);
        }

        if (!m_bLocalBook)
        {
            pLayout->addWidget(paragraph("下载缓存后重新打开本书，即可查找全书。"));
            pLayout->addStretch(1);
        }
        else
        {
            const int nBook = m_oBook.m_nId;
            const auto vChapters = m_vFlat;
            const int nTotalChapters = vChapters.size();
            const QString strScope = QString("搜索范围 · 本书的下载缓存（%1 章）").arg(nTotalChapters);
            auto* pInput = new QLineEdit;
            pInput->setObjectName("readerBookSearchInput");
            pInput->setAccessibleName("全书查找关键词");
            pInput->setPlaceholderText("输入要查找的文字");
            pInput->setClearButtonEnabled(true);
            pInput->setMaxLength(128);
            pInput->setMinimumHeight(bMobile ? 48 : 38);
            pLayout->addWidget(pInput);

            auto* pActions = new QHBoxLayout;
            auto* pSearch = action("查找", "readerBookSearchStart", Icon::Search);
            pSearch->setProperty("mobileRow", false);
            pSearch->setProperty("primary", true);
            pSearch->setEnabled(false);
            pActions->addWidget(pSearch, 1);
            auto* pCancel = new QPushButton("停止");
            pCancel->setObjectName("readerBookSearchCancel");
            pCancel->setMinimumHeight(pSearch->minimumHeight());
            pCancel->setProperty("controlAction", true);
            pCancel->hide();
            pActions->addWidget(pCancel);
            pLayout->addLayout(pActions);

            auto* pStatus = paragraph(strScope);
            pStatus->setObjectName("readerBookSearchStatus");
            pLayout->addWidget(pStatus);
            auto* pResults = new QListWidget;
            pResults->setObjectName("readerBookSearchResults");
            pResults->setAccessibleName("全书查找结果");
            pResults->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
            pResults->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
            pResults->setWordWrap(true);
            pResults->setUniformItemSizes(true);
            pLayout->addWidget(pResults, 1);

            const auto pProgress = std::make_shared<BookSearchProgress>();
            auto* pWatcher = new QFutureWatcher<BookSearchResult>(pPage);
            auto* pProgressTimer = new QTimer(pPage);
            pProgressTimer->setInterval(160);
            connect(pPage, &QObject::destroyed, [pProgress]
            {
                pProgress->m_bCancelled.store(true);
            });
            connect(pProgressTimer, &QTimer::timeout, pPage, [pProgress, pStatus, nTotalChapters]
            {
                if (!pProgress->m_bCancelled.load())
                {
                    pStatus->setText(QString("正在查找 · 已扫描 %1 / %2 章")
                                         .arg(pProgress->m_nScanned.load()).arg(nTotalChapters));
                }
            });
            auto fnCancel = [pCancel, pStatus, pProgress]
            {
                pProgress->m_bCancelled.store(true);
                pCancel->setEnabled(false);
                pStatus->setText("正在停止查找…");
            };
            connect(pCancel, &QPushButton::clicked, pPage, fnCancel);
            connect(pInput, &QLineEdit::textChanged, pPage,
                    [pInput, pSearch, pResults, pStatus, pProgressTimer, fnCancel, strScope]
            {
                pResults->clear();
                if (pProgressTimer->isActive())
                {
                    fnCancel();
                }
                else
                {
                    pSearch->setEnabled(!pInput->text().trimmed().isEmpty());
                    pStatus->setText(strScope);
                }
            });
            const auto strDirectory = m_strDirectory;
            const auto strOrigin = m_strOrigin;
            auto fnStart = [pInput, pSearch, pCancel, pStatus, pResults, pWatcher, pProgress,
                            pProgressTimer, strDirectory, strOrigin, nBook, vChapters, nTotalChapters]
            {
                const QString strQuery = pInput->text().trimmed();
                if (strQuery.isEmpty() || pProgressTimer->isActive())
                {
                    return;
                }
                QGuiApplication::inputMethod()->hide();
                pSearch->setEnabled(false);
                pCancel->setEnabled(true);
                pCancel->show();
                pResults->clear();
                pStatus->setText(QString("正在查找 · 已扫描 0 / %1 章").arg(nTotalChapters));
                pProgress->m_nScanned.store(0);
                pProgress->m_bCancelled.store(false);
                pProgressTimer->start();
                pWatcher->setFuture(QtConcurrent::run(
                    [strDirectory, strOrigin, nBook, vChapters, strQuery, pProgress]
                    {
                        return scanBook(strDirectory, strOrigin, nBook, vChapters, strQuery, *pProgress);
                    }));
            };
            connect(pSearch, &QPushButton::clicked, pPage, fnStart);
            connect(pInput, &QLineEdit::returnPressed, pPage, fnStart);
            connect(pWatcher, &QFutureWatcher<BookSearchResult>::finished, pPage,
                    [pInput, pSearch, pCancel, pStatus, pResults, pWatcher, pProgress,
                     pProgressTimer, nTotalChapters, bMobile]
            {
                pProgressTimer->stop();
                pCancel->hide();
                pSearch->setEnabled(!pInput->text().trimmed().isEmpty());
                if (pProgress->m_bCancelled.load())
                {
                    pStatus->setText("查找已停止。");
                    return;
                }
                const auto oResult = pWatcher->result();
                const int nScanned = pProgress->m_nScanned.load();
                QString strStatus = QString("已扫描 %1 / %2 章").arg(nScanned).arg(nTotalChapters);
                if (nScanned == 0)
                {
                    pStatus->setText(strStatus + " · 暂无可读缓存，请重新下载缓存。");
                    return;
                }
                if (nScanned < nTotalChapters)
                {
                    strStatus += " · 缓存扫描不完整";
                }
                strStatus += oResult.m_nMatchCount == 0 ? QStringLiteral(" · 没有匹配")
                                                       : QString(" · 找到 %1 处").arg(oResult.m_nMatchCount);
                if (oResult.m_nMatchCount > oResult.m_vMatches.size())
                {
                    strStatus += QString("，显示前 %1 处").arg(oResult.m_vMatches.size());
                }
                pStatus->setText(strStatus);
                pResults->setUpdatesEnabled(false);
                for (const auto& oMatch : oResult.m_vMatches)
                {
                    auto* pItem = new QListWidgetItem(oMatch.m_strTitle + '\n' + oMatch.m_strContext, pResults);
                    pItem->setSizeHint(QSize(1, bMobile ? 88 : 76));
                    pItem->setData(Qt::UserRole, oMatch.m_nChapter);
                    pItem->setData(Qt::UserRole + 1, oMatch.m_nId);
                    pItem->setData(Qt::UserRole + 2, oMatch.m_nOffset);
                }
                pResults->setUpdatesEnabled(true);
            });

            auto fnOpen = [this, pPage, nBook, bMobile](QListWidgetItem* pItem)
            {
                if (!pItem || m_oBook.m_nId != nBook || !m_bLocalBook ||
                    (bMobile ? m_pPages->currentWidget() != pPage
                             : !pPage->isVisible() || m_pPages->currentIndex() != 3))
                {
                    return;
                }
                const int nIndex = pItem->data(Qt::UserRole).toInt();
                if (nIndex >= 0 && nIndex < m_vFlat.size() &&
                    m_vFlat[nIndex].m_nId == pItem->data(Qt::UserRole + 1).toInt())
                {
                    jumpToReaderPosition(nIndex, pItem->data(Qt::UserRole + 2).toInt());
                }
            };
            connect(pResults, &QListWidget::itemClicked, pPage, fnOpen);
            connect(pResults, &QListWidget::itemActivated, pPage, fnOpen);
            (new TouchScroll(pResults, [pResults, fnOpen](QPoint oPt)
            {
                fnOpen(pResults->itemAt(oPt));
            }))->setEnabled(bMobile);
        }

        if (bMobile)
        {
            pushMobilePage(pPage, "全书查找");
        }
        else
        {
            showReaderPanel(pPage, "全书查找");
        }
    }
} // namespace Wenku8::Reader
