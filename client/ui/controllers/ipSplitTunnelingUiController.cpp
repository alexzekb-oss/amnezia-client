#include "ipSplitTunnelingUiController.h"

#include <QDebug>

#include "core/controllers/siteListSubscriptionController.h"
#include "core/utils/commonStructs.h"
#include "core/utils/errorCodes.h"
#include "core/utils/routeModes.h"
#include "systemController.h"

IpSplitTunnelingUiController::IpSplitTunnelingUiController(IpSplitTunnelingController *ipSplitTunnelingController,
                                                           IpSplitTunnelingModel *ipSplitTunnelingModel,
                                                           const QList<SiteListSubscriptionController *> &subscriptions, QObject *parent)
    : QObject(parent),
      m_subscriptions(subscriptions),
      m_ipSplitTunnelingController(ipSplitTunnelingController),
      m_ipSplitTunnelingModel(ipSplitTunnelingModel)
{
    for (auto *subscription : m_subscriptions) {
        connect(subscription, &SiteListSubscriptionController::changed, this, &IpSplitTunnelingUiController::subscriptionChanged);
    }
    m_ipSplitTunnelingModel->updateModel(m_ipSplitTunnelingController->getCurrentSites());
}

void IpSplitTunnelingUiController::addSite(QString hostname)
{
    if (m_ipSplitTunnelingController->addSite(hostname)) {
        emit finished(tr("New site added: %1").arg(hostname));
    }
}

void IpSplitTunnelingUiController::removeSite(int index)
{
    auto modelIndex = m_ipSplitTunnelingModel->index(index);
    auto hostname = m_ipSplitTunnelingModel->data(modelIndex, IpSplitTunnelingModel::Roles::UrlRole).toString();
    if (m_ipSplitTunnelingController->removeSite(hostname)) {
        emit finished(tr("Site removed: %1").arg(hostname));
    }
}

void IpSplitTunnelingUiController::removeSites()
{
    m_ipSplitTunnelingController->removeSites();
    emit finished(tr("Site list cleared!"));
}

void IpSplitTunnelingUiController::importSites(const QString &fileName, bool replaceExisting)
{
    QByteArray jsonData;
    if (!SystemController::readFile(fileName, jsonData)) {
        emit errorOccurred(tr("Can't open file: %1").arg(fileName));
        return;
    }

    QString errorMessage;
    if (m_ipSplitTunnelingController->importSitesFromJson(jsonData, replaceExisting, errorMessage)) {
        emit finished(tr("Import completed"));
    } else {
        emit errorOccurred(errorMessage);
    }
}

void IpSplitTunnelingUiController::exportSites(const QString &fileName)
{
    QByteArray jsonData = m_ipSplitTunnelingController->exportSitesToJson();
    if (!SystemController::saveFile(fileName, jsonData)) {
        qInfo() << "IpSplitTunnelingUiController::exportSites: save or share was cancelled or failed";
        return;
    }
    emit finished(tr("Export completed"));
}

void IpSplitTunnelingUiController::toggleSplitTunneling(bool enabled)
{
    m_ipSplitTunnelingController->toggleSplitTunneling(enabled);
    emit isSplitTunnelingEnabledChanged();
}

void IpSplitTunnelingUiController::setRouteMode(int routeMode)
{
    m_ipSplitTunnelingController->setRouteMode(static_cast<amnezia::RouteMode>(routeMode));
    emit routeModeChanged();
}

int IpSplitTunnelingUiController::getRouteMode() const
{
    return static_cast<int>(m_ipSplitTunnelingController->getRouteMode());
}

bool IpSplitTunnelingUiController::isSplitTunnelingEnabled() const
{
    return m_ipSplitTunnelingController->isSplitTunnelingEnabled();
}

void IpSplitTunnelingUiController::updateModel()
{
    m_ipSplitTunnelingModel->updateModel(m_ipSplitTunnelingController->getCurrentSites());
}

QVariantList IpSplitTunnelingUiController::subscriptions() const
{
    QVariantList states;
    bool showNew = true;
    for (auto *subscription : m_subscriptions) {
        auto state = subscription->status();
        const bool empty = state.value("url").toString().isEmpty();
        state.insert("visible", !empty || showNew);
        if (empty) {
            showNew = false;
        }
        states.append(state);
    }
    return states;
}

void IpSplitTunnelingUiController::refreshSubscription(int index, const QString &url)
{
    if (auto *subscription = m_subscriptions.value(index)) {
        subscription->refresh(url);
    }
}

void IpSplitTunnelingUiController::confirmSubscription(int index)
{
    if (auto *subscription = m_subscriptions.value(index)) {
        subscription->confirm();
    }
}

void IpSplitTunnelingUiController::discardSubscription(int index)
{
    if (auto *subscription = m_subscriptions.value(index)) {
        subscription->discard();
    }
}

void IpSplitTunnelingUiController::unsubscribe(int index)
{
    if (auto *subscription = m_subscriptions.value(index)) {
        subscription->unsubscribe();
    }
}

void IpSplitTunnelingUiController::setSubscriptionAutomatic(int index, bool enabled)
{
    if (auto *subscription = m_subscriptions.value(index)) {
        subscription->setAutomatic(enabled);
    }
}

void IpSplitTunnelingUiController::setSubscriptionEnabled(int index, bool enabled)
{
    if (auto *subscription = m_subscriptions.value(index)) {
        subscription->setEnabled(enabled);
    }
}
