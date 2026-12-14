/*
    SPDX-FileCopyrightText: 2026 Tushar Gupta <tushar.197712@gmail.com>

    SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
*/

import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.plasma.networkmanagement.editorqml as PlasmaNMQ

ColumnLayout {
    id: root

    property var setting: null

    spacing: Kirigami.Units.largeSpacing

    PlasmaNMQ.PasswordField {
        Layout.fillWidth: true

        visible: root.setting.passwordRequired

        passwordLabel: i18n("Password:")

        password: root.setting.password
        onPasswordEdited: password => root.setting.password = password
    }

    PlasmaNMQ.PasswordField {
        Layout.fillWidth: true

        visible: root.setting.otpRequired

        // The gateway names its own token when it sends a challenge along.
        passwordLabel: root.setting.otpLabel || i18n("Token:")

        password: root.setting.otp
        onPasswordEdited: password => root.setting.otp = password
    }
}
