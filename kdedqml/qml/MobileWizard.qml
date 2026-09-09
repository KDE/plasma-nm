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

    title: prompt.windowTitle

    width: Kirigami.Units.gridUnit * 28
    height: Kirigami.Units.gridUnit * 26

    minimumWidth: Kirigami.Units.gridUnit * 22
    minimumHeight: Kirigami.Units.gridUnit * 20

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
        anchors.fill: parent
        anchors.margins: Kirigami.Units.largeSpacing

        spacing: Kirigami.Units.largeSpacing

        Kirigami.Heading {
            Layout.fillWidth: true

            level: 3
            wrapMode: Text.WordWrap
            text: [i18nc("Mobile Connection Wizard", "Set up a Mobile Broadband Connection"), i18nc("Mobile Connection Wizard", "Choose your Provider's Country"), i18nc("Mobile Connection Wizard", "Choose your Provider"), i18nc("Mobile Connection Wizard", "Choose your Billing Plan"), i18nc("Mobile Connection Wizard", "Confirm Mobile Broadband Settings")][prompt.currentPage]
        }

        // In Page order, so the model decides what follows what and this only
        // has to follow along.
        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true

            currentIndex: prompt.currentPage

            /* Intro page */
            ColumnLayout {
                spacing: Kirigami.Units.smallSpacing

                QQC2.Label {
                    Layout.fillWidth: true

                    wrapMode: Text.WordWrap
                    text: i18nc("Mobile Connection Wizard", "This assistant helps you easily set up a mobile broadband connection to a cellular (3G) network.")
                }

                QQC2.Label {
                    Layout.fillWidth: true
                    Layout.topMargin: Kirigami.Units.largeSpacing

                    wrapMode: Text.WordWrap
                    text: i18nc("Mobile Connection Wizard", "You will need the following information:")
                }

                Repeater {
                    model: [i18nc("Mobile Connection Wizard", "Your broadband provider's name"), i18nc("Mobile Connection Wizard", "Your broadband billing plan name"), i18nc("Mobile Connection Wizard", "(in some cases) Your broadband billing plan APN (Access Point Name)")]

                    delegate: RowLayout {
                        required property string modelData

                        Layout.fillWidth: true
                        Layout.leftMargin: Kirigami.Units.largeSpacing

                        spacing: Kirigami.Units.smallSpacing

                        QQC2.Label {
                            Layout.alignment: Qt.AlignTop
                            text: "•"
                        }

                        QQC2.Label {
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            text: parent.modelData
                        }
                    }
                }

                QQC2.Label {
                    Layout.fillWidth: true
                    Layout.topMargin: Kirigami.Units.largeSpacing

                    visible: prompt.deviceSelectable
                    wrapMode: Text.WordWrap
                    text: i18nc("Mobile Connection Wizard", "Create a connection for this mobile broadband device:")
                }

                QQC2.ComboBox {
                    Layout.fillWidth: true

                    visible: prompt.deviceSelectable

                    model: prompt.devices
                    currentIndex: prompt.selectedDevice
                    onActivated: index => prompt.selectedDevice = index
                }

                Item {
                    Layout.fillHeight: true
                }
            }

            /* Country page */
            ColumnLayout {
                spacing: Kirigami.Units.smallSpacing

                QQC2.Label {
                    Layout.fillWidth: true
                    text: i18nc("Mobile Connection Wizard", "Country List:")
                }

                QQC2.ScrollView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    ListView {
                        id: countryList

                        clip: true
                        model: prompt.countries
                        currentIndex: prompt.selectedCountry

                        onCurrentIndexChanged: positionViewAtIndex(currentIndex, ListView.Contain)

                        delegate: QQC2.ItemDelegate {
                            required property int index
                            required property string modelData

                            width: countryList.width
                            text: modelData
                            highlighted: ListView.isCurrentItem

                            onClicked: prompt.selectedCountry = index
                        }
                    }
                }
            }

            /* Providers page */
            ColumnLayout {
                spacing: Kirigami.Units.smallSpacing

                QQC2.RadioButton {
                    Layout.fillWidth: true

                    enabled: prompt.providerListAvailable
                    checked: !prompt.manualProvider
                    text: i18nc("Mobile Connection Wizard", "Select your provider from a list:")

                    onToggled: {
                        if (checked) {
                            prompt.manualProvider = false;
                        }
                    }
                }

                QQC2.ScrollView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    ListView {
                        id: providerList

                        clip: true
                        enabled: prompt.providerListAvailable
                        model: prompt.providers
                        currentIndex: prompt.selectedProvider

                        onCurrentIndexChanged: positionViewAtIndex(currentIndex, ListView.Contain)

                        delegate: QQC2.ItemDelegate {
                            required property int index
                            required property string modelData

                            width: providerList.width
                            text: modelData
                            highlighted: ListView.isCurrentItem

                            onClicked: prompt.selectedProvider = index
                        }
                    }
                }

                QQC2.RadioButton {
                    Layout.fillWidth: true

                    checked: prompt.manualProvider
                    text: i18nc("Mobile Connection Wizard", "I cannot find my provider and I wish to enter it manually:")

                    onToggled: {
                        if (checked) {
                            prompt.manualProvider = true;
                        }
                    }
                }

                QQC2.TextField {
                    Layout.fillWidth: true

                    text: prompt.manualProviderName

                    // Typing here is the answer, so it picks the manual option
                    // rather than making the user click the radio button first.
                    onTextEdited: {
                        prompt.manualProvider = true;
                        prompt.manualProviderName = text;
                    }
                }
            }

            /* Plan page */
            ColumnLayout {
                spacing: Kirigami.Units.smallSpacing

                QQC2.Label {
                    Layout.fillWidth: true
                    text: i18nc("Mobile Connection Wizard", "Select your plan:")
                }

                QQC2.ComboBox {
                    Layout.fillWidth: true

                    model: prompt.plans
                    currentIndex: prompt.selectedPlan
                    onActivated: index => prompt.selectedPlan = index
                }

                QQC2.Label {
                    Layout.fillWidth: true
                    Layout.topMargin: Kirigami.Units.largeSpacing

                    text: i18nc("Mobile Connection Wizard", "Selected plan APN (Access Point Name):")
                }

                QQC2.TextField {
                    Layout.fillWidth: true

                    enabled: prompt.apnEditable
                    text: prompt.apn
                    onTextEdited: prompt.apn = text
                }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.topMargin: Kirigami.Units.largeSpacing

                    spacing: Kirigami.Units.largeSpacing

                    Kirigami.Icon {
                        Layout.alignment: Qt.AlignTop

                        source: "dialog-warning"
                        implicitWidth: Kirigami.Units.iconSizes.medium
                        implicitHeight: Kirigami.Units.iconSizes.medium
                    }

                    QQC2.Label {
                        Layout.fillWidth: true

                        wrapMode: Text.WordWrap
                        text: i18nc("Mobile Connection Wizard", "Warning: Selecting an incorrect plan may result in billing issues for your broadband account or may prevent connectivity.\n\nIf you are unsure of your plan please ask your provider for your plan's APN.")
                    }
                }

                Item {
                    Layout.fillHeight: true
                }
            }

            /* Confirm page */
            ColumnLayout {
                spacing: Kirigami.Units.smallSpacing

                QQC2.Label {
                    Layout.fillWidth: true

                    wrapMode: Text.WordWrap
                    text: i18nc("Mobile Connection Wizard", "Your mobile broadband connection is configured with the following settings:")
                }

                QQC2.Label {
                    Layout.fillWidth: true
                    Layout.topMargin: Kirigami.Units.largeSpacing

                    text: i18nc("Mobile Connection Wizard", "Your Provider:")
                }

                QQC2.Label {
                    Layout.fillWidth: true
                    Layout.leftMargin: Kirigami.Units.largeSpacing

                    wrapMode: Text.WordWrap
                    text: prompt.confirmProvider
                }

                QQC2.Label {
                    Layout.fillWidth: true
                    Layout.topMargin: Kirigami.Units.largeSpacing

                    visible: prompt.planShown
                    text: i18nc("Mobile Connection Wizard", "Your Plan:")
                }

                QQC2.Label {
                    Layout.fillWidth: true
                    Layout.leftMargin: Kirigami.Units.largeSpacing

                    visible: prompt.planShown
                    wrapMode: Text.WordWrap
                    text: prompt.confirmPlan
                }

                QQC2.Label {
                    Layout.fillWidth: true
                    Layout.leftMargin: Kirigami.Units.largeSpacing

                    visible: prompt.planShown
                    enabled: false
                    wrapMode: Text.WordWrap
                    text: prompt.confirmApn
                }

                Item {
                    Layout.fillHeight: true
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true

            spacing: Kirigami.Units.smallSpacing

            QQC2.Button {
                text: i18nc("@action:button", "Cancel")
                icon.name: "dialog-cancel"
                onClicked: prompt.reject()
            }

            Item {
                Layout.fillWidth: true
            }

            QQC2.Button {
                text: i18nc("@action:button Go to the previous wizard page", "Back")
                icon.name: "go-previous"
                enabled: !prompt.onFirstPage
                onClicked: prompt.back()
            }

            QQC2.Button {
                text: prompt.onLastPage ? i18nc("@action:button", "Finish") : i18nc("@action:button Go to the next wizard page", "Next")
                icon.name: prompt.onLastPage ? "dialog-ok-apply" : "go-next"
                enabled: prompt.canAdvance
                onClicked: prompt.onLastPage ? prompt.accept() : prompt.next()
            }
        }
    }
}
