import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Pdf
import QtQuick.Dialogs
import QtMultimedia

ApplicationWindow {
    id: window

    visible: true
    visibility: settingsStore.fullScreen ? Window.FullScreen : Window.Windowed
    width: 1280
    height: 800
    minimumWidth: 800
    minimumHeight: 480
    title: qsTr("SmartTouch OS")
    color: accessibilityStore.highContrast ? "#000000" : "#101820"

    property string statusMessage: qsTr("Desktop foundation ready")

    header: Rectangle {
        color: accessibilityStore.highContrast ? "#000000" : "#172631"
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
                    font.pixelSize: 28 * accessibilityStore.textScale
                    font.bold: true
                }

                Label {
                    text: qsTr("CLASSROOM DESKTOP")
                    color: "#9fb4c2"
                    font.pixelSize: 12 * accessibilityStore.textScale
                    font.letterSpacing: 1.5
                }
            }

            Item {
                Layout.fillWidth: true
            }

            Label {
                text: cloudBridgeStore.configured ? qsTr("Cloud relay configured") : qsTr("Offline mode")
                color: "#c5d3db"
                font.pixelSize: 16 * accessibilityStore.textScale
                padding: 12
                background: Rectangle {
                    radius: 18
                    color: "#243b47"
                }
            }
        }
    }

    footer: Rectangle {
        height: 48
        color: "#172631"

        Label {
            anchors.fill: parent
            anchors.leftMargin: 18
            anchors.rightMargin: 18
            verticalAlignment: Text.AlignVCenter
            text: window.statusMessage
            color: "#bdcbd2"
            font.pixelSize: 14 * accessibilityStore.textScale
            elide: Text.ElideRight
        }
    }

    StackView {
        id: pageStack
        anchors.fill: parent
        initialItem: firstBootStore.completed ? homePage : firstBootPage
    }

    Component {
        id: homePage

        Item {
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 24
                spacing: 14

                RowLayout {
                    Layout.fillWidth: true

                    Label {
                        text: qsTr("Your classroom")
                        color: "#f3f6f8"
                        font.pixelSize: 26 * accessibilityStore.textScale
                        font.bold: true
                    }

                    Item {
                        Layout.fillWidth: true
                    }

                    Label {
                        text: qsTr("Modules")
                        color: "#9fb4c2"
                        font.pixelSize: 16 * accessibilityStore.textScale
                    }
                }

                Label {
                    text: qsTr("Choose a workspace. Planned modules are marked clearly.")
                    color: "#aebdc6"
                    font.pixelSize: 16 * accessibilityStore.textScale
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
                            if (modelData.id === "backup-recovery" && modelData.available) {
                                pageStack.push(backupPage)
                            } else if (modelData.id === "originality-lab" && modelData.available) {
                                pageStack.push(originalityPage)
                                originalityStore.load(lessonStore.lessons.length > 0 ? lessonStore.lessons[0].id : "")
                            } else if (modelData.id === "security" && modelData.available) {
                                pageStack.push(securityPage)
                                securityStore.refresh()
                            } else if (modelData.id === "accessibility" && modelData.available) {
                                pageStack.push(accessibilityPage)
                            } else if (modelData.id === "first-boot" && modelData.available) {
                                pageStack.push(firstBootPage)
                            } else if (modelData.id === "board" && modelData.available) {
                                pageStack.push(boardPage)
                                window.statusMessage = qsTr("SmartTouch Board opened")
                            } else if (modelData.id === "lesson-space" && modelData.available) {
                                pageStack.push(lessonSpacePage)
                                lessonStore.refresh()
                                window.statusMessage = qsTr("SmartTouch LessonSpace opened")
                            } else if (modelData.id === "lesson-memory" && modelData.available) {
                                pageStack.push(memoryPage)
                                window.statusMessage = qsTr("SmartTouch Lesson Memory opened")
                            } else if (modelData.id === "continuity" && modelData.available) {
                                pageStack.push(continuityPage)
                                continuityStore.refresh()
                                window.statusMessage = qsTr("SmartTouch Continuity opened")
                            } else if (modelData.id === "settings-centre" && modelData.available) {
                                pageStack.push(settingsPage)
                                settingsStore.refreshStorage()
                            } else if (modelData.id === "media-centre" && modelData.available) {
                                pageStack.push(mediaCentrePage)
                            } else if (modelData.id === "smart-transfer" && modelData.available) {
                                pageStack.push(smartTransferPage)
                            } else if (modelData.id === "pdf-studio" && modelData.available) {
                                pageStack.push(pdfStudioPage)
                            } else if (modelData.id === "explain-mode" && modelData.available) {
                                pageStack.push(explainPage)
                                explainStore.loadSteps(lessonStore.lessons.length > 0 ? lessonStore.lessons[0].id : "")
                            } else if (modelData.id === "multi-view" && modelData.available) {
                                pageStack.push(multiViewPage)
                                window.statusMessage = qsTr("SmartTouch Multi-View opened")
                            } else if (modelData.id === "classroom-bridge" && modelData.available) {
                                pageStack.push(classroomBridgePage)
                            } else if (modelData.id === "desktop") {
                                window.statusMessage = qsTr("The desktop shell is running.")
                            } else if (!modelData.available) {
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
                                font.pixelSize: 18 * accessibilityStore.textScale
                                font.bold: true
                                wrapMode: Text.Wrap
                                maximumLineCount: 2
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }

                            Label {
                                text: modelData.description
                                color: "#b3c2ca"
                                font.pixelSize: 14 * accessibilityStore.textScale
                                wrapMode: Text.Wrap
                                maximumLineCount: 2
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }

                            Label {
                                text: modelData.available ? qsTr("Available") : qsTr("Planned")
                                color: modelData.available ? "#7cd0bd" : "#9baab3"
                                font.pixelSize: 12 * accessibilityStore.textScale
                                font.bold: true
                            }
                        }

                        Accessible.name: modelData.name
                        Accessible.description: modelData.description
                    }
                }
            }
        }
    }


    Component {
        id: lessonSpacePage

        Item {
            id: lessonSpaceRoot
            property string editingId: ""

            Dialog {
                id: renameDialog
                modal: true
                title: qsTr("Rename lesson")
                standardButtons: Dialog.Ok | Dialog.Cancel
                anchors.centerIn: parent
                contentItem: TextField {
                    id: renameField
                    placeholderText: qsTr("Lesson name")
                    Accessible.name: qsTr("New lesson name")
                }
                onOpened: {
                    const item = lessonStore.lessons.find(function(entry) {
                        return entry.id === lessonSpaceRoot.editingId
                    })
                    renameField.text = item ? item.title : ""
                    renameField.forceActiveFocus()
                }
                onAccepted: {
                    if (lessonStore.renameLesson(lessonSpaceRoot.editingId, renameField.text))
                        window.statusMessage = qsTr("Lesson renamed on this device")
                    else
                        window.statusMessage = lessonStore.lastError
                }
            }

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 24
                spacing: 16

                RowLayout {
                    Layout.fillWidth: true
                    Button {
                        text: qsTr("Back")
                        Accessible.name: qsTr("Return to desktop")
                        onClicked: pageStack.pop()
                    }
                    Label {
                        text: qsTr("LessonSpace")
                        color: "#f3f6f8"
                        font.pixelSize: 26 * accessibilityStore.textScale
                        font.bold: true
                    }
                    Item { Layout.fillWidth: true }
                }

                Label {
                    text: qsTr("Create and organize offline lesson workspaces. Lesson materials can be added in a later feature.")
                    color: "#aebdc6"
                    font.pixelSize: 16 * accessibilityStore.textScale
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                }

                RowLayout {
                    Layout.fillWidth: true
                    TextField {
                        id: lessonTitleField
                        Layout.fillWidth: true
                        placeholderText: qsTr("New lesson name")
                        Accessible.name: qsTr("New lesson name")
                        maximumLength: 120
                    }
                    Button {
                        text: qsTr("Create")
                        Accessible.name: qsTr("Create lesson workspace")
                        onClicked: {
                            if (lessonStore.createLesson(lessonTitleField.text)) {
                                lessonTitleField.clear()
                                window.statusMessage = qsTr("Lesson workspace created on this device")
                            } else {
                                window.statusMessage = lessonStore.lastError
                            }
                        }
                    }
                }

                Label {
                    text: lessonStore.lastError
                    color: "#ffb4a8"
                    visible: text.length > 0
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                }

                ListView {
                    id: lessonList
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: lessonStore.lessons
                    spacing: 8
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                    delegate: Rectangle {
                        required property var modelData
                        width: lessonList.width
                        height: 76
                        radius: 12
                        color: "#1b2a35"
                        border.color: "#31434f"
                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 18
                            anchors.rightMargin: 12
                            Label {
                                text: modelData.title
                                color: "#f3f6f8"
                                font.pixelSize: 18 * accessibilityStore.textScale
                                Layout.fillWidth: true
                                elide: Text.ElideRight
                            }
                            Button {
                                text: qsTr("Rename")
                                Accessible.name: qsTr("Rename lesson ") + modelData.title
                                onClicked: {
                                    lessonSpaceRoot.editingId = modelData.id
                                    renameDialog.open()
                                }
                            }
                        }
                    }
                    Label {
                        anchors.centerIn: parent
                        visible: lessonList.count === 0
                        text: qsTr("No lessons yet. Create a workspace above.")
                        color: "#aebdc6"
                        font.pixelSize: 16 * accessibilityStore.textScale
                    }
                }
            }
        }
    }


    Component {
        id: memoryPage
        Item {
            id: memoryRoot
            property string selectedLessonId: lessonStore.lessons.length > 0 ? lessonStore.lessons[0].id : ""
            property var results: []

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 24
                spacing: 14
                RowLayout {
                    Layout.fillWidth: true
                    Button { text: qsTr("Back"); Accessible.name: qsTr("Return to desktop"); onClicked: pageStack.pop() }
                    Label { text: qsTr("Lesson Memory"); color: "#f3f6f8"; font.pixelSize: 26 * accessibilityStore.textScale; font.bold: true }
                    Item { Layout.fillWidth: true }
                }
                Label {
                    text: qsTr("Save short notes inside a lesson and search them offline.")
                    color: "#aebdc6"; font.pixelSize: 16 * accessibilityStore.textScale; wrapMode: Text.Wrap; Layout.fillWidth: true
                }
                ComboBox {
                    id: lessonPicker
                    Layout.fillWidth: true
                    model: lessonStore.lessons
                    textRole: "title"
                    valueRole: "id"
                    Accessible.name: qsTr("Lesson for notes")
                    onCurrentValueChanged: memoryRoot.selectedLessonId = currentValue || ""
                    Component.onCompleted: currentIndex = count > 0 ? 0 : -1
                }
                RowLayout {
                    Layout.fillWidth: true
                    TextField {
                        id: memoryTitle
                        Layout.fillWidth: true
                        placeholderText: qsTr("Note title")
                        Accessible.name: qsTr("Note title")
                        maximumLength: 100
                    }
                    Button {
                        text: qsTr("Save note")
                        enabled: memoryRoot.selectedLessonId.length > 0
                        Accessible.name: qsTr("Save lesson note")
                        onClicked: {
                            if (memoryStore.saveNote(memoryRoot.selectedLessonId, memoryTitle.text, memoryBody.text)) {
                                memoryTitle.clear()
                                memoryBody.clear()
                                memoryRoot.results = memoryStore.search(memoryRoot.selectedLessonId, memoryQuery.text)
                                window.statusMessage = qsTr("Note saved on this device")
                            } else {
                                window.statusMessage = memoryStore.lastError
                            }
                        }
                    }
                }
                TextArea {
                    id: memoryBody
                    Layout.fillWidth: true
                    Layout.preferredHeight: 110
                    placeholderText: qsTr("Write a short lesson note")
                    Accessible.name: qsTr("Lesson note")
                    wrapMode: TextEdit.Wrap
                }
                RowLayout {
                    Layout.fillWidth: true
                    TextField {
                        id: memoryQuery
                        Layout.fillWidth: true
                        placeholderText: qsTr("Search this lesson")
                        Accessible.name: qsTr("Search lesson notes")
                        onAccepted: memoryRoot.results = memoryStore.search(memoryRoot.selectedLessonId, text)
                    }
                    Button {
                        text: qsTr("Search")
                        enabled: memoryRoot.selectedLessonId.length > 0
                        onClicked: memoryRoot.results = memoryStore.search(memoryRoot.selectedLessonId, memoryQuery.text)
                    }
                }
                Label {
                    text: memoryStore.lastError
                    color: "#ffb4a8"; visible: text.length > 0; wrapMode: Text.Wrap; Layout.fillWidth: true
                }
                ListView {
                    id: memoryResults
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: memoryRoot.results
                    spacing: 8
                    delegate: Rectangle {
                        required property var modelData
                        width: memoryResults.width
                        height: Math.max(78, noteLayout.implicitHeight + 20)
                        radius: 12
                        color: "#1b2a35"
                        ColumnLayout {
                            id: noteLayout
                            anchors.fill: parent
                            anchors.margins: 12
                            Label { text: modelData.title; color: "#f3f6f8"; font.pixelSize: 18 * accessibilityStore.textScale; font.bold: true; Layout.fillWidth: true }
                            Label { text: modelData.body; color: "#b3c2ca"; font.pixelSize: 15 * accessibilityStore.textScale; wrapMode: Text.Wrap; Layout.fillWidth: true }
                        }
                    }
                }
            }
        }
    }


    Component {
        id: continuityPage
        Item {
            id: continuityRoot
            property string selectedLessonId: lessonStore.lessons.length > 0 ? lessonStore.lessons[0].id : ""
            property var handoff: ({})

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 24
                spacing: 16
                RowLayout {
                    Layout.fillWidth: true
                    Button { text: qsTr("Back"); Accessible.name: qsTr("Return to desktop"); onClicked: pageStack.pop() }
                    Label { text: qsTr("Continuity"); color: "#f3f6f8"; font.pixelSize: 26 * accessibilityStore.textScale; font.bold: true }
                    Item { Layout.fillWidth: true }
                }
                Label {
                    text: qsTr("Save this device's current lesson and whiteboard state for the next class session.")
                    color: "#aebdc6"; font.pixelSize: 16 * accessibilityStore.textScale; wrapMode: Text.Wrap; Layout.fillWidth: true
                }
                ComboBox {
                    id: handoffLessonPicker
                    Layout.fillWidth: true
                    model: lessonStore.lessons
                    textRole: "title"
                    valueRole: "id"
                    Accessible.name: qsTr("Lesson to hand off")
                    onCurrentValueChanged: continuityRoot.selectedLessonId = currentValue || ""
                    Component.onCompleted: currentIndex = count > 0 ? 0 : -1
                }
                RowLayout {
                    Layout.fillWidth: true
                    Button {
                        text: qsTr("Save handoff")
                        enabled: continuityRoot.selectedLessonId.length > 0
                        Accessible.name: qsTr("Save lesson handoff")
                        onClicked: {
                            if (continuityStore.saveHandoff(continuityRoot.selectedLessonId, boardStore.loadBoard()))
                                window.statusMessage = qsTr("Lesson handoff saved on this device")
                            else
                                window.statusMessage = continuityStore.lastError
                        }
                    }
                    Button {
                        text: qsTr("Restore last handoff")
                        Accessible.name: qsTr("Restore last lesson handoff")
                        onClicked: {
                            const saved = continuityStore.loadHandoff()
                            if (!saved || !saved.lessonId) {
                                window.statusMessage = continuityStore.lastError.length > 0
                                        ? continuityStore.lastError : qsTr("No saved handoff is available")
                                return
                            }
                            if (!boardStore.saveBoard(saved.strokes)) {
                                window.statusMessage = boardStore.lastError()
                                return
                            }
                            continuityRoot.selectedLessonId = saved.lessonId
                            handoffLessonPicker.currentIndex = lessonStore.lessons.findIndex(function(entry) {
                                return entry.id === saved.lessonId
                            })
                            window.statusMessage = qsTr("Lesson and whiteboard restored on this device")
                        }
                    }
                }
                Label {
                    text: continuityStore.lastError
                    color: "#ffb4a8"; visible: text.length > 0; wrapMode: Text.Wrap; Layout.fillWidth: true
                }
                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 12
                    color: "#1b2a35"
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 20
                        Label { text: qsTr("Saved handoff"); color: "#f3f6f8"; font.pixelSize: 20 * accessibilityStore.textScale; font.bold: true }
                        Label {
                            text: continuityStore.lastHandoffTitle.length > 0
                                  ? continuityStore.lastHandoffTitle
                                  : qsTr("No handoff saved yet")
                            color: "#b3c2ca"; font.pixelSize: 17 * accessibilityStore.textScale; wrapMode: Text.Wrap
                        }
                        Label {
                            text: continuityStore.lastHandoffTime
                            color: "#91a4af"; font.pixelSize: 14 * accessibilityStore.textScale
                        }
                        Item { Layout.fillHeight: true }
                    }
                }
            }
        }
    }


    Connections {
        target: cloudBridgeStore
        function onSnapshotReady(remoteSnapshot, revision) {
            let failed = false
            const remoteLessons = remoteSnapshot.lessons || []
            const localLessons = lessonStore.lessons
            for (let index = 0; index < remoteLessons.length; ++index) {
                const remoteLesson = remoteLessons[index]
                const localLesson = localLessons.find(function(item) { return item.id === remoteLesson.id })
                if (localLesson && !memoryStore.mergeNotes(localLesson.id, remoteLesson.notes || [])) {
                    window.statusMessage = memoryStore.lastError
                    failed = true
                    break
                }
            }
            if (failed)
                return
            const mergedLessons = localLessons.map(function(item) {
                return { id: item.id, title: item.title, notes: memoryStore.exportNotes(item.id) }
            })
            for (let remoteIndex = 0; remoteIndex < remoteLessons.length; ++remoteIndex) {
                const remoteLesson = remoteLessons[remoteIndex]
                if (!localLessons.some(function(item) { return item.id === remoteLesson.id }))
                    mergedLessons.push(remoteLesson)
            }
            const remoteHandoff = remoteSnapshot.lastHandoff
            let handoff = continuityStore.loadHandoff()
            if (remoteHandoff && remoteHandoff.lessonId
                    && (!handoff.lessonId || remoteHandoff.savedAt > handoff.savedAt)) {
                const matchingLesson = localLessons.some(function(item) { return item.id === remoteHandoff.lessonId })
                if (matchingLesson) {
                    continuityStore.saveHandoff(remoteHandoff.lessonId, remoteHandoff.strokes || [])
                    handoff = continuityStore.loadHandoff()
                } else {
                    handoff = remoteHandoff
                }
            }
            const snapshot = {
                schemaVersion: 1,
                updatedAt: new Date().toISOString(),
                lessons: mergedLessons,
                lastHandoff: handoff.lessonId ? handoff : null
            }
            cloudBridgeStore.publishSnapshot(snapshot, revision)
        }
        function onOperationFinished(success, message, revision) {
            window.statusMessage = success ? message + qsTr(" Revision ") + revision : message
        }
    }

    Component {
        id: classroomBridgePage
        Item {
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 24
                spacing: 16
                RowLayout {
                    Layout.fillWidth: true
                    Button { text: qsTr("Back"); Accessible.name: qsTr("Return to desktop"); onClicked: pageStack.pop() }
                    Label { text: qsTr("Classroom Bridge"); color: "#f3f6f8"; font.pixelSize: 26 * accessibilityStore.textScale; font.bold: true }
                    Item { Layout.fillWidth: true }
                }
                Label {
                    text: cloudBridgeStore.configured
                        ? qsTr("A cloud relay is configured. Sync now to verify the connection and exchange lesson notes and the latest handoff.")
                        : qsTr("Cloud mode is ready to set up. Enter the HTTPS relay URL and this device's token from your relay administrator.")
                    color: "#b3c2ca"; font.pixelSize: 16 * accessibilityStore.textScale; wrapMode: Text.Wrap; Layout.fillWidth: true
                }
                TextField {
                    id: relayUrlField
                    text: cloudBridgeStore.relayUrl
                    placeholderText: qsTr("HTTPS relay URL, for example https://classroom.example.org")
                    inputMethodHints: Qt.ImhUrlCharactersOnly
                    maximumLength: 512
                    Layout.fillWidth: true
                    Accessible.name: qsTr("HTTPS cloud relay URL")
                }
                TextField {
                    id: relayTokenField
                    placeholderText: qsTr("Device token from relay administrator")
                    echoMode: TextInput.Password
                    maximumLength: 128
                    Layout.fillWidth: true
                    Accessible.name: qsTr("Cloud relay device token")
                }
                RowLayout {
                    Layout.fillWidth: true
                    Button {
                        text: qsTr("Save cloud connection")
                        Accessible.name: qsTr("Save cloud connection on this device")
                        onClicked: {
                            if (cloudBridgeStore.saveConfiguration(relayUrlField.text, relayTokenField.text)) {
                                relayTokenField.clear()
                                window.statusMessage = qsTr("Cloud connection saved. Select Sync now to test and sync.")
                            }
                        }
                    }
                    Button {
                        text: qsTr("Forget cloud connection")
                        enabled: cloudBridgeStore.configured
                        Accessible.name: qsTr("Forget cloud connection on this device")
                        onClicked: {
                            cloudBridgeStore.clearConfiguration()
                            relayTokenField.clear()
                            relayUrlField.clear()
                            window.statusMessage = qsTr("Cloud connection removed from this device.")
                        }
                    }
                }
                Label {
                    text: qsTr("Open the phone browser app at the same relay URL and enter the same device token. The saved token is kept in a user-only configuration file on this device.")
                    color: "#91a4af"; font.pixelSize: 14 * accessibilityStore.textScale; wrapMode: Text.Wrap; Layout.fillWidth: true
                }
                Button {
                    text: qsTr("Sync now")
                    enabled: cloudBridgeStore.configured
                    Accessible.name: qsTr("Sync classroom data with cloud")
                    onClicked: cloudBridgeStore.fetchSnapshot()
                }
                Label {
                    text: cloudBridgeStore.lastError
                    color: "#ffb4a8"; visible: text.length > 0; wrapMode: Text.Wrap; Layout.fillWidth: true
                }
                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 12
                    color: "#1b2a35"
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 20
                        Label { text: qsTr("Cloud status"); color: "#f3f6f8"; font.pixelSize: 20 * accessibilityStore.textScale; font.bold: true }
                        Label {
                            text: cloudBridgeStore.configured
                                ? qsTr("Relay configured · current session revision ") + cloudBridgeStore.revision
                                : qsTr("Offline local work continues until an HTTPS relay is configured.")
                            color: "#b3c2ca"; font.pixelSize: 16 * accessibilityStore.textScale; wrapMode: Text.Wrap; Layout.fillWidth: true
                        }
                        Label {
                            text: qsTr("The phone app uses the same device token at the relay. Notes merge by ID; a cloud handoff restores only when it is newer than the local handoff.")
                            color: "#91a4af"; font.pixelSize: 15 * accessibilityStore.textScale; wrapMode: Text.Wrap; Layout.fillWidth: true
                        }
                        Item { Layout.fillHeight: true }
                    }
                }
            }
        }
    }







    Component {
        id: settingsPage
        Item {
            id: settingsRoot
            property string touchReport: qsTr("Touch the panel inside the box to check input.")
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 24
                spacing: 14
                RowLayout {
                    Layout.fillWidth: true
                    Button { text: qsTr("Back"); Accessible.name: qsTr("Return to desktop"); onClicked: pageStack.pop() }
                    Label { text: qsTr("Settings Centre"); color: "#f3f6f8"; font.pixelSize: 26 * accessibilityStore.textScale; font.bold: true }
                    Item { Layout.fillWidth: true }
                    Button { text: qsTr("Refresh storage"); onClicked: settingsStore.refreshStorage() }
                }
                Label {
                    text: qsTr("Preferences are stored locally. Cloud tokens remain in the protected system service environment.")
                    color: "#aebdc6"; font.pixelSize: 15 * accessibilityStore.textScale; wrapMode: Text.Wrap; Layout.fillWidth: true
                }
                RowLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 14
                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        spacing: 12
                        Rectangle {
                            Layout.fillWidth: true
                            radius: 12
                            color: "#1b2a35"
                            implicitHeight: displayColumn.implicitHeight + 28
                            ColumnLayout {
                                id: displayColumn
                                anchors.fill: parent
                                anchors.margins: 14
                                Label { text: qsTr("Display"); color: "#f3f6f8"; font.pixelSize: 20 * accessibilityStore.textScale; font.bold: true }
                                CheckBox {
                                    text: qsTr("Start in full screen")
                                    checked: settingsStore.fullScreen
                                    Accessible.name: qsTr("Start SmartTouch in full screen")
                                    onToggled: settingsStore.setFullScreen(checked)
                                }
                                Label { text: qsTr("Current HDMI mode: ") + settingsStore.displayResolution; color: "#b3c2ca"; font.pixelSize: 15 * accessibilityStore.textScale }
                                Label {
                                    text: qsTr("Change HDMI resolution in system display settings.")
                                    color: "#91a4af"; font.pixelSize: 13 * accessibilityStore.textScale; wrapMode: Text.Wrap; Layout.fillWidth: true
                                }
                            }
                        }
                        Rectangle {
                            Layout.fillWidth: true
                            radius: 12
                            color: "#1b2a35"
                            implicitHeight: soundColumn.implicitHeight + 28
                            ColumnLayout {
                                id: soundColumn
                                anchors.fill: parent
                                anchors.margins: 14
                                Label { text: qsTr("Sound"); color: "#f3f6f8"; font.pixelSize: 20 * accessibilityStore.textScale; font.bold: true }
                                RowLayout {
                                    Layout.fillWidth: true
                                    Label { text: qsTr("Media volume"); color: "#b3c2ca" }
                                    Slider {
                                        id: systemVolume
                                        Layout.fillWidth: true
                                        from: 0; to: 1
                                        value: settingsStore.volume
                                        Accessible.name: qsTr("Media volume")
                                        onMoved: settingsStore.setVolume(value)
                                    }
                                    Label { text: Math.round(systemVolume.value * 100) + "%"; color: "#b3c2ca" }
                                }
                            }
                        }
                        Rectangle {
                            Layout.fillWidth: true
                            radius: 12
                            color: "#1b2a35"
                            implicitHeight: storageColumn.implicitHeight + 28
                            ColumnLayout {
                                id: storageColumn
                                anchors.fill: parent
                                anchors.margins: 14
                                Label { text: qsTr("Storage"); color: "#f3f6f8"; font.pixelSize: 20 * accessibilityStore.textScale; font.bold: true }
                                Label {
                                    text: settingsStore.dataPath
                                    color: "#b3c2ca"; font.pixelSize: 14 * accessibilityStore.textScale; wrapMode: Text.WrapAnywhere; Layout.fillWidth: true
                                }
                                Label {
                                    text: (settingsStore.availableStorageBytes / (1024 * 1024 * 1024)).toFixed(1) + qsTr(" GiB available on the data filesystem")
                                    color: "#7cd0bd"; font.pixelSize: 15 * accessibilityStore.textScale
                                }
                            }
                        }
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        spacing: 12
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            radius: 12
                            color: "#1b2a35"
                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 14
                                Label { text: qsTr("Touch input check"); color: "#f3f6f8"; font.pixelSize: 20 * accessibilityStore.textScale; font.bold: true }
                                Label {
                                    text: qsTr("IR frames exposed by Linux as pointer input should register here.")
                                    color: "#b3c2ca"; font.pixelSize: 14 * accessibilityStore.textScale; wrapMode: Text.Wrap; Layout.fillWidth: true
                                }
                                Rectangle {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    radius: 10
                                    color: "#243b47"
                                    border.color: "#4f9a91"
                                    Label {
                                        anchors.centerIn: parent
                                        text: settingsRoot.touchReport
                                        color: "#f3f6f8"; font.pixelSize: 17 * accessibilityStore.textScale; wrapMode: Text.Wrap
                                        horizontalAlignment: Text.AlignHCenter
                                    }
                                    MouseArea {
                                        anchors.fill: parent
                                        onPressed: function(mouse) {
                                            settingsRoot.touchReport = qsTr("Input at ")
                                                + Math.round(mouse.x / width * 100) + "%, "
                                                + Math.round(mouse.y / height * 100) + "%"
                                        }
                                    }
                                }
                            }
                        }
                        Button {
                            text: qsTr("Restore defaults")
                            Accessible.name: qsTr("Restore default settings")
                            onClicked: {
                                settingsStore.resetDefaults()
                                settingsRoot.touchReport = qsTr("Touch the panel inside the box to check input.")
                            }
                        }
                    }
                }
            }
        }
    }

    Component {
        id: mediaCentrePage
        Item {
            id: mediaRoot
            property var sources: []
            property int currentIndex: -1
            property url imageSource: ""
            property string currentName: ""
            readonly property var currentUrl: currentIndex >= 0 && currentIndex < sources.length
                                                ? sources[currentIndex] : ""

            function playAt(index) {
                if (index < 0 || index >= sources.length)
                    return
                currentIndex = index
                const sourceText = sources[index].toString()
                if (!sourceText.startsWith("file:")) {
                    window.statusMessage = qsTr("Only local media files can be opened.")
                    return
                }
                currentName = decodeURIComponent(sourceText.split("/").pop())
                const lower = currentName.toLowerCase()
                if (lower.match(/\.(png|jpe?g|gif|webp|bmp)$/)) {
                    mediaPlayer.stop()
                    mediaPlayer.source = ""
                    imageSource = sources[index]
                    window.statusMessage = qsTr("Image opened locally")
                } else {
                    imageSource = ""
                    mediaPlayer.source = sources[index]
                    mediaPlayer.play()
                    window.statusMessage = qsTr("Playing locally")
                }
            }

            function formatTime(milliseconds) {
                const seconds = Math.max(0, Math.floor(milliseconds / 1000))
                const minutes = Math.floor(seconds / 60)
                return minutes + ":" + (seconds % 60).toString().padStart(2, "0")
            }

            FileDialog {
                id: mediaFileDialog
                title: qsTr("Open local media")
                fileMode: FileDialog.OpenFiles
                nameFilters: [qsTr("Media files (*.mp3 *.m4a *.aac *.wav *.ogg *.opus *.flac *.mp4 *.mkv *.webm *.mov *.avi *.png *.jpg *.jpeg *.gif *.webp *.bmp)")]
                onAccepted: {
                    mediaRoot.sources = selectedFiles.slice(0, 100)
                    mediaRoot.currentIndex = -1
                    mediaRoot.imageSource = ""
                    mediaPlayer.stop()
                    if (selectedFiles.length > 100)
                        window.statusMessage = qsTr("Only the first 100 selected files were added.")
                    if (mediaRoot.sources.length > 0)
                        mediaRoot.playAt(0)
                }
            }

            MediaPlayer {
                id: mediaPlayer
                audioOutput: AudioOutput {
                    id: audioOutput
                    volume: settingsStore.volume
                }
                videoOutput: videoOutput
                onErrorOccurred: function(error, errorString) {
                    window.statusMessage = errorString
                }
            }

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 18
                spacing: 12

                RowLayout {
                    Layout.fillWidth: true
                    Button { text: qsTr("Back"); Accessible.name: qsTr("Return to desktop"); onClicked: { mediaPlayer.stop(); pageStack.pop() } }
                    Label { text: qsTr("Media Centre"); color: "#f3f6f8"; font.pixelSize: 26 * accessibilityStore.textScale; font.bold: true }
                    Item { Layout.fillWidth: true }
                    Button { text: qsTr("Open files"); Accessible.name: qsTr("Browse local media files"); onClicked: mediaFileDialog.open() }
                }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 12

                    Rectangle {
                        Layout.preferredWidth: 300
                        Layout.minimumWidth: 220
                        Layout.fillHeight: true
                        radius: 12
                        color: "#1b2a35"
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 12
                            Label { text: qsTr("Playlist"); color: "#f3f6f8"; font.pixelSize: 18 * accessibilityStore.textScale; font.bold: true }
                            ListView {
                                id: mediaList
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                clip: true
                                model: mediaRoot.sources
                                spacing: 6
                                boundsBehavior: Flickable.StopAtBounds
                                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                                delegate: Button {
                                    required property var modelData
                                    required property int index
                                    width: mediaList.width
                                    height: 56
                                    text: decodeURIComponent(modelData.toString().split("/").pop())
                                    Accessible.name: text
                                    onClicked: mediaRoot.playAt(index)
                                    background: Rectangle {
                                        radius: 8
                                        color: index === mediaRoot.currentIndex ? "#35546a" : "#243b47"
                                    }
                                    contentItem: Label {
                                        text: parent.text
                                        color: "#f3f6f8"
                                        font.pixelSize: 14 * accessibilityStore.textScale
                                        elide: Text.ElideMiddle
                                        verticalAlignment: Text.AlignVCenter
                                        leftPadding: 10
                                    }
                                }
                                Label {
                                    anchors.centerIn: parent
                                    visible: mediaList.count === 0
                                    text: qsTr("Open local files to build a playlist.")
                                    color: "#aebdc6"
                                    wrapMode: Text.Wrap
                                    horizontalAlignment: Text.AlignHCenter
                                }
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        radius: 12
                        color: "#101820"
                        clip: true
                        Image {
                            anchors.fill: parent
                            visible: mediaRoot.imageSource.toString().length > 0
                            source: mediaRoot.imageSource
                            fillMode: Image.PreserveAspectFit
                            sourceSize: Qt.size(width, height)
                            asynchronous: true
                            cache: false
                        }
                        VideoOutput {
                            id: videoOutput
                            anchors.fill: parent
                            visible: mediaPlayer.hasVideo
                            fillMode: VideoOutput.PreserveAspectFit
                        }
                        Label {
                            anchors.centerIn: parent
                            visible: mediaRoot.imageSource.toString().length === 0 && !mediaPlayer.hasVideo
                            text: mediaRoot.currentName.length > 0
                                ? mediaRoot.currentName : qsTr("Choose audio, video, or an image")
                            color: "#b3c2ca"
                            font.pixelSize: 20 * accessibilityStore.textScale
                            wrapMode: Text.Wrap
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    Button { text: qsTr("Previous"); enabled: mediaRoot.currentIndex > 0; onClicked: mediaRoot.playAt(mediaRoot.currentIndex - 1) }
                    Button { text: mediaPlayer.playing ? qsTr("Pause") : qsTr("Play"); enabled: mediaPlayer.source.toString().length > 0; onClicked: mediaPlayer.playing ? mediaPlayer.pause() : mediaPlayer.play() }
                    Button { text: qsTr("Stop"); enabled: mediaPlayer.source.toString().length > 0; onClicked: mediaPlayer.stop() }
                    Button { text: qsTr("Next"); enabled: mediaRoot.currentIndex + 1 < mediaRoot.sources.length; onClicked: mediaRoot.playAt(mediaRoot.currentIndex + 1) }
                    Label {
                        text: mediaPlayer.duration > 0
                            ? mediaRoot.formatTime(mediaPlayer.position) + " / " + mediaRoot.formatTime(mediaPlayer.duration)
                            : qsTr("—:—")
                        color: "#b3c2ca"
                    }
                    Slider {
                        id: positionSlider
                        Layout.fillWidth: true
                        from: 0
                        to: Math.max(1, mediaPlayer.duration)
                        value: mediaPlayer.position
                        enabled: mediaPlayer.seekable
                        onMoved: mediaPlayer.position = value
                    }
                    Label { text: qsTr("Volume"); color: "#b3c2ca" }
                    Slider { id: volumeSlider; from: 0; to: 1; value: settingsStore.volume; onMoved: settingsStore.setVolume(value); Layout.preferredWidth: 100 }
                }

                Label {
                    text: qsTr("Playback formats depend on installed GStreamer codecs and Pi hardware drivers. Files are read directly from local storage.")
                    color: "#91a4af"; font.pixelSize: 13 * accessibilityStore.textScale; wrapMode: Text.Wrap; Layout.fillWidth: true
                }
            }
        }
    }

    Component {
        id: smartTransferPage
        Item {
            id: transferRoot
            property string selectedLessonId: lessonStore.lessons.length > 0 ? lessonStore.lessons[0].id : ""

            FileDialog {
                id: exportDialog
                title: qsTr("Export lesson bundle")
                fileMode: FileDialog.SaveFile
                defaultSuffix: "stlesson"
                nameFilters: [qsTr("SmartTouch lesson bundles (*.stlesson)")]
                onAccepted: {
                    const lesson = lessonStore.lessons.find(function(item) {
                        return item.id === transferRoot.selectedLessonId
                    })
                    if (!lesson) {
                        window.statusMessage = qsTr("Choose a lesson to export.")
                        return
                    }
                    const notes = memoryStore.exportNotes(lesson.id)
                    if (memoryStore.lastError.length > 0) {
                        window.statusMessage = memoryStore.lastError
                        return
                    }
                    if (transferStore.exportBundle(selectedFile, lesson.title, notes))
                        window.statusMessage = qsTr("Lesson bundle exported")
                    else
                        window.statusMessage = transferStore.lastError
                }
            }

            FileDialog {
                id: importDialog
                title: qsTr("Import lesson bundle")
                fileMode: FileDialog.OpenFile
                nameFilters: [qsTr("SmartTouch lesson bundles (*.stlesson)")]
                onAccepted: {
                    const imported = transferStore.importBundle(selectedFile)
                    if (imported.id) {
                        lessonStore.refresh()
                        window.statusMessage = qsTr("Imported lesson: ") + imported.title
                    } else {
                        window.statusMessage = transferStore.lastError
                    }
                }
            }

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 24
                spacing: 16
                RowLayout {
                    Layout.fillWidth: true
                    Button { text: qsTr("Back"); Accessible.name: qsTr("Return to desktop"); onClicked: pageStack.pop() }
                    Label { text: qsTr("SmartTransfer"); color: "#f3f6f8"; font.pixelSize: 26 * accessibilityStore.textScale; font.bold: true }
                    Item { Layout.fillWidth: true }
                }
                Label {
                    text: qsTr("Move lesson notes between SmartTouch devices with a portable .stlesson bundle. Import always creates a new lesson.")
                    color: "#aebdc6"; font.pixelSize: 16 * accessibilityStore.textScale; wrapMode: Text.Wrap; Layout.fillWidth: true
                }
                ComboBox {
                    id: transferLessonPicker
                    Layout.fillWidth: true
                    model: lessonStore.lessons
                    textRole: "title"
                    valueRole: "id"
                    Accessible.name: qsTr("Lesson to export")
                    onCurrentValueChanged: transferRoot.selectedLessonId = currentValue || ""
                    Component.onCompleted: currentIndex = count > 0 ? 0 : -1
                }
                RowLayout {
                    Layout.fillWidth: true
                    Button {
                        text: qsTr("Export lesson")
                        enabled: transferRoot.selectedLessonId.length > 0
                        Accessible.name: qsTr("Export selected lesson")
                        onClicked: exportDialog.open()
                    }
                    Button {
                        text: qsTr("Import lesson")
                        Accessible.name: qsTr("Import lesson bundle")
                        onClicked: importDialog.open()
                    }
                }
                Label {
                    text: transferStore.lastError
                    color: "#ffb4a8"; visible: text.length > 0; wrapMode: Text.Wrap; Layout.fillWidth: true
                }
                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 14
                    color: "#1b2a35"
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 20
                        Label { text: qsTr("Bundle contents"); color: "#f3f6f8"; font.pixelSize: 20 * accessibilityStore.textScale; font.bold: true }
                        Label {
                            text: qsTr("Stage 9 transfers lesson titles and text notes. Files, PDF annotations, explanation cards, and whiteboard drawings remain on the source device.")
                            color: "#b3c2ca"; font.pixelSize: 16 * accessibilityStore.textScale; wrapMode: Text.Wrap; Layout.fillWidth: true
                        }
                        Label {
                            text: qsTr("Bundles are validated JSON, limited to 8 MiB, and imported notes receive new IDs.")
                            color: "#91a4af"; font.pixelSize: 15 * accessibilityStore.textScale; wrapMode: Text.Wrap; Layout.fillWidth: true
                        }
                        Item { Layout.fillHeight: true }
                    }
                }
            }
        }
    }

    Component {
        id: pdfStudioPage
        Item {
            id: pdfRoot
            property var pageStrokes: []
            property string fileName: ""
            property bool annotateMode: false

            function loadPageAnnotations() {
                if (pdfDocument.status === PdfDocument.Ready && pdfPage.currentPage >= 0) {
                    pageStrokes = pdfAnnotationStore.loadAnnotations(pdfDocument.source, pdfPage.currentPage)
                    annotationCanvas.requestPaint()
                }
            }
            function savePageAnnotations() {
                if (pdfDocument.status !== PdfDocument.Ready || pdfPage.currentPage < 0)
                    return false
                const ok = pdfAnnotationStore.saveAnnotations(pdfDocument.source, pdfPage.currentPage, pageStrokes)
                if (!ok)
                    window.statusMessage = pdfAnnotationStore.lastError
                return ok
            }

            PdfDocument {
                id: pdfDocument
                onStatusChanged: {
                    if (status === PdfDocument.Ready) {
                        pdfRoot.fileName = source.toString().split("/").pop()
                        pdfRoot.loadPageAnnotations()
                        window.statusMessage = qsTr("PDF opened locally")
                    } else if (status === PdfDocument.Error) {
                        window.statusMessage = error
                    }
                }
                onPasswordRequired: passwordDialog.open()
            }

            FileDialog {
                id: pdfFileDialog
                title: qsTr("Open PDF")
                fileMode: FileDialog.OpenFile
                nameFilters: [qsTr("PDF documents (*.pdf)")]
                onAccepted: {
                    if (pdfAnnotationStore.canOpen(selectedFile)) {
                        pdfDocument.password = ""
                        pdfDocument.source = selectedFile
                    } else {
                        window.statusMessage = pdfAnnotationStore.lastError
                    }
                }
            }

            Dialog {
                id: passwordDialog
                modal: true
                title: qsTr("Password protected PDF")
                standardButtons: Dialog.Ok | Dialog.Cancel
                anchors.centerIn: parent
                contentItem: TextField {
                    id: pdfPassword
                    echoMode: TextInput.Password
                    placeholderText: qsTr("PDF password")
                    Accessible.name: qsTr("PDF password")
                }
                onAccepted: pdfDocument.password = pdfPassword.text
            }

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 14
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true
                    Button { text: qsTr("Back"); Accessible.name: qsTr("Return to desktop"); onClicked: pageStack.pop() }
                    Button { text: qsTr("Open PDF"); Accessible.name: qsTr("Choose a local PDF"); onClicked: pdfFileDialog.open() }
                    Label {
                        text: pdfRoot.fileName.length > 0 ? pdfRoot.fileName : qsTr("No PDF open")
                        color: "#f3f6f8"; font.pixelSize: 18 * accessibilityStore.textScale; font.bold: true
                        elide: Text.ElideMiddle; Layout.fillWidth: true
                    }
                    Button {
                        text: pdfRoot.annotateMode ? qsTr("Reading") : qsTr("Annotate")
                        Accessible.name: pdfRoot.annotateMode ? qsTr("Switch to reading mode") : qsTr("Start PDF annotation")
                        enabled: pdfDocument.status === PdfDocument.Ready
                        onClicked: pdfRoot.annotateMode = !pdfRoot.annotateMode
                    }
                    Button {
                        text: qsTr("Save ink")
                        enabled: pdfDocument.status === PdfDocument.Ready
                        onClicked: {
                            if (pdfRoot.savePageAnnotations())
                                window.statusMessage = qsTr("PDF annotations saved on this device")
                        }
                    }
                    Button {
                        text: qsTr("Clear ink")
                        enabled: pdfDocument.status === PdfDocument.Ready
                        onClicked: {
                            pdfRoot.pageStrokes = []
                            annotationCanvas.requestPaint()
                            pdfRoot.savePageAnnotations()
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    Button {
                        text: qsTr("Previous page")
                        enabled: pdfDocument.status === PdfDocument.Ready && pdfPage.currentPage > 0
                        onClicked: pdfPage.goToPage(pdfPage.currentPage - 1)
                    }
                    Label {
                        text: pdfDocument.status === PdfDocument.Ready
                            ? qsTr("Page ") + (pdfPage.currentPage + 1) + qsTr(" of ") + pdfDocument.pageCount
                            : qsTr("Open a PDF to begin")
                        color: "#b3c2ca"; font.pixelSize: 15 * accessibilityStore.textScale
                    }
                    Button {
                        text: qsTr("Next page")
                        enabled: pdfDocument.status === PdfDocument.Ready && pdfPage.currentPage + 1 < pdfDocument.pageCount
                        onClicked: pdfPage.goToPage(pdfPage.currentPage + 1)
                    }
                    TextField {
                        id: pdfSearch
                        Layout.fillWidth: true
                        placeholderText: qsTr("Search this PDF")
                        Accessible.name: qsTr("Search PDF text")
                    }
                    Label {
                        text: pdfAnnotationStore.lastError
                        color: "#ffb4a8"; visible: text.length > 0; elide: Text.ElideRight
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    color: "#27323a"
                    clip: true

                    PdfPageView {
                        id: pdfPage
                        anchors.fill: parent
                        visible: pdfDocument.status === PdfDocument.Ready
                        document: pdfDocument
                        searchString: pdfSearch.text
                        zoomEnabled: true
                        onCurrentPageChanged: pdfRoot.loadPageAnnotations()
                    }

                    Canvas {
                        id: annotationCanvas
                        anchors.fill: pdfPage
                        visible: pdfDocument.status === PdfDocument.Ready
                        onPaint: {
                            const context = getContext("2d")
                            context.clearRect(0, 0, width, height)
                            for (let i = 0; i < pdfRoot.pageStrokes.length; ++i) {
                                const stroke = pdfRoot.pageStrokes[i]
                                if (!stroke.points || stroke.points.length === 0)
                                    continue
                                context.beginPath()
                                context.strokeStyle = stroke.color
                                context.fillStyle = stroke.color
                                context.lineWidth = Math.max(2, stroke.width * width)
                                context.lineCap = "round"
                                context.lineJoin = "round"
                                const first = stroke.points[0]
                                context.moveTo(first.x * width, first.y * height)
                                if (stroke.points.length === 1) {
                                    context.arc(first.x * width, first.y * height,
                                                context.lineWidth / 2, 0, Math.PI * 2)
                                    context.fill()
                                } else {
                                    for (let j = 1; j < stroke.points.length; ++j)
                                        context.lineTo(stroke.points[j].x * width, stroke.points[j].y * height)
                                    context.stroke()
                                }
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            enabled: pdfRoot.annotateMode
                            preventStealing: true
                            function normalizedPoint(x, y) {
                                return { "x": Math.max(0, Math.min(1, x / width)),
                                         "y": Math.max(0, Math.min(1, y / height)) }
                            }
                            onPressed: function(mouse) {
                                const next = pdfRoot.pageStrokes.slice()
                                next.push({ "color": "#b8323c", "width": 0.004,
                                            "points": [normalizedPoint(mouse.x, mouse.y)] })
                                pdfRoot.pageStrokes = next
                            }
                            onPositionChanged: function(mouse) {
                                if (!pressed || pdfRoot.pageStrokes.length === 0)
                                    return
                                const next = pdfRoot.pageStrokes.slice()
                                const active = next.pop()
                                const points = active.points.slice()
                                points.push(normalizedPoint(mouse.x, mouse.y))
                                next.push({ "color": active.color, "width": active.width, "points": points })
                                pdfRoot.pageStrokes = next
                            }
                            onReleased: pdfRoot.savePageAnnotations()
                            onCanceled: pdfRoot.savePageAnnotations()
                        }
                    }

                    Label {
                        anchors.centerIn: parent
                        visible: pdfDocument.status !== PdfDocument.Ready
                        text: pdfDocument.status === PdfDocument.Error
                            ? pdfDocument.error : qsTr("Choose a PDF file to open it locally.")
                        color: "#f3f6f8"; font.pixelSize: 18 * accessibilityStore.textScale; wrapMode: Text.Wrap
                    }
                }

                Label {
                    text: pdfRoot.annotateMode
                        ? qsTr("Draw over the current page. Ink is saved in a separate local sidecar; the original PDF is unchanged.")
                        : qsTr("Select text, search, and navigate pages. Turn on Annotate to draw with touch.")
                    color: "#9fb4c2"; font.pixelSize: 13 * accessibilityStore.textScale; wrapMode: Text.Wrap; Layout.fillWidth: true
                }
            }
        }
    }

    Component {
        id: explainPage
        Item {
            id: explainRoot
            property string selectedLessonId: lessonStore.lessons.length > 0 ? lessonStore.lessons[0].id : ""
            property int currentIndex: 0
            property bool presenting: false
            readonly property var currentStep: currentIndex >= 0 && currentIndex < explainStore.steps.length
                                               ? explainStore.steps[currentIndex] : ({})

            function loadSelectedLesson() {
                explainStore.loadSteps(selectedLessonId)
                currentIndex = 0
            }

            Rectangle {
                anchors.fill: parent
                visible: explainRoot.presenting
                color: "#101820"
                z: 2
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 48
                    spacing: 24
                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: qsTr("Step ") + (explainRoot.currentIndex + 1) + qsTr(" of ") + explainStore.steps.length
                            color: "#9fb4c2"
                            font.pixelSize: 20 * accessibilityStore.textScale
                        }
                        Item { Layout.fillWidth: true }
                        Button {
                            text: qsTr("Exit presentation")
                            Accessible.name: qsTr("Exit Explain Mode presentation")
                            onClicked: explainRoot.presenting = false
                        }
                    }
                    Label {
                        text: explainRoot.currentStep.title || ""
                        color: "#f3f6f8"
                        font.pixelSize: 38 * accessibilityStore.textScale
                        font.bold: true
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                    }
                    Label {
                        text: explainRoot.currentStep.prompt || ""
                        color: "#7cd0bd"
                        font.pixelSize: 27 * accessibilityStore.textScale
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                    }
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        radius: 18
                        color: "#1b2a35"
                        Label {
                            anchors.fill: parent
                            anchors.margins: 28
                            text: explainRoot.currentStep.body || ""
                            color: "#f3f6f8"
                            font.pixelSize: 24 * accessibilityStore.textScale
                            wrapMode: Text.Wrap
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Button {
                            text: qsTr("Previous")
                            enabled: explainRoot.currentIndex > 0
                            onClicked: explainRoot.currentIndex--
                        }
                        Item { Layout.fillWidth: true }
                        Button {
                            text: qsTr("Next")
                            enabled: explainRoot.currentIndex + 1 < explainStore.steps.length
                            onClicked: explainRoot.currentIndex++
                        }
                    }
                }
            }

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 24
                spacing: 14
                visible: !explainRoot.presenting
                RowLayout {
                    Layout.fillWidth: true
                    Button { text: qsTr("Back"); Accessible.name: qsTr("Return to desktop"); onClicked: pageStack.pop() }
                    Label { text: qsTr("Explain Mode"); color: "#f3f6f8"; font.pixelSize: 26 * accessibilityStore.textScale; font.bold: true }
                    Item { Layout.fillWidth: true }
                    Button {
                        text: qsTr("Present")
                        enabled: explainStore.steps.length > 0
                        Accessible.name: qsTr("Present explanation steps")
                        onClicked: { explainRoot.currentIndex = 0; explainRoot.presenting = true }
                    }
                }
                Label {
                    text: qsTr("Build a short sequence of prompts and explanations, then present it one step at a time.")
                    color: "#aebdc6"; font.pixelSize: 16 * accessibilityStore.textScale; wrapMode: Text.Wrap; Layout.fillWidth: true
                }
                ComboBox {
                    id: explainLessonPicker
                    Layout.fillWidth: true
                    model: lessonStore.lessons
                    textRole: "title"
                    valueRole: "id"
                    Accessible.name: qsTr("Lesson for explanation steps")
                    onCurrentValueChanged: {
                        explainRoot.selectedLessonId = currentValue || ""
                        explainRoot.loadSelectedLesson()
                    }
                    Component.onCompleted: currentIndex = count > 0 ? 0 : -1
                }
                RowLayout {
                    Layout.fillWidth: true
                    TextField {
                        id: stepTitle
                        Layout.fillWidth: true
                        placeholderText: qsTr("Step title")
                        Accessible.name: qsTr("Explanation step title")
                        maximumLength: 100
                    }
                    Button {
                        text: qsTr("Add step")
                        enabled: explainRoot.selectedLessonId.length > 0
                        Accessible.name: qsTr("Add explanation step")
                        onClicked: {
                            if (explainStore.addStep(explainRoot.selectedLessonId, stepTitle.text,
                                                     stepPrompt.text, stepBody.text)) {
                                stepTitle.clear()
                                stepPrompt.clear()
                                stepBody.clear()
                                explainRoot.loadSelectedLesson()
                                window.statusMessage = qsTr("Explanation step saved on this device")
                            } else {
                                window.statusMessage = explainStore.lastError
                            }
                        }
                    }
                }
                TextField {
                    id: stepPrompt
                    Layout.fillWidth: true
                    placeholderText: qsTr("Prompt or question")
                    Accessible.name: qsTr("Explanation prompt")
                    maximumLength: 200
                }
                TextArea {
                    id: stepBody
                    Layout.fillWidth: true
                    Layout.preferredHeight: 100
                    placeholderText: qsTr("Explanation")
                    Accessible.name: qsTr("Explanation text")
                    wrapMode: TextEdit.Wrap
                }
                Label {
                    text: explainStore.lastError
                    color: "#ffb4a8"; visible: text.length > 0; wrapMode: Text.Wrap; Layout.fillWidth: true
                }
                ListView {
                    id: explanationList
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: explainStore.steps
                    spacing: 8
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                    delegate: Rectangle {
                        required property var modelData
                        required property int index
                        width: explanationList.width
                        height: 82
                        radius: 12
                        color: "#1b2a35"
                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 16
                            anchors.rightMargin: 12
                            Label {
                                text: (index + 1) + ". " + modelData.title + "\n" + modelData.prompt
                                color: "#f3f6f8"
                                font.pixelSize: 16 * accessibilityStore.textScale
                                wrapMode: Text.Wrap
                                Layout.fillWidth: true
                            }
                            Button {
                                text: qsTr("Present")
                                Accessible.name: qsTr("Present step ") + (index + 1)
                                onClicked: { explainRoot.currentIndex = index; explainRoot.presenting = true }
                            }
                        }
                    }
                    Label {
                        anchors.centerIn: parent
                        visible: explanationList.count === 0
                        text: qsTr("No steps yet. Add a prompt and explanation above.")
                        color: "#aebdc6"
                    }
                }
            }
        }
    }

    Component {
        id: multiViewPage

        Item {
            id: multiRoot
            property string selectedLessonId: lessonStore.lessons.length > 0 ? lessonStore.lessons[0].id : ""
            property var notes: []
            property var strokes: []
            property string inkColor: "#18324a"

            function refreshNotes() {
                if (selectedLessonId.length === 0) {
                    notes = []
                    return
                }
                notes = memoryStore.search(selectedLessonId, noteSearch.text)
            }

            Component.onCompleted: {
                strokes = boardStore.loadBoard()
                refreshNotes()
            }
            onStrokesChanged: drawingCanvas.requestPaint()

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 18
                spacing: 12

                RowLayout {
                    Layout.fillWidth: true
                    Button {
                        text: qsTr("Back")
                        Accessible.name: qsTr("Return to desktop")
                        onClicked: pageStack.pop()
                    }
                    Label {
                        text: qsTr("Multi-View")
                        color: "#f3f6f8"
                        font.pixelSize: 26 * accessibilityStore.textScale
                        font.bold: true
                    }
                    Item { Layout.fillWidth: true }
                    Button {
                        text: qsTr("Save board")
                        Accessible.name: qsTr("Save whiteboard from multi-view")
                        onClicked: {
                            if (boardStore.saveBoard(multiRoot.strokes))
                                window.statusMessage = qsTr("Whiteboard saved on this device")
                            else
                                window.statusMessage = boardStore.lastError()
                        }
                    }
                    Button {
                        text: qsTr("Clear")
                        onClicked: {
                            multiRoot.strokes = []
                            window.statusMessage = qsTr("Canvas cleared. Save board to replace the saved state.")
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 12

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.preferredWidth: multiRoot.width * 0.37
                        Layout.minimumWidth: 250
                        radius: 14
                        color: "#1b2a35"
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 16
                            spacing: 10
                            Label {
                                text: qsTr("Lesson notes")
                                color: "#f3f6f8"
                                font.pixelSize: 20 * accessibilityStore.textScale
                                font.bold: true
                            }
                            ComboBox {
                                id: multiLessonPicker
                                Layout.fillWidth: true
                                model: lessonStore.lessons
                                textRole: "title"
                                valueRole: "id"
                                Accessible.name: qsTr("Lesson shown in multi-view")
                                onCurrentValueChanged: {
                                    multiRoot.selectedLessonId = currentValue || ""
                                    multiRoot.refreshNotes()
                                }
                                Component.onCompleted: currentIndex = count > 0 ? 0 : -1
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                TextField {
                                    id: noteSearch
                                    Layout.fillWidth: true
                                    placeholderText: qsTr("Search notes")
                                    Accessible.name: qsTr("Search notes in selected lesson")
                                    onAccepted: multiRoot.refreshNotes()
                                }
                                Button {
                                    text: qsTr("Search")
                                    onClicked: multiRoot.refreshNotes()
                                }
                            }
                            Label {
                                text: memoryStore.lastError
                                color: "#ffb4a8"
                                visible: text.length > 0
                                wrapMode: Text.Wrap
                                Layout.fillWidth: true
                            }
                            ListView {
                                id: multiNotes
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                clip: true
                                model: multiRoot.notes
                                spacing: 8
                                boundsBehavior: Flickable.StopAtBounds
                                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                                delegate: Rectangle {
                                    required property var modelData
                                    width: multiNotes.width
                                    height: Math.max(68, noteContents.implicitHeight + 18)
                                    radius: 10
                                    color: "#243b47"
                                    ColumnLayout {
                                        id: noteContents
                                        anchors.fill: parent
                                        anchors.margins: 10
                                        Label {
                                            text: modelData.title
                                            color: "#f3f6f8"
                                            font.pixelSize: 16 * accessibilityStore.textScale
                                            font.bold: true
                                            wrapMode: Text.Wrap
                                            Layout.fillWidth: true
                                        }
                                        Label {
                                            text: modelData.body
                                            color: "#c2d0d7"
                                            font.pixelSize: 14 * accessibilityStore.textScale
                                            wrapMode: Text.Wrap
                                            Layout.fillWidth: true
                                        }
                                    }
                                }
                                Label {
                                    anchors.centerIn: parent
                                    visible: multiNotes.count === 0
                                    text: qsTr("No matching notes in this lesson.")
                                    color: "#aebdc6"
                                }
                            }
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.preferredWidth: multiRoot.width * 0.63
                        spacing: 10

                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                text: qsTr("Whiteboard")
                                color: "#f3f6f8"
                                font.pixelSize: 20 * accessibilityStore.textScale
                                font.bold: true
                            }
                            Item { Layout.fillWidth: true }
                            Button { text: qsTr("Ink"); onClicked: multiRoot.inkColor = "#18324a" }
                            Button { text: qsTr("Red"); onClicked: multiRoot.inkColor = "#b8323c" }
                            Button { text: qsTr("Green"); onClicked: multiRoot.inkColor = "#1f7a68" }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            radius: 12
                            color: "#f7f7f2"
                            clip: true
                            Canvas {
                                id: drawingCanvas
                                anchors.fill: parent
                                anchors.margins: 2
                                onPaint: {
                                    const context = getContext("2d")
                                    context.clearRect(0, 0, width, height)
                                    context.fillStyle = "#f7f7f2"
                                    context.fillRect(0, 0, width, height)
                                    for (let index = 0; index < multiRoot.strokes.length; ++index) {
                                        const stroke = multiRoot.strokes[index]
                                        if (!stroke.points || stroke.points.length === 0)
                                            continue
                                        context.beginPath()
                                        context.strokeStyle = stroke.color
                                        context.fillStyle = stroke.color
                                        context.lineWidth = Math.max(2, stroke.width * width)
                                        context.lineCap = "round"
                                        context.lineJoin = "round"
                                        const first = stroke.points[0]
                                        context.moveTo(first.x * width, first.y * height)
                                        if (stroke.points.length === 1) {
                                            context.arc(first.x * width, first.y * height,
                                                        context.lineWidth / 2, 0, Math.PI * 2)
                                            context.fill()
                                        } else {
                                            for (let point = 1; point < stroke.points.length; ++point)
                                                context.lineTo(stroke.points[point].x * width,
                                                               stroke.points[point].y * height)
                                            context.stroke()
                                        }
                                    }
                                }
                                MouseArea {
                                    anchors.fill: parent
                                    preventStealing: true
                                    function normalizedPoint(x, y) {
                                        return { "x": Math.max(0, Math.min(1, x / width)),
                                                 "y": Math.max(0, Math.min(1, y / height)) }
                                    }
                                    onPressed: function(mouse) {
                                        const next = multiRoot.strokes.slice()
                                        next.push({ "color": multiRoot.inkColor, "width": 0.004,
                                                    "points": [normalizedPoint(mouse.x, mouse.y)] })
                                        multiRoot.strokes = next
                                    }
                                    onPositionChanged: function(mouse) {
                                        if (!pressed || multiRoot.strokes.length === 0)
                                            return
                                        const next = multiRoot.strokes.slice()
                                        const active = next.pop()
                                        const points = active.points.slice()
                                        points.push(normalizedPoint(mouse.x, mouse.y))
                                        next.push({ "color": active.color, "width": active.width, "points": points })
                                        multiRoot.strokes = next
                                    }
                                }
                            }
                        }
                        Label {
                            text: qsTr("Notes are local to the selected lesson. The board uses the shared saved whiteboard.")
                            color: "#9fb4c2"
                            font.pixelSize: 13 * accessibilityStore.textScale
                            wrapMode: Text.Wrap
                            Layout.fillWidth: true
                        }
                    }
                }
            }
        }
    }

    Component {
        id: boardPage

        Item {
            id: boardRoot

            property var strokes: []
            property string inkColor: "#18324a"

            Component.onCompleted: {
                strokes = boardStore.loadBoard()
                if (boardStore.lastError().length > 0) {
                    window.statusMessage = boardStore.lastError()
                }
            }

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 18
                spacing: 12

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    Button {
                        text: qsTr("Back")
                        onClicked: pageStack.pop()
                        Accessible.name: qsTr("Return to desktop")
                    }

                    Button {
                        text: qsTr("Save")
                        onClicked: {
                            if (boardStore.saveBoard(boardRoot.strokes)) {
                                window.statusMessage = qsTr("Board saved on this device")
                            } else {
                                window.statusMessage = boardStore.lastError()
                            }
                        }
                    }

                    Button {
                        text: qsTr("Clear")
                        onClicked: {
                            boardRoot.strokes = []
                            drawingCanvas.requestPaint()
                            window.statusMessage = qsTr("Canvas cleared. Save to replace the saved board.")
                        }
                    }

                    Item {
                        Layout.fillWidth: true
                    }

                    Button {
                        text: qsTr("Ink")
                        onClicked: boardRoot.inkColor = "#18324a"
                    }

                    Button {
                        text: qsTr("Red")
                        onClicked: boardRoot.inkColor = "#b8323c"
                    }

                    Button {
                        text: qsTr("Green")
                        onClicked: boardRoot.inkColor = "#1f7a68"
                    }
                }

                Label {
                    text: qsTr("Draw with touch or a mouse. Save stores this board locally.")
                    color: "#aebdc6"
                    font.pixelSize: 14 * accessibilityStore.textScale
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 12
                    color: "#f7f7f2"
                    clip: true

                    Canvas {
                        id: drawingCanvas
                        anchors.fill: parent
                        anchors.margins: 2

                        onPaint: {
                            const context = getContext("2d")
                            context.clearRect(0, 0, width, height)
                            context.fillStyle = "#f7f7f2"
                            context.fillRect(0, 0, width, height)

                            for (let strokeIndex = 0; strokeIndex < boardRoot.strokes.length; ++strokeIndex) {
                                const stroke = boardRoot.strokes[strokeIndex]
                                const points = stroke.points
                                if (!points || points.length === 0)
                                    continue

                                context.beginPath()
                                context.strokeStyle = stroke.color
                                context.fillStyle = stroke.color
                                context.lineWidth = Math.max(2, stroke.width * width)
                                context.lineCap = "round"
                                context.lineJoin = "round"

                                const first = points[0]
                                context.moveTo(first.x * width, first.y * height)

                                if (points.length === 1) {
                                    context.arc(first.x * width, first.y * height,
                                                context.lineWidth / 2, 0, Math.PI * 2)
                                    context.fill()
                                } else {
                                    for (let pointIndex = 1; pointIndex < points.length; ++pointIndex) {
                                        const point = points[pointIndex]
                                        context.lineTo(point.x * width, point.y * height)
                                    }
                                    context.stroke()
                                }
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            preventStealing: true

                            function normalizedPoint(x, y) {
                                return {
                                    "x": Math.max(0, Math.min(1, x / width)),
                                    "y": Math.max(0, Math.min(1, y / height))
                                }
                            }

                            onPressed: function(mouse) {
                                const nextStrokes = boardRoot.strokes.slice()
                                nextStrokes.push({
                                    "color": boardRoot.inkColor,
                                    "width": 0.004,
                                    "points": [normalizedPoint(mouse.x, mouse.y)]
                                })
                                boardRoot.strokes = nextStrokes
                                drawingCanvas.requestPaint()
                            }

                            onPositionChanged: function(mouse) {
                                if (!pressed || boardRoot.strokes.length === 0)
                                    return

                                const nextStrokes = boardRoot.strokes.slice()
                                const currentStroke = nextStrokes.pop()
                                const nextPoints = currentStroke.points.slice()
                                nextPoints.push(normalizedPoint(mouse.x, mouse.y))
                                nextStrokes.push({
                                    "color": currentStroke.color,
                                    "width": currentStroke.width,
                                    "points": nextPoints
                                })
                                boardRoot.strokes = nextStrokes
                                drawingCanvas.requestPaint()
                            }
                        }
                    }
                }
            }
        }
    }

    Component {
        id: firstBootPage

        Item {
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 28
                spacing: 18

                Label {
                    text: qsTr("Welcome to SmartTouch")
                    color: "#f3f6f8"
                    font.pixelSize: 30 * accessibilityStore.textScale
                    font.bold: true
                    Layout.fillWidth: true
                    Accessible.heading: Accessible.H1
                }

                Label {
                    text: qsTr("Set up this classroom display. Your name and preferences are stored locally and remain available offline.")
                    color: "#b8c8d0"
                    font.pixelSize: 17 * accessibilityStore.textScale
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                }

                Label {
                    text: qsTr("Device name")
                    color: "#f3f6f8"
                    font.pixelSize: 18 * accessibilityStore.textScale
                    font.bold: true
                }

                TextField {
                    id: firstBootName
                    Layout.fillWidth: true
                    Layout.maximumWidth: 720
                    text: firstBootStore.deviceName
                    placeholderText: qsTr("For example: Room 1 Display")
                    maximumLength: 48
                    Accessible.name: qsTr("Classroom device name")
                }

                Label {
                    text: qsTr("Display detected: %1").arg(settingsStore.displayResolution)
                    color: "#b8c8d0"
                    font.pixelSize: 16 * accessibilityStore.textScale
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                }

                Label {
                    text: qsTr("Language: English (available in this release)")
                    color: "#b8c8d0"
                    font.pixelSize: 16 * accessibilityStore.textScale
                    Layout.fillWidth: true
                }

                Item { Layout.fillHeight: true }

                Label {
                    text: qsTr("Cloud sync can be configured later in Classroom Bridge. It requires your own HTTPS relay and credentials; setup works without a network.")
                    color: "#b8c8d0"
                    font.pixelSize: 15 * accessibilityStore.textScale
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                }

                RowLayout {
                    Layout.fillWidth: true
                    Button {
                        text: qsTr("Continue to SmartTouch")
                        Accessible.name: qsTr("Complete first-run setup")
                        onClicked: {
                            if (firstBootStore.completeSetup(firstBootName.text)) {
                                pageStack.replace(homePage)
                                window.statusMessage = qsTr("Setup saved on this device")
                            } else {
                                window.statusMessage = qsTr("Enter a device name with at least one visible character")
                            }
                        }
                    }
                    Item { Layout.fillWidth: true }
                }
            }
        }
    }


    Component {
        id: accessibilityPage
        Item {
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 24
                spacing: 18
                RowLayout {
                    Layout.fillWidth: true
                    Button { text: qsTr("Back"); Accessible.name: qsTr("Return to desktop"); onClicked: pageStack.pop() }
                    Label { text: qsTr("Accessibility"); color: "#f3f6f8"; font.pixelSize: 26 * accessibilityStore.textScale; font.bold: true }
                    Item { Layout.fillWidth: true }
                }
                Label {
                    text: qsTr("Adjust reading size and contrast. These preferences are stored locally and work offline.")
                    color: "#b8c8d0"; font.pixelSize: 16 * accessibilityStore.textScale
                    wrapMode: Text.Wrap; Layout.fillWidth: true
                }
                Label {
                    text: qsTr("Text size: %1%").arg(Math.round(accessibilityStore.textScale * 100))
                    color: "#f3f6f8"; font.pixelSize: 18 * accessibilityStore.textScale
                }
                Slider {
                    Layout.fillWidth: true; Layout.maximumWidth: 720; from: 1.0; to: 1.6; stepSize: 0.1
                    value: accessibilityStore.textScale; Accessible.name: qsTr("Text size")
                    onMoved: accessibilityStore.setTextScale(value)
                }
                Switch {
                    text: qsTr("High contrast"); checked: accessibilityStore.highContrast
                    Accessible.name: qsTr("High contrast display")
                    onToggled: accessibilityStore.setHighContrast(checked)
                }
                Label {
                    text: qsTr("Text scaling applies throughout the SmartTouch interface. High contrast changes the application background to black.")
                    color: "#b8c8d0"; font.pixelSize: 15 * accessibilityStore.textScale
                    wrapMode: Text.Wrap; Layout.fillWidth: true
                }
                Item { Layout.fillHeight: true }
            }
        }
    }


    Component {
        id: securityPage
        Item {
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 24
                spacing: 14
                RowLayout {
                    Layout.fillWidth: true
                    Button { text: qsTr("Back"); Accessible.name: qsTr("Return to desktop"); onClicked: pageStack.pop() }
                    Label { text: qsTr("Security and Users"); color: "#f3f6f8"; font.pixelSize: 26 * accessibilityStore.textScale; font.bold: true }
                    Item { Layout.fillWidth: true }
                }
                Label {
                    text: qsTr("Create local SmartTouch profiles for classroom organization. These profiles do not create Linux accounts or change operating-system permissions.")
                    color: "#b8c8d0"; font.pixelSize: 15 * accessibilityStore.textScale
                    wrapMode: Text.Wrap; Layout.fillWidth: true
                }
                RowLayout {
                    Layout.fillWidth: true
                    TextField { id: profileName; placeholderText: qsTr("Name"); maximumLength: 64; Layout.fillWidth: true; Accessible.name: qsTr("Profile name") }
                    ComboBox { id: profileRole; model: [qsTr("Teacher"), qsTr("Student")]; Accessible.name: qsTr("Profile role") }
                }
                RowLayout {
                    Layout.fillWidth: true
                    TextField { id: profilePin; placeholderText: qsTr("Passphrase (10+ characters)"); echoMode: TextInput.Password; maximumLength: 128; Layout.fillWidth: true; Accessible.name: qsTr("Profile passphrase") }
                    Button {
                        text: qsTr("Add profile")
                        Accessible.name: qsTr("Add local profile")
                        onClicked: {
                            if (securityStore.addProfile(profileName.text, profileRole.currentIndex === 0 ? "teacher" : "student", profilePin.text)) {
                                profileName.clear(); profilePin.clear(); securityStore.refresh()
                            }
                        }
                    }
                }
                Label { text: securityStore.lastError; visible: text.length > 0; color: "#ffb4a8"; wrapMode: Text.Wrap; Layout.fillWidth: true }
                ListView {
                    id: profilesView
                    Layout.fillWidth: true; Layout.fillHeight: true; clip: true
                    model: securityStore.profiles; spacing: 8
                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                    delegate: Rectangle {
                        required property var modelData
                        width: profilesView.width; height: 68; radius: 10; color: "#243b47"
                        RowLayout {
                            anchors.fill: parent; anchors.margins: 12
                            ColumnLayout {
                                Layout.fillWidth: true; spacing: 2
                                Label { text: modelData.name; color: "#f3f6f8"; font.pixelSize: 16 * accessibilityStore.textScale; font.bold: true }
                                Label { text: modelData.role; color: "#b8c8d0"; font.pixelSize: 13 * accessibilityStore.textScale }
                            }
                            Button { text: qsTr("Remove"); Accessible.name: qsTr("Remove profile %1").arg(modelData.name); onClicked: securityStore.removeProfile(modelData.id) }
                        }
                    }
                    Label { anchors.centerIn: parent; visible: profilesView.count === 0; text: qsTr("No local profiles yet."); color: "#b8c8d0" }
                }
                Label {
                    text: qsTr("Passphrases are stored as salted PBKDF2-SHA-256 digests in a user-only local file. Profiles are not authentication for Linux or cloud services.")
                    color: "#9fb4c2"; font.pixelSize: 13 * accessibilityStore.textScale
                    wrapMode: Text.Wrap; Layout.fillWidth: true
                }
            }
        }
    }


    Component {
        id: originalityPage
        Item {
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 20
                spacing: 10
                RowLayout {
                    Layout.fillWidth: true
                    Button { text: qsTr("Back"); Accessible.name: qsTr("Return to desktop"); onClicked: pageStack.pop() }
                    Label { text: qsTr("Originality Lab"); color: "#f3f6f8"; font.pixelSize: 26 * accessibilityStore.textScale; font.bold: true }
                    Item { Layout.fillWidth: true }
                }
                Label {
                    text: qsTr("Record where lesson materials came from and keep a dated, teacher-entered revision history.")
                    color: "#b8c8d0"; font.pixelSize: 15 * accessibilityStore.textScale
                    wrapMode: Text.Wrap; Layout.fillWidth: true
                }
                ComboBox {
                    id: originalityLesson
                    Layout.fillWidth: true; Layout.maximumWidth: 720
                    model: lessonStore.lessons; textRole: "title"
                    Accessible.name: qsTr("Lesson for source and revision records")
                    onActivated: originalityStore.load(lessonStore.lessons[currentIndex].id)
                }
                Label {
                    visible: lessonStore.lessons.length === 0
                    text: qsTr("Create a LessonSpace workspace before recording sources.")
                    color: "#ffcf70"; wrapMode: Text.Wrap; Layout.fillWidth: true
                }
                RowLayout {
                    Layout.fillWidth: true
                    TextField { id: sourceTitle; placeholderText: qsTr("Source title (required)"); maximumLength: 160; Layout.fillWidth: true; Accessible.name: qsTr("Source title") }
                    TextField { id: sourceCreator; placeholderText: qsTr("Author or organization"); maximumLength: 120; Layout.fillWidth: true; Accessible.name: qsTr("Source author or organization") }
                }
                RowLayout {
                    Layout.fillWidth: true
                    TextField { id: sourceUrl; placeholderText: qsTr("HTTPS or HTTP link (optional)"); maximumLength: 512; Layout.fillWidth: true; Accessible.name: qsTr("Source web link") }
                    Button {
                        text: qsTr("Add source"); enabled: lessonStore.lessons.length > 0
                        Accessible.name: qsTr("Save source citation")
                        onClicked: {
                            if (originalityStore.addSource(sourceTitle.text, sourceCreator.text, sourceUrl.text)) {
                                sourceTitle.clear(); sourceCreator.clear(); sourceUrl.clear()
                            }
                        }
                    }
                }
                TextField {
                    id: revisionText; Layout.fillWidth: true
                    placeholderText: qsTr("Revision note (what changed or was reviewed)")
                    maximumLength: 240; Accessible.name: qsTr("Lesson revision note")
                }
                Button {
                    text: qsTr("Record revision"); enabled: lessonStore.lessons.length > 0
                    Accessible.name: qsTr("Record lesson revision")
                    onClicked: { if (originalityStore.addRevision(revisionText.text)) revisionText.clear() }
                }
                Label { text: originalityStore.lastError; visible: text.length > 0; color: "#ffb4a8"; wrapMode: Text.Wrap; Layout.fillWidth: true }
                SplitView {
                    Layout.fillWidth: true; Layout.fillHeight: true; orientation: Qt.Horizontal
                    ListView {
                        SplitView.preferredWidth: parent.width * 0.48
                        clip: true; model: originalityStore.sources; spacing: 6
                        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                        delegate: Rectangle {
                            required property var modelData
                            width: parent.width; height: sourceInfo.implicitHeight + 18; radius: 8; color: "#243b47"
                            ColumnLayout {
                                id: sourceInfo; anchors.fill: parent; anchors.margins: 9; spacing: 3
                                Label { text: modelData.title; color: "#f3f6f8"; font.bold: true; wrapMode: Text.Wrap; Layout.fillWidth: true }
                                Label { text: modelData.creator; color: "#c2d0d7"; wrapMode: Text.Wrap; Layout.fillWidth: true }
                                Label { text: modelData.url; color: "#8cd4f5"; wrapMode: Text.Wrap; Layout.fillWidth: true; visible: text.length > 0 }
                            }
                        }
                    }
                    ListView {
                        SplitView.preferredWidth: parent.width * 0.52
                        clip: true; model: originalityStore.revisions; spacing: 6
                        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                        delegate: Rectangle {
                            required property var modelData
                            width: parent.width; height: revisionInfo.implicitHeight + 18; radius: 8; color: "#243b47"
                            ColumnLayout {
                                id: revisionInfo; anchors.fill: parent; anchors.margins: 9; spacing: 3
                                Label { text: modelData.date; color: "#8cd4f5"; font.pixelSize: 12 * accessibilityStore.textScale; wrapMode: Text.Wrap; Layout.fillWidth: true }
                                Label { text: modelData.note; color: "#f3f6f8"; wrapMode: Text.Wrap; Layout.fillWidth: true }
                            }
                        }
                    }
                }
                Label {
                    text: qsTr("Records are manually entered and stored locally. They do not determine authorship, detect plagiarism, or certify originality.")
                    color: "#9fb4c2"; font.pixelSize: 13 * accessibilityStore.textScale
                    wrapMode: Text.Wrap; Layout.fillWidth: true
                }
            }
        }
    }


    Component {
        id: backupPage
        Item {
            FolderDialog {
                id: backupFolderPicker
                title: qsTr("Choose a folder for the encrypted backup")
                onAccepted: backupStore.createBackup(selectedFolder.toLocalFile(), backupPassphrase.text)
            }
            FolderDialog {
                id: restoreFolderPicker
                title: qsTr("Choose an encrypted SmartTouch backup folder")
                onAccepted: backupStore.restoreBackup(selectedFolder.toLocalFile(), recoveryTarget.text, backupPassphrase.text)
            }
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 22
                spacing: 12
                RowLayout {
                    Layout.fillWidth: true
                    Button { text: qsTr("Back"); Accessible.name: qsTr("Return to desktop"); onClicked: pageStack.pop() }
                    Label { text: qsTr("Backup and Recovery"); color: "#f3f6f8"; font.pixelSize: 26 * accessibilityStore.textScale; font.bold: true }
                    Item { Layout.fillWidth: true }
                }
                Label {
                    text: qsTr("Back up classroom application data to removable storage. A passphrase of at least 12 characters encrypts the backup.")
                    color: "#b8c8d0"; font.pixelSize: 15 * accessibilityStore.textScale
                    wrapMode: Text.Wrap; Layout.fillWidth: true
                }
                TextField {
                    id: backupPassphrase
                    placeholderText: qsTr("Backup passphrase (12+ characters)")
                    echoMode: TextInput.Password; maximumLength: 128
                    Layout.fillWidth: true; Layout.maximumWidth: 720
                    Accessible.name: qsTr("Backup encryption passphrase")
                }
                RowLayout {
                    Layout.fillWidth: true
                    Button { text: qsTr("Create encrypted backup"); Accessible.name: qsTr("Create encrypted backup"); onClicked: backupFolderPicker.open() }
                    Item { Layout.fillWidth: true }
                }
                Label {
                    text: qsTr("Recover into a new folder")
                    color: "#f3f6f8"; font.pixelSize: 18 * accessibilityStore.textScale; font.bold: true
                }
                TextField {
                    id: recoveryTarget
                    placeholderText: qsTr("Recovery destination folder path")
                    Layout.fillWidth: true; maximumLength: 1024
                    Accessible.name: qsTr("Recovery destination folder")
                }
                Button {
                    text: qsTr("Choose backup and recover files")
                    Accessible.name: qsTr("Choose backup and recover files")
                    onClicked: restoreFolderPicker.open()
                }
                Label {
                    text: qsTr("Restore writes recovered files into a new directory and leaves the active application data untouched. It does not restore settings or the operating system.")
                    color: "#b8c8d0"; font.pixelSize: 14 * accessibilityStore.textScale
                    wrapMode: Text.Wrap; Layout.fillWidth: true
                }
                Label {
                    text: backupStore.lastError.length > 0 ? backupStore.lastError : backupStore.status
                    color: backupStore.lastError.length > 0 ? "#ffb4a8" : "#7cd0bd"
                    wrapMode: Text.Wrap; Layout.fillWidth: true
                }
                Item { Layout.fillHeight: true }
            }
        }
    }

}
