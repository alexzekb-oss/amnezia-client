#include <QSignalSpy>
#include <QTest>
#include <QUuid>

#include "core/controllers/networkProfileController.h"
#include "core/controllers/autoEventLog.h"
#include "core/repositories/secureAppSettingsRepository.h"

class TestNetworkProfiles : public QObject
{
    Q_OBJECT

    SecureQSettings storage { "Amnezia-Test-" + QUuid::createUuid().toString(), "profiles", nullptr, false };
    SecureAppSettingsRepository settings { &storage };
    using Profile = NetworkProfileController;

private slots:
    void cleanup()
    {
        settings.clearSettings();
    }

    void stableNetworkOnly()
    {
        Profile profiles(&storage, &settings, this);
        QSignalSpy spy(&profiles, &Profile::actionRequested);
        profiles.setEnabled(true);
        profiles.setAction("mobile", Profile::Connect);
        profiles.observe("mobile");
        profiles.observe("");
        profiles.observe("mobile");
        QCOMPARE(spy.size(), 0);
        profiles.observe("mobile");
        QCOMPARE(spy.size(), 1);
        profiles.manualOverride();
        profiles.observe("mobile");
        profiles.observe("");
        profiles.observe("mobile");
        profiles.observe("mobile");
        QCOMPARE(spy.size(), 1);
        profiles.setEnabled(false);
        profiles.observe("mobile");
        profiles.observe("mobile");
        QCOMPARE(spy.size(), 1);
    }

    void defaultsAndOverrides()
    {
        Profile profiles(&storage, &settings, this);
        profiles.setEnabled(true);
        profiles.setAction("wifi", Profile::Connect);
        profiles.setAction("wifi", Profile::Disconnect);
        profiles.setAction("wifi", Profile::ExcludeListed);
        QCOMPARE(profiles.actions()["wifi"].toInt(), int(Profile::Connect));
        profiles.observe("wifi:test");
        profiles.observe("wifi:test");
        profiles.setAction("current", Profile::Manual);
        profiles.observe("");
        QVERIFY(profiles.wifiName().isEmpty());
        QVERIFY(!storage.backupAppConfig().contains("networkProfiles"));
        Profile restored(&storage, &settings, this);
        QSignalSpy spy(&restored, &Profile::actionRequested);
        restored.observe("wifi:test");
        restored.observe("wifi:test");
        QCOMPARE(spy.size(), 0);
        restored.observe("wifi");
        restored.observe("wifi");
        QCOMPARE(spy.size(), 1);
        QCOMPARE(spy.first().first().toInt(), int(Profile::Connect));
        settings.clearSettings();
        QVERIFY(!restored.enabled());
        QVERIFY(restored.wifiName().isEmpty());
    }

    void manualBeforeDetection()
    {
        Profile profiles(&storage, &settings, this);
        profiles.setEnabled(true);
        profiles.setAction("mobile", Profile::Disconnect);
        QSignalSpy spy(&profiles, &Profile::actionRequested);
        profiles.manualOverride();
        profiles.observe("mobile");
        profiles.observe("mobile");
        QCOMPARE(spy.size(), 0);
    }

    void eventLog()
    {
        AutoEventLog log;
        log.healthResult(-1);
        log.healthResult(4);
        QVERIFY(log.entries().isEmpty());
        for (int i = 0; i < 120; ++i) {
            log.healthResult(i % 4);
        }
        QCOMPARE(log.entries().size(), 100);
        QVERIFY(log.entries().first().endsWith("Tunnel recovery requested"));
        log.clear();
        QVERIFY(log.entries().isEmpty());
    }

    void networkStatus()
    {
        Profile profiles(&storage, &settings, this);
        profiles.setEnabled(true);
        profiles.setAction("mobile", Profile::Connect);
        QSignalSpy spy(&profiles, &Profile::actionRequested);
        profiles.updateReading("mobile|mobile");
        QCOMPARE(profiles.networkStatus(), "mobile");
        QVERIFY(profiles.wifiName().isEmpty());
        profiles.updateReading("mobile|mobile");
        QCOMPARE(spy.size(), 1);
        for (const auto &status : QStringList { "permission", "denied", "location", "hidden" }) {
            profiles.updateReading(status + "|wifi");
            QCOMPARE(profiles.networkStatus(), status);
            QVERIFY(profiles.wifiName().isEmpty());
        }
        profiles.updateReading("known|wifi:test|guest");
        QVERIFY(profiles.wifiName().isEmpty());
        profiles.updateReading("known|wifi:test|guest");
        QCOMPARE(profiles.wifiName(), "test|guest");
        profiles.updateReading("ambiguous|");
        QVERIFY(profiles.wifiName().isEmpty());
        QCOMPARE(spy.size(), 1);
    }

    void temporaryRouting()
    {
        settings.setRouteMode(RouteMode::VpnOnlyForwardSites);
        settings.setSitesSplitTunnelingEnabled(false);
        settings.setProfileRouteMode(RouteMode::VpnAllExceptSites);
        QCOMPARE(settings.connectionRouteMode(), RouteMode::VpnAllExceptSites);
        QCOMPARE(settings.routeMode(), RouteMode::VpnOnlyForwardSites);
        QVERIFY(!settings.isSitesSplitTunnelingEnabled());
        settings.setProfileRouteMode(RouteMode::VpnAllSites);
        QCOMPARE(settings.connectionRouteMode(), RouteMode::VpnAllSites);
    }
};

QTEST_GUILESS_MAIN(TestNetworkProfiles)
#include "testNetworkProfiles.moc"
