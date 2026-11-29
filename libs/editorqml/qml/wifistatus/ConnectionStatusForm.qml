/*
    SPDX-FileCopyrightText: 2026 Tushar Gupta <tushar.197712@gmail.com>
    SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
*/
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.plasma.networkmanagement.editorqml

Item {
    id: root

    required property ConnectionStatus connectionStatus

    QQC2.Label {
        anchors.horizontalCenter: parent.horizontalCenter

        visible: !root.connectionStatus.hasDetails
        text: i18n("Disconnected")
    }

    QQC2.ScrollView {
        id: scrollView

        anchors.fill: parent
        visible: root.connectionStatus.hasDetails
        contentWidth: availableWidth
        leftPadding: Kirigami.Units.gridUnit
        rightPadding: Kirigami.Units.gridUnit
        focusPolicy: contentHeight > availableHeight ? Qt.TabFocus : Qt.NoFocus

        Connections {
            target: root.connectionStatus

            function onDetailsChanged(): void {
                // Create the form with the new groups so their labels align together.
                formLoader.active = false;
                formLoader.active = true;

                const view = scrollView.contentItem as Flickable;
                if (view) {
                    view.cancelFlick();
                    view.contentY = view.originY;
                }
            }
        }

        Loader {
            id: formLoader

            width: scrollView.availableWidth

            sourceComponent: Kirigami.Form {
                Repeater {
                    model: root.connectionStatus.sections

                    Kirigami.FormGroup {
                        id: section

                        required property var modelData

                        title: modelData.title

                        Repeater {
                            model: section.modelData.details

                            Kirigami.FormEntry {
                                id: entry

                                required property string label
                                required property string value

                                title: entry.label + ":"
                                contentItem: QQC2.Label {
                                    Layout.fillWidth: true
                                    Layout.preferredWidth: Kirigami.Units.gridUnit * 18

                                    text: entry.value
                                    textFormat: Text.PlainText
                                    wrapMode: Text.Wrap
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
