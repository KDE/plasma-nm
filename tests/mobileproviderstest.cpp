/*
    SPDX-FileCopyrightText: 2021 Nicolas Fella <nicolas.fella@gmx.de>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#include "mobileproviders.h"
#include <QTest>

class MobileProvidersTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void testProviders();
    void testProviderFromMccMnc();
    void testProviderFromMccMnc_data();
    void testApnsFromMccMnc();
};

void MobileProvidersTest::testProviders()
{
    MobileProviders providers;

    const QStringList germanProviders = providers.getProvidersList(QStringLiteral("DE"), NetworkManager::ConnectionSettings::Gsm);

    QVERIFY(germanProviders.contains(QStringLiteral("Vodafone")));

    const QStringList vodafoneApns = providers.getApns(QStringLiteral("Vodafone"));
    QVERIFY(!vodafoneApns.isEmpty());

    const QVariantMap apnInfo = providers.getApnInfo(vodafoneApns.constFirst());
    QVERIFY(apnInfo.contains(QStringLiteral("apn")));
}

void MobileProvidersTest::testProviderFromMccMnc()
{
    QFETCH(QString, mccmnc);
    QFETCH(QStringList, providerNames);

    MobileProviders providers;

    const QStringList actualNames = providers.getProvidersFromMCCMNC(mccmnc);
    for (const QString &name : providerNames) {
        QVERIFY2(actualNames.contains(name), qPrintable(name));
    }
}

void MobileProvidersTest::testProviderFromMccMnc_data()
{
    QTest::addColumn<QString>("mccmnc");
    QTest::addColumn<QStringList>("providerNames");

    QTest::newRow("Aldi 1") << "26277" << QStringList{"AldiTalk/MedionMobile", "blau.de", "E-Plus", "simyo Internet"};
    QTest::newRow("Aldi 2") << "26203" << QStringList{"AldiTalk/MedionMobile", "blau.de", "E-Plus", "simyo Internet"};
    QTest::newRow("Vodafone CZ") << "23003" << QStringList{"Vodafone"};
    QTest::newRow("1&1") << "26202" << QStringList{"Bild Mobil", "Vodafone", "1&1"};
}

void MobileProvidersTest::testApnsFromMccMnc()
{
    MobileProviders providers;

    // "Vodafone" exists in many countries, ensure that we get the APNs for the right one
    QVERIFY(providers.getProvidersFromMCCMNC(QStringLiteral("23003")).contains(QStringLiteral("Vodafone")));
    const QStringList czechApns = providers.getApns(QStringLiteral("Vodafone"));
    QVERIFY(!czechApns.isEmpty());

    for (const QString &apn : czechApns) {
        QCOMPARE(providers.getApnInfo(apn).value(QStringLiteral("usageType")).toString(), QStringLiteral("internet"));
    }

    QVERIFY(providers.getProvidersFromMCCMNC(QStringLiteral("26202")).contains(QStringLiteral("Vodafone")));
    const QStringList germanApns = providers.getApns(QStringLiteral("Vodafone"));
    QVERIFY(!germanApns.isEmpty());
    QVERIFY(germanApns != czechApns);

    providers.getProvidersList(QStringLiteral("CZ"), NetworkManager::ConnectionSettings::Gsm);
    QCOMPARE(providers.getApns(QStringLiteral("Vodafone")), czechApns);
}

QTEST_GUILESS_MAIN(MobileProvidersTest)

#include "mobileproviderstest.moc"
