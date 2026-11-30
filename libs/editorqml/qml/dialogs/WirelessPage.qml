/*
      SPDX-FileCopyrightText: 2026 Tushar Gupta <tushar.197712@gmail.com>

      SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
  */

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.plasma.networkmanagement.editorqml as PlasmaNMQ

ColumnLayout {
    id: root

    anchors.fill: parent

    QQC2.TabBar {
        id: tabBar
        Layout.fillWidth: true

        QQC2.TabButton {
            text: i18nc("@title", "General")
        }
        QQC2.TabButton {
            text: i18nc("@title", "Wi-Fi")
        }
        QQC2.TabButton {
            text: i18nc("@title", "Wi-Fi Security")
        }
        QQC2.TabButton {
            text: i18nc("@title", "IPv4")
        }
        QQC2.TabButton {
            text: i18nc("@title", "IPv6")
        }
    }

    StackLayout {
        Layout.fillWidth: true
        Layout.fillHeight: true
        currentIndex: tabBar.currentIndex

        Item {
            PlasmaNMQ.GeneralSettings {
                anchors.fill: parent
                setting: kcm.generalSettings
            }
        }

        Item {
            PlasmaNMQ.WifiConnectionSettings {
                anchors.fill: parent
                setting: kcm.wifiSetting
            }
        }

        PlasmaNMQ.EditorScrollView {
            id: securityView

            leftPadding: 0
            rightPadding: 0
            contentHeight: securityForm.implicitHeight

            PlasmaNMQ.WifiSecurityForm {
                id: securityForm

                width: securityView.availableWidth
                wifiSetting: kcm.wifiSecurity
                setting8021x: kcm.wifiSecurity.setting8021x
            }
        }

        Item {
            PlasmaNMQ.IPv4Settings {
                anchors.fill: parent
                setting: kcm.ipv4Settings
            }
        }

        Item {
            PlasmaNMQ.IPv6Settings {
                anchors.fill: parent
                setting: kcm.ipv6Settings
            }
        }
    }
}
