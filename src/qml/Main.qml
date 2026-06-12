import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import io.github.marvi.tempus

Kirigami.ApplicationWindow {
    id: root

    title: "Tempus"
    width: 820
    height: 620

    globalDrawer: Kirigami.GlobalDrawer {
        actions: [
            Kirigami.Action {
                text: "Today"
                icon.name: "view-calendar-day"
                onTriggered: root.pageStack.replace(todayPage)
            },
            Kirigami.Action {
                text: "Reports"
                icon.name: "office-chart-pie"
                onTriggered: root.pageStack.replace(reportsPage)
            },
            Kirigami.Action {
                text: "Settings"
                icon.name: "settings-configure"
                onTriggered: settingsDialog.open()
            }
        ]
    }

    pageStack.initialPage: todayPage

    Component {
        id: todayPage
        TodayPage {}
    }
    Component {
        id: reportsPage
        ReportsPage {}
    }

    Kirigami.Dialog {
        id: settingsDialog
        title: "Settings"
        standardButtons: Kirigami.Dialog.Close
        padding: Kirigami.Units.largeSpacing

        RowLayout {
            spacing: Kirigami.Units.largeSpacing
            QQC2.Label {
                text: "Consider me idle after"
            }
            QQC2.SpinBox {
                from: 1
                to: 120
                value: Engine.idleMinutes
                onValueModified: Engine.idleMinutes = value
            }
            QQC2.Label {
                text: "minutes"
            }
        }
    }

    // Close to tray; quit from the tray menu.
    onClosing: (close) => {
        close.accepted = false
        root.hide()
    }
}
