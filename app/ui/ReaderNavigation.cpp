// SPDX-License-Identifier: LicenseRef-MITNC-1.0
#include "ClientWindow.h"
#include "AnimatedStack.h"
#include "TouchScroll.h"
#include "AndroidKeys.h"
#include "ReadAloudController.h"
#include <QPushButton>
#include <QLabel>
#include <QSlider>
#include <QSignalBlocker>
#include <QGuiApplication>
#include <limits>
namespace Wenku8::Reader
{
    void ClientWindow::setReadingMode(ReadingMode eMode)
    {
        m_pReader->setReadingMode(eMode);
        m_pReaderTouch->setPageGestures(eMode == ReadingMode::Paged,
                                        [this](int nDirection)
                                        {
                                            turnReaderPage(nDirection);
                                        });
        for (auto pChoice : findChildren<QPushButton*>("readingModeChoice"))
            pChoice->setChecked(pChoice->property("modeIndex").toInt() == int(eMode));
        saveReaderPreferences();
        updateReaderFooter();
    }
    void ClientWindow::saveReaderPreferences()
    {
        m_oSettings.setValue("readingMode", int(m_pReader->readingMode()));
        m_oSettings.setValue("volumePageKeys", m_bVolumePaging);
        m_oSettings.setValue("readerKeepAwake", m_bKeepAwake);
    }
    void ClientWindow::updateReaderFooter()
    {
        updateReaderJumpActions();
        if (m_nChapter < 0)
            return;
        updateReaderProgress();
        const bool bPaged = m_pReader->readingMode() == ReadingMode::Paged;
        m_pChapterLabel->setText(
            bPaged ? QString("章节 %1 / %2  ·  本章 %3 / %4 页")
                         .arg(m_nChapter + 1)
                         .arg(m_vFlat.size())
                         .arg(m_pReader->pageNumber())
                         .arg(m_pReader->pageCount())
                   : QString("章节 %1 / %2").arg(m_nChapter + 1).arg(m_vFlat.size()));
        m_pPrevious->setText(bPaged ? (mobileMode() ? "上页" : "上一页") : "上一章");
        m_pNext->setText(bPaged ? (mobileMode() ? "下页" : "下一页") : "下一章");
        m_pPrevious->setEnabled(m_pRead->isEnabled() &&
                                (m_nChapter > 0 || (bPaged && m_pReader->pageNumber() > 1)));
        m_pNext->setEnabled(m_pRead->isEnabled() &&
                            (m_nChapter + 1 < m_vFlat.size() ||
                             (bPaged && m_pReader->pageNumber() < m_pReader->pageCount())));
    }
    ClientWindow::ReaderPosition ClientWindow::readerPosition() const
    {
        return {m_nChapter, m_pPages->currentIndex() == 3 ? m_pReader->readingPosition()
                                                        : m_nMobileReaderOffset};
    }
    void ClientWindow::updateReaderJumpActions()
    {
        if (!m_pReaderJumpBack || !m_pReaderJumpForward)
        {
            return;
        }
        const bool bCanJump = m_pPages->currentIndex() == 3 && canReadBook() && m_nChapter >= 0 &&
                              !m_bLoadingBusy && !m_bRestoring;
        m_pReaderJumpBack->setEnabled(bCanJump && !m_vReaderBack.isEmpty());
        m_pReaderJumpForward->setEnabled(bCanJump && !m_vReaderForward.isEmpty());
    }
    void ClientWindow::discardPendingReaderJump()
    {
        if (m_oPendingReaderJump)
        {
            m_oPendingReaderJump.reset();
            ++m_nBusinessContext;
            updateNetworkActions();
        }
    }
    void ClientWindow::jumpToReaderPosition(int nChapter, int nOffset)
    {
        if (!canReadBook() || m_bLoadingBusy || m_bRestoring || nChapter < 0 ||
            nChapter >= m_vFlat.size() || m_nChapter < 0 ||
            (m_pPages->currentIndex() != 3 && !m_vMobileHistory.contains(3)))
        {
            return;
        }
        const auto oFrom = readerPosition();
        while (!m_vMobileHistory.isEmpty() && m_pPages->currentIndex() >= 4)
        {
            popMobilePage(false);
        }
        if (m_pPages->currentIndex() == 3)
        {
            applyReaderJump({oFrom, {nChapter, nOffset}, JumpKind::New});
        }
    }
    void ClientWindow::moveReaderHistory(bool bBackward)
    {
        if (m_pPages->currentIndex() != 3 || !canReadBook() || m_nChapter < 0 ||
            m_bLoadingBusy || m_bRestoring)
        {
            return;
        }
        const auto oFrom = readerPosition();
        auto& vSource = bBackward ? m_vReaderBack : m_vReaderForward;
        while (!vSource.isEmpty() && vSource.last() == oFrom)
        {
            vSource.removeLast();
        }
        if (!vSource.isEmpty())
        {
            applyReaderJump({oFrom, vSource.last(), bBackward ? JumpKind::Back : JumpKind::Forward});
        }
        updateReaderJumpActions();
    }
    void ClientWindow::applyReaderJump(const ReaderJump& oJump)
    {
        if (oJump.m_oTarget.m_nChapter != m_nChapter)
        {
            // Preserve the previous anchor if a cross-chapter load fails.
            if (!(readerPosition() == oJump.m_oFrom))
            {
                m_pReader->restorePosition(oJump.m_oFrom.m_nOffset);
            }
            openChapter(oJump.m_oTarget.m_nChapter, oJump);
            return;
        }
        if (m_pReadAloud)
        {
            m_pReadAloud->setFollow(false);
        }
        m_pReader->restorePosition(oJump.m_oTarget.m_nOffset);
        finishReaderJump(oJump.m_oFrom, oJump.m_eKind);
        saveProgress();
    }
    void ClientWindow::finishReaderJump(ReaderPosition oFrom, JumpKind eKind)
    {
        if (eKind == JumpKind::New && oFrom == readerPosition())
        {
            return;
        }
        discardPendingReaderJump();
        auto& vDestination = eKind == JumpKind::Back ? m_vReaderForward : m_vReaderBack;
        switch (eKind)
        {
        case JumpKind::New:
            m_vReaderForward.clear();
            break;
        case JumpKind::Back:
            m_vReaderBack.removeLast();
            break;
        case JumpKind::Forward:
            m_vReaderForward.removeLast();
            break;
        }
        if (vDestination.isEmpty() || !(vDestination.last() == oFrom))
        {
            constexpr int nHistoryLimit = 40;
            if (vDestination.size() >= nHistoryLimit)
            {
                vDestination.removeFirst();
            }
            vDestination.append(oFrom);
        }
        updateReaderJumpActions();
    }
    void ClientWindow::updateReaderProgress()
    {
        if (!m_pReaderProgress || m_pReaderProgress->isSliderDown())
        {
            return;
        }
        const int nProgress = m_pReader->chapterProgress();
        const QSignalBlocker oBlocker(m_pReaderProgress);
        m_pReaderProgress->setValue(nProgress);
        m_pReaderProgress->setEnabled(m_nChapter >= 0 && m_pRead->isEnabled() && !m_bLoadingBusy &&
                                      m_pReader->canSeekProgress());
        updateReaderPositionText(nProgress);
    }
    void ClientWindow::updateReaderPositionText(int nPermille)
    {
        const auto strPercent = QString("%1%").arg(nPermille / 10);
        if (m_pReaderProgressPercent->text() != strPercent)
        {
            m_pReaderProgressPercent->setText(strPercent);
        }
        QString strPosition = "本章";
        if (mobileMode() && m_nChapter >= 0 && m_nChapter < m_vFlat.size())
        {
            const int nPageCount = m_pReader->pageCount();
            if (m_pReader->readingMode() == ReadingMode::Paged && nPageCount > 0)
            {
                const int nPage = m_pReaderProgress->isSliderDown()
                    ? int((qint64(nPermille) * (nPageCount - 1) + 500) / 1000) + 1
                    : m_pReader->pageNumber();
                strPosition = QString("第 %1/%2 页").arg(nPage).arg(nPageCount);
            }
            else
            {
                strPosition = QString("第 %1/%2 章").arg(m_nChapter + 1).arg(m_vFlat.size());
            }
        }
        if (m_pReaderPosition->text() != strPosition)
        {
            m_pReaderPosition->setText(strPosition);
        }
    }
    void ClientWindow::turnReaderPage(int nDirection)
    {
        if (m_bLoadingBusy)
            return;
        if (!canReadBook() || m_pPages->currentIndex() != 3 || m_nChapter < 0 || m_bRestoring ||
            !m_pRead->isEnabled())
            return;
        if (m_pReadAloud)
        {
            m_pReadAloud->setFollow(false);
        }
        if (m_pReader->turnPage(nDirection))
            return;
        int nNext = m_nChapter + (nDirection < 0 ? -1 : 1);
        if (nNext >= 0 && nNext < m_vFlat.size())
        {
            m_nRestoreOffset = nDirection < 0 ? std::numeric_limits<int>::max() : 0;
            openChapter(nNext);
        }
        else
            message(nDirection < 0 ? "已到本书开头。" : "已到本书末尾。");
    }
    void ClientWindow::updateVolumePaging()
    {
        const bool bListening = m_pReadAloud && speechPageActive() &&
                                m_pReadAloud->state() == ReadAloudController::State::Playing;
        setAndroidReadingActive(canReadBook() && (m_pPages->currentIndex() == 3 || bListening) &&
                                    QGuiApplication::applicationState() == Qt::ApplicationActive,
                                m_bKeepAwake || bListening);
        setAndroidVolumePaging(m_bVolumePaging && canReadBook() && !m_bLoadingBusy && !bListening &&
                               m_pPages->currentIndex() == 3 &&
                               QGuiApplication::applicationState() == Qt::ApplicationActive);
    }
} // namespace Wenku8::Reader
