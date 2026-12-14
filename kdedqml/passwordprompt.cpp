/*
    SPDX-FileCopyrightText: 2026 Tushar Gupta <tushar.197712@gmail.com>

    SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
*/

#include "passwordprompt.h"

#include "plasma_nm_kdedqml.h"
#include "ui_wireguardinterfacewidget.h"
#include "uiutils.h"

#include "fortisslvpnauth.h"
#include "iodineauth.h"
#include "l2tpauth.h"
#include "libreswanauth.h"
#include "openvpnauth.h"
#include "pptpauth.h"
#include "sshauth.h"
#include "sstpauth.h"
#include "strongswanauth.h"
#include "vpncauth.h"

#include <KLocalizedString>

#include <NetworkManagerQt/Utils>
#include <NetworkManagerQt/VpnSetting>
#include <NetworkManagerQt/WirelessSecuritySetting>
#include <NetworkManagerQt/WirelessSetting>

namespace
{
template<typename AuthSetting>
QObject *createAuth(const QStringList &hints, QObject *parent, const NetworkManager::VpnSetting::Ptr &vpnSetting, std::function<QVariantMap()> &readBack)
{
    auto *auth = new AuthSetting(hints, parent);
    auth->loadSecrets(vpnSetting);
    readBack = [auth] {
        return auth->setting();
    };

    return auth;
}
}

PasswordPrompt::PasswordPrompt(const NetworkManager::ConnectionSettings::Ptr &connectionSettings,
                               NetworkManager::SecretAgent::GetSecretsFlags flags,
                               const QString &settingName,
                               const QStringList &hints,
                               QObject *parent)
    : QObject(parent)
    , m_connectionSettings(connectionSettings)
    , m_flags(flags)
    , m_settingName(settingName)
{
    m_headline = m_connectionSettings->id();

    initialize(hints);
}

PasswordPrompt::~PasswordPrompt() = default;

void PasswordPrompt::fail(NetworkManager::SecretAgent::Error error, const QString &message)
{
    m_hasError = true;
    m_error = error;
    m_errorMessage = message;
}

void PasswordPrompt::initialize(const QStringList &hints)
{
    if (m_connectionSettings->connectionType() == NetworkManager::ConnectionSettings::Vpn) {
        initializeVpn(hints);
        return;
    }

    const NetworkManager::Setting::Ptr setting = m_connectionSettings->setting(m_settingName);
    if (!setting) {
        qCWarning(PLASMA_NM_KDEDQML_LOG) << "Asked for secrets of a setting the connection does not have:" << m_settingName;
        fail(NetworkManager::SecretAgent::InternalError, i18nc("@info:status", "No secrets were requested"));
        return;
    }

    m_neededSecrets = setting->needSecrets(m_flags & NetworkManager::SecretAgent::RequestNew);
    if (m_neededSecrets.isEmpty()) {
        qCWarning(PLASMA_NM_KDEDQML_LOG) << "List of secrets is empty";
        fail(NetworkManager::SecretAgent::InternalError,
             i18nc("@info:status 'secrets' means the authentication needed for a VPN", "No secrets were requested"));
        return;
    }

    const NetworkManager::WirelessSetting::Ptr wifi =
        m_connectionSettings->setting(NetworkManager::Setting::Wireless).dynamicCast<NetworkManager::WirelessSetting>();
    const NetworkManager::Setting::SettingType type = setting->type();
    const bool retrying = m_flags & NetworkManager::SecretAgent::RequestNew;

    if (wifi && (type == NetworkManager::Setting::WirelessSecurity || type == NetworkManager::Setting::Security8021x)) {
        const QString ssid = QString::fromUtf8(wifi->ssid());

        m_message = retrying ? i18n("Incorrect password for the Wi-Fi network \"%1\". Please try again.", ssid)
                             : i18n("Enter the password for the Wi-Fi network \"%1\":", ssid);
    } else {
        m_message = retrying ? i18n("Incorrect password for the connection \"%1\". Please try again.", m_connectionSettings->id())
                             : i18n("Enter the password for the connection \"%1\":", m_connectionSettings->id());
    }

    QString connectionLabel;
    UiUtils::iconAndTitleForConnectionSettingsType(m_connectionSettings->connectionType(), connectionLabel);
    m_windowTitle = i18nc("@title:dialog The placeholder is the type of connection, e.g. 'Wi-Fi'", "%1 Password", connectionLabel);
}

void PasswordPrompt::initializeVpn(const QStringList &hints)
{
    const NetworkManager::VpnSetting::Ptr vpnSetting = m_connectionSettings->setting(NetworkManager::Setting::Vpn).dynamicCast<NetworkManager::VpnSetting>();

    if (!vpnSetting) {
        qCWarning(PLASMA_NM_KDEDQML_LOG) << "Missing VPN setting";
        fail(NetworkManager::SecretAgent::InternalError, i18nc("@info:status", "VPN settings are missing"));
        return;
    }

    m_vpnServiceType = vpnSetting->serviceType();
    const QString shortName = m_vpnServiceType.section(QLatin1Char('.'), -1);

    if (shortName == QStringLiteral("ssh")) {
        m_vpnAuth = createAuth<SshAuthSetting>(hints, this, vpnSetting, m_vpnSecrets);
    } else if (shortName == QStringLiteral("sstp")) {
        m_vpnAuth = createAuth<SstpAuthSetting>(hints, this, vpnSetting, m_vpnSecrets);
    } else if (shortName == QStringLiteral("vpnc")) {
        m_vpnAuth = createAuth<VpncAuthSetting>(hints, this, vpnSetting, m_vpnSecrets);
    } else if (shortName == QStringLiteral("fortisslvpn")) {
        m_vpnAuth = createAuth<FortisslvpnAuthSetting>(hints, this, vpnSetting, m_vpnSecrets);
    } else if (shortName == QStringLiteral("iodine")) {
        m_vpnAuth = createAuth<IodineAuthSetting>(hints, this, vpnSetting, m_vpnSecrets);
    } else if (shortName == QStringLiteral("libreswan")) {
        m_vpnAuth = createAuth<LibreswanAuthSetting>(hints, this, vpnSetting, m_vpnSecrets);
    } else if (shortName == QStringLiteral("strongswan")) {
        m_vpnAuth = createAuth<StrongswanAuthSetting>(hints, this, vpnSetting, m_vpnSecrets);
    } else if (shortName == QStringLiteral("l2tp")) {
        m_vpnAuth = createAuth<L2tpAuthSetting>(hints, this, vpnSetting, m_vpnSecrets);
    } else if (shortName == QStringLiteral("pptp")) {
        m_vpnAuth = createAuth<PptpAuthSetting>(hints, this, vpnSetting, m_vpnSecrets);
    } else if (shortName == QStringLiteral("openvpn")) {
        m_vpnAuth = createAuth<OpenvpnAuthSetting>(hints, this, vpnSetting, m_vpnSecrets);
    }

    if (!m_vpnAuth) {
        qCWarning(PLASMA_NM_KDEDQML_LOG) << "No authentication page for VPN service" << m_vpnServiceType;
        fail(NetworkManager::SecretAgent::InternalError, i18n("Cannot ask for the secrets of a %1 connection.", shortName));
        return;
    }

    m_message = i18n("Provide the secrets for the VPN connection \"%1\":", m_connectionSettings->id());
    m_windowTitle = i18n("VPN secrets (%1) dialog", m_vpnServiceType.section(QLatin1Char('.'), -1));
}

bool PasswordPrompt::hasError() const
{
    return m_hasError;
}

NetworkManager::SecretAgent::Error PasswordPrompt::error() const
{
    return m_error;
}

QString PasswordPrompt::errorMessage() const
{
    return m_errorMessage;
}

NMVariantMapMap PasswordPrompt::secrets() const
{
    NMVariantMapMap connection = m_connectionSettings->toMap();
    QVariantMap answered;

    if (m_vpnSecrets) {
        answered = m_vpnSecrets();
    } else if (!m_password.isEmpty() && !m_neededSecrets.isEmpty()) {
        answered.insert(m_neededSecrets.first(), m_password);
    }

    connection.insert(m_settingName, answered);

    return connection;
}

QString PasswordPrompt::windowTitle() const
{
    return m_windowTitle;
}

QString PasswordPrompt::headline() const
{
    return m_headline;
}

QString PasswordPrompt::message() const
{
    return m_message;
}

bool PasswordPrompt::isVpn() const
{
    return m_vpnAuth != nullptr;
}

QString PasswordPrompt::vpnServiceType() const
{
    return m_vpnServiceType;
}

QObject *PasswordPrompt::vpnAuth() const
{
    return m_vpnAuth;
}

QString PasswordPrompt::password() const
{
    return m_password;
}

void PasswordPrompt::setPassword(const QString &password)
{
    if (m_password == password) {
        return;
    }

    m_password = password;
    Q_EMIT passwordChanged();
    Q_EMIT validChanged();
}

bool PasswordPrompt::isValid() const
{
    if (m_vpnAuth || m_connectionSettings->connectionType() != NetworkManager::ConnectionSettings::Wireless) {
        return true;
    }

    const NetworkManager::WirelessSecuritySetting::Ptr security =
        m_connectionSettings->setting(NetworkManager::Setting::WirelessSecurity).dynamicCast<NetworkManager::WirelessSecuritySetting>();

    if (!security) {
        return true;
    }

    switch (security->keyMgmt()) {
    case NetworkManager::WirelessSecuritySetting::WpaPsk:
        return NetworkManager::wpaPskIsValid(m_password);
    case NetworkManager::WirelessSecuritySetting::Wep:
        return NetworkManager::wepKeyIsValid(m_password, security->wepKeyType());
    default:
        return true;
    }
}

void PasswordPrompt::accept()
{
    Q_EMIT accepted();
}

void PasswordPrompt::reject()
{
    Q_EMIT rejected();
}

#include "moc_passwordprompt.cpp"
