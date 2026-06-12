import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.quickcharts as Charts
import io.github.marvi.tempus

Kirigami.ScrollablePage {
    title: "Reports"

    ListView {
        id: list
        model: ReportModel
        spacing: Kirigami.Units.smallSpacing

        header: ColumnLayout {
            width: list.width
            spacing: Kirigami.Units.largeSpacing

            RowLayout {
                spacing: Kirigami.Units.largeSpacing
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: Kirigami.Units.largeSpacing

                QQC2.ComboBox {
                    model: ["Today", "Last 7 days", "Last 30 days"]
                    currentIndex: ReportModel.rangeMode
                    onActivated: (index) => ReportModel.rangeMode = index
                }
                QQC2.Switch {
                    text: "Group by category"
                    checked: ReportModel.byCategory
                    onToggled: ReportModel.byCategory = checked
                }
            }

            Item {
                Layout.fillWidth: true
                implicitHeight: 280

                Charts.PieChart {
                    anchors.centerIn: parent
                    width: 240
                    height: 240
                    thickness: 36
                    valueSources: Charts.ModelSource {
                        roleName: "seconds"
                        model: ReportModel
                    }
                    colorSource: Charts.ModelSource {
                        roleName: "color"
                        model: ReportModel
                    }
                    nameSource: Charts.ModelSource {
                        roleName: "name"
                        model: ReportModel
                    }
                }

                ColumnLayout {
                    anchors.centerIn: parent
                    spacing: 0

                    Kirigami.Heading {
                        text: ReportModel.totalText
                        level: 1
                        Layout.alignment: Qt.AlignHCenter
                    }
                    QQC2.Label {
                        text: "total"
                        opacity: 0.6
                        Layout.alignment: Qt.AlignHCenter
                    }
                }
            }

            Kirigami.Heading {
                level: 2
                text: ReportModel.byCategory ? "By category" : "By application"
                Layout.leftMargin: Kirigami.Units.largeSpacing
                Layout.bottomMargin: Kirigami.Units.smallSpacing
            }
        }

        delegate: QQC2.ItemDelegate {
            width: list.width
            hoverEnabled: !ReportModel.byCategory
            onClicked: {
                if (!ReportModel.byCategory) {
                    applicationWindow().openCategoryDialog(model.appId, model.name, model.category)
                }
            }

            contentItem: RowLayout {
                spacing: Kirigami.Units.largeSpacing

                Rectangle {
                    width: Kirigami.Units.gridUnit * 0.7
                    height: width
                    radius: width / 2
                    color: model.color
                }

                Kirigami.Icon {
                    source: ReportModel.byCategory ? "view-categories" : model.appId
                    fallback: "application-x-executable"
                    Layout.preferredWidth: Kirigami.Units.iconSizes.medium
                    Layout.preferredHeight: Kirigami.Units.iconSizes.medium
                }

                QQC2.Label {
                    text: model.name
                    font.bold: true
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
                QQC2.Label {
                    text: Math.round(model.percent * 100) + "%"
                    opacity: 0.6
                }
                QQC2.Label {
                    text: model.duration
                }
            }
        }

        Kirigami.PlaceholderMessage {
            anchors.centerIn: parent
            width: parent.width - Kirigami.Units.gridUnit * 4
            visible: list.count === 0
            icon.name: "office-chart-pie"
            text: "Nothing tracked in this period"
        }
    }
}
