/*
    SPDX-FileCopyrightText: 2026 Tushar Gupta <tushar.197712@gmail.com>

    SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
*/

#ifndef PLASMA_NM_PASSWORD_PROMPT_H
#define PLASMA_NM_PASSWORD_PROMPT_H

#include <NetworkManagerQt/ConnectionSettings>
#include <NetworkManagerQt/SecretAgent>

#include <QObject>

#include <functional>

class PasswordPrompt : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QString windowTitle READ windowTitle CONSTANT)
    Q_PROPERTY(QString headline READ headline CONSTANT)
    Q_PROPERTY(QString message READ message CONSTANT)

    Q_PROPERTY(bool isVpn READ isVpn CONSTANT)

    Q_PROPERTY(QString vpnServiceType READ vpnServiceType CONSTANT)
    Q_PROPERTY(QObject *vpnAuth READ vpnAuth CONSTANT)

    Q_PROPERTY(QString password READ password WRITE setPassword NOTIFY passwordChanged)

    Q_PROPERTY(bool valid READ isValid NOTIFY validChanged)

public:
    explicit PasswordPrompt(const NetworkManager::ConnectionSettings::Ptr &connectionSettings,
                            NetworkManager::SecretAgent::GetSecretsFlags flags,
                            const QString &settingName,
                            const QStringList &hints,
                            QObject *parent = nullptr);
    ~PasswordPrompt() override;

    bool hasError() const;
    NetworkManager::SecretAgent::Error error() const;
    QString errorMessage() const;

    NMVariantMapMap secrets() const;

    QString windowTitle() const;
    QString headline() const;
    QString message() const;

    bool isVpn() const;
    QString vpnServiceType() const;
    QObject *vpnAuth() const;

    QString password() const;
    void setPassword(const QString &password);

    bool isValid() const;

    Q_INVOKABLE void accept();
    Q_INVOKABLE void reject();

Q_SIGNALS:
    void passwordChanged();
    void validChanged();

    void accepted();
    void rejected();

private:
    void initialize(const QStringList &hints);
    void initializeVpn(const QStringList &hints);
    void fail(NetworkManager::SecretAgent::Error error, const QString &message);

    const NetworkManager::ConnectionSettings::Ptr m_connectionSettings;
    const NetworkManager::SecretAgent::GetSecretsFlags m_flags;
    const QString m_settingName;

    QStringList m_neededSecrets;
    QString m_password;

    QString m_windowTitle;
    QString m_headline;
    QString m_message;

    QString m_vpnServiceType;
    QObject *m_vpnAuth = nullptr;
    std::function<QVariantMap()> m_vpnSecrets;

    bool m_hasError = false;
    NetworkManager::SecretAgent::Error m_error = NetworkManager::SecretAgent::NoSecrets;
    QString m_errorMessage;
};

#endif // PLASMA_NM_PASSWORD_PROMPT_H
