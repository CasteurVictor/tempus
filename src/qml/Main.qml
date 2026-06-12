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
    visible: !Engine.startHidden

    function openCategoryDialog(appId, name, category) {
        categoryDialog.appId = appId
        categoryDialog.appName = name
        categoryCombo.editText = category
        categoryDialog.open()
    }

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

        ColumnLayout {
            spacing: Kirigami.Units.largeSpacing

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

            QQC2.Switch {
                text: "Start tracking on login"
                checked: Engine.autostart
                onToggled: Engine.autostart = checked
            }
        }
    }

    Kirigami.Dialog {
        id: categoryDialog

        property string appId
        property string appName

        title: "Category for " + appName
        standardButtons: Kirigami.Dialog.Ok | Kirigami.Dialog.Cancel
        padding: Kirigami.Units.largeSpacing
        preferredWidth: Kirigami.Units.gridUnit * 18
        onAccepted: Engine.setCategory(appId, categoryCombo.editText)

        ColumnLayout {
            spacing: Kirigami.Units.largeSpacing

            QQC2.Label {
                text: "Pick an existing category or type a new one:"
                wrapMode: Text.Wrap
                Layout.fillWidth: true
            }
            QQC2.ComboBox {
                id: categoryCombo
                editable: true
                model: Engine.categories
                Layout.fillWidth: true
            }
            QQC2.Label {
                text: "Leave empty to remove the category."
                opacity: 0.6
                font: Kirigami.Theme.smallFont
            }
        }
    }

    // Close to tray; quit from the tray menu.
    onClosing: (close) => {
        close.accepted = false
        root.hide()
    }
}
