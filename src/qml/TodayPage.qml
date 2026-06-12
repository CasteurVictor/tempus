import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import io.github.marvi.tempus

Kirigami.ScrollablePage {
    title: "Today"

    ListView {
        id: list
        model: TodayModel
        spacing: Kirigami.Units.smallSpacing

        header: ColumnLayout {
            width: list.width
            spacing: Kirigami.Units.largeSpacing

            Kirigami.AbstractCard {
                Layout.fillWidth: true
                Layout.margins: Kirigami.Units.largeSpacing

                contentItem: RowLayout {
                    spacing: Kirigami.Units.largeSpacing

                    Kirigami.Icon {
                        source: !Engine.trackingEnabled ? "media-playback-pause"
                              : Engine.idle ? "user-away"
                              : "media-record"
                        Layout.preferredWidth: Kirigami.Units.iconSizes.large
                        Layout.preferredHeight: Kirigami.Units.iconSizes.large
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: Kirigami.Units.smallSpacing

                        Kirigami.Heading {
                            level: 3
                            text: !Engine.trackingEnabled ? "Tracking paused"
                                : Engine.idle ? "Idle"
                                : (Engine.currentApp || "Nothing active")
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                        QQC2.Label {
                            text: Engine.currentTitle
                            visible: Engine.trackingEnabled && !Engine.idle && Engine.currentTitle.length > 0
                            opacity: 0.7
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                        QQC2.Label {
                            text: Engine.todayText + " tracked today"
                        }
                    }

                    QQC2.Switch {
                        text: "Tracking"
                        checked: Engine.trackingEnabled
                        onToggled: Engine.trackingEnabled = checked
                    }
                }
            }

            Kirigami.Heading {
                level: 2
                text: "Today's activity"
                Layout.leftMargin: Kirigami.Units.largeSpacing
                Layout.bottomMargin: Kirigami.Units.smallSpacing
            }
        }

        delegate: QQC2.ItemDelegate {
            width: list.width
            onClicked: applicationWindow().openCategoryDialog(model.appId, model.name, model.category)

            QQC2.ToolTip.text: "Click to assign a category"
            QQC2.ToolTip.visible: hovered
            QQC2.ToolTip.delay: 800

            contentItem: RowLayout {
                spacing: Kirigami.Units.largeSpacing

                Kirigami.Icon {
                    source: model.appId
                    fallback: "application-x-executable"
                    Layout.preferredWidth: Kirigami.Units.iconSizes.medium
                    Layout.preferredHeight: Kirigami.Units.iconSizes.medium
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: Kirigami.Units.smallSpacing

                    RowLayout {
                        QQC2.Label {
                            text: model.name
                            font.bold: true
                            elide: Text.ElideRight
                        }
                        QQC2.Label {
                            text: model.category
                            visible: model.category.length > 0
                            opacity: 0.6
                            Layout.fillWidth: true
                        }
                        Item {
                            visible: model.category.length === 0
                            Layout.fillWidth: true
                        }
                        QQC2.Label {
                            text: model.duration
                            opacity: 0.8
                        }
                    }
                    QQC2.ProgressBar {
                        from: 0
                        to: 1
                        value: model.percent
                        Layout.fillWidth: true
                    }
                }
            }
        }

        Kirigami.PlaceholderMessage {
            anchors.centerIn: parent
            width: parent.width - Kirigami.Units.gridUnit * 4
            visible: list.count === 0
            icon.name: "chronometer"
            text: "No activity tracked yet today"
            explanation: "Switch to another window and time will start accumulating here."
        }
    }
}
