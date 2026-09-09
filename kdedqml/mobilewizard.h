/*
    SPDX-FileCopyrightText: 2026 Tushar Gupta <tushar.197712@gmail.com>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#ifndef PLASMA_NM_MOBILE_WIZARD_H
#define PLASMA_NM_MOBILE_WIZARD_H

#include <QObject>
#include <QStringList>
#include <QVariantList>

#include <NetworkManagerQt/ConnectionSettings>
#include <NetworkManagerQt/Device>
#include <NetworkManagerQt/Manager>

#include "mobileproviders.h"

class MobileWizard : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QString windowTitle READ windowTitle CONSTANT)

    // Navigation. The pages are in Page order, so a StackLayout can bind
    // straight to currentPage and let this decide what follows what.
    Q_PROPERTY(int currentPage READ currentPage NOTIFY currentPageChanged)
    Q_PROPERTY(bool onFirstPage READ onFirstPage NOTIFY currentPageChanged)
    Q_PROPERTY(bool onLastPage READ onLastPage NOTIFY currentPageChanged)
    Q_PROPERTY(bool canAdvance READ canAdvance NOTIFY canAdvanceChanged)

    // Intro page
    Q_PROPERTY(bool deviceSelectable READ deviceSelectable CONSTANT)
    Q_PROPERTY(QStringList devices READ devices NOTIFY devicesChanged)
    Q_PROPERTY(int selectedDevice READ selectedDevice WRITE setSelectedDevice NOTIFY selectedDeviceChanged)

    // Country page
    Q_PROPERTY(QStringList countries READ countries CONSTANT)
    Q_PROPERTY(int selectedCountry READ selectedCountry WRITE setSelectedCountry NOTIFY selectedCountryChanged)

    // Providers page
    Q_PROPERTY(QStringList providers READ providers NOTIFY providersChanged)
    Q_PROPERTY(int selectedProvider READ selectedProvider WRITE setSelectedProvider NOTIFY selectedProviderChanged)
    Q_PROPERTY(bool providerListAvailable READ providerListAvailable NOTIFY providersChanged)
    Q_PROPERTY(bool manualProvider READ manualProvider WRITE setManualProvider NOTIFY manualProviderChanged)
    Q_PROPERTY(QString manualProviderName READ manualProviderName WRITE setManualProviderName NOTIFY manualProviderNameChanged)

    // Plans page
    Q_PROPERTY(QStringList plans READ plans NOTIFY plansChanged)
    Q_PROPERTY(int selectedPlan READ selectedPlan WRITE setSelectedPlan NOTIFY selectedPlanChanged)
    Q_PROPERTY(QString apn READ apn WRITE setApn NOTIFY apnChanged)
    Q_PROPERTY(bool apnEditable READ apnEditable NOTIFY apnEditableChanged)

    // Confirm page
    Q_PROPERTY(QString confirmProvider READ confirmProvider NOTIFY confirmChanged)
    Q_PROPERTY(QString confirmPlan READ confirmPlan NOTIFY confirmChanged)
    Q_PROPERTY(QString confirmApn READ confirmApn NOTIFY confirmChanged)
    Q_PROPERTY(bool planShown READ planShown NOTIFY confirmChanged)

public:
    enum Page {
        Intro = 0,
        Country,
        Providers,
        Plans,
        Confirm,
    };
    Q_ENUM(Page)

    explicit MobileWizard(NetworkManager::ConnectionSettings::ConnectionType connectionType = NetworkManager::ConnectionSettings::Unknown,
                          QObject *parent = nullptr);
    ~MobileWizard() override;

    /*
     * Returns the information to configure one connection from the last wizard run.
     * The format is:
     * for GSM connections: provider's name + QMap with apn information
     * where apn information is: dial number + apn + apn name (optional) + username (optional) + password (optional) + QList of name servers (optional)
     *
     * for CDMA connections: provider's name + QMap with cdma information.
     * where cdma information is: name (optional) + username (optional) + password (optional) + list of sids (optional)
     */
    QVariantList args();

    NetworkManager::ConnectionSettings::ConnectionType type() const
    {
        return m_type;
    }
    MobileProviders::ErrorCodes getError();

    QString windowTitle() const;

    int currentPage() const;
    bool onFirstPage() const;
    bool onLastPage() const;
    bool canAdvance() const;

    bool deviceSelectable() const;
    QStringList devices() const;
    int selectedDevice() const;
    void setSelectedDevice(int index);

    QStringList countries() const;
    int selectedCountry() const;
    void setSelectedCountry(int index);

    QStringList providers() const;
    int selectedProvider() const;
    void setSelectedProvider(int index);
    bool providerListAvailable() const;
    bool manualProvider() const;
    void setManualProvider(bool manual);
    QString manualProviderName() const;
    void setManualProviderName(const QString &name);

    QStringList plans() const;
    int selectedPlan() const;
    void setSelectedPlan(int index);
    QString apn() const;
    void setApn(const QString &apn);
    bool apnEditable() const;

    QString confirmProvider() const;
    QString confirmPlan() const;
    QString confirmApn() const;
    bool planShown() const;

public Q_SLOTS:
    void next();
    void back();
    void accept();
    void reject();

Q_SIGNALS:
    void accepted();
    void rejected();

    void currentPageChanged();
    void canAdvanceChanged();
    void devicesChanged();
    void selectedDeviceChanged();
    void selectedCountryChanged();
    void providersChanged();
    void selectedProviderChanged();
    void manualProviderChanged();
    void manualProviderNameChanged();
    void plansChanged();
    void selectedPlanChanged();
    void apnChanged();
    void apnEditableChanged();
    void confirmChanged();

private Q_SLOTS:
    void introDeviceAdded(const QString &uni);
    void introDeviceRemoved(const QString &uni);
    void introStatusChanged(NetworkManager::Status status);

private:
    struct DeviceEntry {
        QString name;
        QString uni;
        NetworkManager::ConnectionSettings::ConnectionType type;
    };

    void setCurrentPage(int page);
    void initializePage(int page);
    void initializeCountryPage();
    void initializeProvidersPage();
    void initializePlansPage();
    void initializeConfirmPage();

    void introAddInitialDevices();
    void introRemoveAllDevices();
    void introAddDevice(const NetworkManager::Device::Ptr &device);
    void resolveTypeFromDevice();

    static QString planNotListed();

    MobileProviders *m_providers = nullptr;
    QString m_country;
    QString m_provider;
    QString m_apn;
    NetworkManager::ConnectionSettings::ConnectionType m_type = NetworkManager::ConnectionSettings::Unknown;
    bool m_initialMethodType = false;

    int m_currentPage = Intro;

    QList<DeviceEntry> m_devices;
    int m_selectedDevice = 0;

    QStringList m_countries;
    int m_selectedCountry = 0;

    QStringList m_providers_list;
    int m_selectedProvider = 0;
    bool m_manualProvider = false;
    QString m_manualProviderName;

    QStringList m_plans;
    QStringList m_planApns;
    int m_selectedPlan = 0;
    QString m_userApn;

    QString m_confirmProvider;
    QString m_confirmPlan;
    QString m_confirmApn;
};

#endif // PLASMA_NM_MOBILE_WIZARD_H
