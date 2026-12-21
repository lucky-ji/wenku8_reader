// SPDX-License-Identifier: LicenseRef-MITNC-1.0
#include "ExportDestination.h"
#include <QDir>
#include <QMetaObject>
#include <QPointer>
#include <QSaveFile>
#include <QTemporaryDir>
#include <QUrl>
#include <QWidget>
#include <memory>
#include <utility>
#import <UIKit/UIKit.h>
#import <objc/runtime.h>

@interface Wenku8DocumentExport : NSObject <UIDocumentPickerDelegate, UIAdaptivePresentationControllerDelegate>
{
@public
    std::unique_ptr<QTemporaryDir> m_pDirectory;
    std::function<void(bool)> m_fnResult;
}
- (void)finish:(BOOL)bSaved;
@end

@implementation Wenku8DocumentExport
- (void)finish:(BOOL)bSaved
{
    const auto fnResult = std::exchange(m_fnResult, {});
    if (fnResult)
    {
        fnResult(bSaved);
    }
}
- (void)documentPicker:(UIDocumentPickerViewController*)pPicker
    didPickDocumentsAtURLs:(NSArray<NSURL*>*)vUrls
{
    (void)pPicker;
    [self finish:vUrls.count > 0];
}
- (void)documentPickerWasCancelled:(UIDocumentPickerViewController*)pPicker
{
    (void)pPicker;
    [self finish:NO];
}
- (void)presentationControllerDidDismiss:(UIPresentationController*)pPresentation
{
    (void)pPresentation;
    [self finish:NO];
}
@end

namespace Wenku8::Reader
{
    void exportTextDocument(QWidget* pParent, const QString& strFileName, const QByteArray& baText,
                            std::function<void(bool, const QString&)> fnResult)
    {
        UIView* pView = (__bridge UIView*)reinterpret_cast<void*>(pParent->window()->winId());
        UIViewController* pPresenter = pView.window.rootViewController;
        while (pPresenter.presentedViewController)
        {
            pPresenter = pPresenter.presentedViewController;
        }
        if (!pPresenter || !pPresenter.viewIfLoaded.window)
        {
            fnResult(false, "无法打开系统文件选择器，请返回应用后重试。");
            return;
        }
        auto pDirectory = std::make_unique<QTemporaryDir>();
        if (!pDirectory->isValid())
        {
            fnResult(false, "无法创建临时笔记文件，请检查可用存储空间。");
            return;
        }
        const auto strPath = QDir(pDirectory->path()).filePath(strFileName);
        QSaveFile oFile(strPath);
        if (!oFile.open(QIODevice::WriteOnly) || oFile.write(baText) != baText.size() || !oFile.commit())
        {
            fnResult(false, "无法写入笔记文件，请检查可用存储空间。");
            return;
        }
        UIDocumentPickerViewController* pPicker = [[UIDocumentPickerViewController alloc]
            initForExportingURLs:@[QUrl::fromLocalFile(strPath).toNSURL()] asCopy:YES];
        Wenku8DocumentExport* pDelegate = [Wenku8DocumentExport new];
        pDelegate->m_pDirectory = std::move(pDirectory);
        pDelegate->m_fnResult = [pGuard = QPointer<QWidget>(pParent), fnResult](bool bSaved)
        {
            if (pGuard)
            {
                QMetaObject::invokeMethod(pGuard.data(), [fnResult, bSaved]
                {
                    fnResult(bSaved, {});
                }, Qt::QueuedConnection);
            }
        };
        static char chDelegateKey;
        objc_setAssociatedObject(pPicker, &chDelegateKey, pDelegate, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        pPicker.delegate = pDelegate;
        pPicker.presentationController.delegate = pDelegate;
        [pPresenter presentViewController:pPicker animated:YES completion:nil];
    }
} // namespace Wenku8::Reader
