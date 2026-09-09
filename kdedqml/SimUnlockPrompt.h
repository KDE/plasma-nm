/*
    SPDX-FileCopyrightText: 2026 Tushar Gupta <tushar.197712@gmail.com>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#ifndef PLASMA_NM_SIM_UNLOCK_PROMPT_H
#define PLASMA_NM_SIM_UNLOCK_PROMPT_H

#include <ModemManagerQt/Modem>

#include <QObject>

class SimUnlockPrompt : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QString title READ title CONSTANT)
    Q_PROPERTY(QString message READ message CONSTANT)

    Q_PROPERTY(bool pukRequired READ pukRequired CONSTANT)

    Q_PROPERTY(QString pukLabel READ pukLabel CONSTANT)
    Q_PROPERTY(QString pinLabel READ pinLabel CONSTANT)
    Q_PROPERTY(QString pin2Label READ pin2Label CONSTANT)
    Q_PROPERTY(QString showPasswordLabel READ showPasswordLabel CONSTANT)

    Q_PROPERTY(QString pin READ pin WRITE setPin NOTIFY pinChanged)
    Q_PROPERTY(QString pin2 READ pin2 WRITE setPin2 NOTIFY pin2Changed)
    Q_PROPERTY(QString puk READ puk WRITE setPuk NOTIFY pukChanged)

    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged)

public:
    enum Type {
        SimPin,
        SimPin2,
        SimPuk,
        SimPuk2,
        ModemServiceProviderPin,
        ModemServiceProviderPuk,
        ModemNetworkPin,
        ModemNetworkPuk,
        ModemPin,
        ModemCorporatePin,
        ModemCorporatePuk,
        ModemPhFsimPin,
        ModemPhFsimPuk,
        ModemNetworkSubsetPin,
        ModemNetworkSubsetPuk,
    };
    Q_ENUM(Type)

    explicit SimUnlockPrompt(ModemManager::Modem *modem, Type type, QObject *parent = nullptr);
    ~SimUnlockPrompt() override;

    Type type() const;

    QString title() const;
    QString message() const;
    bool pukRequired() const;

    QString pukLabel() const;
    QString pinLabel() const;
    QString pin2Label() const;
    QString showPasswordLabel() const;

    QString pin() const;
    void setPin(const QString &pin);
    QString pin2() const;
    void setPin2(const QString &pin2);
    QString puk() const;
    void setPuk(const QString &puk);

    QString errorMessage() const;

    Q_INVOKABLE void accept();
    Q_INVOKABLE void reject();

Q_SIGNALS:
    void pinChanged();
    void pin2Changed();
    void pukChanged();
    void errorMessageChanged();

    void accepted();
    void rejected();

private:
    void setErrorMessage(const QString &message);

    const Type m_type;
    QString m_deviceName;
    QString m_udi;

    QString m_pin;
    QString m_pin2;
    QString m_puk;
    QString m_errorMessage;
};

#endif // PLASMA_NM_PIN_PROMPT_H
