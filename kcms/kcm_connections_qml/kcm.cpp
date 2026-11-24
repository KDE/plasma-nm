/*
      SPDX-FileCopyrightText: 2016 Jan Grulich <jgrulich@redhat.com>
      SPDX-FileCopyrightText: 2026 Tushar Gupta <tushar.197712@gmail.com>

      SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
*/

#include "kcm.h"
#include "configuration.h"
#include "plasma_nm_kcm_qml.h"
#include "uiutils.h"
#include "vpnc.h"
#include "vpnvirtualbase.h"

#include <KLocalizedString>
#include <KMessageBox>
#include <KNotification>
#include <KPluginFactory>

#include <NetworkManagerQt/ActiveConnection>
#include <NetworkManagerQt/Connection>
#include <NetworkManagerQt/ConnectionSettings>
#include <NetworkManagerQt/GenericTypes>
#include <NetworkManagerQt/Ipv4Setting>
#include <NetworkManagerQt/Ipv6Setting>
#include <NetworkManagerQt/Manager>
#include <NetworkManagerQt/Settings>
#include <NetworkManagerQt/WiredSetting>
#include <NetworkManagerQt/WirelessDevice>
#include <NetworkManagerQt/WirelessSetting>

#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>

#include <kquickconfigmodule.h>
#include <networkmanagerqt/connectionsettings.h>

K_PLUGIN_CLASS_WITH_JSON(KCMNetworkManagementQml, "kcm_networkmanagement_qml.json")

KCMNetworkManagementQml::KCMNetworkManagementQml(QObject *parent, const KPluginMetaData &data)
    : KQuickConfigModule(parent, data)
    , m_handler(new Handler(this))
    , m_wifiSecurity(new WifiSecuritySetting(this))
    , m_security8021xSetting(new Security8021xSetting(this))
    , m_connectionStatus(new ConnectionStatus(this))
    , m_generalSettings(new GeneralSetting(this))
    , m_wifiSetting(new WifiSetting(this))
    , m_wiredSetting(new WiredSetting(this))
    , m_ipv4Settings(new IPv4Settings(this))
    , m_ipv6Settings(new IPv6Settings(this))
    , m_vpnSshSetting(new SshSetting(this))
    , m_vpnSstpSetting(new SstpSetting(this))
    , m_vpnVpncSetting(new VpncSetting(this))
    , m_vpnFortisslvpnSetting(new FortisslvpnSetting(this))
    , m_vpnIodineSetting(new IodineSetting(this))
    , m_vpnLibreswanSetting(new LibreswanSetting(this))
    , m_vpnStrongswanSetting(new StrongswanSetting(this))
    , m_vpnL2tpSetting(new L2tpSetting(this))
    , m_vpnPptpSetting(new PptpSetting(this))
    , m_vpnOpenconnectSetting(new OpenconnectSetting(this))
    , m_vpnOpenvpnSetting(new OpenvpnSetting(this))
    , m_wireguardSetting(new WireguardSetting(this))
    , m_timer(new QTimer(this))
{
    // constant map with its connection type and security Type
    m_secretsHandlers = {
        {QStringLiteral("802-11-wireless-security"),
         [this](const NetworkManager::Setting::Ptr &setting) {
             m_wifiSecurity->loadSecrets(setting.staticCast<NetworkManager::WirelessSecuritySetting>(), nullptr);
         }},
        {QStringLiteral("802-1x"),
         [this](const NetworkManager::Setting::Ptr &setting) {
             if (m_connectionType == NetworkManager::ConnectionSettings::Wireless) {
                 m_wifiSecurity->loadSecrets(
                     m_currentSettings->setting(NetworkManager::Setting::WirelessSecurity).staticCast<NetworkManager::WirelessSecuritySetting>(),
                     setting.staticCast<NetworkManager::Security8021xSetting>());
             } else {
                 m_security8021xSetting->loadSecrets(setting);
             }
         }},
        {QStringLiteral("wireguard"),
         [this](const NetworkManager::Setting::Ptr &setting) {
             m_wireguardSetting->loadSecrets(setting);
         }},
        {QStringLiteral("vpn"),
         [this](const NetworkManager::Setting::Ptr &setting) {
             const NetworkManager::VpnSetting::Ptr vpnSetting = setting.staticCast<NetworkManager::VpnSetting>();

             if (m_vpnServiceType == m_vpnSshSetting->serviceType()) {
                 m_vpnSshSetting->loadSecrets(vpnSetting);
             } else if (m_vpnServiceType == m_vpnSstpSetting->serviceType()) {
                 m_vpnSstpSetting->loadSecrets(vpnSetting);
             } else if (m_vpnServiceType == m_vpnVpncSetting->serviceType()) {
                 m_vpnVpncSetting->loadSecrets(vpnSetting);
             } else if (m_vpnServiceType == m_vpnFortisslvpnSetting->serviceType()) {
                 m_vpnFortisslvpnSetting->loadSecrets(vpnSetting);
             } else if (m_vpnServiceType == m_vpnIodineSetting->serviceType()) {
                 m_vpnIodineSetting->loadSecrets(vpnSetting);
             } else if (m_vpnServiceType == m_vpnLibreswanSetting->serviceType()) {
                 m_vpnLibreswanSetting->loadSecrets(vpnSetting);
             } else if (m_vpnServiceType == m_vpnStrongswanSetting->serviceType()) {
                 m_vpnStrongswanSetting->loadSecrets(vpnSetting);
             } else if (m_vpnServiceType == m_vpnL2tpSetting->serviceType()) {
                 m_vpnL2tpSetting->loadSecrets(vpnSetting);
             } else if (m_vpnServiceType == m_vpnPptpSetting->serviceType()) {
                 m_vpnPptpSetting->loadSecrets(vpnSetting);
             } else if (m_vpnServiceType == m_vpnOpenconnectSetting->serviceType()) {
                 m_vpnOpenconnectSetting->loadSecrets(vpnSetting);
             } else if (m_vpnServiceType == m_vpnOpenvpnSetting->serviceType()) {
                 m_vpnOpenvpnSetting->loadSecrets(vpnSetting);
             }
         }},
    };

    connect(this, &KCMNetworkManagementQml::connectionNameChanged, this, &KCMNetworkManagementQml::connectionValidChanged);
    connect(this, &KCMNetworkManagementQml::connectionTypeChanged, this, &KCMNetworkManagementQml::connectionValidChanged);
    connect(this, &KCMNetworkManagementQml::vpnServiceTypeChanged, this, &KCMNetworkManagementQml::connectionValidChanged);
    connect(this, &KCMNetworkManagementQml::wiredSecurityEnabledChanged, this, &KCMNetworkManagementQml::connectionValidChanged);

    // Check if we can use AP mode to identify security type
    bool foundInactive = false;
    NetworkManager::WirelessDevice::Ptr wifiDev;

    for (const NetworkManager::Device::Ptr &device : NetworkManager::networkInterfaces()) {
        if (device->type() == NetworkManager::Device::Wifi) {
            wifiDev = device.objectCast<NetworkManager::WirelessDevice>();
            if (wifiDev) {
                if (!wifiDev->isActive()) {
                    foundInactive = true;
                } else {
                    // Prefer previous device if it was inactive
                    if (foundInactive) {
                        break;
                    }
                }

                if (wifiDev->wirelessCapabilities().testFlag(NetworkManager::WirelessDevice::ApCap)) {
                    m_useApMode = true;
                }

                // We prefer inactive wireless card with AP capabilities
                if (foundInactive && m_useApMode) {
                    break;
                }
            }
        }
    }

    NetworkManager::Connection::Ptr selectedConnection;

    // Pre-select the currently active primary connection
    if (auto active = NetworkManager::primaryConnection(); active && active->isValid()) {
        selectedConnection = active->connection();
        if (selectedConnection) {
            qCDebug(PLASMA_NM_KCM_QML_LOG) << "Selecting active connection:" << selectedConnection->uuid();
        }
    }

    // Select the very first connection as a fallback
    if (!selectedConnection || !selectedConnection->isValid()) {
        NetworkManager::Connection::List connectionList = NetworkManager::listConnections();
        std::sort(connectionList.begin(), connectionList.end(), [](const NetworkManager::Connection::Ptr &left, const NetworkManager::Connection::Ptr &right) {
            const QString leftName = left->settings()->id();
            const UiUtils::SortedConnectionType leftType = UiUtils::connectionTypeToSortedType(left->settings()->connectionType());
            const QDateTime leftDate = left->settings()->timestamp();

            const QString rightName = right->settings()->id();
            const UiUtils::SortedConnectionType rightType = UiUtils::connectionTypeToSortedType(right->settings()->connectionType());
            const QDateTime rightDate = right->settings()->timestamp();

            if (leftType < rightType) {
                return true;
            } else if (leftType > rightType) {
                return false;
            }

            if (leftDate > rightDate) {
                return true;
            } else if (leftDate < rightDate) {
                return false;
            }

            if (QString::localeAwareCompare(leftName, rightName) > 0) {
                return true;
            } else {
                return false;
            }
        });

        for (const NetworkManager::Connection::Ptr &connection : connectionList) {
            const NetworkManager::ConnectionSettings::ConnectionType type = connection->settings()->connectionType();
            if (UiUtils::isConnectionTypeSupported(type)) {
                selectedConnection = connection;
                qCDebug(PLASMA_NM_KCM_QML_LOG) << "Selecting first connection:" << connection->uuid();
                break;
            }
        }
    }

    if (selectedConnection && selectedConnection->isValid()) {
        onSelectedConnectionChanged(selectedConnection->path());
    } else {
        qCDebug(PLASMA_NM_KCM_QML_LOG) << "Cannot preselect a connection";
    }

    connect(m_wifiSecurity, &WifiSecuritySetting::validChanged, this, [this]() {
        if (m_wifiSecurity->isValid()) {
            kcmChanged(true);
        }
        Q_EMIT connectionValidChanged();
    });

    connect(m_generalSettings, &GeneralSetting::validChanged, this, [this]() {
        kcmChanged(true);
        Q_EMIT connectionValidChanged();
    });

    connect(m_wifiSetting, &WifiSetting::validChanged, this, [this]() {
        if (m_wifiSetting->isValid()) {
            kcmChanged(true);
        }
        Q_EMIT connectionValidChanged();
    });

    connect(m_wiredSetting, &WiredSetting::validChanged, this, [this]() {
        if (m_wiredSetting->isValid()) {
            kcmChanged(true);
        }
        Q_EMIT connectionValidChanged();
    });

    connect(m_security8021xSetting, &Security8021xSetting::validChanged, this, [this]() {
        if (m_security8021xSetting->isValid()) {
            kcmChanged(true);
        }
        Q_EMIT connectionValidChanged();
    });

    connect(m_ipv4Settings, &IPv4Settings::validChanged, this, [this]() {
        if (m_ipv4Settings->isValid()) {
            kcmChanged(true);
        }
        Q_EMIT connectionValidChanged();
    });

    connect(m_ipv6Settings, &IPv6Settings::validChanged, this, [this]() {
        if (m_ipv6Settings->isValid()) {
            kcmChanged(true);
        }
        Q_EMIT connectionValidChanged();
    });

    connect(m_vpnSshSetting, &SshSetting::validChanged, this, [this]() {
        if (m_vpnSshSetting->isValid()) {
            kcmChanged(true);
        }
        Q_EMIT connectionValidChanged();
    });

    connect(m_vpnSstpSetting, &SstpSetting::validChanged, this, [this]() {
        if (m_vpnSstpSetting->isValid()) {
            kcmChanged(true);
        }
        Q_EMIT connectionValidChanged();
    });

    connect(m_vpnVpncSetting, &VpncSetting::validChanged, this, [this]() {
        if (m_vpnVpncSetting->isValid()) {
            kcmChanged(true);
        }
        Q_EMIT connectionValidChanged();
    });

    connect(m_vpnFortisslvpnSetting, &FortisslvpnSetting::validChanged, this, [this]() {
        if (m_vpnFortisslvpnSetting->isValid()) {
            kcmChanged(true);
        }
        Q_EMIT connectionValidChanged();
    });

    connect(m_vpnIodineSetting, &IodineSetting::validChanged, this, [this]() {
        if (m_vpnIodineSetting->isValid()) {
            kcmChanged(true);
        }
        Q_EMIT connectionValidChanged();
    });

    connect(m_vpnLibreswanSetting, &LibreswanSetting::validChanged, this, [this]() {
        if (m_vpnLibreswanSetting->isValid()) {
            kcmChanged(true);
        }
        Q_EMIT connectionValidChanged();
    });

    connect(m_vpnStrongswanSetting, &StrongswanSetting::validChanged, this, [this]() {
        if (m_vpnStrongswanSetting->isValid()) {
            kcmChanged(true);
        }
        Q_EMIT connectionValidChanged();
    });

    connect(m_vpnL2tpSetting, &L2tpSetting::validChanged, this, [this]() {
        if (m_vpnL2tpSetting->isValid()) {
            kcmChanged(true);
        }
        Q_EMIT connectionValidChanged();
    });

    connect(m_vpnPptpSetting, &PptpSetting::validChanged, this, [this]() {
        if (m_vpnPptpSetting->isValid()) {
            kcmChanged(true);
        }
        Q_EMIT connectionValidChanged();
    });

    connect(m_vpnOpenconnectSetting, &OpenconnectSetting::validChanged, this, [this]() {
        if (m_vpnOpenconnectSetting->isValid()) {
            kcmChanged(true);
        }
        Q_EMIT connectionValidChanged();
    });

    connect(m_wireguardSetting, &WireguardSetting::validChanged, this, [this]() {
        if (m_wireguardSetting->isValid()) {
            kcmChanged(true);
        }
        Q_EMIT connectionValidChanged();
    });

    connect(m_vpnOpenvpnSetting, &OpenvpnSetting::validChanged, this, [this]() {
        if (m_vpnOpenvpnSetting->isValid()) {
            kcmChanged(true);
        }
        Q_EMIT connectionValidChanged();
    });

    connect(NetworkManager::settingsNotifier(),
            &NetworkManager::SettingsNotifier::connectionAdded,
            this,
            &KCMNetworkManagementQml::onConnectionAdded,
            Qt::UniqueConnection);

    // Initialize first scan and then scan every 15 seconds
    m_handler->requestScan();
    m_timer->setInterval(15000);
    connect(m_timer, &QTimer::timeout, this, [this]() {
        m_handler->requestScan();
    });
    m_timer->start();
}

KCMNetworkManagementQml::~KCMNetworkManagementQml() = default;

IPv4Settings *KCMNetworkManagementQml::ipv4Settings() const
{
    return m_ipv4Settings;
}

IPv6Settings *KCMNetworkManagementQml::ipv6Settings() const
{
    return m_ipv6Settings;
}

SshSetting *KCMNetworkManagementQml::vpnSshSetting() const
{
    return m_vpnSshSetting;
}

SstpSetting *KCMNetworkManagementQml::vpnSstpSetting() const
{
    return m_vpnSstpSetting;
}

VpncSetting *KCMNetworkManagementQml::vpnVpncSetting() const
{
    return m_vpnVpncSetting;
}

FortisslvpnSetting *KCMNetworkManagementQml::vpnFortisslvpnSetting() const
{
    return m_vpnFortisslvpnSetting;
}

IodineSetting *KCMNetworkManagementQml::vpnIodineSetting() const
{
    return m_vpnIodineSetting;
}

LibreswanSetting *KCMNetworkManagementQml::vpnLibreswanSetting() const
{
    return m_vpnLibreswanSetting;
}

StrongswanSetting *KCMNetworkManagementQml::vpnStrongswanSetting() const
{
    return m_vpnStrongswanSetting;
}

L2tpSetting *KCMNetworkManagementQml::vpnL2tpSetting() const
{
    return m_vpnL2tpSetting;
}

PptpSetting *KCMNetworkManagementQml::vpnPptpSetting() const
{
    return m_vpnPptpSetting;
}

OpenconnectSetting *KCMNetworkManagementQml::vpnOpenconnectSetting() const
{
    return m_vpnOpenconnectSetting;
}

OpenvpnSetting *KCMNetworkManagementQml::vpnOpenvpnSetting() const
{
    return m_vpnOpenvpnSetting;
}

WireguardSetting *KCMNetworkManagementQml::wireguardSetting() const
{
    return m_wireguardSetting;
}

QString KCMNetworkManagementQml::vpnServiceType() const
{
    return m_vpnServiceType;
}

QString KCMNetworkManagementQml::connectionName() const
{
    return m_connectionName;
}

void KCMNetworkManagementQml::setConnectionName(const QString &name)
{
    if (m_connectionName == name) {
        return;
    }

    m_connectionName = name;
    Q_EMIT connectionNameChanged();

    kcmChanged(true);
}

bool KCMNetworkManagementQml::vpnSettingValid() const
{
    const QList<VpnSettingBase *> vpnSettings = {
        m_vpnSshSetting,
        m_vpnSstpSetting,
        m_vpnVpncSetting,
        m_vpnFortisslvpnSetting,
        m_vpnIodineSetting,
        m_vpnLibreswanSetting,
        m_vpnStrongswanSetting,
        m_vpnL2tpSetting,
        m_vpnPptpSetting,
        m_vpnOpenconnectSetting,
        m_vpnOpenvpnSetting,
    };

    for (const VpnSettingBase *setting : vpnSettings) {
        if (setting && m_vpnServiceType == setting->serviceType()) {
            return setting->isValid();
        }
    }

    return true;
}

bool KCMNetworkManagementQml::connectionValid() const
{
    if (m_connectionName.isEmpty()) {
        return false;
    }

    if (!m_ipv4Settings->isValid() || !m_ipv6Settings->isValid()) {
        return false;
    }

    switch (m_connectionType) {
    case NetworkManager::ConnectionSettings::Wireless:
        return m_wifiSetting->isValid() && m_wifiSecurity->isValid();

    case NetworkManager::ConnectionSettings::Wired:
        return m_wiredSetting->isValid() && (!m_security8021xEnabled || m_security8021xSetting->isValid());

    case NetworkManager::ConnectionSettings::WireGuard:
        return m_wireguardSetting->isValid();

    case NetworkManager::ConnectionSettings::Vpn:
        return vpnSettingValid();

    default:
        return true;
    }
}

GeneralSetting *KCMNetworkManagementQml::generalSettings() const
{
    return m_generalSettings;
}
WifiSetting *KCMNetworkManagementQml::wifiSetting() const
{
    return m_wifiSetting;
}
WiredSetting *KCMNetworkManagementQml::wiredSetting() const
{
    return m_wiredSetting;
}

bool KCMNetworkManagementQml::wiredSecurityEnabled() const
{
    return m_security8021xEnabled;
}

void KCMNetworkManagementQml::setWiredSecurityEnabled(bool enabled)
{
    if (m_security8021xEnabled == enabled) {
        return;
    }
    m_security8021xEnabled = enabled;
    Q_EMIT wiredSecurityEnabledChanged();
    kcmChanged(true);
}
ConnectionStatus *KCMNetworkManagementQml::connectionStatus() const
{
    return m_connectionStatus;
}
WifiSecuritySetting *KCMNetworkManagementQml::wifiSecurity() const
{
    return m_wifiSecurity;
}

Handler *KCMNetworkManagementQml::handler() const
{
    return m_handler;
}

Security8021xSetting *KCMNetworkManagementQml::security8021xSetting() const
{
    return m_security8021xSetting;
}

bool KCMNetworkManagementQml::useApMode() const
{
    return m_useApMode;
}
void KCMNetworkManagementQml::defaults()
{
    KQuickConfigModule::defaults();
}

Enums::ConnectionType KCMNetworkManagementQml::connectionType() const
{
    switch (m_connectionType) {
    case NetworkManager::ConnectionSettings::Wireless:
        return Enums::Wireless;

    case NetworkManager::ConnectionSettings::Wired:
        return Enums::Wired;

    case NetworkManager::ConnectionSettings::WireGuard:
        return Enums::WireGuard;

    case NetworkManager::ConnectionSettings::Gsm:
        return Enums::Gsm;

    case NetworkManager::ConnectionSettings::Cdma:
        return Enums::Cdma;

    case NetworkManager::ConnectionSettings::Bluetooth:
        return Enums::Bluetooth;

    case NetworkManager::ConnectionSettings::Infiniband:
        return Enums::Infiniband;

    case NetworkManager::ConnectionSettings::Bond:
        return Enums::Bond;

    case NetworkManager::ConnectionSettings::Bridge:
        return Enums::Bridge;

    case NetworkManager::ConnectionSettings::Vlan:
        return Enums::Vlan;

    case NetworkManager::ConnectionSettings::Vpn:
        return Enums::Vpn;

    case NetworkManager::ConnectionSettings::Adsl:
        return Enums::Adsl;

    case NetworkManager::ConnectionSettings::Pppoe:
        return Enums::Pppoe;

    default:
        return Enums::UnknownConnectionType;
    }
}

void KCMNetworkManagementQml::acceptVpnImport(const QString &fileName)
{
    const ImportResult result = importVpnFile(fileName);

    if (result.success) {
        Q_EMIT importSucceeded();
    } else {
        Q_EMIT importFailed(result.errorMessage);
    }
}

void KCMNetworkManagementQml::load()
{
    if (m_currentConnectionPath.isEmpty()) {
        return;
    }

    NetworkManager::Connection::Ptr connection = NetworkManager::findConnection(m_currentConnectionPath);
    if (connection) {
        loadConnectionSettings(connection->settings());
    }

    KQuickConfigModule::load();
}

void KCMNetworkManagementQml::applyWirelessSetting(NMVariantMapMap &map)
{
    if (!map.contains(QStringLiteral("802-11-wireless"))) {
        return;
    }

    NetworkManager::ConnectionSettings settings(NetworkManager::ConnectionSettings::Wireless);
    settings.fromMap(map);

    auto securitySetting = settings.setting(NetworkManager::Setting::WirelessSecurity).staticCast<NetworkManager::WirelessSecuritySetting>();
    auto wirelessSetting = settings.setting(NetworkManager::Setting::Wireless).staticCast<NetworkManager::WirelessSetting>();

    if (securitySetting && wirelessSetting) {
        if (securitySetting->keyMgmt() != NetworkManager::WirelessSecuritySetting::Unknown) {
            wirelessSetting->setSecurity(QStringLiteral("802-11-wireless-security"));
        }

        if (securitySetting->keyMgmt() == NetworkManager::WirelessSecuritySetting::SAE && wirelessSetting->mode() == NetworkManager::WirelessSetting::Adhoc) {
            // Ad-Hoc settings as specified by the supplicant
            // Proto
            QList<NetworkManager::WirelessSecuritySetting::WpaProtocolVersion> protoVersions = securitySetting->proto();
            protoVersions << NetworkManager::WirelessSecuritySetting::Rsn;
            securitySetting->setProto(protoVersions);
            // Pairwise
            QList<NetworkManager::WirelessSecuritySetting::WpaEncryptionCapabilities> pairwiseEncrypts = securitySetting->pairwise();
            pairwiseEncrypts << NetworkManager::WirelessSecuritySetting::Ccmp;
            securitySetting->setPairwise(pairwiseEncrypts);
            // Group
            QList<NetworkManager::WirelessSecuritySetting::WpaEncryptionCapabilities> groupEncrypts = securitySetting->group();
            groupEncrypts << NetworkManager::WirelessSecuritySetting::Ccmp;
            securitySetting->setGroup(groupEncrypts);
        }

        map[QStringLiteral("802-11-wireless")] = wirelessSetting->toMap();
        if (map.contains(QStringLiteral("802-11-wireless-security"))) {
            map[QStringLiteral("802-11-wireless-security")] = securitySetting->toMap();
        }
    }
}
void KCMNetworkManagementQml::applyTypeSettings(NMVariantMapMap &map, NetworkManager::ConnectionSettings::ConnectionType type)
{
    switch (type) {
    case NetworkManager::ConnectionSettings::Wireless:
        map.insert(QStringLiteral("802-11-wireless"), m_wifiSetting->setting());

        if (m_wifiSecurity->securityType() != WifiSecuritySetting::None) {
            map.insert(QStringLiteral("802-11-wireless-security"), m_wifiSecurity->setting());

            if (m_wifiSecurity->enabled8021x()) {
                map.insert(QStringLiteral("802-1x"), m_wifiSecurity->setting8021x());
            } else {
                map.remove(QStringLiteral("802-1x"));
            }
        } else {
            map.remove(QStringLiteral("802-11-wireless-security"));
            map.remove(QStringLiteral("802-1x"));
        }

        applyWirelessSetting(map);
        break;

    case NetworkManager::ConnectionSettings::WireGuard: {
        map.insert(QStringLiteral("wireguard"), m_wireguardSetting->setting());

        QVariantMap connectionMap = map.value(QStringLiteral("connection"));
        connectionMap.insert(QStringLiteral("interface-name"), m_wireguardSetting->interfaceName());
        map.insert(QStringLiteral("connection"), connectionMap);
        break;
    }

    case NetworkManager::ConnectionSettings::Wired:
        map.insert(QStringLiteral("802-3-ethernet"), m_wiredSetting->setting());

        if (m_security8021xEnabled) {
            map.insert(QStringLiteral("802-1x"), m_security8021xSetting->setting());
        } else {
            map.remove(QStringLiteral("802-1x"));
            m_security8021xSetting->reset();
        }
        break;

    case NetworkManager::ConnectionSettings::Vpn:
        if (m_vpnServiceType == m_vpnSshSetting->serviceType()) {
            map.insert(QStringLiteral("vpn"), m_vpnSshSetting->setting());
        } else if (m_vpnServiceType == m_vpnSstpSetting->serviceType()) {
            map.insert(QStringLiteral("vpn"), m_vpnSstpSetting->setting());
        } else if (m_vpnServiceType == m_vpnVpncSetting->serviceType()) {
            map.insert(QStringLiteral("vpn"), m_vpnVpncSetting->setting());
        } else if (m_vpnServiceType == m_vpnFortisslvpnSetting->serviceType()) {
            map.insert(QStringLiteral("vpn"), m_vpnFortisslvpnSetting->setting());
        } else if (m_vpnServiceType == m_vpnIodineSetting->serviceType()) {
            map.insert(QStringLiteral("vpn"), m_vpnIodineSetting->setting());
        } else if (m_vpnServiceType == m_vpnLibreswanSetting->serviceType()) {
            map.insert(QStringLiteral("vpn"), m_vpnLibreswanSetting->setting());
        } else if (m_vpnServiceType == m_vpnStrongswanSetting->serviceType()) {
            map.insert(QStringLiteral("vpn"), m_vpnStrongswanSetting->setting());
        } else if (m_vpnServiceType == m_vpnL2tpSetting->serviceType()) {
            map.insert(QStringLiteral("vpn"), m_vpnL2tpSetting->setting());
        } else if (m_vpnServiceType == m_vpnPptpSetting->serviceType()) {
            map.insert(QStringLiteral("vpn"), m_vpnPptpSetting->setting());
        } else if (m_vpnServiceType == m_vpnOpenconnectSetting->serviceType()) {
            map.insert(QStringLiteral("vpn"), m_vpnOpenconnectSetting->setting());
        } else if (m_vpnServiceType == m_vpnOpenvpnSetting->serviceType()) {
            map.insert(QStringLiteral("vpn"), m_vpnOpenvpnSetting->setting());
        }
        break;

    default:
        break;
    }

    map.insert(QStringLiteral("ipv4"), m_ipv4Settings->setting());
    map.insert(QStringLiteral("ipv6"), m_ipv6Settings->setting());
}

void KCMNetworkManagementQml::save()
{
    if (m_pendingNewSettings) {
        m_pendingNewSettings->setId(m_connectionName);
        m_generalSettings->applyTo(m_pendingNewSettings, m_wifiSecurity);

        NMVariantMapMap map = m_pendingNewSettings->toMap();
        applyTypeSettings(map, m_pendingNewSettings->connectionType());

        m_handler->addConnection(map);

        m_pendingNewSettings.reset();
        kcmChanged(false);
        KQuickConfigModule::save();
        return;
    }

    NetworkManager::Connection::Ptr connection = NetworkManager::findConnection(m_currentConnectionPath);
    if (!connection) {
        Q_EMIT saveFailed(QStringLiteral("No connection selected"));
        return;
    }

    NetworkManager::ConnectionSettings::Ptr settings = connection->settings();

    if (!m_connectionName.isEmpty()) {
        settings->setId(m_connectionName);
    }

    m_generalSettings->applyTo(settings, m_wifiSecurity);

    NMVariantMapMap map = settings->toMap();
    applyTypeSettings(map, m_connectionType);

    qDebug() << map;
    m_handler->updateConnection(connection, map);

    kcmChanged(false);
    KQuickConfigModule::save();
}

void KCMNetworkManagementQml::onSelectedConnectionChanged(const QString &connectionPath)
{
    if (connectionPath.isEmpty()) {
        if (m_pendingNewSettings) {
            return;
        }

        m_connectionStatus->setConnectionUuid(QString());
        resetSelection();
        return;
    }

    if (connectionPath == m_currentConnectionPath) {
        return;
    }

    m_pendingNewSettings.reset();
    m_currentConnectionPath = connectionPath;
    NetworkManager::Connection::Ptr connection = NetworkManager::findConnection(connectionPath);
    if (connection) {
        qDebug() << "Selected connection:" << connection->name() << "Type:" << connection->settings()->connectionType();
        loadConnectionSettings(connection->settings());
        m_connectionStatus->setConnectionUuid(connection->uuid());
    }
}

void KCMNetworkManagementQml::loadVpnSetting(const NetworkManager::ConnectionSettings::Ptr &connectionSettings)
{
    const NetworkManager::VpnSetting::Ptr vpnSetting = connectionSettings->setting(NetworkManager::Setting::Vpn).staticCast<NetworkManager::VpnSetting>();

    if (!vpnSetting) {
        return;
    }

    if (m_vpnServiceType == m_vpnSshSetting->serviceType()) {
        m_vpnSshSetting->loadConfig(vpnSetting);
        Q_EMIT vpnSshSettingChanged();
    } else if (m_vpnServiceType == m_vpnSstpSetting->serviceType()) {
        m_vpnSstpSetting->loadConfig(vpnSetting);
        Q_EMIT vpnSstpSettingChanged();
    } else if (m_vpnServiceType == m_vpnVpncSetting->serviceType()) {
        m_vpnVpncSetting->loadConfig(vpnSetting);
        Q_EMIT vpnVpncSettingChanged();
    } else if (m_vpnServiceType == m_vpnFortisslvpnSetting->serviceType()) {
        m_vpnFortisslvpnSetting->loadConfig(vpnSetting);
        Q_EMIT vpnFortisslvpnSettingChanged();
    } else if (m_vpnServiceType == m_vpnIodineSetting->serviceType()) {
        m_vpnIodineSetting->loadConfig(vpnSetting);
        Q_EMIT vpnIodineSettingChanged();
    } else if (m_vpnServiceType == m_vpnLibreswanSetting->serviceType()) {
        m_vpnLibreswanSetting->loadConfig(vpnSetting);
        Q_EMIT vpnLibreswanSettingChanged();
    } else if (m_vpnServiceType == m_vpnStrongswanSetting->serviceType()) {
        m_vpnStrongswanSetting->loadConfig(vpnSetting);
        Q_EMIT vpnStrongswanSettingChanged();
    } else if (m_vpnServiceType == m_vpnL2tpSetting->serviceType()) {
        m_vpnL2tpSetting->loadConfig(vpnSetting);
        Q_EMIT vpnL2tpSettingChanged();
    } else if (m_vpnServiceType == m_vpnPptpSetting->serviceType()) {
        m_vpnPptpSetting->loadConfig(vpnSetting);
        Q_EMIT vpnPptpSettingChanged();
    } else if (m_vpnServiceType == m_vpnOpenconnectSetting->serviceType()) {
        m_vpnOpenconnectSetting->loadConfig(vpnSetting);
        Q_EMIT vpnOpenconnectSettingChanged();
    } else if (m_vpnServiceType == m_vpnOpenvpnSetting->serviceType()) {
        m_vpnOpenvpnSetting->loadConfig(vpnSetting);
        Q_EMIT vpnOpenvpnSettingChanged();
    }
}

void KCMNetworkManagementQml::loadConnectionSettings(const NetworkManager::ConnectionSettings::Ptr &connectionSettings)
{
    if (!connectionSettings)
        return;

    m_currentSettings = connectionSettings;
    m_connectionType = connectionSettings->connectionType();
    Q_EMIT connectionTypeChanged();

    m_connectionName = connectionSettings->id();
    Q_EMIT connectionNameChanged();

    m_generalSettings->loadConfig(connectionSettings);
    m_wifiSetting->loadConfig(connectionSettings);
    m_wiredSetting->loadConfig(connectionSettings);
    m_wireguardSetting->loadConfig(connectionSettings);
    m_ipv4Settings->loadConfig(connectionSettings->setting(NetworkManager::Setting::Ipv4).staticCast<NetworkManager::Ipv4Setting>());
    m_ipv6Settings->loadConfig(connectionSettings->setting(NetworkManager::Setting::Ipv6).staticCast<NetworkManager::Ipv6Setting>());

    const NetworkManager::VpnSetting::Ptr vpnSetting = connectionSettings->setting(NetworkManager::Setting::Vpn).staticCast<NetworkManager::VpnSetting>();
    m_vpnServiceType = vpnSetting ? vpnSetting->serviceType() : QString();
    Q_EMIT vpnServiceTypeChanged();

    requestSecrets(connectionSettings);

    if (connectionSettings->connectionType() == NetworkManager::ConnectionSettings::Wired) {
        NetworkManager::Security8021xSetting::Ptr wiredSecurity =
            connectionSettings->setting(NetworkManager::Setting::Security8021x).staticCast<NetworkManager::Security8021xSetting>();

        setWiredSecurityEnabled(wiredSecurity && !wiredSecurity->isNull());

        if (wiredSecurity && !wiredSecurity->isNull()) {
            m_security8021xSetting->loadConfig(wiredSecurity);
            m_security8021xSetting->loadSecrets(wiredSecurity);
        } else {
            m_security8021xSetting->reset();
        }

        Q_EMIT connectionLoaded(m_currentConnectionPath);

        kcmChanged(false);
        return;
    }

    if (connectionSettings->connectionType() == NetworkManager::ConnectionSettings::Vpn) {
        loadVpnSetting(connectionSettings);

        Q_EMIT connectionLoaded(m_currentConnectionPath);

        kcmChanged(false);
        return;
    }

    if (connectionSettings->connectionType() == NetworkManager::ConnectionSettings::WireGuard) {
        Q_EMIT connectionLoaded(m_currentConnectionPath);

        kcmChanged(false);
        return;
    }

    // TODO: remove this piece of code in future MR after all virtual connection Types are refactored
    if (connectionSettings->connectionType() != NetworkManager::ConnectionSettings::Wireless) {
        kcmChanged(false);
        return;
    }

    NetworkManager::WirelessSecuritySetting::Ptr wifiSecurity =
        connectionSettings->setting(NetworkManager::Setting::WirelessSecurity).staticCast<NetworkManager::WirelessSecuritySetting>();

    NetworkManager::Security8021xSetting::Ptr security8021x =
        connectionSettings->setting(NetworkManager::Setting::Security8021x).staticCast<NetworkManager::Security8021xSetting>();
    if (wifiSecurity || security8021x) {
        m_wifiSecurity->loadConfig(wifiSecurity);
        m_wifiSecurity->loadSecrets(wifiSecurity, security8021x);
    }

    Q_EMIT connectionLoaded(m_currentConnectionPath);

    kcmChanged(false);
}

void KCMNetworkManagementQml::requestSecrets(const NetworkManager::ConnectionSettings::Ptr &connectionSettings)
{
    NetworkManager::Connection::Ptr connection = NetworkManager::findConnectionByUuid(connectionSettings->uuid());
    if (!connection) {
        return;
    }

    for (const NetworkManager::Setting::Ptr &setting : connectionSettings->settings()) {
        const QString settingName = NetworkManager::Setting::typeAsString(setting->type());

        if (!m_secretsHandlers.contains(settingName)) {
            continue;
        }

        if (settingName != QLatin1String("vpn")) {
            QStringList requiredSecrets = setting->needSecrets();
            requiredSecrets.removeAll(QLatin1String("password-raw"));

            if (requiredSecrets.isEmpty()) {
                continue;
            }

            const QVariantMap map = setting->toMap();
            const bool stored = std::any_of(requiredSecrets.cbegin(), requiredSecrets.cend(), [&map](const QString &secret) {
                const QString flagKey = secret + QLatin1String("-flags");

                if (!map.contains(flagKey)) {
                    return true;
                }

                const auto flag = static_cast<NetworkManager::Setting::SecretFlagType>(map.value(flagKey).toInt());

                return flag == NetworkManager::Setting::None || flag == NetworkManager::Setting::AgentOwned;
            });

            if (!stored) {
                continue;
            }
        }

        auto watcher = new QDBusPendingCallWatcher(connection->secrets(settingName), this);
        watcher->setProperty("connection", connection->name());
        watcher->setProperty("connectionPath", m_currentConnectionPath);
        watcher->setProperty("settingName", settingName);
        connect(watcher, &QDBusPendingCallWatcher::finished, this, &KCMNetworkManagementQml::onSecretsArrived);
    }
}

void KCMNetworkManagementQml::onSecretsArrived(QDBusPendingCallWatcher *watcher)
{
    QDBusPendingReply<NMVariantMapMap> reply = *watcher;
    const QString settingName = watcher->property("settingName").toString();

    if (reply.isValid()) {
        const NMVariantMapMap secrets = reply.argumentAt<0>();
        for (const QString &key : secrets.keys()) {
            if (key != settingName) {
                continue;
            }

            if (!m_currentSettings || watcher->property("connectionPath").toString() != m_currentConnectionPath) {
                break;
            }

            NetworkManager::Setting::Ptr setting = m_currentSettings->setting(NetworkManager::Setting::typeFromString(key));
            if (setting) {
                setting->secretsFromMap(secrets.value(key));

                const auto handler = m_secretsHandlers.value(settingName);
                if (handler) {
                    handler(setting);
                }
            }
        }
    } else {
        auto notification = new KNotification(QStringLiteral("FailedToGetSecrets"), KNotification::CloseOnTimeout);
        notification->setComponentName(QStringLiteral("networkmanagement"));
        notification->setTitle(i18n("Failed to get secrets for %1", watcher->property("connection").toString()));
        notification->setText(reply.error().message());
        notification->setIconName(QStringLiteral("dialog-warning"));
        notification->sendEvent();
    }

    watcher->deleteLater();

    kcmChanged(false);
}

void KCMNetworkManagementQml::onRequestCreateConnection(int connectionType, const QString &vpnType, const QString &specificType, bool shared)
{
    auto type = static_cast<NetworkManager::ConnectionSettings::ConnectionType>(connectionType);

    if (type == NetworkManager::ConnectionSettings::Vpn && vpnType == QLatin1String("imported")) {
        Q_EMIT vpnImportFileRequested();
        return;
    }

    NetworkManager::ConnectionSettings::Ptr connectionSettings(new NetworkManager::ConnectionSettings(type));

    if (type == NetworkManager::ConnectionSettings::Vpn) {
        auto vpnSetting = connectionSettings->setting(NetworkManager::Setting::Vpn).dynamicCast<NetworkManager::VpnSetting>();
        vpnSetting->setServiceType(vpnType);

        if (vpnType == QLatin1String("org.freedesktop.NetworkManager.openconnect")) {
            NMStringMap data = vpnSetting->data();
            data.insert(QLatin1String("protocol"), specificType);
            vpnSetting->setData(data);
        }
    }

    if (type == NetworkManager::ConnectionSettings::Wired) {
        auto wiredSetting = connectionSettings->setting(NetworkManager::Setting::Wired).dynamicCast<NetworkManager::WiredSetting>();
        wiredSetting->setAutoNegotiate(true);
    }

    if (shared && (type == NetworkManager::ConnectionSettings::Wired || type == NetworkManager::ConnectionSettings::Wireless)) {
        if (type == NetworkManager::ConnectionSettings::Wireless) {
            auto wifiSetting = connectionSettings->setting(NetworkManager::Setting::Wireless).dynamicCast<NetworkManager::WirelessSetting>();
            wifiSetting->setMode(NetworkManager::WirelessSetting::Adhoc);
            wifiSetting->setSsid(i18n("my_shared_connection").toUtf8());

            const auto devices = NetworkManager::networkInterfaces();
            for (const auto &device : devices) {
                if (device->type() != NetworkManager::Device::Wifi) {
                    continue;
                }

                auto wifiDevice = device.objectCast<NetworkManager::WirelessDevice>();
                if (wifiDevice && wifiDevice->wirelessCapabilities().testFlag(NetworkManager::WirelessDevice::ApCap)) {
                    wifiSetting->setMode(NetworkManager::WirelessSetting::Ap);
                    wifiSetting->setMacAddress(NetworkManager::macAddressFromString(wifiDevice->permanentHardwareAddress()));
                }
            }
        }

        auto ipv4Setting = connectionSettings->setting(NetworkManager::Setting::Ipv4).dynamicCast<NetworkManager::Ipv4Setting>();
        ipv4Setting->setMethod(NetworkManager::Ipv4Setting::Shared);
        connectionSettings->setAutoconnect(false);
    }

    if (type == NetworkManager::ConnectionSettings::WireGuard) {
        auto ipv4Setting = connectionSettings->setting(NetworkManager::Setting::Ipv4).dynamicCast<NetworkManager::Ipv4Setting>();
        auto ipv6Setting = connectionSettings->setting(NetworkManager::Setting::Ipv6).dynamicCast<NetworkManager::Ipv6Setting>();

        ipv4Setting->setMethod(NetworkManager::Ipv4Setting::Disabled);
        ipv6Setting->setMethod(NetworkManager::Ipv6Setting::Ignored);
        connectionSettings->setAutoconnect(false);
    }

    connectionSettings->setUuid(NetworkManager::ConnectionSettings::createNewUuid());
    addConnection(connectionSettings);

    if (type == NetworkManager::ConnectionSettings::Vlan || type == NetworkManager::ConnectionSettings::Bridge
        || type == NetworkManager::ConnectionSettings::Bond || type == NetworkManager::ConnectionSettings::Team) {
        Configuration::self().setManageVirtualConnections(true);
    }
}

void KCMNetworkManagementQml::addConnection(const NetworkManager::ConnectionSettings::Ptr &connectionSettings)
{
    m_pendingNewSettings = connectionSettings;
    m_createdConnectionUuid = connectionSettings->uuid();

    m_currentConnectionPath.clear();

    m_wifiSecurity->loadConfig(connectionSettings->setting(NetworkManager::Setting::WirelessSecurity).staticCast<NetworkManager::WirelessSecuritySetting>());
    m_security8021xSetting->reset();
    setWiredSecurityEnabled(false);

    m_connectionType = connectionSettings->connectionType();
    Q_EMIT connectionTypeChanged();

    const NetworkManager::VpnSetting::Ptr vpnSetting = connectionSettings->setting(NetworkManager::Setting::Vpn).staticCast<NetworkManager::VpnSetting>();
    m_vpnServiceType = vpnSetting ? vpnSetting->serviceType() : QString();
    Q_EMIT vpnServiceTypeChanged();

    m_connectionName = connectionSettings->id().isEmpty()
        ? i18nc("@title", "New %1 connection", NetworkManager::ConnectionSettings::typeAsString(m_connectionType))
        : connectionSettings->id();
    Q_EMIT connectionNameChanged();

    m_generalSettings->loadConfig(connectionSettings);

    if (m_connectionType == NetworkManager::ConnectionSettings::Wireless) {
        m_wifiSetting->loadConfig(connectionSettings);
    } else if (m_connectionType == NetworkManager::ConnectionSettings::Wired) {
        m_wiredSetting->loadConfig(connectionSettings);
    } else if (m_connectionType == NetworkManager::ConnectionSettings::WireGuard) {
        m_wireguardSetting->loadConfig(connectionSettings);
    } else if (m_connectionType == NetworkManager::ConnectionSettings::Vpn) {
        loadVpnSetting(connectionSettings);
    }

    m_ipv4Settings->loadConfig(connectionSettings->setting(NetworkManager::Setting::Ipv4).staticCast<NetworkManager::Ipv4Setting>());
    m_ipv6Settings->loadConfig(connectionSettings->setting(NetworkManager::Setting::Ipv6).staticCast<NetworkManager::Ipv6Setting>());

    Q_EMIT connectionLoaded(QString());
    Q_EMIT newConnectionRequested();
}

void KCMNetworkManagementQml::onConnectionAdded(const QString &connection)
{
    if (m_createdConnectionUuid.isEmpty())
        return;

    NetworkManager::Connection::Ptr newConnection = NetworkManager::findConnection(connection);
    if (!newConnection)
        return;

    auto settings = newConnection->settings();
    if (settings && settings->uuid() == m_createdConnectionUuid) {
        m_currentConnectionPath = newConnection->path();
        loadConnectionSettings(settings);
        m_createdConnectionUuid.clear();
    }
}

void KCMNetworkManagementQml::onRequestToChangeConnection(const QString &connectionName, const QString &connectionPath)
{
    Q_UNUSED(connectionName)

    NetworkManager::Connection::Ptr connection = NetworkManager::findConnection(m_currentConnectionPath);

    if (connection && needsSave()) {
        if (KMessageBox::questionTwoActions(nullptr,
                                            i18n("Do you want to save changes made to the "
                                                 "connection '%1'?",
                                                 connection->name()),
                                            i18nc("@title:window", "Save Changes"),
                                            KStandardGuiItem::save(),
                                            KStandardGuiItem::discard(),
                                            QString(),
                                            KMessageBox::Notify)
            == KMessageBox::ButtonCode::PrimaryAction) {
            save();
        }
    }

    onSelectedConnectionChanged(connectionPath);
}
void KCMNetworkManagementQml::onRequestDuplicateConnection(const QString &connectionPath)
{
    NetworkManager::Connection::Ptr connection = NetworkManager::findConnection(connectionPath);
    if (!connection)
        return;

    auto connSettings = connection->settings();
    if (!connSettings)
        return;

    // only duplicate wireless for now
    if (connSettings->connectionType() != NetworkManager::ConnectionSettings::Wireless)
        return;

    NetworkManager::ConnectionSettings::Ptr newSettings(new NetworkManager::ConnectionSettings(connSettings->connectionType()));
    newSettings->fromMap(connSettings->toMap());
    newSettings->setUuid(NetworkManager::ConnectionSettings::createNewUuid());
    newSettings->setId(connSettings->id() + i18nc("Suffix appended to duplicated connection name", " (Copy)"));

    addConnection(newSettings);
}
void KCMNetworkManagementQml::kcmChanged(bool changed)
{
    setNeedsSave(changed);
    Q_EMIT kcmChangedStateChanged(changed);
}

QStringList KCMNetworkManagementQml::vpnFileNameFilters() const
{
    QStringList extensions;

    const QList<KPluginMetaData> services = KPluginMetaData::findPlugins(QStringLiteral("plasma/network/vpn"));
    for (const KPluginMetaData &service : services) {
        const auto result = KPluginFactory::instantiatePlugin<VpnUiPlugin>(service);
        if (result) {
            std::unique_ptr<VpnUiPlugin> vpnPlugin(result.plugin);
            extensions += vpnPlugin->supportedFileExtensions();
        }
    }

    return {i18n("VPN connections (%1)", extensions.join(QLatin1Char(' '))), i18n("All files (*)")};
}

void KCMNetworkManagementQml::importVpnFromFile(const QUrl &fileUrl)
{
    acceptVpnImport(fileUrl.toLocalFile());
}

void KCMNetworkManagementQml::onRequestExportConnection(const QString &connectionPath)
{
    m_pendingExportPath.clear();

    const NetworkManager::Connection::Ptr connection = NetworkManager::findConnection(connectionPath);
    if (!connection) {
        return;
    }

    const NetworkManager::ConnectionSettings::Ptr connectionSettings = connection->settings();
    if (connectionSettings->connectionType() != NetworkManager::ConnectionSettings::Vpn) {
        return;
    }

    const NetworkManager::VpnSetting::Ptr vpnSetting = connectionSettings->setting(NetworkManager::Setting::Vpn).dynamicCast<NetworkManager::VpnSetting>();
    if (!vpnSetting) {
        return;
    }

    qCDebug(PLASMA_NM_KCM_QML_LOG) << "Exporting VPN connection" << connection->name() << "type:" << vpnSetting->serviceType();

    const auto result = VpnUiPlugin::loadPluginForType(this, vpnSetting->serviceType());
    if (!result) {
        qCWarning(PLASMA_NM_KCM_QML_LOG) << "Error getting VpnUiPlugin for export:" << result.errorText;
        Q_EMIT exportFailed(result.errorText);
        return;
    }

    std::unique_ptr<VpnUiPlugin> vpnPlugin(result.plugin);

    const QString suggestedFileName = vpnPlugin->suggestedFileName(connectionSettings);
    if (suggestedFileName.isEmpty()) {
        qCWarning(PLASMA_NM_KCM_QML_LOG) << "This VPN doesn't support export";
        Q_EMIT exportFailed(i18n("This VPN type cannot be exported."));
        return;
    }

    m_pendingExportPath = connectionPath;

    Q_EMIT vpnExportFileRequested(suggestedFileName, vpnPlugin->supportedFileExtensions());
}

void KCMNetworkManagementQml::exportVpnToFile(const QUrl &fileUrl)
{
    const QString fileName = fileUrl.toLocalFile();
    const QString connectionPath = m_pendingExportPath;
    m_pendingExportPath.clear();

    if (fileName.isEmpty() || connectionPath.isEmpty()) {
        return;
    }

    const NetworkManager::Connection::Ptr connection = NetworkManager::findConnection(connectionPath);
    if (!connection) {
        Q_EMIT exportFailed(i18n("The connection is no longer available."));
        return;
    }

    const NetworkManager::ConnectionSettings::Ptr connectionSettings = connection->settings();
    const NetworkManager::VpnSetting::Ptr vpnSetting = connectionSettings->setting(NetworkManager::Setting::Vpn).dynamicCast<NetworkManager::VpnSetting>();
    if (!vpnSetting) {
        Q_EMIT exportFailed(i18n("The connection is no longer available."));
        return;
    }

    const auto result = VpnUiPlugin::loadPluginForType(this, vpnSetting->serviceType());
    if (!result) {
        qCWarning(PLASMA_NM_KCM_QML_LOG) << "Error getting VpnUiPlugin for export:" << result.errorText;
        Q_EMIT exportFailed(result.errorText);
        return;
    }

    std::unique_ptr<VpnUiPlugin> vpnPlugin(result.plugin);

    if (const auto exported = vpnPlugin->exportConnectionSettings(connectionSettings, fileName)) {
        Q_EMIT exportSucceeded(fileName);
    } else {
        qCWarning(PLASMA_NM_KCM_QML_LOG) << "Failed to export VPN connection" << exported.errorMessage();
        Q_EMIT exportFailed(exported.errorMessage());
    }
}

void KCMNetworkManagementQml::cancelVpnExport()
{
    m_pendingExportPath.clear();
}

void KCMNetworkManagementQml::cancelVpnImport()
{
    Q_EMIT importFailed(i18n("No file was provided"));
}

void KCMNetworkManagementQml::cancelNewConnection()
{
    if (!m_pendingNewSettings) {
        return;
    }

    m_createdConnectionUuid.clear();
    m_connectionType = NetworkManager::ConnectionSettings::Unknown;

    resetSelection();

    Q_EMIT connectionTypeChanged();
}

KCMNetworkManagementQml::ImportResult KCMNetworkManagementQml::importVpnFile(const QString &filename)
{
    QFileInfo fi(filename);
    const QString ext = QStringLiteral("*.") % fi.suffix();
    qCDebug(PLASMA_NM_KCM_QML_LOG) << "Importing VPN connection " << filename << "extension:" << ext;

    if (WireguardSetting::supportedFileExtensions().contains(ext)) {
#if NM_CHECK_VERSION(1, 40, 0)
        GError *error = nullptr;
        NMConnection *conn = nm_conn_wireguard_import(filename.toUtf8().constData(), &error);

        if (conn) {
            g_object_set(nm_connection_get_setting_connection(conn), NM_SETTING_CONNECTION_AUTOCONNECT, FALSE, nullptr);
            m_handler->addConnection(conn);
            return ImportResult::pass();
        }

        const QString message = error ? QString::fromUtf8(error->message) : i18n("Could not read the WireGuard configuration");
        qCWarning(PLASMA_NM_KCM_QML_LOG) << "Could not import WireGuard connection:" << message;

        g_clear_error(&error);
        return ImportResult::fail(message);
#else
        const NMVariantMapMap map = WireguardSetting::importConnectionSettings(filename);

        if (map.isEmpty()) {
            return ImportResult::fail(i18n("Could not read the WireGuard configuration"));
        }

        NetworkManager::ConnectionSettings connectionSettings;
        connectionSettings.fromMap(map);
        connectionSettings.setUuid(NetworkManager::ConnectionSettings::createNewUuid());

        m_handler->addConnection(connectionSettings.toMap());
        return ImportResult::pass();
#endif
    }

    const QVector<KPluginMetaData> services = KPluginMetaData::findPlugins(QStringLiteral("plasma/network/vpn"));
    for (const KPluginMetaData &service : services) {
        const auto result = KPluginFactory::instantiatePlugin<VpnUiPlugin>(service);

        if (!result) {
            continue;
        }

        std::unique_ptr<VpnUiPlugin> vpnPlugin(result.plugin);

        if (vpnPlugin->supportedFileExtensions().contains(ext)) {
            qCDebug(PLASMA_NM_KCM_QML_LOG) << "Found VPN plugin" << service.name() << ", type:" << service.value("X-NetworkManager-Services");

            VpnUiPlugin::ImportResult result = vpnPlugin->importConnectionSettings(filename);

            if (!result) {
                qWarning(PLASMA_NM_KCM_QML_LOG) << "Failed to import" << filename << result.errorMessage();
                return ImportResult::fail(result.errorMessage());
            }

            m_handler->addConnection(result.connection());

            // qCDebug(PLASMA_NM_KCM_LOG) << "Adding imported connection under id:" << conId;
            return ImportResult::pass();
        }
    }

    return ImportResult::fail(i18n("Unknown VPN type"));
}

void KCMNetworkManagementQml::resetSelection()
{
    m_currentConnectionPath.clear();
    m_pendingNewSettings.reset();
    m_currentSettings.reset();
    m_vpnServiceType.clear();
    Q_EMIT vpnServiceTypeChanged();
    m_connectionName.clear();
    Q_EMIT connectionNameChanged();
    setNeedsSave(false);
    Q_EMIT kcmChangedStateChanged(false);
}
KCMNetworkManagementQml::ImportResult KCMNetworkManagementQml::ImportResult::pass()
{
    return {true, QString()};
}

KCMNetworkManagementQml::ImportResult KCMNetworkManagementQml::ImportResult::fail(const QString &message)
{
    return {false, message};
}
#include "kcm.moc"
