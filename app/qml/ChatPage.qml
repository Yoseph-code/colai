import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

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
                width: list.width
                height: bubble.height
                Rectangle {
                    id: bubble
                    anchors.right: fromMe ? parent.right : undefined
                    anchors.left: fromMe ? undefined : parent.left
                    width: Math.min(label.implicitWidth + 28, list.width * 0.78)
                    height: label.implicitHeight + 20
                    radius: 16
                    color: fromMe ? chat.brand : "#10283f"
                    border.color: fromMe ? chat.brand : "#2b4a73"
                    border.width: 1
                    Text {
                        id: label
                        anchors.centerIn: parent
                        width: parent.width - 28
                        text: body
                        color: "white"; font.pixelSize: 15
                        wrapMode: Text.WordWrap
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

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            TextField {
                id: input
                Layout.fillWidth: true
                implicitHeight: 50
                placeholderText: qsTr("Mensagem para %1").arg(chat.deviceName)
                color: "white"; font.pixelSize: 15
                background: Rectangle {
                    radius: 25
                    color: "#10283f"
                    border.color: "#2b4a73"; border.width: 1
                }
                onAccepted: sendButton.clicked()
            }
            Button {
                id: sendButton
                implicitWidth: 50; implicitHeight: 50
                background: Rectangle {
                    radius: 25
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
