// SPDX-License-Identifier: GPL-2.0-only
#include "ClientWindow.h"
#include "AnimatedStack.h"
#include "ExportDestination.h"
#include "PageControls.h"
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QInputMethod>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPointer>
#include <QStackedWidget>
#include <algorithm>
#include <memory>

namespace Wenku8::Reader
{
    void ClientWindow::showReaderNotes()
    {
        const bool bMobile = mobileMode();
        const int nBook = m_oBook.m_nId;
        if (!canReadBook() || m_bLoadingBusy || m_bRestoring || nBook <= 0 || m_nChapter < 0 ||
            m_nChapter >= m_vFlat.size() || (m_pPages->currentIndex() != 3 &&
                                            !(bMobile && m_vMobileHistory.contains(3))))
        {
            return;
        }
        const auto strBookTitle = QString::fromStdString(m_oBook.m_strTitle);
        auto* pPage = new QWidget;
        pPage->setObjectName("readerNotesPage");
        auto* pLayout = new QVBoxLayout(pPage);
        pLayout->setContentsMargins(4, 8, 4, 8);
        auto* pModes = new QStackedWidget(pPage);
        pLayout->addWidget(pModes);
        auto* pListPage = new QWidget;
        auto* pListLayout = new QVBoxLayout(pListPage);
        pListLayout->setContentsMargins(0, 0, 0, 0);
        pModes->addWidget(pListPage);

        auto fnAction = [bMobile](const QString& strLabel, const char* pName, Icon eIcon)
        {
            auto* pButton = new QPushButton(strLabel);
            pButton->setObjectName(pName);
            pButton->setMinimumHeight(bMobile ? 48 : 38);
            pButton->setCursor(Qt::PointingHandCursor);
            setButtonIcon(pButton, eIcon);
            return pButton;
        };
        auto* pAdd = fnAction("添加笔记", "readerNoteAdd", Icon::Book);
        pAdd->setProperty("primary", true);
        auto* pExport = fnAction("导出笔记", "readerNoteExport", Icon::Download);
        auto* pActions = new QHBoxLayout;
        pActions->addWidget(pAdd, 1);
        pActions->addWidget(pExport, 1);
        pListLayout->addLayout(pActions);
        auto* pEmpty = PageControls::paragraph("还没有笔记。添加笔记时会记住当前阅读位置。");
        pListLayout->addWidget(pEmpty);
        auto* pList = new QListWidget;
        pList->setObjectName("readerNoteItems");
        pList->setAccessibleName("本书阅读笔记");
        pList->setWordWrap(true);
        pList->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
        pList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        pListLayout->addWidget(pList, 1);
        auto* pOpen = fnAction("打开选中笔记", "readerNoteOpen", Icon::Right);
        if (!bMobile)
        {
            pListLayout->addWidget(pOpen);
        }
        else
        {
            pOpen->setParent(pListPage);
            pOpen->hide();
        }
        auto* pFeedback = PageControls::paragraph({}, "settingsHint");
        pListLayout->addWidget(pFeedback);
        pFeedback->hide();

        auto* pEditorPage = new QWidget;
        auto* pEditorLayout = new QVBoxLayout(pEditorPage);
        pEditorLayout->setContentsMargins(0, 0, 0, 0);
        pModes->addWidget(pEditorPage);
        auto* pChapter = PageControls::paragraph({}, "settingsSectionTitle");
        auto* pSnippet = PageControls::paragraph({}, "settingsHint");
        pEditorLayout->addWidget(pChapter);
        pEditorLayout->addWidget(pSnippet);
        auto* pEditor = new QPlainTextEdit;
        pEditor->setObjectName("readerNoteText");
        pEditor->setAccessibleName("笔记内容");
        pEditor->setPlaceholderText("写下读到这里时的想法…");
        pEditorLayout->addWidget(pEditor, 1);
        auto* pHint = PageControls::paragraph({}, "settingsHint");
        pEditorLayout->addWidget(pHint);
        auto* pSave = fnAction("保存笔记", "readerNoteSave", Icon::Book);
        pSave->setProperty("primary", true);
        auto* pCancel = fnAction("返回笔记列表", "readerNoteCancel", Icon::Left);
        auto* pJump = fnAction("跳到原文", "readerNoteJump", Icon::Right);
        auto* pRemove = fnAction("删除笔记", "readerNoteRemove", Icon::Cancel);
        auto* pSavedActions = new QHBoxLayout;
        pSavedActions->addWidget(pJump, 1);
        pSavedActions->addWidget(pRemove, 1);
        auto* pEditorActions = new QHBoxLayout;
        pEditorActions->addWidget(pCancel, 1);
        pEditorActions->addWidget(pSave, 1);
        pEditorLayout->addLayout(pSavedActions);
        pEditorLayout->addLayout(pEditorActions);

        const auto pNotes = std::make_shared<QVector<ReadingNote>>();
        const auto pDraft = std::make_shared<ReadingNote>();
        auto fnReload = [this, pNotes, nBook, pList, pEmpty, pExport, pOpen]
        {
            *pNotes = m_pReadingState->notes(nBook);
            pList->clear();
            for (const auto& oNote : *pNotes)
            {
                auto* pItem = new QListWidgetItem(
                    oNote.m_strChapterTitle + '\n' + oNote.m_strText.simplified().left(112), pList);
                pItem->setSizeHint(QSize(0, 74));
            }
            pList->setVisible(!pNotes->isEmpty());
            pEmpty->setVisible(pNotes->isEmpty());
            pExport->setEnabled(!pNotes->isEmpty() && !pExport->property("exporting").toBool());
            pOpen->setEnabled(false);
        };
        auto fnShowList = [bMobile, pListPage, pModes, pPage, pEditor]
        {
            if (bMobile)
            {
                QGuiApplication::inputMethod()->hide();
            }
            pEditor->clear();
            pPage->setProperty("readerNoteEditing", false);
            pModes->setCurrentWidget(pListPage);
        };
        auto fnEdit = [pModes, pPage, pEditorPage, pDraft, pChapter, pSnippet, pEditor,
                       pJump, pRemove, pHint, pSave](const ReadingNote& oNote)
        {
            *pDraft = oNote;
            const bool bExisting = !oNote.m_strId.isEmpty();
            pChapter->setText(oNote.m_strChapterTitle);
            pSnippet->setText(oNote.m_strSnippet);
            pSnippet->setVisible(!oNote.m_strSnippet.isEmpty());
            pEditor->setPlainText(oNote.m_strText);
            pHint->clear();
            pSave->setEnabled(false);
            pJump->setVisible(bExisting);
            pRemove->setVisible(bExisting);
            pRemove->setText("删除笔记");
            pPage->setProperty("readerNoteEditing", true);
            pModes->setCurrentWidget(pEditorPage);
            if (!bExisting)
            {
                pEditor->setFocus();
            }
        };
        auto fnOpen = [pNotes, pList, pModes, pListPage, fnEdit](QListWidgetItem* pItem)
        {
            const int nIndex = pItem ? pList->row(pItem) : -1;
            if (pModes->currentWidget() == pListPage && nIndex >= 0 && nIndex < pNotes->size())
            {
                fnEdit(pNotes->at(nIndex));
            }
        };
        connect(pList, &QListWidget::currentRowChanged, pPage, [pOpen](int nIndex)
        {
            pOpen->setEnabled(nIndex >= 0);
        });
        connect(pOpen, &QPushButton::clicked, pPage, [pList, fnOpen]
        {
            fnOpen(pList->currentItem());
        });
        connect(pList, &QListWidget::itemActivated, pPage, fnOpen);
        if (bMobile)
        {
            connect(pList, &QListWidget::itemClicked, pPage, fnOpen);
            (new TouchScroll(pList, [pList, fnOpen](QPoint oPosition)
            {
                if (auto* pItem = pList->itemAt(oPosition))
                {
                    fnOpen(pItem);
                }
            }))->setEnabled(true);
        }
        connect(pAdd, &QPushButton::clicked, pPage, [this, nBook, fnEdit]
        {
            const auto oAnchor = readerPosition();
            if (m_oBook.m_nId != nBook || m_bLoadingBusy || m_bRestoring ||
                oAnchor.m_nChapter < 0 || oAnchor.m_nChapter >= m_vFlat.size())
            {
                return;
            }
            const auto& oChapter = m_vFlat[oAnchor.m_nChapter];
            ReadingNote oNote;
            oNote.m_nChapter = oChapter.m_nId;
            oNote.m_nOffset = oAnchor.m_nOffset;
            oNote.m_strChapterTitle = QString::fromStdString(oChapter.m_strTitle);
            oNote.m_strSnippet = m_pReader->readingSnippet(oAnchor.m_nOffset);
            fnEdit(oNote);
        });
        connect(pCancel, &QPushButton::clicked, pPage, fnShowList);
        connect(pEditor, &QPlainTextEdit::textChanged, pPage, [pEditor, pSave, pDraft, pHint, pRemove]
        {
            const auto strText = pEditor->toPlainText().trimmed();
            const bool bTooLong = strText.size() > ReadingNote::nTextLimit;
            pSave->setEnabled(!strText.isEmpty() && !bTooLong && strText != pDraft->m_strText);
            pHint->setText(bTooLong ? QString("笔记最多可保存 %1 个字符。").arg(ReadingNote::nTextLimit)
                                    : QString());
            pRemove->setText("删除笔记");
        });
        connect(pSave, &QPushButton::clicked, pPage, [this, nBook, pDraft, pEditor, pHint, fnReload, fnShowList]
        {
            auto oNote = *pDraft;
            oNote.m_strText = pEditor->toPlainText();
            if (!m_pReadingState->saveNote(nBook, oNote))
            {
                pHint->setText("保存失败，请重试。");
                return;
            }
            fnReload();
            fnShowList();
            message("笔记已保存。");
        });
        connect(pRemove, &QPushButton::clicked, pPage, [this, nBook, pDraft, pRemove, pHint, fnReload, fnShowList]
        {
            if (pRemove->text() != "确认删除")
            {
                pRemove->setText("确认删除");
                return;
            }
            if (!m_pReadingState->removeNote(nBook, pDraft->m_strId))
            {
                pHint->setText("删除失败，请重试。");
                return;
            }
            fnReload();
            fnShowList();
        });
        connect(pJump, &QPushButton::clicked, pPage, [this, nBook, pDraft, pHint, pEditor, fnShowList]
        {
            if (m_bLoadingBusy || m_bRestoring || !canReadBook())
            {
                pHint->setText("正文尚未就绪，请稍后再试。");
                return;
            }
            const auto itChapter = std::find_if(m_vFlat.cbegin(), m_vFlat.cend(), [pDraft](const Chapter& oChapter)
            {
                return oChapter.m_nId == pDraft->m_nChapter;
            });
            if (m_oBook.m_nId != nBook || itChapter == m_vFlat.cend())
            {
                pHint->setText("当前目录中找不到这条笔记对应的章节。");
                return;
            }
            if (pEditor->toPlainText().trimmed() != pDraft->m_strText)
            {
                pHint->setText("请先保存笔记，再跳到原文。");
                return;
            }
            const int nOffset = pDraft->m_nOffset;
            fnShowList();
            jumpToReaderPosition(int(itChapter - m_vFlat.cbegin()), nOffset);
        });
        connect(pExport, &QPushButton::clicked, pPage, [this, pPage, pExport, pFeedback, pNotes, strBookTitle, nBook]
        {
            if (pNotes->isEmpty())
            {
                return;
            }
            QString strText = strBookTitle + " · 阅读笔记\n";
            for (const auto& oNote : *pNotes)
            {
                strText += "\n" + oNote.m_strChapterTitle + "\n" +
                           oNote.m_oUpdated.toLocalTime().toString("yyyy-MM-dd HH:mm") + "\n" +
                           oNote.m_strText + "\n";
            }
            pFeedback->hide();
            pExport->setProperty("exporting", true);
            pExport->setEnabled(false);
            const QPointer<QWidget> pGuard(pPage);
            exportTextDocument(pPage, QString("阅读笔记-%1.txt").arg(nBook), strText.toUtf8(),
                [this, pGuard, pExport, pFeedback, pNotes](bool bSaved, const QString& strError)
                {
                    if (!pGuard)
                    {
                        return;
                    }
                    pExport->setProperty("exporting", false);
                    pExport->setEnabled(!pNotes->isEmpty());
                    pFeedback->setText(strError);
                    pFeedback->setVisible(!strError.isEmpty());
                    if (bSaved)
                    {
                        message("笔记已导出。");
                    }
                });
        });

        fnReload();
        if (bMobile)
        {
            pushMobilePage(pPage, "阅读笔记");
        }
        else
        {
            showReaderPanel(pPage, "阅读笔记");
        }
    }
} // namespace Wenku8::Reader
