/*
      SPDX-FileCopyrightText: 2026 Tushar Gupta <tushar.197712@gmail.com>

      SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
*/

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.plasma.networkmanagement.editorqml

EditorScrollView {
    id: root

    required property IPv6Setting setting

    contentHeight: form.implicitHeight

    Kirigami.Form {
        id: form

        width: root.availableWidth

        Kirigami.FormGroup {
            Kirigami.FormEntry {
                title: i18nc("@label", "Method:")
                contentItem: QQC2.ComboBox {
                    Layout.fillWidth: true

                    model: [i18nc("@item:inlistbox IPv6 method", "Automatic"), i18nc("@item:inlistbox IPv6 method", "Automatic (Only addresses)"), i18nc("@item:inlistbox IPv6 method", "Automatic (Only DHCP)"), i18nc("@item:inlistbox IPv6 method", "Link-Local"), i18nc("@item:inlistbox like in use Manual configuration", "Manual"), i18nc("@item:inlistbox like in this setting is Ignored", "Ignored"), i18nc("@item:inlistbox like in this setting is Disabled", "Disabled")]

                    currentIndex: root.setting.method
                    onActivated: root.setting.method = currentIndex

                    hoverEnabled: true
                    QQC2.ToolTip.visible: hovered
                    QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                    QQC2.ToolTip.text: i18n("How to configure the IPv6 address:\n• Automatic: obtain address and DNS automatically (via SLAAC and/or DHCPv6)\n• Automatic (Only addresses): obtain address automatically but configure DNS manually\n• Automatic (Only DHCP): obtain address and DNS via DHCPv6 only (ignore SLAAC)\n• Link-Local: use automatic link-local addressing (fe80::/10)\n• Manual: enter a static IP address\n• Ignored: skip IPv6 configuration but allow connection\n• Disabled: turn off IPv6 completely")
                }
            }

            Kirigami.FormEntry {
                title: root.setting.dnsLabel
                enabled: root.setting.dnsEnabled
                contentItem: RowLayout {
                    Kirigami.FormData.buddyFor: dnsField
                    Layout.fillWidth: true
                    spacing: Kirigami.Units.smallSpacing


                    QQC2.TextField {
                        id: dnsField

                        Layout.fillWidth: true

                        text: root.setting.dns
                        onTextEdited: root.setting.dns = text

                        hoverEnabled: true
                        QQC2.ToolTip.visible: hovered
                        QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                        QQC2.ToolTip.text: i18n("Use this field to specify the IP address(es) of one or more DNS servers. Use ',' to separate entries.")
                    }

                    QQC2.Button {
                        icon.name: "document-properties"

                        onClicked: {
                            dnsDialog.addresses = dnsField.text.length > 0 ? dnsField.text.split(",").map(s => s.trim()).filter(s => s.length > 0) : [];
                            dnsDialog.open();
                        }

                        hoverEnabled: true
                        QQC2.ToolTip.visible: hovered
                        QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                        QQC2.ToolTip.text: i18n("Edit the list of DNS servers")
                    }
                }
            }

            Kirigami.FormEntry {
                title: i18nc("@label:textbox", "Search Domains:")
                enabled: root.setting.dnsEnabled
                contentItem: RowLayout {
                    Kirigami.FormData.buddyFor: dnsSearchField
                    Layout.fillWidth: true
                    spacing: Kirigami.Units.smallSpacing


                    QQC2.TextField {
                        id: dnsSearchField

                        Layout.fillWidth: true

                        text: root.setting.dnsSearch
                        onTextEdited: root.setting.dnsSearch = text

                        hoverEnabled: true
                        QQC2.ToolTip.visible: hovered
                        QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                        QQC2.ToolTip.text: i18n("Use this field to specify one or more DNS domains to search. Use ',' to separate entries.")
                    }

                    QQC2.Button {
                        icon.name: "document-properties"

                        onClicked: {
                            searchDomainDialog.addresses = dnsSearchField.text.length > 0 ? dnsSearchField.text.split(",").map(s => s.trim()).filter(s => s.length > 0) : [];
                            searchDomainDialog.open();
                        }

                        hoverEnabled: true
                        QQC2.ToolTip.visible: hovered
                        QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                        QQC2.ToolTip.text: i18n("Edit the list of DNS domains being searched")
                    }
                }
            }

            Kirigami.FormEntry {
                title: i18nc("@label", "Privacy:")
                enabled: root.setting.privacyEnabled
                contentItem: QQC2.ComboBox {
                    Layout.fillWidth: true


                    model: [i18nc("@item:inlistbox IPv6 privacy extensions left to NetworkManager", "Default"), i18nc("@item:inlistbox privacy disabled", "Disabled"), i18nc("@item:inlistbox IPv6 privacy extensions", "Enabled (prefer public address)"), i18nc("@item:inlistbox IPv6 privacy extensions", "Enabled (prefer temporary addresses)")]

                    currentIndex: root.setting.privacy
                    onActivated: root.setting.privacy = currentIndex

                    hoverEnabled: true
                    QQC2.ToolTip.visible: hovered
                    QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                    QQC2.ToolTip.text: i18n("Configure IPv6 Privacy Extensions for SLAAC, described in RFC4941. If enabled, it makes the kernel generate a temporary IPv6 address in addition to the public one generated from MAC address via modified EUI-64.")
                }
            }

            Kirigami.FormEntry {
                title: i18nc("@label", "Route Metric:")
                contentItem: QQC2.SpinBox {
                    Layout.fillWidth: true

                    from: -1
                    to: 2147483647
                    editable: true

                    value: root.setting.routeMetric
                    onValueModified: root.setting.routeMetric = value

                    textFromValue: (value, locale) => Number(value).toLocaleString(locale, 'f', 0)

                    valueFromText: (text, locale) => {
                        const digits = text.replace(/[^0-9-]/g, "");
                        const parsed = parseInt(digits, 10);

                        if (isNaN(parsed))
                            return -1;

                        return Math.max(-1, Math.min(parsed, 2147483647));
                    }

                    hoverEnabled: true

                    QQC2.ToolTip.visible: hovered
                    QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                    QQC2.ToolTip.text: i18n("A score that helps choose the best path for data packets to reach their destination, based on factors like distance, delay, and reliability.\n\nDefault value -1 means that NetworkManager gets to choose and manage the actual metric of the route.")
                }
            }
        }

        Kirigami.FormGroup {
            title: i18nc("@title:group", "Addresses")
            visible: root.setting.addressTableEnabled

            Kirigami.FormEntry {
                fullWidth: true
                contentItem: ColumnLayout {
                    QQC2.Frame {
                        Layout.fillWidth: true
                        Layout.preferredHeight: Kirigami.Units.gridUnit * 7
                        Layout.preferredWidth: Kirigami.Units.gridUnit * 20

                        padding: 0

                        GridLayout {
                            anchors.fill: parent

                            columns: 2
                            rowSpacing: 0
                            columnSpacing: 0

                            Item {
                                Layout.preferredWidth: addressVerticalHeader.width
                                Layout.preferredHeight: addressHorizontalHeader.height
                            }

                            QQC2.HorizontalHeaderView {
                                id: addressHorizontalHeader

                                Layout.fillWidth: true

                                syncView: addressTable
                                clip: true
                            }

                            QQC2.VerticalHeaderView {
                                id: addressVerticalHeader

                                Layout.fillHeight: true

                                syncView: addressTable
                                clip: true
                            }

                            TableView {
                                id: addressTable

                                Layout.fillWidth: true
                                Layout.fillHeight: true

                                clip: true
                                rowSpacing: 1
                                columnSpacing: 1

                                model: root.setting.addressModel

                                selectionModel: ItemSelectionModel {
                                    id: addressSelection

                                    model: addressTable.model
                                }

                                onWidthChanged: Qt.callLater(addressTable.forceLayout)

                                columnWidthProvider: function (column) {
                                    if (column === Ipv6RouteTableModel.MetricColumn)
                                        return 0;

                                    const available = addressTable.width - addressTable.columnSpacing * 2;
                                    return Math.max(Kirigami.Units.gridUnit * 6, available / 3);
                                }

                                delegate: QQC2.TextField {
                                    id: addressCell

                                    required property int row
                                    required property int column
                                    required property var display

                                    text: addressCell.display === undefined ? "" : addressCell.display

                                    placeholderText: {
                                        switch (addressCell.column) {
                                        case Ipv6RouteTableModel.AddressColumn:
                                            return i18nc("@info:placeholder", "2001:db8::1");
                                        case Ipv6RouteTableModel.PrefixColumn:
                                            return i18nc("@info:placeholder IPv6 prefix length", "64");
                                        default:
                                            return i18nc("@info:placeholder optional field", "Optional");
                                        }
                                    }

                                    validator: addressCell.column === Ipv6RouteTableModel.PrefixColumn ? prefixValidator : null

                                    onActiveFocusChanged: if (activeFocus)
                                        addressSelection.setCurrentIndex(addressTable.model.index(addressCell.row, addressCell.column), ItemSelectionModel.ClearAndSelect)

                                    onEditingFinished: {
                                        if (addressCell.column === Ipv6RouteTableModel.PrefixColumn) {
                                            const parsed = parseInt(text, 10);
                                            const prefix = isNaN(parsed) ? 0 : Math.min(parsed, 128);
                                            root.setting.addressModel.setRouteField(addressCell.row, addressCell.column, prefix);
                                            text = Number(prefix).toFixed(0);
                                        } else {
                                            root.setting.addressModel.setRouteField(addressCell.row, addressCell.column, text);
                                            if (addressCell.column === Ipv6RouteTableModel.AddressColumn)
                                                root.setting.suggestPrefixForAddress(addressCell.row);
                                        }
                                    }
                                }
                            }
                        }
                    }

                    RowLayout {
                        Layout.alignment: Qt.AlignRight
                        spacing: Kirigami.Units.smallSpacing

                        QQC2.Button {
                            text: i18nc("@action:button Add an entry", "Add")
                            icon.name: "list-add"

                            onClicked: root.setting.addressModel.addRoute()
                        }

                        QQC2.Button {
                            text: i18nc("@action:button Remove an entry", "Remove")
                            icon.name: "list-remove"

                            enabled: addressSelection.hasSelection

                            onClicked: root.setting.addressModel.removeRoute(addressSelection.currentIndex.row)
                        }
                    }
                }
            }
        }

        Kirigami.FormGroup {
            Kirigami.FormEntry {
                enabled: root.setting.ipv6RequiredEnabled
                contentItem: QQC2.CheckBox {
                    Layout.fillWidth: true

                    text: i18n("IPv6 is required for this connection")


                    checked: root.setting.ipv6Required
                    onToggled: root.setting.ipv6Required = checked

                    hoverEnabled: true
                    QQC2.ToolTip.visible: hovered
                    QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                    QQC2.ToolTip.text: i18n("When connecting to IPv4-capable networks, allows the connection to complete if IPv6 configuration fails but IPv4 configuration succeeds")
                }
            }

            Kirigami.FormEntry {
                fullWidth: true
                contentItem: RowLayout {
                    spacing: Kirigami.Units.smallSpacing
                    Item {
                        Layout.fillWidth: true
                    }

                    QQC2.Button {
                        text: i18nc("@action:button", "Routes…")

                        enabled: root.setting.routesEnabled

                        onClicked: routesDialog.open()
                    }
                }
            }
        }
    }

    RegularExpressionValidator {
        id: prefixValidator

        regularExpression: /^(1[01][0-9]|12[0-8]|[1-9][0-9]|[0-9])$/
    }

    IPv6Routes {
        id: routesDialog

        setting: root.setting
    }

    DnsList {
        id: dnsDialog

        validate: text => root.setting.isValidAddress(text)

        onAccepted: root.setting.dns = addresses.join(",")
    }

    SearchDomainList {
        id: searchDomainDialog

        onAccepted: root.setting.dnsSearch = addresses.join(",")
    }
}
