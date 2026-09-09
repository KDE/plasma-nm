/*
    SPDX-FileCopyrightText: 2009 Will Stephenson <wstephenson@kde.org>
    SPDX-FileCopyrightText: 2013 Lukas Tinkl <ltinkl@redhat.com>
    SPDX-FileCopyrightText: 2014 Jan Grulich <jgrulich@redhat.com>
    SPDX-FileCopyrightText: 2026 Tushar Gupta <tushar.197712@gmail.com>

    SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
*/

#include "modemmonitor.h"
#include "plasma_nm_kded.h"

#include <QDBusPendingReply>
#include <QPointer>

#include <KConfigGroup>
#include <KLocalizedString>
#include <KNotification>
#include <KSharedConfig>

#include <NetworkManagerQt/Connection>
#include <NetworkManagerQt/Device>
#include <NetworkManagerQt/GsmSetting>
#include <NetworkManagerQt/Manager>

#include <ModemManager/ModemManager.h>
#include <ModemManagerQt/Manager>
#include <ModemManagerQt/Sim>

#ifdef HAVE_KDEDQML
#include "SimUnlockPrompt.h"
#include "promptwindow.h"
using PinRequest = SimUnlockPrompt;
#else
#include "pindialog.h"
using PinRequest = PinDialog;
#endif

class ModemMonitorPrivate
{
public:
    QPointer<PinRequest> prompt;
#ifdef HAVE_KDEDQML
    PromptWindow *window = nullptr;
#endif
};

ModemMonitor::ModemMonitor(QObject *parent)
    : QObject(parent)
    , d_ptr(new ModemMonitorPrivate)
{
    Q_D(ModemMonitor);
    d->prompt.clear();
#ifdef HAVE_KDEDQML
    d->window = new PromptWindow(this);
#endif

    KSharedConfigPtr config = KSharedConfig::openConfig(QLatin1String("plasma-nm"));
    KConfigGroup grp(config, QLatin1String("General"));

    if (grp.isValid()) {
        if (grp.readEntry(QLatin1String("UnlockModemOnDetection"), true)) {
            connect(ModemManager::notifier(), &ModemManager::Notifier::modemAdded, this, &ModemMonitor::unlockModem);
            for (const ModemManager::ModemDevice::Ptr &iface : ModemManager::modemDevices()) {
                unlockModem(iface->uni());
            }
        }
    }
}

ModemMonitor::~ModemMonitor()
{
    delete d_ptr;
}

void ModemMonitor::unlockModem(const QString &modemUni)
{
    Q_D(ModemMonitor);

    ModemManager::Modem::Ptr modem;
    ModemManager::ModemDevice::Ptr modemDevice = ModemManager::findModemDevice(modemUni);
    if (modemDevice) {
        modem = modemDevice->interface(ModemManager::ModemDevice::ModemInterface).objectCast<ModemManager::Modem>();
    } else {
        return;
    }

    connect(modem.data(), &ModemManager::Modem::unlockRequiredChanged, this, &ModemMonitor::requestPin, Qt::UniqueConnection);

    if (d->prompt || (modem && modem->unlockRequired() == MM_MODEM_LOCK_NONE) || (modem && modem->unlockRequired() == MM_MODEM_LOCK_UNKNOWN)) {
        return;
    }

    if (modem) {
        QMetaObject::invokeMethod(modem.data(), "unlockRequiredChanged", Qt::QueuedConnection, Q_ARG(MMModemLock, modem->unlockRequired()));
    }
}

void ModemMonitor::requestPin(MMModemLock lock)
{
    Q_D(ModemMonitor);
    qCDebug(PLASMA_NM_KDED_LOG) << "unlockRequired == " << lock;
    // Handle just SIM-PIN and SIM-PUK, because some other types may cause problems and they are not also handled by nm-applet
    if (lock == MM_MODEM_LOCK_NONE || lock == MM_MODEM_LOCK_UNKNOWN || (lock != MM_MODEM_LOCK_SIM_PIN && lock != MM_MODEM_LOCK_SIM_PUK)) {
        return;
    }

    auto modem = qobject_cast<ModemManager::Modem *>(sender());
    if (!modem) {
        return;
    }

    if (d->prompt) {
        qCDebug(PLASMA_NM_KDED_LOG) << "PIN prompt already running";
        return;
    }

#define MM_DIALOG(lockType, promptType)                                                                                                                        \
    if (lock == lockType) {                                                                                                                                    \
        d->prompt = QPointer<PinRequest>(new PinRequest(modem, PinRequest::promptType));                                                                       \
    }

    // clang-format off
    /**/ MM_DIALOG(MM_MODEM_LOCK_SIM_PIN, SimPin)
    else MM_DIALOG(MM_MODEM_LOCK_SIM_PIN2, SimPin2)
    else MM_DIALOG(MM_MODEM_LOCK_SIM_PUK, SimPuk)
    else MM_DIALOG(MM_MODEM_LOCK_SIM_PUK2, SimPuk2)
    else MM_DIALOG(MM_MODEM_LOCK_PH_SP_PIN, ModemServiceProviderPin)
    else MM_DIALOG(MM_MODEM_LOCK_PH_SP_PUK, ModemServiceProviderPuk)
    else MM_DIALOG(MM_MODEM_LOCK_PH_NET_PIN, ModemNetworkPin)
    else MM_DIALOG(MM_MODEM_LOCK_PH_NET_PUK, ModemNetworkPuk)
    else MM_DIALOG(MM_MODEM_LOCK_PH_SIM_PIN, ModemPin)
    else MM_DIALOG(MM_MODEM_LOCK_PH_CORP_PIN, ModemCorporatePin)
    else MM_DIALOG(MM_MODEM_LOCK_PH_CORP_PUK, ModemCorporatePuk)
    else MM_DIALOG(MM_MODEM_LOCK_PH_FSIM_PIN, ModemPhFsimPin)
    else MM_DIALOG(MM_MODEM_LOCK_PH_FSIM_PUK, ModemPhFsimPuk)
    else MM_DIALOG(MM_MODEM_LOCK_PH_NETSUB_PIN, ModemNetworkSubsetPin)
    else MM_DIALOG(MM_MODEM_LOCK_PH_NETSUB_PUK, ModemNetworkSubsetPuk);
    // clang-format on

    if (!d->prompt) {
        return;
    }

    const QString modemUni = modem->uni();
    connect(d->prompt, &PinRequest::accepted, this, [this, modemUni]() {
        sendUnlockCode(modemUni);
    });
    connect(d->prompt, &PinRequest::rejected, this, &ModemMonitor::closePrompt);

#ifdef HAVE_KDEDQML
    d->window->show(QUrl(QStringLiteral("qrc:/plasma-nm/kdedqml/qml/SimUnlockPrompt.qml")), d->prompt);
#else
    d->prompt.data()->open();
#endif
}

void ModemMonitor::sendUnlockCode(const QString &modemUni)
{
    Q_D(ModemMonitor);

    if (!d->prompt) {
        return;
    }

    qCDebug(PLASMA_NM_KDED_LOG) << "Sending unlock code";

    ModemManager::Sim::Ptr sim;
    ModemManager::ModemDevice::Ptr modemDevice = ModemManager::findModemDevice(modemUni);
    if (modemDevice && modemDevice->sim()) {
        sim = modemDevice->sim();
    }

    if (!sim) {
        closePrompt();
        return;
    }

    QDBusPendingCallWatcher *watcher = nullptr;

    const PinRequest::Type type = d->prompt.data()->type();

    if (type == PinRequest::SimPin || type == PinRequest::SimPin2 || type == PinRequest::ModemServiceProviderPin || type == PinRequest::ModemNetworkPin
        || type == PinRequest::ModemPin || type == PinRequest::ModemCorporatePin || type == PinRequest::ModemPhFsimPin
        || type == PinRequest::ModemNetworkSubsetPin) {
        QDBusPendingCall reply = sim->sendPin(d->prompt.data()->pin());
        watcher = new QDBusPendingCallWatcher(reply, sim.data());
    } else if (type == PinRequest::SimPuk || type == PinRequest::SimPuk2 || type == PinRequest::ModemServiceProviderPuk || type == PinRequest::ModemNetworkPuk
               || type == PinRequest::ModemCorporatePuk || type == PinRequest::ModemPhFsimPuk || type == PinRequest::ModemNetworkSubsetPuk) {
        QDBusPendingCall reply = sim->sendPuk(d->prompt.data()->puk(), d->prompt.data()->pin());
        watcher = new QDBusPendingCallWatcher(reply, sim.data());
    }

    if (watcher) {
        connect(watcher, &QDBusPendingCallWatcher::finished, this, &ModemMonitor::onSendPinArrived);
    }

    closePrompt();
}

void ModemMonitor::closePrompt()
{
    Q_D(ModemMonitor);

#ifdef HAVE_KDEDQML
    d->window->close();
#endif

    if (d->prompt) {
        d->prompt.data()->deleteLater();
    }
    d->prompt.clear();
}

void ModemMonitor::onSendPinArrived(QDBusPendingCallWatcher *watcher)
{
    QDBusPendingReply<> reply = *watcher;

    if (reply.isValid()) {
        // Automatically enabling this for cell phones with expensive data plans is not a good idea.
        // NetworkManager::setWwanEnabled(true);
    } else {
        KNotification::event(QStringLiteral("FailedToUnlockModem"),
                             i18nc("@title Notification for a SIM that could not be unlocked", "PIN/PUK unlock error"),
                             i18nc("@info", "Error unlocking modem: %1", reply.error().message()),
                             QStringLiteral("phone"),
                             KNotification::CloseOnTimeout,
                             QStringLiteral("networkmanagement"));
    }

    watcher->deleteLater();
}

#include "moc_modemmonitor.cpp"
