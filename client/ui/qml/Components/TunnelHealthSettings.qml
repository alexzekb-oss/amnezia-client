import QtQuick
import QtQuick.Layouts

import "../Controls2"
import "../Controls2/TextTypes"

ColumnLayout {
    id: root

    readonly property var events: Qt.platform.os === "android" ? AutoEvents : null
    property bool expanded: false

    visible: events !== null
    spacing: 12

    SwitchType {
        Layout.fillWidth: true
        text: qsTr("Check and recover VPN")
        descriptionText: qsTr("From the next connection, check TLS on 1.1.1.1 and, if needed, 8.8.8.8. Retry after three failures, at most twice per session.")
        checked: root.events ? root.events.recoveryEnabled : false
        onToggled: root.events.recoveryEnabled = checked
    }

    SmallTextType {
        Layout.fillWidth: true
        text: qsTr("Requires Android 11+, full-tunnel AmneziaWG or WireGuard and Android’s Block connections without VPN. This system setting affects all apps.")
    }

    ListItemType {
        Layout.fillWidth: true
        text: qsTr("Event log")
        subtitle: qsTr("Last 100 events in memory while the app runs")
        trailingIconSource: root.expanded ? "qrc:/images/controls/chevron-up.svg" : "qrc:/images/controls/chevron-down.svg"
        onClicked: root.expanded = !root.expanded
    }

    SmallTextType {
        Layout.fillWidth: true
        visible: root.expanded
        textFormat: Text.PlainText
        text: root.events && root.events.entries.length ? root.events.entries.join("\n") : qsTr("No events yet")
    }

    ButtonType {
        Layout.fillWidth: true
        visible: root.expanded && root.events && root.events.entries.length > 0
        text: qsTr("Clear event log")
        variant: ButtonType.Text
        onClicked: root.events.clear()
    }
}
