/*
    SPDX-FileCopyrightText: 2026 Tushar Gupta <tushar.197712@gmail.com>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#include "mobilewizard.h"
#include "uiutils.h"

#include <KLocalizedString>
#include <Solid/Device>

#include <NetworkManagerQt/ModemDevice>

#include <ModemManagerQt/Manager>
#include <ModemManagerQt/Modem>

static const int StaticDeviceEntries = 2;

MobileWizard::MobileWizard(NetworkManager::ConnectionSettings::ConnectionType connectionType, QObject *parent)
    : QObject(parent)
{
    if (connectionType == NetworkManager::ConnectionSettings::Unknown) {
        m_initialMethodType = false;
    } else {
        m_initialMethodType = true;

        if (connectionType == NetworkManager::ConnectionSettings::Bluetooth) {
            m_type = NetworkManager::ConnectionSettings::Gsm;
        } else {
            m_type = connectionType;
        }
    }

    m_providers = new MobileProviders();

    m_countries.append(i18nc("Mobile Connection Wizard", "My country is not listed"));
    m_countries.append(m_providers->getCountryList());

    if (!m_initialMethodType) {
        connect(NetworkManager::notifier(), &NetworkManager::Notifier::deviceAdded, this, &MobileWizard::introDeviceAdded);
        connect(NetworkManager::notifier(), &NetworkManager::Notifier::deviceRemoved, this, &MobileWizard::introDeviceRemoved);
        connect(NetworkManager::notifier(), &NetworkManager::Notifier::statusChanged, this, &MobileWizard::introStatusChanged);

        introRemoveAllDevices();
        introAddInitialDevices();
    }
}

MobileWizard::~MobileWizard()
{
    delete m_providers;
}

MobileProviders::ErrorCodes MobileWizard::getError()
{
    if (m_providers) {
        return m_providers->getError();
    }
    return MobileProviders::Success;
}

QString MobileWizard::windowTitle() const
{
    return i18nc("Mobile Connection Wizard", "New Mobile Broadband Connection");
}

QString MobileWizard::planNotListed()
{
    return i18nc("Mobile Connection Wizard", "My plan is not listed…");
}

/**********************************************************/
/* Navigation */
/**********************************************************/

int MobileWizard::currentPage() const
{
    return m_currentPage;
}

bool MobileWizard::onFirstPage() const
{
    return m_currentPage == Intro;
}

bool MobileWizard::onLastPage() const
{
    return m_currentPage == Confirm;
}

bool MobileWizard::canAdvance() const
{
    switch (m_currentPage) {
    case Providers:
        return m_manualProvider ? !m_manualProviderName.isEmpty() : providerListAvailable();
    case Plans:
        return apnEditable() ? !m_userApn.isEmpty() : true;
    default:
        return true;
    }
}

void MobileWizard::next()
{
    int target = m_currentPage + 1;

    if (m_currentPage == Providers && type() != NetworkManager::ConnectionSettings::Gsm) {
        target = Confirm;
    }

    if (target > Confirm) {
        return;
    }

    setCurrentPage(target);
}

void MobileWizard::back()
{
    int target = m_currentPage - 1;

    if (m_currentPage == Confirm && type() != NetworkManager::ConnectionSettings::Gsm) {
        target = Providers;
    }

    if (target < Intro) {
        return;
    }

    setCurrentPage(target);
}

void MobileWizard::accept()
{
    Q_EMIT accepted();
}

void MobileWizard::reject()
{
    Q_EMIT rejected();
}

void MobileWizard::setCurrentPage(int page)
{
    if (m_currentPage == page) {
        return;
    }

    m_currentPage = page;
    initializePage(page);

    Q_EMIT currentPageChanged();
    Q_EMIT canAdvanceChanged();
}

void MobileWizard::initializePage(int page)
{
    switch (page) {
    case Country:
        initializeCountryPage();
        break;
    case Providers:
        initializeProvidersPage();
        break;
    case Plans:
        initializePlansPage();
        break;
    case Confirm:
        initializeConfirmPage();
        break;
    default:
        break;
    }
}

bool MobileWizard::deviceSelectable() const
{
    return !m_initialMethodType;
}

QStringList MobileWizard::devices() const
{
    QStringList names;
    names.reserve(m_devices.count());
    for (const DeviceEntry &entry : m_devices) {
        names.append(entry.name);
    }
    return names;
}

int MobileWizard::selectedDevice() const
{
    return m_selectedDevice;
}

void MobileWizard::setSelectedDevice(int index)
{
    if (m_selectedDevice == index) {
        return;
    }

    m_selectedDevice = index;
    Q_EMIT selectedDeviceChanged();
}

void MobileWizard::introAddDevice(const NetworkManager::Device::Ptr &device)
{
    if (!device) {
        return;
    }

    QString desc;

    ModemManager::ModemDevice::Ptr modem = ModemManager::findModemDevice(device->udi());
    if (modem) {
        ModemManager::Modem::Ptr modemInterface = modem->interface(ModemManager::ModemDevice::ModemInterface).objectCast<ModemManager::Modem>();
        if (modemInterface->powerState() == MM_MODEM_POWER_STATE_ON) {
            desc.append(modemInterface->manufacturer());
            desc.append(QLatin1Char(' '));
            desc.append(modemInterface->model());
        } else {
            QString deviceName = modemInterface->device();
            for (const Solid::Device &d : Solid::Device::allDevices()) {
                if (d.udi().contains(deviceName, Qt::CaseInsensitive)) {
                    deviceName = d.product();
                    if (!deviceName.startsWith(d.vendor())) {
                        deviceName = d.vendor() + QLatin1Char(' ') + deviceName;
                    }
                    desc.append(deviceName);
                    break;
                }
            }
        }
    }

    NetworkManager::ModemDevice::Ptr nmModemIface = device.objectCast<NetworkManager::ModemDevice>();
    if (!nmModemIface) {
        return;
    }

    NetworkManager::ConnectionSettings::ConnectionType deviceType = NetworkManager::ConnectionSettings::Unknown;
    if (UiUtils::modemSubType(nmModemIface->currentCapabilities()) == NetworkManager::ModemDevice::GsmUmts) {
        deviceType = NetworkManager::ConnectionSettings::Gsm;
        if (desc.isEmpty()) {
            desc.append(i18nc("Mobile Connection Wizard", "Installed GSM device"));
        }
    } else if (UiUtils::modemSubType(nmModemIface->currentCapabilities()) == NetworkManager::ModemDevice::CdmaEvdo) {
        deviceType = NetworkManager::ConnectionSettings::Cdma;
        if (desc.isEmpty()) {
            desc.append(i18nc("Mobile Connection Wizard", "Installed CDMA device"));
        }
    } else {
        return;
    }

    m_devices.append(DeviceEntry{desc, device->uni(), deviceType});

    m_selectedDevice = StaticDeviceEntries;

    Q_EMIT devicesChanged();
    Q_EMIT selectedDeviceChanged();
}

void MobileWizard::introDeviceAdded(const QString &uni)
{
    introAddDevice(NetworkManager::findNetworkInterface(uni));
}

void MobileWizard::introDeviceRemoved(const QString &uni)
{
    const auto it = std::find_if(m_devices.cbegin(), m_devices.cend(), [&uni](const DeviceEntry &entry) {
        return entry.uni == uni;
    });

    if (it == m_devices.cend()) {
        return;
    }

    m_devices.erase(it);

    if (m_devices.count() == StaticDeviceEntries) {
        m_selectedDevice = 0;
        Q_EMIT devicesChanged();
        Q_EMIT selectedDeviceChanged();

        if (m_currentPage > Intro) {
            reject();
        }
        return;
    }

    m_selectedDevice = StaticDeviceEntries;
    Q_EMIT devicesChanged();
    Q_EMIT selectedDeviceChanged();
}

void MobileWizard::introStatusChanged(NetworkManager::Status status)
{
    switch (status) {
    case NetworkManager::Unknown:
    case NetworkManager::Asleep:
    case NetworkManager::Disconnected:
    case NetworkManager::Disconnecting:
        introRemoveAllDevices();
        break;
    case NetworkManager::Connecting:
    case NetworkManager::ConnectedLinkLocal:
    case NetworkManager::ConnectedSiteOnly:
    case NetworkManager::Connected:
        introAddInitialDevices();
        break;
    }
}

void MobileWizard::introAddInitialDevices()
{
    const NetworkManager::Device::List interfaces = NetworkManager::networkInterfaces();
    for (const NetworkManager::Device::Ptr &n : interfaces) {
        introAddDevice(n);
    }

    m_selectedDevice = m_devices.count() == StaticDeviceEntries ? 0 : StaticDeviceEntries;

    Q_EMIT devicesChanged();
    Q_EMIT selectedDeviceChanged();
}

void MobileWizard::introRemoveAllDevices()
{
    m_devices.clear();
    m_devices.append(DeviceEntry{i18nc("Mobile Connection Wizard", "Any GSM device"), QString(), NetworkManager::ConnectionSettings::Gsm});
    m_devices.append(DeviceEntry{i18nc("Mobile Connection Wizard", "Any CDMA device"), QString(), NetworkManager::ConnectionSettings::Cdma});
    m_selectedDevice = 0;

    Q_EMIT devicesChanged();
    Q_EMIT selectedDeviceChanged();
}

void MobileWizard::resolveTypeFromDevice()
{
    const DeviceEntry entry = m_devices.value(m_selectedDevice);

    if (!entry.uni.isEmpty()) {
        NetworkManager::Device::Ptr iface = NetworkManager::findNetworkInterface(entry.uni);
        if (iface) {
            NetworkManager::ModemDevice::Ptr nmModemIface = iface.objectCast<NetworkManager::ModemDevice>();
            if (nmModemIface && UiUtils::modemSubType(nmModemIface->currentCapabilities()) == NetworkManager::ModemDevice::CdmaEvdo) {
                m_type = NetworkManager::ConnectionSettings::Cdma;
            } else {
                m_type = NetworkManager::ConnectionSettings::Gsm;
            }
            return;
        }
    }

    m_type = entry.type;
}

/**********************************************************/
/* Country page */
/**********************************************************/

QStringList MobileWizard::countries() const
{
    return m_countries;
}

int MobileWizard::selectedCountry() const
{
    return m_selectedCountry;
}

void MobileWizard::setSelectedCountry(int index)
{
    if (m_selectedCountry == index) {
        return;
    }

    m_selectedCountry = index;
    Q_EMIT selectedCountryChanged();
}

void MobileWizard::initializeCountryPage()
{
    if (m_country.isEmpty()) {
        m_country = m_providers->countryFromLocale();
    }

    if (m_country.isEmpty()) {
        m_selectedCountry = 0;
    } else {
        const int index = m_countries.indexOf(m_providers->getCountryName(m_country));
        if (index >= 0) {
            m_selectedCountry = index;
        }
    }
    Q_EMIT selectedCountryChanged();

    if (!m_initialMethodType) {
        resolveTypeFromDevice();
    }

    // Without the provider database there is nothing left to ask, so hand back
    // to the caller, which reports the error getError() carries.
    if (m_providers->getError() != MobileProviders::Success) {
        accept();
    }
}

/**********************************************************/
/* Providers page */
/**********************************************************/

QStringList MobileWizard::providers() const
{
    return m_providers_list;
}

int MobileWizard::selectedProvider() const
{
    return m_selectedProvider;
}

void MobileWizard::setSelectedProvider(int index)
{
    if (m_selectedProvider == index) {
        return;
    }

    m_selectedProvider = index;
    Q_EMIT selectedProviderChanged();

    setManualProvider(false);
    setManualProviderName(QString());
}

bool MobileWizard::providerListAvailable() const
{
    return !m_providers_list.isEmpty();
}

bool MobileWizard::manualProvider() const
{
    return m_manualProvider;
}

void MobileWizard::setManualProvider(bool manual)
{
    if (m_manualProvider == manual) {
        return;
    }

    m_manualProvider = manual;
    Q_EMIT manualProviderChanged();
    Q_EMIT canAdvanceChanged();
}

QString MobileWizard::manualProviderName() const
{
    return m_manualProviderName;
}

void MobileWizard::setManualProviderName(const QString &name)
{
    if (m_manualProviderName == name) {
        return;
    }

    m_manualProviderName = name;
    Q_EMIT manualProviderNameChanged();
    Q_EMIT canAdvanceChanged();
}

void MobileWizard::initializeProvidersPage()
{
    m_country = m_countries.value(m_selectedCountry);

    m_providers_list.clear();
    m_manualProviderName.clear();
    m_manualProvider = false;

    switch (type()) {
    case NetworkManager::ConnectionSettings::Gsm:
        m_providers_list = m_providers->getProvidersList(m_country, NetworkManager::ConnectionSettings::Gsm);
        break;
    case NetworkManager::ConnectionSettings::Cdma:
        m_providers_list = m_providers->getProvidersList(m_country, NetworkManager::ConnectionSettings::Cdma);
        break;
    default:
        break;
    }

    m_selectedProvider = 0;

    // Nothing to pick from leaves typing it as the only way forward.
    if (m_providers_list.isEmpty()) {
        m_manualProvider = true;
    }

    Q_EMIT providersChanged();
    Q_EMIT selectedProviderChanged();
    Q_EMIT manualProviderChanged();
    Q_EMIT manualProviderNameChanged();
}

/**********************************************************/
/* Plan page */
/**********************************************************/

QStringList MobileWizard::plans() const
{
    return m_plans;
}

int MobileWizard::selectedPlan() const
{
    return m_selectedPlan;
}

void MobileWizard::setSelectedPlan(int index)
{
    if (m_selectedPlan == index) {
        return;
    }

    m_selectedPlan = index;
    Q_EMIT selectedPlanChanged();

    if (apnEditable()) {
        m_userApn.clear();
    } else {
        m_userApn = m_planApns.value(m_selectedPlan);
    }

    Q_EMIT apnChanged();
    Q_EMIT apnEditableChanged();
    Q_EMIT canAdvanceChanged();
}

QString MobileWizard::apn() const
{
    return m_userApn;
}

void MobileWizard::setApn(const QString &apn)
{
    if (m_userApn == apn) {
        return;
    }

    m_userApn = apn;
    Q_EMIT apnChanged();
    Q_EMIT canAdvanceChanged();
}

bool MobileWizard::apnEditable() const
{
    // The plans list always ends with the "not listed" entry, and only that one
    // leaves the APN up to the user.
    return m_selectedPlan >= m_planApns.count();
}

void MobileWizard::initializePlansPage()
{
    m_plans.clear();
    m_planApns.clear();
    m_selectedPlan = 0;

    if (type() != NetworkManager::ConnectionSettings::Gsm) {
        Q_EMIT plansChanged();
        Q_EMIT selectedPlanChanged();
        return;
    }

    if (m_manualProvider) {
        if (m_manualProviderName.isEmpty()) {
            m_manualProviderName = i18nc("Mobile Connection Wizard", "Unknown Provider");
            Q_EMIT manualProviderNameChanged();
        }
    } else {
        const QStringList apns = m_providers->getApns(m_providers_list.value(m_selectedProvider));
        if (!apns.isEmpty()) {
            m_planApns = apns;
            m_plans = apns;
            m_plans[0] = i18nc("Mobile Connection Wizard", "Default");
        }
    }

    m_plans.append(planNotListed());

    if (apnEditable()) {
        m_userApn.clear();
    } else {
        m_userApn = m_planApns.value(m_selectedPlan);
    }

    Q_EMIT plansChanged();
    Q_EMIT selectedPlanChanged();
    Q_EMIT apnChanged();
    Q_EMIT apnEditableChanged();
}

/**********************************************************/
/* Confirm page */
/**********************************************************/

QString MobileWizard::confirmProvider() const
{
    return m_confirmProvider;
}

QString MobileWizard::confirmPlan() const
{
    return m_confirmPlan;
}

QString MobileWizard::confirmApn() const
{
    return m_confirmApn;
}

bool MobileWizard::planShown() const
{
    return type() != NetworkManager::ConnectionSettings::Cdma;
}

void MobileWizard::initializeConfirmPage()
{
    if (m_manualProvider) {
        m_provider = m_manualProviderName;
    } else {
        m_provider = m_providers_list.value(m_selectedProvider);
    }
    m_confirmProvider = m_provider + QStringLiteral(", ") + m_country;

    if (type() == NetworkManager::ConnectionSettings::Cdma) {
        m_userApn.clear();
        m_apn.clear();
        m_confirmPlan.clear();
        m_confirmApn.clear();
        Q_EMIT apnChanged();
    } else {
        m_apn = m_userApn;
        m_confirmPlan = apnEditable() ? m_userApn : m_plans.value(m_selectedPlan);
        m_confirmApn = i18nc("Mobile Connection Wizard", "APN: %1", m_apn);
    }

    Q_EMIT confirmChanged();
}

QVariantList MobileWizard::args()
{
    QVariantList temp;

    switch (type()) {
    case NetworkManager::ConnectionSettings::Cdma:
        temp << m_provider << m_providers->getCdmaInfo(m_provider);
        break;

    case NetworkManager::ConnectionSettings::Gsm:
        temp << m_provider << m_providers->getApnInfo(m_apn);
        break;

    default:
        break;
    }
    return temp;
}

#include "moc_mobilewizard.cpp"
