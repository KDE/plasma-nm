/*
    SPDX-FileCopyrightText: 2026 Tushar Gupta <tushar.197712@gmail.com>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.plasma.networkmanagement.editorqml as PlasmaNMQ

ColumnLayout {
    id: root

    property var setting: null

    spacing: Kirigami.Units.largeSpacing

    PlasmaNMQ.PasswordField {
        Layout.fillWidth: true

        visible: root.setting.userPasswordRequired

        passwordLabel: i18n("User Password:")

        password: root.setting.userPassword
        onPasswordEdited: password => root.setting.userPassword = password
    }

    PlasmaNMQ.PasswordField {
        Layout.fillWidth: true

        visible: root.setting.groupPasswordRequired

        passwordLabel: i18n("Group Password:")

        password: root.setting.groupPassword
        onPasswordEdited: password => root.setting.groupPassword = password
    }
}
