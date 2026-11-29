/*
    SPDX-FileCopyrightText: 2026 Peder Bergan <contact@pederbe.dev>
    SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
*/

import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

QQC2.ScrollView {
    id: root

    contentWidth: availableWidth
    leftPadding: Kirigami.Units.gridUnit
    rightPadding: Kirigami.Units.gridUnit

    onAvailableWidthChanged: Qt.callLater(revealFocusedItem)
    onAvailableHeightChanged: Qt.callLater(revealFocusedItem)

    function revealFocusedItem(): void {
        const focus = root.Window?.activeFocusItem;
        const view = root.contentItem as Flickable;
        if (!root.visible || !focus || !view) {
            return;
        }

        let ancestor = focus.parent;
        while (ancestor && ancestor !== view.contentItem) {
            ancestor = ancestor.parent;
        }
        if (!ancestor) {
            return;
        }

        const top = focus.mapToItem(view.contentItem, 0, 0).y;
        const bottom = top + focus.height;
        if (top < view.contentY) {
            view.contentY = top;
        } else if (bottom > view.contentY + view.height) {
            view.contentY = bottom - view.height;
        }
    }

    Connections {
        target: root.Window
        enabled: root.visible

        function onActiveFocusItemChanged(): void {
            root.revealFocusedItem();
        }
    }
}
