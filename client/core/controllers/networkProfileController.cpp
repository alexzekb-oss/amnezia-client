#include "networkProfileController.h"

#include <QCryptographicHash>
#include "core/repositories/secureAppSettingsRepository.h"

#ifdef Q_OS_ANDROID
    #include <QGuiApplication>
    #include "platforms/android/android_utils.h"
#endif

namespace
{
    const QString key = "Conf/networkProfiles/";
}

NetworkProfileController::NetworkProfileController(SecureQSettings *storage, SecureAppSettingsRepository *settings, QObject *parent)
    : QObject(parent), m_storage(storage)
{
    connect(settings, &SecureAppSettingsRepository::settingsCleared, this, &NetworkProfileController::updateMonitoring);
#ifdef Q_OS_ANDROID
    m_timer.setInterval(5000);
    const auto refresh = [this]() {
        if (!enabled()) {
            return;
        }
        if (QGuiApplication::applicationState() != Qt::ApplicationActive) {
            updateReading({ });
            return;
        }
        const auto activity = AndroidUtils::getActivity();
        if (activity.isValid()) {
            updateReading(activity.callObjectMethod("profileNetwork", "()Ljava/lang/String;").toString());
        }
    };
    connect(&m_timer, &QTimer::timeout, this, refresh);
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, refresh);
#endif
    updateMonitoring();
}

bool NetworkProfileController::enabled() const
{
    return m_storage->value(key + "enabled", false).toBool();
}

void NetworkProfileController::setEnabled(bool enabled)
{
    m_storage->setValue(key + "enabled", enabled);
    updateMonitoring();
}

void NetworkProfileController::updateMonitoring()
{
    m_status.clear();
    m_network.clear();
    m_candidate.clear();
    m_manual = false;
#ifdef Q_OS_ANDROID
    if (enabled()) {
        m_timer.start();
    } else {
        m_timer.stop();
        const auto activity = AndroidUtils::getActivity();
        if (activity.isValid()) {
            activity.callMethod<void>("stopProfileNetwork", "()V");
        }
    }
#endif
    emit changed();
}

QString NetworkProfileController::networkStatus() const
{
    return m_status;
}

void NetworkProfileController::updateReading(const QString &reading)
{
    const auto previous = m_status;
    m_status = reading.section('|', 0, 0);
    observe(reading.section('|', 1));
    if (previous != m_status) {
        emit changed();
    }
}

QString NetworkProfileController::wifiName() const
{
    return m_candidate == m_network && m_network.startsWith("wifi:") ? m_network.mid(5) : QString();
}

QString NetworkProfileController::wifiKey() const
{
    return "ssid-" + QCryptographicHash::hash(wifiName().toUtf8(), QCryptographicHash::Sha256).toHex();
}

QVariantMap NetworkProfileController::actions() const
{
    const auto saved = m_storage->value(key + "actions").toMap();
    return { { "mobile", saved.value("mobile", 0) }, { "wifi", saved.value("wifi", 0) },
             { "current", saved.value(wifiKey(), -1) } };
}

void NetworkProfileController::setAction(const QString &profile, int action)
{
    if (!enabled() || action > ExcludeListed || action < -1) {
        return;
    }
    const bool current = profile == "current";
    if (current ? wifiName().isEmpty() : ((profile != "wifi" && profile != "mobile") || action < 0)) {
        return;
    }
    if (profile == "wifi" && (action == Disconnect || action == ExcludeListed)) {
        return;
    }
    auto saved = m_storage->value(key + "actions").toMap();
    const QString name = current ? wifiKey() : profile;
    if (action == -1) {
        saved.remove(name);
    } else {
        saved.insert(name, action);
    }
    m_storage->setValue(key + "actions", saved);
    emit changed();
}

void NetworkProfileController::manualOverride()
{
    m_manual = m_network.isEmpty() || m_candidate != m_network;
}

void NetworkProfileController::observe(const QString &network)
{
    if (!enabled() || network.isEmpty()) {
        if (!m_candidate.isEmpty()) {
            m_candidate.clear();
            emit changed();
        }
        return;
    }
    if (network != m_candidate) {
        m_candidate = network;
        emit changed();
        return;
    }
    if (network == m_network) {
        m_manual = false;
        return;
    }
    const bool skip = m_manual;
    m_manual = false;
    m_network = network;
    emit networkChanged();
    emit changed();
    if (skip) {
        return;
    }
    const auto rules = actions();
    int action = Manual;
    if (network == "mobile") {
        action = rules.value("mobile").toInt();
    } else if (network == "wifi" || !wifiName().isEmpty()) {
        action = rules.value("current").toInt();
        if (wifiName().isEmpty() || action == -1) {
            action = rules.value("wifi").toInt();
        }
    }
    if (action > Manual && action <= ExcludeListed) {
        emit actionRequested(static_cast<Action>(action));
    }
}

void NetworkProfileController::requestWifiPermission()
{
#ifdef Q_OS_ANDROID
    AndroidUtils::runOnAndroidThreadAsync([]() {
        AndroidUtils::getActivity().callMethod<void>("requestProfileWifiPermission", "()V");
    });
#endif
}

void NetworkProfileController::openWifiSettings()
{
#ifdef Q_OS_ANDROID
    AndroidUtils::runOnAndroidThreadAsync([]() {
        AndroidUtils::getActivity().callMethod<void>("openProfileWifiSettings", "()V");
    });
#endif
}
