/*
    SPDX-FileCopyrightText: 2026 Tushar Gupta <tushar.197712@gmail.com>

    SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
*/

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami

Kirigami.Dialog {
    id: dialog

    required property var setting

    parent: QQC2.Overlay.overlay

    header: null
    leftPadding: Kirigami.Units.gridUnit
    rightPadding: Kirigami.Units.gridUnit

    standardButtons: Kirigami.Dialog.Ok | Kirigami.Dialog.Cancel

    preferredWidth: Kirigami.Units.gridUnit * 30
    preferredHeight: Kirigami.Units.gridUnit * 18

    Kirigami.Form {
        id: form

        Connections {
            target: form.Window

            function onActiveFocusItemChanged(): void {
                const focusedItem = form.Window.activeFocusItem;
                let entry = focusedItem;
                let ancestor = focusedItem?.parent;
                while (ancestor && ancestor !== form) {
                    if (ancestor instanceof Kirigami.FormEntry) {
                        entry = ancestor;
                    }
                    ancestor = ancestor.parent;
                }
                if (!ancestor) {
                    return;
                }

                // Keep a pressed control under the pointer until release.
                const focusReason = (focusedItem as T.Control)?.focusReason ?? (focusedItem as T.TextField)?.focusReason;
                if (focusReason === Qt.MouseFocusReason) {
                    return;
                }

                const scrollView = dialog.contentItem as QQC2.ScrollView;
                const view = scrollView.contentItem as Flickable;
                const item = entry.height <= view.height ? entry : focusedItem;
                const top = item.mapToItem(view.contentItem, 0, 0).y;
                const bottom = top + item.height;
                if (top < view.contentY) {
                    view.contentY = top;
                } else if (bottom > view.contentY + view.height) {
                    view.contentY = bottom - view.height;
                }
            }
        }

        Kirigami.FormGroup {
            title: i18n("Authentication")

            Kirigami.FormEntry {
                contentItem: QQC2.CheckBox {
                    Layout.fillWidth: true

                    text: i18n("Use a One-Time Password")

                    QQC2.ToolTip.text: i18n("Ask for a one-time password every time this connection is activated.")
                    QQC2.ToolTip.visible: hovered
                    QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay

                    checked: dialog.setting.useOtp
                    onToggled: dialog.setting.useOtp = checked
                }
            }

            Kirigami.FormEntry {
                contentItem: QQC2.CheckBox {
                    Layout.fillWidth: true

                    text: i18n("2FA")

                    QQC2.ToolTip.text: i18n("Use two-factor authentication. This supersedes the one-time password.")
                    QQC2.ToolTip.visible: hovered
                    QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay

                    checked: dialog.setting.useTwoFactorAuth
                    onToggled: dialog.setting.useTwoFactorAuth = checked
                }
            }

            Kirigami.FormEntry {
                title: i18n("Realm:")
                contentItem: QQC2.TextField {
                    Layout.fillWidth: true

                    text: dialog.setting.realm
                    onTextEdited: dialog.setting.realm = text
                }
            }
        }

        Kirigami.FormGroup {
            title: i18n("Security")

            Kirigami.FormEntry {
                title: i18n("Trusted certificate:")
                contentItem: QQC2.TextField {
                    Layout.fillWidth: true

                    placeholderText: "0123456789abcdef0123456789abcdef0123456789abcdef0123456789"

                    text: dialog.setting.trustedCert
                    onTextEdited: dialog.setting.trustedCert = text
                }
            }
        }
    }
}
