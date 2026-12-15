import QtQuick
import QtQuick.Layouts

import Style 1.0

import "../Config"
import "../Controls2"
import "../Controls2/TextTypes"

ColumnLayout {
    id: root

    readonly property var controller: IpSplitTunnelingController
    required property int index
    readonly property var stateInfo: controller.subscriptions[index]
    visible: stateInfo.visible
    readonly property bool subscribed: stateInfo.url !== ""
    readonly property bool reviewing: stateInfo.preview !== ""
    property bool expanded: false
    required property string modeName

    spacing: 0

    Connections {
        target: root.controller

        function onRouteModeChanged() {
            source.textField.text = root.stateInfo.url
            root.expanded = false
        }
    }

    ListItemType {
        Layout.fillWidth: true
        text: root.subscribed ? root.stateInfo.url.split("/")[2] : qsTr("Subnet subscription")
        subtitle: {
            if (root.stateInfo.busy) return qsTr("Checking for updates…")
            if (root.stateInfo.error) return root.stateInfo.error
            if (root.reviewing) return qsTr("Review changes")
            if (root.subscribed && !root.stateInfo.enabled) return qsTr("Disabled")
            if (!root.subscribed) return qsTr("Add an Amnezia JSON list by URL")
            return qsTr("%1 rules · %2").arg(root.stateInfo.count)
                                       .arg(root.stateInfo.automatic ? qsTr("Daily") : qsTr("Manual"))
        }
        subtitleColor: root.stateInfo.error ? AmneziaStyle.color.statusDestructive : AmneziaStyle.color.textTertiary
        trailingIconSource: root.expanded ? "qrc:/images/controls/chevron-up.svg" : "qrc:/images/controls/chevron-down.svg"
        onClicked: root.expanded = !root.expanded
    }

    ColumnLayout {
        Layout.fillWidth: true
        Layout.topMargin: 12
        Layout.bottomMargin: 16
        spacing: 12
        visible: root.expanded

        ButtonType {
            Layout.fillWidth: true
            visible: !root.subscribed && !root.reviewing
            enabled: !root.stateInfo.busy
            variant: ButtonType.Text
            text: qsTr("Russian services · Lite (lib4u)")
            onClicked: root.controller.refreshSubscription(root.index, "https://github.com/lib4u/amnezia-tunneling-ru/releases/download/latest/amnezia-ip-lite.json")
        }

        TextFieldType {
            id: source
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            Layout.preferredWidth: 0
            visible: !root.subscribed && !root.reviewing
            enabled: !root.stateInfo.busy
            headerText: qsTr("List URL")
            placeholderText: "https://…/list.json"
            textField.inputMethodHints: Qt.ImhUrlCharactersOnly | Qt.ImhNoPredictiveText
            clearable: true
        }

        SmallTextType {
            Layout.fillWidth: true
            Layout.preferredWidth: 0
            visible: root.subscribed || root.reviewing
            text: root.reviewing ? root.stateInfo.preview : root.stateInfo.url
            textFormat: Text.PlainText
            wrapMode: Text.WrapAnywhere
            color: AmneziaStyle.color.textPrimary
        }

        BodyTextType {
            Layout.fillWidth: true
            visible: root.reviewing
            text: qsTr("%1 · %2 rules (+%3 / −%4)").arg(root.modeName).arg(root.stateInfo.count)
                                                     .arg(root.stateInfo.added).arg(root.stateInfo.removed)
        }

        SmallTextType {
            Layout.fillWidth: true
            visible: root.subscribed && !root.reviewing
            text: qsTr("Last checked %1").arg(Qt.formatDateTime(root.stateInfo.checked, "dd.MM.yyyy HH:mm"))
        }

        SmallTextType {
            Layout.fillWidth: true
            text: root.reviewing
                  ? qsTr("Check the routing direction. Lists may include foreign networks and shared services. The publisher can change which addresses use the VPN.")
                  : qsTr("IPv4 addresses and subnets apply on the next connection. Your own rules stay separate.")
        }

        SmallTextType {
            Layout.fillWidth: true
            visible: root.reviewing && Qt.platform.os === "android"
            color: AmneziaStyle.color.statusDestructive
            text: qsTr("Large lists can cause VPN and system failures on Android.")
        }

        SwitchType {
            Layout.fillWidth: true
            visible: root.subscribed && !root.reviewing
            enabled: !root.stateInfo.busy
            text: qsTr("Use this list")
            checked: root.stateInfo.enabled
            onToggled: root.controller.setSubscriptionEnabled(root.index, checked)
        }

        SwitchType {
            Layout.fillWidth: true
            visible: root.subscribed && !root.reviewing
            enabled: root.stateInfo.enabled && !root.stateInfo.busy
            text: qsTr("Update daily")
            descriptionText: qsTr("While the app is running and this mode is enabled")
            checked: root.stateInfo.automatic
            onToggled: root.controller.setSubscriptionAutomatic(root.index, checked)
        }

        ButtonType {
            Layout.fillWidth: true
            enabled: !root.stateInfo.busy && (root.reviewing || root.subscribed || source.textField.text.trim() !== "")
            loading: root.stateInfo.busy
            text: root.reviewing ? qsTr("Apply list") : root.subscribed ? qsTr("Refresh now") : qsTr("Preview list")
            onClicked: {
                source.textField.focus = false
                if (root.reviewing) {
                    root.controller.confirmSubscription(root.index)
                    source.textField.clear()
                } else {
                    root.controller.refreshSubscription(root.index, root.subscribed ? root.stateInfo.url : source.textField.text)
                }
            }
        }

        ButtonType {
            Layout.fillWidth: true
            visible: root.reviewing || root.subscribed
            variant: ButtonType.Text
            destructive: !root.reviewing
            text: root.reviewing ? qsTr("Cancel") : qsTr("Unsubscribe")
            onClicked: {
                if (root.reviewing) {
                    root.controller.discardSubscription(root.index)
                    return
                }
                Dialogs.askQuestion(qsTr("Unsubscribe?"), qsTr("Your own rules will be kept."),
                                    qsTr("Unsubscribe"), qsTr("Cancel"), function() {
                    root.controller.unsubscribe(root.index)
                    source.textField.clear()
                }, function() {})
            }
        }
    }
}
