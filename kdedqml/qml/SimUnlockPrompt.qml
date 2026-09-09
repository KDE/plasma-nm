/*
    SPDX-FileCopyrightText: 2026 Tushar Gupta <tushar.197712@gmail.com>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Window {
    id: root

    title: prompt.title

    width: Math.max(360, layout.implicitWidth + 2 * Kirigami.Units.largeSpacing)
    height: layout.implicitHeight + 2 * Kirigami.Units.largeSpacing

    minimumWidth: width
    minimumHeight: height
    maximumWidth: width
    maximumHeight: height

    flags: Qt.Dialog
    modality: Qt.NonModal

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
                implicitWidth: Kirigami.Units.iconSizes.medium
                implicitHeight: Kirigami.Units.iconSizes.medium
            }

            ColumnLayout {
                Layout.fillWidth: true

                spacing: Kirigami.Units.smallSpacing

                Kirigami.Heading {
                    Layout.fillWidth: true

                    level: 3
                    text: prompt.title
                    wrapMode: Text.WordWrap
                }

                QQC2.Label {
                    Layout.fillWidth: true

                    text: prompt.message
                    wrapMode: Text.WordWrap
                }
            }
        }

        Kirigami.InlineMessage {
            Layout.fillWidth: true

            type: Kirigami.MessageType.Error
            text: prompt.errorMessage
            visible: prompt.errorMessage.length > 0
        }

        Kirigami.FormLayout {
            Layout.fillWidth: true

            QQC2.TextField {
                id: pukField

                Kirigami.FormData.label: prompt.pukLabel
                Layout.fillWidth: true

                visible: prompt.pukRequired

                echoMode: showPassword.checked ? TextInput.Normal : TextInput.Password
                inputMethodHints: Qt.ImhDigitsOnly

                text: prompt.puk
                onTextEdited: prompt.puk = text
                onAccepted: prompt.accept()
            }

            QQC2.TextField {
                id: pinField

                Kirigami.FormData.label: prompt.pinLabel
                Layout.fillWidth: true

                echoMode: showPassword.checked ? TextInput.Normal : TextInput.Password
                inputMethodHints: Qt.ImhDigitsOnly
                validator: RegularExpressionValidator {
                    regularExpression: /^[0-9]{4,8}$/
                }

                text: prompt.pin
                onTextEdited: prompt.pin = text
                onAccepted: prompt.accept()
            }

            QQC2.TextField {
                Kirigami.FormData.label: prompt.pin2Label
                Layout.fillWidth: true

                visible: prompt.pukRequired

                echoMode: showPassword.checked ? TextInput.Normal : TextInput.Password
                inputMethodHints: Qt.ImhDigitsOnly

                text: prompt.pin2
                onTextEdited: prompt.pin2 = text
                onAccepted: prompt.accept()
            }

            QQC2.CheckBox {
                id: showPassword

                text: prompt.showPasswordLabel
            }
        }

        QQC2.DialogButtonBox {
            Layout.fillWidth: true

            standardButtons: QQC2.DialogButtonBox.Ok | QQC2.DialogButtonBox.Cancel

            onAccepted: prompt.accept()
            onRejected: prompt.reject()
        }
    }

    Component.onCompleted: {
        if (prompt.pukRequired) {
            pukField.forceActiveFocus();
        } else {
            pinField.forceActiveFocus();
        }
    }
}
