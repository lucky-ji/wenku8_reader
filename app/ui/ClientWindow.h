// SPDX-License-Identifier: LicenseRef-MITNC-1.0
#pragma once
#include "Reader.h"
#include "Theme.h"
#include "ReadingState.h"
#include "CoverStore.h"
#include <QMainWindow>
#include <QSettings>
#include <QSet>
#include <QPointer>
#include <array>
#include <optional>
class QLabel;
class QBoxLayout;
class QLineEdit;
class QPushButton;
class QComboBox;
class QListWidget;
class QListWidgetItem;
class QTreeWidget;
class QStackedWidget;
class QProgressBar;
class QCheckBox;
class QSplitter;
class QVBoxLayout;
class QHBoxLayout;
class QBoxLayout;
class QGridLayout;
class QKeyEvent;
class QMenuBar;
class QDockWidget;
class QSlider;
class QShortcut;
class QTimer;
namespace Wenku8::Reader
{
    inline constexpr int nLazyCoverRole = Qt::UserRole + 8;
    inline constexpr int nLibraryStatusRole = Qt::UserRole + 9;
    inline constexpr int nLibraryLastReadRole = Qt::UserRole + 10;

    class OnlineSession;
    class AnimatedStack;
    class TouchScroll;
    class LoadingPanel;
    class PullRefreshIndicator;
    class DownloadOption;
    class DownloadTaskPanel;
    class Toast;
    class ReadAloudController;
    class MobileContinueCard;
    class ClientWindow final : public QMainWindow
    {
      public:
        ClientWindow(const QString& strDirectory, const QString& strOrigin,
                     const QString& strSessionDirectory = {});
        ~ClientWindow() override;
        void start(int nNovel = 0);
        void setTheme(Theme);
        void setReadingMode(ReadingMode);

      protected:
        void closeEvent(QCloseEvent*) override;
        void resizeEvent(QResizeEvent*) override;
        void keyPressEvent(QKeyEvent*) override;
        bool eventFilter(QObject*, QEvent*) override;

      private:
        QSettings m_oSettings;
        std::unique_ptr<ReadingState> m_pReadingState;
        std::unique_ptr<CoverStore> m_pCovers;
        QString m_strDirectory, m_strOrigin;
        Theme m_eTheme = Theme::Light;
        bool m_bThemeApplied = false;
        bool m_bAuthenticated = false, m_bRestoring = false, m_bLocalBook = false,
             m_bResumeOnOpen = false;
        bool m_bReturnAfterLogin = false;
        quint64 m_nRestoreGeneration = 0;
        QSet<int> m_vShelfIds;
        bool m_bReaderFullscreen = false, m_bLoadingBusy = false;
        DownloadTaskPanel* m_pDownloadTasks = nullptr;
        Toast* m_pToast = nullptr;
        LoadingPanel* m_pLoading = nullptr;
        QPointer<QWidget> m_pLoadingFocus;
        Qt::WindowStates m_oPreviousWindowState;
        QWidget* m_pHeading = nullptr;
        bool m_bCompact = false, m_bReaderToolsOpen = false, m_bAdaptingLayout = false;
        bool m_bReaderChrome = true;
        bool m_bVolumePaging = true;
        bool m_bKeepAwake = false;
        QVector<int> m_vMobileHistory;
        int m_nMobileReaderOffset = 0;
        TouchScroll *m_pCardsTouch = nullptr, *m_pTocTouch = nullptr, *m_pReaderTouch = nullptr;
        QLabel* m_pMobileTitle = nullptr;
        QWidget *m_pMobileHeader = nullptr, *m_pMobileNavigation = nullptr,
                *m_pReaderTools = nullptr;
        MobileContinueCard* m_pMobileContinue = nullptr;
        QWidget* m_pMobileShelfView = nullptr;
        QPushButton *m_pMobileGrid = nullptr, *m_pMobileList = nullptr;
        bool m_bMobileShelfList = false, m_bMobileRecentUpdatesList = true;
        bool m_bShowContinueReading = true;
        QWidget* m_pDesktopShelfView = nullptr;
        QPushButton *m_pDesktopGrid = nullptr, *m_pDesktopList = nullptr,
                    *m_pDesktopClearSearch = nullptr;
        QList<QShortcut*> m_vDesktopLibraryShortcuts;
        bool m_bDesktopShelfList = false, m_bDesktopRecentUpdatesList = false;
        enum class LibraryStatus
        {
            Any,
            Ongoing,
            Finished,
            Other
        };
        enum class LibraryRead
        {
            Any,
            Week,
            Month,
            Unread
        };
        struct LibraryFilter
        {
            QString m_strAuthor;
            LibraryStatus m_eStatus = LibraryStatus::Any;
            LibraryRead m_eRead = LibraryRead::Any;
            int count() const;
        };
        std::array<LibraryFilter, 5> m_vLibraryFilters;
        QPushButton *m_pLibraryFilterButton = nullptr, *m_pLibraryLoadMore = nullptr;
        struct LibraryReturn
        {
            int m_nBook = 0, m_nScroll = 0;
            QString m_strTitle, m_strSubtitle;
        };
        LibraryReturn m_oLibraryReturn;
        QPushButton* m_pReaderToolsToggle = nullptr;
        QList<QPushButton*> m_vMobileNav;
        QVBoxLayout *m_pBodyLayout = nullptr, *m_pDetailLayout = nullptr;
        QHBoxLayout* m_pDetailHeaderLayout = nullptr;
        QGridLayout* m_pDetailActions = nullptr;
        QBoxLayout* m_pDetailColumns = nullptr;
        QLabel *m_pDetailProgressText = nullptr, *m_pDetailChapterHeading = nullptr;
        QProgressBar* m_pDetailProgress = nullptr;
        QLineEdit* m_pDetailFilter = nullptr;
        QPushButton* m_pDetailFilterToggle = nullptr;
        bool m_bDetailFiltering = false;
        int m_nSection = 0, m_nChapter = -1, m_nPendingChapter = -1,
            m_nRestoreOffset = -1, m_nFontSize = 18, m_nStartupNovel = 0;
        struct ReaderPosition
        {
            int m_nChapter;
            int m_nOffset;

            bool operator==(const ReaderPosition& oOther) const
            {
                return m_nChapter == oOther.m_nChapter && m_nOffset == oOther.m_nOffset;
            }
        };
        enum class JumpKind
        {
            New,
            Back,
            Forward
        };
        struct ReaderJump
        {
            ReaderPosition m_oFrom;
            ReaderPosition m_oTarget;
            JumpKind m_eKind;
        };
        QVector<ReaderPosition> m_vReaderBack, m_vReaderForward;
        std::optional<ReaderJump> m_oPendingReaderJump;
        std::unique_ptr<NovelDownloader> m_pStore;
        OnlineSession* m_pSession = nullptr;
        Wenku8::Novel m_oBook;
        QVector<Chapter> m_vFlat;
        QList<QPushButton*> m_vNav;
        QWidget* m_pSidebar = nullptr;
        QDockWidget* m_pReaderDock = nullptr;
        bool m_bReaderDockRequested = false;
        QMenuBar* m_pDesktopMenuBar = nullptr;
        AnimatedStack* m_pPages = nullptr;
        QWidget* m_pRoot = nullptr;
        QLabel *m_pTitle = nullptr, *m_pSubtitle = nullptr, *m_pStatus = nullptr,
               *m_pGuestTitle = nullptr, *m_pCount = nullptr, *m_pDetailCover = nullptr,
               *m_pDetailTitle = nullptr, *m_pDetailMeta = nullptr, *m_pDetailIntro = nullptr,
               *m_pReadTitle = nullptr, *m_pReadBook = nullptr, *m_pChapterLabel = nullptr;
        QLineEdit* m_pSearch = nullptr;
        QPushButton *m_pRefresh = nullptr, *m_pDesktopAccount = nullptr, *m_pRead = nullptr,
                    *m_pDownload = nullptr, *m_pLocalDownload = nullptr, *m_pShelfAdd = nullptr,
                    *m_pFullscreen = nullptr, *m_pPrevious = nullptr, *m_pNext = nullptr;
        QPushButton* m_pReaderContents = nullptr;
        QPushButton *m_pReaderJumpBack = nullptr, *m_pReaderJumpForward = nullptr;
        QBoxLayout* m_pReaderActionLayout = nullptr;
        QVector<QPushButton*> m_vReaderQuickActions;
        QSlider* m_pReaderProgress = nullptr;
        QLabel* m_pReaderPosition = nullptr;
        QLabel* m_pReaderProgressPercent = nullptr;
        QComboBox* m_pThemes = nullptr;
        DownloadOption* m_pIllustrations = nullptr;
        PullRefreshIndicator *m_pCardsRefresh = nullptr, *m_pTocRefresh = nullptr;
        QListWidget* m_pCards = nullptr;
        QTimer* m_pDiscoveryLoadTimer = nullptr;
        int m_nDiscoveryPage = 0, m_nDiscoveryLastPage = 0, m_nDiscoveryPendingPage = 0;
        bool m_bDiscoveryAppendFailed = false;
        QTreeWidget* m_pToc = nullptr;
        ReadingView* m_pReader = nullptr;
        ReadAloudController* m_pReadAloud = nullptr;
        QWidget* m_pSpeechMini = nullptr;
        QLabel* m_pSpeechMiniText = nullptr;
        QPushButton* m_pSpeechMiniPlay = nullptr;
        bool m_bSpeechPreferencesReady = false;
        bool m_bSpeechChangingChapter = false;
        bool m_bReopenReadAloud = false;
        int m_nSpeechPendingBook = 0, m_nSpeechPendingChapter = -1;
        QWidget* m_pOperations = nullptr;
        QWidget* m_pStatusArea = nullptr;
        QPushButton* m_pRetryNetwork = nullptr;
        quint64 m_nBusinessContext = 0, m_nActiveRequestContext = 0, m_nRetryContext = 0;
        QString m_strActiveSearch;
        void build();
        void adaptLayout();
        void showAccountPage();
        void updateAccountControls();
        void signInFromAccount();
        bool canReadBook() const;
        bool mobileMode() const;
        void buildMobileLibrary(QVBoxLayout*, QHBoxLayout*);
        void updateMobileLibraryLayout();
        void applyMobileLibraryStyle();
        void updateMobileContinueReading();
        void updateMobileContinueCover(int nNovel, const QImage&);
        QCheckBox* createContinueReadingToggle();
        void setContinueReadingVisible(bool);
        void buildDesktopLibrary(QHBoxLayout*);
        bool desktopLibraryActive() const;
        bool handleDesktopLibraryKey(QObject*, QKeyEvent*);
        void applyDesktopLibraryStyle();
        void updateDesktopLibraryLayout();
        bool returnToLibrary();
        void setLibraryPosition(QListWidgetItem*, const ReadingEntry&);
        void pushMobilePage(QWidget*, const QString&);
        void popMobilePage(bool bRestoreReader = true);
        void clearMobilePages();
        void showMobileAppearance();
        void showMobileReaderTools();
        void showReaderContents();
        void applyReaderContentsTheme(QTreeWidget* pTree);
        void showReaderSearch();
        void showBookTextSearch();
        void initializeReadAloud();
        void showReadAloud();
        QWidget* createSpeechMini();
        void updateSpeechMini();
        void requestSpeechChapter(int nDirection);
        void cancelSpeechChapter();
        void saveSpeechPosition();
        bool speechPageActive() const;
        void showReaderPanel(QWidget*, const QString&);
        void initializeDesktopReaderPanelShortcut();
        void toggleDesktopReaderPanel();
        bool revealDesktopReaderPanel(const QString&);
        void closeReaderPanel();
        void showDesktopBookmarks();
        void updateReaderProgress();
        void updateReaderPositionText(int nPermille);
        ReaderPosition readerPosition() const;
        void updateReaderJumpActions();
        void jumpToReaderPosition(int nChapter, int nOffset);
        void moveReaderHistory(bool bBackward);
        void applyReaderJump(const ReaderJump&);
        void finishReaderJump(ReaderPosition, JumpKind);
        void discardPendingReaderJump();
        void saveReaderPreferences();
        void updateReaderFooter();
        void turnReaderPage(int nDirection);
        void updateVolumePaging();
        void showMobileBookmarks();
        void showReaderNotes();
        void showMobileText(const QString&, const QString&);
        void showAppInformation(int nSection);
        void showDesktopNotices();
        void showInformationDocument(const QString& strTitle, const QString& strContents);
        void goBack();
        void authenticate(bool);
        void setLibraryHeading();
        void enterLibrarySection();
        void navigate(int);
        void refresh(bool bForce = false);
        void refreshCurrentPage();
        void positionPullIndicators();
        void wireLibraryFeed();
        void buildLibraryFilters(QHBoxLayout*, QVBoxLayout*);
        void updateLibraryFilterControls();
        void showLibraryFilters();
        void buildLibraryFilterForm(QVBoxLayout*, bool bMobile,
                                    std::function<void(LibraryFilter)> fnApply);
        int libraryFilterIndex() const;
        const LibraryFilter& libraryFilter() const;
        bool matchesLibraryFilter(const QListWidgetItem&, const QDateTime& oNow) const;
        void applyLibraryFilters(bool bScrollToTop);
        int visibleLibraryBookCount() const;
        bool isDiscoveryFeed() const;
        void resetDiscoveryFeed();
        void loadMoreDiscovery(bool bRetry = false, bool bExplicit = false);
        void finishDiscoveryLoad();
        void receiveLibraryNovels(int nDiscoveryPage, int nDiscoveryLastPage, bool bStale);
        int appendLibraryBooks(const std::vector<Novel>&);
        void updateLibraryCount(const QString& strStatus = {});
        void populate(const std::vector<Novel>&);
        void downloadedBooks();
        void cacheBook();
        void downloadBookToLocal();
        void chooseLocalDownloadDirectory(std::function<void(bool)> fnAfter = {});
        void showDownloadSettings();
        void openBook(int, bool bResume = false);
        void historyBooks();
        void requestCover(int);
        void showBookmarks();
        void addBookmark();
        void highlightChapter();
        void updateBookActions();
        void toggleReaderFullscreen();
        void leaveReaderFullscreen();
        void showBook(const Novel&, const std::vector<Volume>&, bool bLocal);
        void updateBookDetailProgress();
        void updateBookDetailFilter();
        void updateBookDetailLayout(bool bMobile, bool bLandscape);
        void openChapter(int, std::optional<ReaderJump> oJump = std::nullopt);
        void renderChapter(const QString&);
        QString progressKey() const;
        void saveProgress(bool bVisited = false);
        void updateBusy(bool);
        void updateNetworkActions();
        void message(const QString&);
    };
} // namespace Wenku8::Reader
