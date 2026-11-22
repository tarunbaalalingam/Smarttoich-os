import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window

    visible: true
    width: 1280
    height: 800
    minimumWidth: 800
    minimumHeight: 480
    title: qsTr("SmartTouch OS")
    color: "#101820"

    property string statusMessage: qsTr("Desktop foundation ready")

    header: Rectangle {
        color: "#172631"
        height: 84

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 28
            anchors.rightMargin: 28
            spacing: 18

            ColumnLayout {
                spacing: 2

                Label {
                    text: qsTr("SmartTouch")
                    color: "#f3f6f8"
                    font.pixelSize: 28
                    font.bold: true
                }

                Label {
                    text: qsTr("CLASSROOM DESKTOP")
                    color: "#9fb4c2"
                    font.pixelSize: 12
                    font.letterSpacing: 1.5
                }
            }

            Item {
                Layout.fillWidth: true
            }

            Label {
                text: qsTr("Local mode")
                color: "#c5d3db"
                font.pixelSize: 16
                padding: 12
                background: Rectangle {
                    radius: 18
                    color: "#243b47"
                }
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 14

        RowLayout {
            Layout.fillWidth: true

            Label {
                text: qsTr("Your classroom")
                color: "#f3f6f8"
                font.pixelSize: 26
                font.bold: true
            }

            Item {
                Layout.fillWidth: true
            }

            Label {
                text: qsTr("Modules")
                color: "#9fb4c2"
                font.pixelSize: 16
            }
        }

        Label {
            text: qsTr("Choose a workspace. Planned modules are shown so the project layout is clear.")
            color: "#aebdc6"
            font.pixelSize: 16
            wrapMode: Text.Wrap
            Layout.fillWidth: true
        }

        GridView {
            id: moduleGrid

            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: moduleCatalog
            cellWidth: width >= 1100 ? width / 4 : (width >= 760 ? width / 3 : width / 2)
            cellHeight: 156
            boundsBehavior: Flickable.StopAtBounds

            ScrollBar.vertical: ScrollBar {
                policy: ScrollBar.AsNeeded
            }

            delegate: Button {
                id: moduleButton

                required property var modelData

                width: moduleGrid.cellWidth - 12
                height: moduleGrid.cellHeight - 12
                hoverEnabled: true
                onClicked: {
                    if (modelData.available) {
                        window.statusMessage = qsTr("The desktop shell is running.")
                    } else {
                        window.statusMessage = modelData.name + qsTr(" is planned and is not available in this build.")
                    }
                }

                background: Rectangle {
                    radius: 16
                    color: moduleButton.down
                           ? "#35546a"
                           : (moduleButton.hovered ? "#294357" : "#1b2a35")
                    border.color: modelData.available ? "#4f9a91" : "#31434f"
                    border.width: modelData.available ? 2 : 1
                }

                contentItem: ColumnLayout {
                    spacing: 8

                    Label {
                        text: modelData.name
                        color: "#f3f6f8"
                        font.pixelSize: 18
                        font.bold: true
                        wrapMode: Text.Wrap
                        maximumLineCount: 2
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }

                    Label {
                        text: modelData.description
                        color: "#b3c2ca"
                        font.pixelSize: 14
                        wrapMode: Text.Wrap
                        maximumLineCount: 2
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }

                    Label {
                        text: modelData.available ? qsTr("Foundation") : qsTr("Planned")
                        color: modelData.available ? "#7cd0bd" : "#9baab3"
                        font.pixelSize: 12
                        font.bold: true
                    }
                }

                Accessible.name: modelData.name
                Accessible.description: modelData.description
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 48
            radius: 12
            color: "#172631"

            Label {
                id: statusLabel

                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 16
                verticalAlignment: Text.AlignVCenter
                text: window.statusMessage
                color: "#bdcbd2"
                font.pixelSize: 14
                elide: Text.ElideRight
            }

            Connections {
                target: window
                function onStatusMessageChanged() {
                    statusLabel.text = window.statusMessage
                }
            }
        }
    }
}
