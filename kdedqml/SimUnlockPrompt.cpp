/*
    SPDX-FileCopyrightText: 2026 Tushar Gupta <tushar.197712@gmail.com>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#include "SimUnlockPrompt.h"

#include <KLocalizedString>

#include <ModemManagerQt/Manager>
#include <Solid/Device>

#include <QStringBuilder>
#include <modemmanagerqt/sim.h>

namespace
{
constexpr int MinimumPinLength = 4;
constexpr int PukLength = 8;

bool isPukType(SimUnlockPrompt::Type type)
{
    switch (type) {
    case SimUnlockPrompt::SimPuk:
    case SimUnlockPrompt::SimPuk2:
    case SimUnlockPrompt::ModemServiceProviderPuk:
    case SimUnlockPrompt::ModemNetworkPuk:
    case SimUnlockPrompt::ModemCorporatePuk:
    case SimUnlockPrompt::ModemPhFsimPuk:
    case SimUnlockPrompt::ModemNetworkSubsetPuk:
        return true;
    default:
        return false;
    }
}

QString codeName(SimUnlockPrompt::Type type)
{
    switch (type) {
    case SimUnlockPrompt::SimPin:
        return i18n("SIM PIN");
    case SimUnlockPrompt::SimPin2:
        return i18n("SIM PIN2");
    case SimUnlockPrompt::ModemServiceProviderPin:
        return i18n("Service provider PIN");
    case SimUnlockPrompt::ModemNetworkPin:
        return i18n("Network PIN");
    case SimUnlockPrompt::ModemPin:
        return i18n("PIN");
    case SimUnlockPrompt::ModemCorporatePin:
        return i18n("Corporate PIN");
    case SimUnlockPrompt::ModemPhFsimPin:
        return i18n("PH-FSIM PIN");
    case SimUnlockPrompt::ModemNetworkSubsetPin:
        return i18n("Network Subset PIN");

    case SimUnlockPrompt::SimPuk:
        return i18n("SIM PUK");
    case SimUnlockPrompt::SimPuk2:
        return i18n("SIM PUK2");
    case SimUnlockPrompt::ModemServiceProviderPuk:
        return i18n("Service provider PUK");
    case SimUnlockPrompt::ModemNetworkPuk:
        return i18n("Network PUK");
    case SimUnlockPrompt::ModemCorporatePuk:
        return i18n("Corporate PUK");
    case SimUnlockPrompt::ModemPhFsimPuk:
        return i18n("PH-FSIM PUK");
    case SimUnlockPrompt::ModemNetworkSubsetPuk:
        return i18n("Network Subset PUK");
    }

    return i18n("PIN");
}

QString describeModem(ModemManager::Modem *modem)
{
    if (!modem) {
        return QString();
    }

    const QString device = modem->device();

    const QList<Solid::Device> devices = Solid::Device::allDevices();
    for (const Solid::Device &solidDevice : devices) {
        if (!solidDevice.udi().contains(device, Qt::CaseInsensitive)) {
            continue;
        }

        const QString product = solidDevice.product();
        if (product.startsWith(solidDevice.vendor())) {
            return product;
        }

        return solidDevice.vendor() % QLatin1Char(' ') % product;
    }

    return device;
}
}

SimUnlockPrompt::SimUnlockPrompt(ModemManager::Modem *modem, Type type, QObject *parent)
    : QObject(parent)
    , m_type(type)
    , m_deviceName(describeModem(modem))
    , m_udi(modem ? modem->uni() : QString())
{
    // A modem that is unplugged mid-prompt has nothing left to unlock.
    connect(ModemManager::notifier(), &ModemManager::Notifier::modemRemoved, this, [this](const QString &udi) {
        if (udi == m_udi) {
            Q_EMIT rejected();
        }
    });
}

SimUnlockPrompt::~SimUnlockPrompt() = default;

SimUnlockPrompt::Type SimUnlockPrompt::type() const
{
    return m_type;
}

bool SimUnlockPrompt::pukRequired() const
{
    return isPukType(m_type);
}

QString SimUnlockPrompt::title() const
{
    return i18n("%1 Unlock Required", codeName(m_type));
}

QString SimUnlockPrompt::message() const
{
    return i18n("The mobile broadband device '%1' requires a %2 code before it can be used.", m_deviceName, codeName(m_type));
}

QString SimUnlockPrompt::pukLabel() const
{
    return i18n("%1 code:", codeName(m_type));
}

QString SimUnlockPrompt::pinLabel() const
{
    return pukRequired() ? i18n("New PIN code:") : i18n("%1 code:", codeName(m_type));
}

QString SimUnlockPrompt::pin2Label() const
{
    return i18n("Re-enter new PIN code:");
}

QString SimUnlockPrompt::showPasswordLabel() const
{
    return pukRequired() ? i18n("Show PIN/PUK code") : i18n("Show PIN code");
}

QString SimUnlockPrompt::pin() const
{
    return m_pin;
}

void SimUnlockPrompt::setPin(const QString &pin)
{
    if (m_pin == pin) {
        return;
    }

    m_pin = pin;
    Q_EMIT pinChanged();

    setErrorMessage(QString());
}

QString SimUnlockPrompt::pin2() const
{
    return m_pin2;
}

void SimUnlockPrompt::setPin2(const QString &pin2)
{
    if (m_pin2 == pin2) {
        return;
    }

    m_pin2 = pin2;
    Q_EMIT pin2Changed();

    setErrorMessage(QString());
}

QString SimUnlockPrompt::puk() const
{
    return m_puk;
}

void SimUnlockPrompt::setPuk(const QString &puk)
{
    if (m_puk == puk) {
        return;
    }

    m_puk = puk;
    Q_EMIT pukChanged();

    setErrorMessage(QString());
}

QString SimUnlockPrompt::errorMessage() const
{
    return m_errorMessage;
}

void SimUnlockPrompt::setErrorMessage(const QString &message)
{
    if (m_errorMessage == message) {
        return;
    }

    m_errorMessage = message;
    Q_EMIT errorMessageChanged();
}

void SimUnlockPrompt::accept()
{
    if (pukRequired()) {
        if (m_pin != m_pin2) {
            setErrorMessage(i18n("The two PIN codes do not match"));
            return;
        }

        if (m_puk.length() < PukLength) {
            setErrorMessage(i18n("PUK code too short. It should be 8 digits."));
            return;
        }
    }

    if (m_pin.length() < MinimumPinLength) {
        setErrorMessage(i18n("PIN code too short. It should be at least 4 digits."));
        return;
    }

    setErrorMessage(QString());
    Q_EMIT accepted();
}

void SimUnlockPrompt::reject()
{
    Q_EMIT rejected();
}

#include "moc_SimUnlockPrompt.cpp"
