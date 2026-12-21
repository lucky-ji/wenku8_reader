// SPDX-License-Identifier: LicenseRef-MITNC-1.0
#include "LoginHost.h"
#include <QApplication>
#include <QFutureWatcher>
#include <QTimer>
#include <QWidget>
#include <QtConcurrentRun>
#include <iostream>
#import <WebKit/WebKit.h>

using namespace Wenku8;
using namespace Wenku8::Reader;

namespace
{
    WKWebView* webViewIn(NSView* pView)
    {
        if ([pView isKindOfClass:WKWebView.class])
        {
            return (WKWebView*)pView;
        }
        for (NSView* pChild in pView.subviews)
        {
            if (auto* pBrowser = webViewIn(pChild))
            {
                return pBrowser;
            }
        }
        return nil;
    }

    int fail(const char* pMessage)
    {
        std::cerr << pMessage << std::endl;
        QCoreApplication::exit(1);
        return 1;
    }
}

int main(int nArgumentCount, char** ppArguments)
{
    QApplication oApp(nArgumentCount, ppArguments);
    if (nArgumentCount != 4)
    {
        return 2;
    }
    const QUrl oOrigin(QString::fromLocal8Bit(ppArguments[1]));
    const QString strMode = QString::fromLatin1(ppArguments[2]);
    const bool bBackground = strMode == "restore" || strMode == "restore-empty";
    if (strMode != "login" && strMode != "reset" && !bBackground)
    {
        return 2;
    }
    QWidget oWindow;
    oWindow.resize(850, 700);
    oWindow.show();
    auto pHost = makeLoginHost(&oWindow, oOrigin, QString::fromLocal8Bit(ppArguments[3]));
    if (!pHost->persistent())
    {
        return fail("Expected a persistent WKWebsiteDataStore");
    }
    QFutureWatcher<bool> oWatcher;
    bool bSubmitted = false;
    bool bChecking = false;
    QObject::connect(pHost.get(), &LoginHost::unavailable, &oApp, []
    {
        fail("WKWebView could not attach to its Qt host");
    });
    QObject::connect(&oWatcher, &QFutureWatcher<bool>::finished, &oApp, [&]
    {
        if (!oWatcher.result() || pHost->visible())
        {
            fail("WKWebView cookie or dialog visibility check failed");
            return;
        }
        std::cout << "PASS native WKWebView " << strMode.toStdString() << std::endl;
        // Give WebKit's network process time to flush the persistent cookie before relaunch.
        QTimer::singleShot(1200, &oApp, &QCoreApplication::quit);
    });
    QObject::connect(pHost.get(), &LoginHost::pageLoaded, &oApp, [&]
    {
        if (!pHost->hasPage() || bChecking)
        {
            return;
        }
        if (strMode == "login" && !bSubmitted)
        {
            auto* pContainer = oWindow.findChild<QWidget*>("loginBrowserContainer");
            auto* pBrowser = pContainer ? webViewIn(
                (__bridge NSView*)reinterpret_cast<void*>(pContainer->winId())) : nil;
            if (!pBrowser || !pContainer->isVisible() || !pHost->visible())
            {
                fail("Native login view is missing or hidden");
                return;
            }
            bSubmitted = true;
            [pBrowser evaluateJavaScript:@"document.getElementById('fixture-form').requestSubmit()"
                        completionHandler:nil];
            return;
        }
        if (bBackground && pHost->visible())
        {
            fail("Background verification opened the login dialog");
            return;
        }
        pHost->accept();
        bChecking = true;
        const auto pMain = pHost->transport();
        const auto pDownload = pHost->downloadTransport();
        const auto strProtected = oOrigin.resolved(QUrl("/protected")).toString().toStdString();
        oWatcher.setFuture(QtConcurrent::run([pMain, pDownload, strProtected, strMode]
        {
            try
            {
                HttpRequest oRequest;
                oRequest.m_strUrl = strProtected;
                TransferOptions oLimits;
                oLimits.m_oTimeout = std::chrono::seconds(15);
                oLimits.m_nMaxResponseBytes = 1024;
                const int nExpected = strMode == "login" || strMode == "restore" ? 200 : 401;
                const auto oMain = pMain->perform(oRequest, oLimits);
                const auto oDownload = pDownload->perform(oRequest, oLimits);
                return oMain.m_nStatus == nExpected && oDownload.m_nStatus == nExpected &&
                       oMain.m_strBody == oDownload.m_strBody;
            }
            catch (const std::exception& oError)
            {
                std::cerr << oError.what() << std::endl;
                return false;
            }
        }));
    });
    QTimer::singleShot(0, &oApp, [&]
    {
        if (bBackground)
        {
            pHost->openLogin();
        }
        else
        {
            pHost->show(strMode == "reset");
        }
    });
    QTimer::singleShot(45000, &oApp, []
    {
        fail("Timed out waiting for native login or browser requests");
    });
    const int nResult = oApp.exec();
    pHost->close();
    oWatcher.waitForFinished();
    return nResult;
}
