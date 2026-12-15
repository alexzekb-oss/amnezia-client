#include "autoEventLog.h"

#include <QDateTime>

#ifdef Q_OS_ANDROID
    #include "platforms/android/android_utils.h"
#endif

QStringList AutoEventLog::entries() const
{
    return m_entries;
}

bool AutoEventLog::recoveryEnabled() const
{
#ifdef Q_OS_ANDROID
    return AndroidUtils::getActivity().callMethod<jboolean>("recoveryEnabled", "()Z");
#else
    return false;
#endif
}

void AutoEventLog::setRecoveryEnabled(bool enabled)
{
#ifdef Q_OS_ANDROID
    AndroidUtils::getActivity().callMethod<void>("setRecoveryEnabled", "(Z)V", jboolean(enabled));
#else
    Q_UNUSED(enabled)
#endif
    emit recoveryChanged();
}

void AutoEventLog::healthResult(int result)
{
    if (result >= ProbeUnavailable && result <= RecoveryStarted) {
        record(static_cast<Event>(result));
    }
}

void AutoEventLog::record(Event event)
{
    const QStringList messages {
        tr("Probe skipped: check Android lockdown and VPN routes"),
        tr("Tunnel TLS check passed"),
        tr("Both tunnel checks failed"),
        tr("Tunnel recovery requested"),
        tr("Network detected or changed"),
        tr("Profile requested a connection"),
        tr("Profile requested disconnection"),
        tr("Profile skipped: VPN already active or changing state"),
        tr("VPN connected"),
        tr("VPN disconnected"),
        tr("VPN connection failed"),
        tr("Subnet subscription saved"),
        tr("Subnet update failed or requires review"),
        tr("Subnet list awaiting confirmation"),
        tr("Manual VPN control"),
        tr("VPN reconnecting")
    };
    m_entries.prepend(QDateTime::currentDateTime().toString("dd.MM HH:mm:ss · ") + messages.at(event));
    if (m_entries.size() > 100) {
        m_entries.removeLast();
    }
    emit changed();
}

void AutoEventLog::clear()
{
    m_entries.clear();
    emit changed();
}
