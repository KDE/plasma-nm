/*
    SPDX-FileCopyrightText: 2026 Tushar Gupta <tushar.197712@gmail.com>

    SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
*/

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

import org.kde.plasma.networkmanagement.editorqml as PlasmaNMQ

Window {
    id: root

    title: prompt.windowTitle

    width: Math.max(Kirigami.Units.gridUnit * 26, layout.implicitWidth + 2 * Kirigami.Units.largeSpacing)
    height: layout.implicitHeight + 2 * Kirigami.Units.largeSpacing

    minimumWidth: width
    minimumHeight: height

    flags: Qt.Dialog

    color: Kirigami.Theme.backgroundColor

    onClosing: prompt.reject()

    Connections {
        target: prompt

        function onAccepted() {
            root.visible = false;
        }

        function onRejected() {
            root.visible = false;
        }
    }

    ColumnLayout {
        id: layout

        anchors.fill: parent
        anchors.margins: Kirigami.Units.largeSpacing

        spacing: Kirigami.Units.largeSpacing

        RowLayout {
            Layout.fillWidth: true

            spacing: Kirigami.Units.largeSpacing

            Kirigami.Icon {
                Layout.alignment: Qt.AlignTop

                source: "dialog-password"
                implicitWidth: Kirigami.Units.iconSizes.huge
                implicitHeight: Kirigami.Units.iconSizes.huge
            }

            ColumnLayout {
                Layout.fillWidth: true

                spacing: Kirigami.Units.smallSpacing

                Kirigami.Heading {
                    Layout.fillWidth: true

                    level: 3
                    text: prompt.headline
                    wrapMode: Text.WordWrap
                }

                QQC2.Label {
                    Layout.fillWidth: true

                    text: prompt.message
                    wrapMode: Text.WordWrap
                }
            }
        }
        PlasmaNMQ.PasswordField {
            Layout.fillWidth: true

            visible: !prompt.isVpn

            passwordLabel: i18n("Password:")

            password: prompt.password
            onPasswordEdited: password => prompt.password = password

            Component.onCompleted: forceActiveFocus()
            onAccepted: {
                if (prompt.valid) {
                    prompt.accept();
                }
            }
        }

        Loader {
            id: vpnLoader

            Layout.fillWidth: true
            Layout.fillHeight: false

            active: prompt.isVpn

            function loadVpnComponent() {
                let typeName;

                switch (prompt.vpnServiceType) {
                case "org.freedesktop.NetworkManager.ssh":
                    typeName = "SshAuth";
                    break;
                case "org.freedesktop.NetworkManager.sstp":
                    typeName = "SstpAuth";
                    break;
                case "org.freedesktop.NetworkManager.vpnc":
                    typeName = "VpncAuth";
                    break;
                case "org.freedesktop.NetworkManager.fortisslvpn":
                    typeName = "FortisslvpnAuth";
                    break;
                case "org.freedesktop.NetworkManager.iodine":
                    typeName = "IodineAuth";
                    break;
                case "org.freedesktop.NetworkManager.libreswan":
                    typeName = "LibreswanAuth";
                    break;
                case "org.freedesktop.NetworkManager.strongswan":
                    typeName = "StrongswanAuth";
                    break;
                case "org.freedesktop.NetworkManager.l2tp":
                    typeName = "L2tpAuth";
                    break;
                case "org.freedesktop.NetworkManager.pptp":
                    typeName = "PptpAuth";
                    break;
                case "org.freedesktop.NetworkManager.openvpn":
                    typeName = "OpenvpnAuth";
                    break;
                default:
                    sourceComponent = null;
                    return;
                }

                const component = Qt.createComponent("org.kde.plasma.networkmanagement.editorqml", typeName);

                if (component.status === Component.Ready) {
                    sourceComponent = component;
                } else {
                    console.error("Failed to load VPN component:", component.errorString());
                    sourceComponent = null;
                }
            }

            onLoaded: {
                if (item)
                    item.setting = Qt.binding(() => prompt.vpnAuth);
            }

            onActiveChanged: {
                if (active)
                    loadVpnComponent();
                else
                    sourceComponent = null;
            }

            Component.onCompleted: {
                if (active)
                    loadVpnComponent();
            }
        }
        QQC2.DialogButtonBox {
            id: buttonBox

            Layout.fillWidth: true

            standardButtons: QQC2.DialogButtonBox.Ok | QQC2.DialogButtonBox.Cancel

            Component.onCompleted: {
                const okButton = buttonBox.standardButton(QQC2.DialogButtonBox.Ok);
                if (okButton) {
                    okButton.enabled = Qt.binding(() => prompt.valid);
                }
            }

            onAccepted: prompt.accept()
            onRejected: prompt.reject()
        }
    }
}
