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

    preferredWidth: Kirigami.Units.gridUnit * 34
    preferredHeight: Kirigami.Units.gridUnit * 24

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

                // Keep pointer targets stationary between press and release.
                const focusReason = (focusedItem as T.Control)?.focusReason
                    ?? (focusedItem as T.TextField)?.focusReason
                    ?? ((entry as Kirigami.FormEntry)?.contentItem as T.Control)?.focusReason;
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
            title: i18n("Identification")

            Kirigami.FormEntry {
                title: i18n("Domain:")
                contentItem: QQC2.TextField {
                    Layout.fillWidth: true

                    QQC2.ToolTip.text: i18n("(NT-)Domain name for authentication.")
                    QQC2.ToolTip.visible: hovered
                    QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay

                    text: dialog.setting.domain
                    onTextEdited: dialog.setting.domain = text
                }
            }

            Kirigami.FormEntry {
                title: i18n("Vendor:")
                contentItem: QQC2.ComboBox {
                    Layout.fillWidth: true

                    QQC2.ToolTip.text: i18n("Vendor of your IPsec gateway.")
                    QQC2.ToolTip.visible: hovered
                    QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay

                    model: [i18nc("VPNC vendor name", "Cisco"), i18nc("VPNC vendor name", "Netscreen"), i18nc("VPNC vendor name", "Fortigate")]

                    currentIndex: dialog.setting.vendor
                    onActivated: dialog.setting.vendor = currentIndex
                }
            }
        }

        Kirigami.FormGroup {
            title: i18n("Transport and Security")

            Kirigami.FormEntry {
                title: i18n("Encryption method:")
                contentItem: QQC2.ComboBox {
                    Layout.fillWidth: true

                    QQC2.ToolTip.text: i18n("Encryption method.")
                    QQC2.ToolTip.visible: hovered
                    QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay

                    model: [i18nc("VPNC encryption method", "Secure (default)"), i18nc("VPNC encryption method", "Weak (DES encryption, use with caution)"), i18nc("VPNC encryption method", "None (completely insecure)")]

                    currentIndex: dialog.setting.encryption
                    onActivated: dialog.setting.encryption = currentIndex
                }
            }

            Kirigami.FormEntry {
                title: i18n("NAT traversal:")
                contentItem: QQC2.ComboBox {
                    Layout.fillWidth: true

                    QQC2.ToolTip.text: i18n("NAT traversal method to use.")
                    QQC2.ToolTip.visible: hovered
                    QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay

                    model: [i18nc("NAT traversal method", "NAT-T when available (default)"), i18nc("NAT traversal method", "NAT-T always"), i18nc("NAT traversal method", "Cisco UDP"), i18nc("NAT traversal method", "Disabled")]

                    currentIndex: dialog.setting.natTraversal
                    onActivated: dialog.setting.natTraversal = currentIndex
                }
            }

            Kirigami.FormEntry {
                title: i18n("IKE DH Group:")
                contentItem: QQC2.ComboBox {
                    Layout.fillWidth: true

                    QQC2.ToolTip.text: i18n("Name of the IKE DH group.")
                    QQC2.ToolTip.visible: hovered
                    QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay

                    model: [i18nc("IKE DH group", "DH Group 1"), i18nc("IKE DH group", "DH Group 2 (default)"), i18nc("IKE DH group", "DH Group 5")]

                    currentIndex: dialog.setting.dhGroup
                    onActivated: dialog.setting.dhGroup = currentIndex
                }
            }

            Kirigami.FormEntry {
                title: i18n("Perfect Forward Secrecy:")
                contentItem: QQC2.ComboBox {
                    Layout.fillWidth: true

                    QQC2.ToolTip.text: i18n("Diffie-Hellman group to use for PFS.")
                    QQC2.ToolTip.visible: hovered
                    QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay

                    model: [i18nc("Perfect Forward Secrecy", "Server (default)"), i18nc("Perfect Forward Secrecy", "None"), i18nc("Perfect Forward Secrecy", "DH Group 1"), i18nc("Perfect Forward Secrecy", "DH Group 2"), i18nc("Perfect Forward Secrecy", "DH Group 5")]

                    currentIndex: dialog.setting.perfectForwardSecrecy
                    onActivated: dialog.setting.perfectForwardSecrecy = currentIndex
                }
            }

            Kirigami.FormEntry {
                title: i18n("Local Port:")
                contentItem: QQC2.SpinBox {
                    QQC2.ToolTip.text: i18n("Local port to use (0-65535). 0 (default value) means random port. 500 is vpnc's default.")
                    QQC2.ToolTip.visible: hovered
                    QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay

                    from: 0
                    to: 65535

                    // 0 shows as "Random", like the spin box's specialValueText did.
                    textFromValue: (value, locale) => value === 0 ? i18n("Random") : Number(value).toLocaleString(locale, 'f', 0)
                    valueFromText: (text, locale) => text === i18n("Random") ? 0 : Number.fromLocaleString(locale, text)

                    value: dialog.setting.localPort
                    onValueModified: dialog.setting.localPort = value
                }
            }

            Kirigami.FormEntry {
                contentItem: QQC2.CheckBox {
                    Layout.fillWidth: true

                    text: i18n("Disable dead peer detection")

                    QQC2.ToolTip.text: i18n("Disable sending DPD packets (set timeout to 0).")
                    QQC2.ToolTip.visible: hovered
                    QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay

                    checked: dialog.setting.disableDeadPeerDetection
                    onToggled: dialog.setting.disableDeadPeerDetection = checked
                }
            }
        }
    }
}
