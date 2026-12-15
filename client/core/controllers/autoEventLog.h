#pragma once

#include <QObject>
#include <QStringList>

class AutoEventLog : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QStringList entries READ entries NOTIFY changed)
    Q_PROPERTY(bool recoveryEnabled READ recoveryEnabled WRITE setRecoveryEnabled NOTIFY recoveryChanged)

public:
    enum Event {
        ProbeUnavailable, ProbeSucceeded, ProbeFailed, RecoveryStarted, NetworkChanged, ProfileConnect,
        ProfileDisconnect, ProfileSkipped, Connected, Disconnected, Error, SubscriptionSaved, SubscriptionFailed,
        SubscriptionReview, ManualControl, Reconnecting
    };

    using QObject::QObject;
    QStringList entries() const;
    bool recoveryEnabled() const;
    void setRecoveryEnabled(bool enabled);
    void record(Event event);
    void healthResult(int result);

public slots:
    void clear();

signals:
    void changed();
    void recoveryChanged();

private:
    QStringList m_entries;
};
