// SPDX-License-Identifier: LicenseRef-MITNC-1.0
#pragma once
#include <QIcon>
#include <QColor>
class QAbstractButton;
namespace Wenku8::Reader
{
    // Original SVG assets embedded in icons.qrc; rendered at the target screen DPR.
    enum class Icon
    {
        Library,
        Discover,
        Download,
        Search,
        Refresh,
        SignIn,
        Book,
        List,
        Left,
        Right,
        TextSmaller,
        TextLarger,
        Bookmark,
        RestoreBookmark,
        Cancel,
        Sun,
        Moon,
        Leaf,
        Shield,
        History,
        ShelfAdd,
        Fullscreen,
        Profile,
        Folder,
        Settings,
        Headphones,
        Play,
        Pause,
        Stop,
        Grid,
        JumpBack,
        JumpForward
    };
    QIcon makeIcon(Icon, const QColor& oNormal, const QColor& oDisabled, const QColor& oActive);
    void setButtonIcon(QAbstractButton*, Icon);
} // namespace Wenku8::Reader
