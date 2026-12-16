import QtQuick
import QtQuick.Layouts

import "../Controls2"
import "../Controls2/TextTypes"

ColumnLayout {
    id: root

    readonly property var profiles: Qt.platform.os === "android" ? NetworkProfiles : null
    readonly property var keys: ["mobile", "wifi", "current"]
    readonly property string profile: keys[selector.currentIndex]
    readonly property string status: profiles ? profiles.networkStatus : ""
    readonly property bool known: profiles && profiles.wifiName !== ""

    visible: profiles !== null
    spacing: 12

    SwitchType {
        Layout.fillWidth: true
        text: qsTr("Network profiles")
        descriptionText: qsTr("Apply once when the app detects a network in the foreground. Manual changes last until the network changes.")
        checked: root.profiles ? root.profiles.enabled : false
        onToggled: root.profiles.enabled = checked
    }

    ColumnLayout {
        Layout.fillWidth: true
        visible: root.profiles && root.profiles.enabled
        spacing: 8

        SegmentedControlType {
            id: selector
            Layout.fillWidth: true
            model: [qsTr("Mobile"), qsTr("Wi-Fi"), qsTr("Current")]
        }

        SmallTextType {
            Layout.fillWidth: true
            textFormat: Text.PlainText
            text: {
                if (root.profile === "mobile") return qsTr("Mobile data")
                if (root.profile === "wifi") return qsTr("Default for Wi-Fi, including hidden network names")
                if (root.known) return qsTr("Wi-Fi: %1. Network names can be imitated.").arg(root.profiles.wifiName)
                if (root.status === "mobile") return qsTr("Mobile data is active. Connect to Wi-Fi to see its name.")
                if (root.status === "permission") return qsTr("Allow precise location to read the connected Wi-Fi name.")
                if (root.status === "denied") return qsTr("Precise location is unavailable. Check the app permissions.")
                if (root.status === "location") return qsTr("Wi-Fi is connected. Turn on Android location services to see its name.")
                if (root.status === "hidden") return qsTr("Android has not provided the Wi-Fi name. The default Wi-Fi rule applies.")
                if (root.status === "offline") return qsTr("No active network.")
                if (root.status === "ambiguous") return qsTr("Cannot identify the active network. No profile applied.")
                if (root.status === "unvalidated") return qsTr("Waiting for Android to confirm internet access.")
                return qsTr("Checking the current network…")
            }
        }

        ButtonType {
            Layout.fillWidth: true
            visible: root.profile === "current" && ["permission", "denied", "location", "mobile", "offline", "hidden"].includes(root.status)
            variant: ButtonType.Text
            text: {
                if (root.status === "permission") return qsTr("Allow reading Wi-Fi name")
                if (root.status === "denied") return qsTr("Open app settings")
                if (root.status === "location") return qsTr("Open location settings")
                return qsTr("Open Wi-Fi settings")
            }
            onClicked: {
                if (["mobile", "offline", "hidden"].includes(root.status)) root.profiles.openWifiSettings()
                else root.profiles.requestWifiPermission()
            }
        }

        Repeater {
            model: [qsTr("Use Wi-Fi default"), qsTr("Keep manual control"), qsTr("Connect VPN"),
                    qsTr("Disconnect VPN"), qsTr("VPN only for listed addresses"), qsTr("VPN except for listed addresses")]

            RadioItemType {
                required property int index
                required property string modelData
                readonly property int ruleId: index - 1
                Layout.fillWidth: true
                visible: (root.profile !== "current" || root.known)
                         && (ruleId !== -1 || root.profile === "current")
                         && (root.profile !== "wifi" || (ruleId !== 2 && ruleId !== 4))
                checked: root.profiles && root.profiles.actions[root.profile] === ruleId
                text: modelData
                onClicked: root.profiles.setAction(root.profile, ruleId)
            }
        }

        SmallTextType {
            Layout.fillWidth: true
            text: qsTr("Changes apply on the next network transition or app restart. Routing actions start a disconnected VPN with the matching split list. They do not restart an active tunnel.")
        }
    }
}
