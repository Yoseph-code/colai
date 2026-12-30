import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import QtMultimedia

// Chat com um aparelho conectado. As mensagens ficam salvas no
// SQLite local (tabela messages); quando a conexão direta com o
// aparelho entrar, o envio passa a ir aparelho a aparelho.
Item {
    id: chat

    property string deviceName: ""
    property string deviceKind: ""
    signal backRequested()

    readonly property color brand: "#1d6ff2"
    readonly property color brand2: "#00c2ff"
    readonly property color blip: "#2ee6a8"

    function reload() {
        messageModel.clear()
        const rows = accountStore.messagesFor(deviceName)
        for (let i = 0; i < rows.length; ++i)
            messageModel.append(rows[i])
        list.positionViewAtEnd()
    }
    onDeviceNameChanged: if (deviceName !== "") reload()

    property bool recording: false
    property bool showAttachOptions: false
    property string recordingPath: ""
    function toggleRecording() {
        if (recording) {
            recorder.stop()
            recording = false
            if (accountStore.sendAttachment(deviceName, recordingPath, "audio"))
                reload()
        } else {
            recordingPath = accountStore.newRecordingPath()
            recorder.outputLocation = "file:///" + recordingPath
            recorder.record()
            recording = true
        }
    }

    FileDialog {
        id: fileDialog
        title: qsTr("Enviar arquivo")
        onAccepted: {
            if (accountStore.sendAttachment(chat.deviceName,
                                            selectedFile.toString(), "file"))
                chat.reload()
        }
    }
    FileDialog {
        id: imageDialog
        title: qsTr("Enviar imagem")
        nameFilters: [qsTr("Imagens (*.png *.jpg *.jpeg *.gif *.webp *.bmp)")]
        onAccepted: {
            if (accountStore.sendAttachment(chat.deviceName,
                                            selectedFile.toString(), "image"))
                chat.reload()
        }
    }
    property string playingPath: ""
    function fmtTime(ms) {
        const t = Math.max(0, Math.floor(ms / 1000))
        return Math.floor(t / 60) + ":" + String(t % 60).padStart(2, "0")
    }
    MediaPlayer {
        id: player
        audioOutput: AudioOutput {}
        onPlaybackStateChanged: {
            if (playbackState === MediaPlayer.StoppedState)
                chat.playingPath = ""
        }
    }
    CaptureSession {
        audioInput: AudioInput {}
        recorder: MediaRecorder { id: recorder }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            Rectangle {
                width: 40; height: 40; radius: 20
                color: "#10283f"
                border.color: chat.brand2; border.width: 1
                Text {
                    anchors.centerIn: parent
                    text: "←"; color: "white"; font.pixelSize: 18; font.bold: true
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: chat.backRequested()
                }
            }
            Rectangle {
                width: 44; height: 44; radius: 22
                color: "#0a2e22"
                border.color: chat.blip; border.width: 2
                Text {
                    anchors.centerIn: parent
                    text: chat.deviceKind === "Celular" ? "▯"
                        : chat.deviceKind === "Tablet" ? "▭" : "▢"
                    color: "white"; font.pixelSize: 18
                }
            }
            ColumnLayout {
                spacing: 0
                Text {
                    text: chat.deviceName
                    color: "white"; font.pixelSize: 18; font.bold: true
                }
                Text {
                    text: qsTr("Conectado · salvo nos seus registros")
                    color: chat.blip; font.pixelSize: 12
                }
            }
            Item { Layout.fillWidth: true }
        }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 8
            model: ListModel { id: messageModel }
            delegate: Item {
                required property bool fromMe
                required property string body
                required property string type
                required property string filePath
                required property string fileName
                required property real fileSize
                width: list.width
                height: bubble.height
                Rectangle {
                    id: bubble
                    anchors.right: fromMe ? parent.right : undefined
                    anchors.left: fromMe ? undefined : parent.left
                    width: (type === "image" || type === "audio") ? Math.min(280, list.width * 0.82)
                         : Math.min(Math.max(label.implicitWidth, fileLabel.implicitWidth) + 28,
                                    list.width * 0.78)
                    height: content.height + 20
                    radius: 16
                    color: fromMe ? chat.brand : "#10283f"
                    border.color: fromMe ? chat.brand : "#2b4a73"
                    border.width: 1
                    Column {
                        id: content
                        anchors.centerIn: parent
                        width: parent.width - 24
                        spacing: 6
                        Image {
                            visible: type === "image"
                            width: parent.width
                            height: visible ? width * 0.72 : 0
                            source: visible ? "file:///" + filePath : ""
                            fillMode: Image.PreserveAspectCrop
                        }
                        Text {
                            id: label
                            visible: type === "text"
                            width: parent.width
                            text: body
                            color: "white"; font.pixelSize: 15
                            wrapMode: Text.WordWrap
                        }
                        Text {
                            id: fileLabel
                            visible: type === "file" || type === "image"
                            width: parent.width
                            text: (type === "image" ? "🖼 " : type === "audio" ? "🎙 " : "📎 ")
                                  + fileName + "\n"
                                  + (fileSize >= 1048576
                                     ? (fileSize / 1048576).toFixed(1).replace(".", ",") + " MB"
                                     : Math.max(1, Math.round(fileSize / 1024)) + " KB")
                                  + qsTr(" · tocar para abrir")
                            color: "white"; font.pixelSize: 14
                            wrapMode: Text.WordWrap
                        }

                        // Player de áudio dentro do app: play/pause, barra e tempo
                        Row {
                            visible: type === "audio"
                            width: parent.width
                            spacing: 10
                            Rectangle {
                                width: 44; height: 44; radius: 22
                                color: "white"
                                Text {
                                    anchors.centerIn: parent
                                    text: (chat.playingPath === filePath
                                           && player.playbackState === MediaPlayer.PlayingState)
                                          ? "❚❚" : "▶"
                                    color: chat.brand
                                    font.pixelSize: 16; font.bold: true
                                }
                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: {
                                        if (chat.playingPath === filePath) {
                                            if (player.playbackState === MediaPlayer.PlayingState)
                                                player.pause()
                                            else
                                                player.play()
                                        } else {
                                            chat.playingPath = filePath
                                            player.source = "file:///" + filePath
                                            player.play()
                                        }
                                    }
                                }
                            }
                            Column {
                                width: parent.width - 54
                                spacing: 6
                                anchors.verticalCenter: parent.verticalCenter
                                Rectangle {
                                    id: track
                                    width: parent.width; height: 6; radius: 3
                                    color: "#ffffff55"
                                    Rectangle {
                                        height: parent.height; radius: 3
                                        color: "white"
                                        width: (chat.playingPath === filePath && player.duration > 0)
                                               ? parent.width * player.position / player.duration : 0
                                    }
                                    MouseArea {
                                        anchors.fill: parent
                                        enabled: chat.playingPath === filePath && player.duration > 0
                                        onClicked: mouse => player.position =
                                            player.duration * mouse.x / track.width
                                    }
                                }
                                Text {
                                    text: chat.playingPath === filePath
                                          ? chat.fmtTime(player.position) + " / " + chat.fmtTime(player.duration)
                                          : "🎙 " + fileName
                                    color: "white"; font.pixelSize: 12
                                    elide: Text.ElideRight
                                    width: parent.width
                                }
                            }
                        }
                    }
                    MouseArea {
                        anchors.fill: parent
                        enabled: type === "file" || type === "image"
                        onClicked: Qt.openUrlExternally("file:///" + filePath)
                    }
                }
            }
            Text {
                anchors.centerIn: parent
                visible: messageModel.count === 0
                width: parent.width - 48
                text: qsTr("Vocês estão conectados. Manda a primeira mensagem — ela fica salva neste aparelho.")
                color: "#7f93b8"; font.pixelSize: 14
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
            }
        }

        // Opções do botão + (arquivo, imagem), estilo Muse
        Rectangle {
            Layout.fillWidth: true
            visible: chat.showAttachOptions
            implicitHeight: visible ? 118 : 0
            radius: 18
            color: "#10283f"
            border.color: "#2b4a73"; border.width: 1
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 8
                spacing: 4
                Repeater {
                    model: [
                        { icon: "📎", label: qsTr("Enviar arquivo"), action: "file" },
                        { icon: "🖼", label: qsTr("Enviar imagem"), action: "image" }
                    ]
                    delegate: Rectangle {
                        required property var modelData
                        Layout.fillWidth: true
                        implicitHeight: 46
                        radius: 12
                        color: "transparent"
                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 14
                            spacing: 12
                            Text {
                                Layout.preferredWidth: 28
                                text: modelData.icon
                                font.pixelSize: 18
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            Text {
                                Layout.fillWidth: true
                                text: modelData.label
                                color: "white"; font.pixelSize: 15
                                verticalAlignment: Text.AlignVCenter
                            }
                        }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: {
                                chat.showAttachOptions = false
                                if (modelData.action === "file") fileDialog.open()
                                else imageDialog.open()
                            }
                        }
                    }
                }
            }
        }

        // Barra de mensagem estilo Muse: + | texto | áudio | enviar
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 62
            radius: 31
            color: "#10283f"
            border.color: "#2b4a73"; border.width: 1
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 8
                anchors.rightMargin: 8
                spacing: 6

                Rectangle {
                    implicitWidth: 44; implicitHeight: 44; radius: 22
                    color: chat.showAttachOptions ? chat.brand : "transparent"
                    Text {
                        anchors.centerIn: parent
                        text: "+"; color: "white"
                        font.pixelSize: 28; font.bold: true
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        rotation: chat.showAttachOptions ? 45 : 0
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: chat.showAttachOptions = !chat.showAttachOptions
                    }
                }
                TextField {
                    id: input
                    Layout.fillWidth: true
                    placeholderText: chat.recording
                        ? qsTr("Gravando áudio…")
                        : qsTr("Mensagem")
                    color: "white"; font.pixelSize: 15
                    verticalAlignment: TextInput.AlignVCenter
                    leftPadding: 6; rightPadding: 6
                    background: Rectangle { color: "transparent" }
                    onAccepted: sendButton.clicked()
                }
                Rectangle {
                    implicitWidth: 44; implicitHeight: 44; radius: 22
                    color: chat.recording ? "#d93a4e" : "transparent"
                    Text {
                        anchors.centerIn: parent
                        text: chat.recording ? "⏹" : "🎙"
                        font.pixelSize: 19
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: chat.toggleRecording()
                    }
                }
                Button {
                    id: sendButton
                    implicitWidth: 46; implicitHeight: 46
                    enabled: input.text.trim() !== ""
                    opacity: enabled ? 1.0 : 0.45
                    background: Rectangle {
                        radius: 23
                        gradient: Gradient {
                            GradientStop { position: 0; color: chat.brand2 }
                            GradientStop { position: 1; color: chat.brand }
                        }
                    }
                    contentItem: Text {
                        text: "➤"; color: "white"; font.pixelSize: 18
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: {
                        if (input.text.trim() === "") return
                        if (accountStore.sendMessage(chat.deviceName, input.text)) {
                            input.text = ""
                            chat.reload()
                        }
                    }
                }
            }
        }
    }
}
