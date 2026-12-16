#pragma once

#include <QObject>
#include <QTimer>
#include <QVariantMap>

class SecureAppSettingsRepository;
class SecureQSettings;

class NetworkProfileController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY changed)
    Q_PROPERTY(QString networkStatus READ networkStatus NOTIFY changed)
    Q_PROPERTY(QString wifiName READ wifiName NOTIFY changed)
    Q_PROPERTY(QVariantMap actions READ actions NOTIFY changed)

public:
    enum Action { Manual, Connect, Disconnect, ForwardListed, ExcludeListed };
    Q_ENUM(Action)

    NetworkProfileController(SecureQSettings *storage, SecureAppSettingsRepository *settings, QObject *parent);
    bool enabled() const;
    void setEnabled(bool enabled);
    QString wifiName() const;
    QString networkStatus() const;
    void updateReading(const QString &reading);
    QVariantMap actions() const;
    void observe(const QString &network);
    void manualOverride();

public slots:
    void setAction(const QString &profile, int action);
    void requestWifiPermission();
    void openWifiSettings();

signals:
    void changed();
    void networkChanged();
    void actionRequested(Action action);

private:
    QString wifiKey() const;
    void updateMonitoring();

    SecureQSettings *m_storage;
    QTimer m_timer;
    QString m_status;
    QString m_candidate;
    QString m_network;
    bool m_manual = false;
};
