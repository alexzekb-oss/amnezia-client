#ifndef IPSPLITTUNNELINGUICONTROLLER_H
#define IPSPLITTUNNELINGUICONTROLLER_H

#include <QObject>

#include "core/controllers/ipSplitTunnelingController.h"
#include "ui/models/ipSplitTunnelingModel.h"

class SiteListSubscriptionController;

class IpSplitTunnelingUiController : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QVariantList subscriptions READ subscriptions NOTIFY subscriptionChanged)
    Q_PROPERTY(int routeMode READ getRouteMode WRITE setRouteMode NOTIFY routeModeChanged)
    Q_PROPERTY(bool isSplitTunnelingEnabled READ isSplitTunnelingEnabled NOTIFY isSplitTunnelingEnabledChanged)

public:
    explicit IpSplitTunnelingUiController(IpSplitTunnelingController *ipSplitTunnelingController,
                                          IpSplitTunnelingModel *ipSplitTunnelingModel,
                                          const QList<SiteListSubscriptionController *> &subscriptions, QObject *parent = nullptr);

    QVariantList subscriptions() const;

public slots:
    void refreshSubscription(int index, const QString &url);
    void confirmSubscription(int index);
    void discardSubscription(int index);
    void unsubscribe(int index);
    void setSubscriptionEnabled(int index, bool enabled);
    void setSubscriptionAutomatic(int index, bool enabled);

    void addSite(QString hostname);
    void removeSite(int index);
    void removeSites();
    void importSites(const QString &fileName, bool replaceExisting);
    void exportSites(const QString &fileName);
    void toggleSplitTunneling(bool enabled);
    void setRouteMode(int routeMode);

    int getRouteMode() const;
    bool isSplitTunnelingEnabled() const;

    void updateModel();

signals:
    void subscriptionChanged();
    void routeModeChanged();
    void isSplitTunnelingEnabledChanged();
    void errorOccurred(const QString &errorMessage);
    void finished(const QString &message);
    void saveFile(const QString &fileName, const QString &data);

private:
    const QList<SiteListSubscriptionController *> m_subscriptions;
    IpSplitTunnelingController* m_ipSplitTunnelingController;
    IpSplitTunnelingModel* m_ipSplitTunnelingModel;
};

#endif // IPSPLITTUNNELINGUICONTROLLER_H
