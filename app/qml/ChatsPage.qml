import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Tela própria de chats: só os aparelhos já conectados
// (registros de conexões no SQLite local), do mais recente
// para o mais antigo. Tocar num item abre o chat dele.
Item {
    id: page

    readonly property color brand: "#1d6ff2"
    readonly property color brand2: "#00c2ff"
    readonly property color blip: "#2ee6a8"

    property var connectedChats: []
    function refresh() { connectedChats = accountStore.connections() }
    Component.onCompleted: refresh()
    onVisibleChanged: if (visible) refresh()

    signal backRequested()
    signal chatRequested(string deviceName, string deviceKind)

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            Rectangle {
                implicitWidth: 42; implicitHeight: 42; radius: 21
                color: "#10283f"
                border.color: page.brand2; border.width: 1
                Text {
                    anchors.centerIn: parent
                    text: "←"; color: "white"
                    font.pixelSize: 18; font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: page.backRequested()
                }
            }
            ColumnLayout {
                spacing: 0
                Text {
                    text: qsTr("Chats conectados")
                    color: "white"; font.pixelSize: 24; font.bold: true
                }
                Text {
                    text: qsTr("Só os aparelhos que você já conectou.")
                    color: "#aab0d4"; font.pixelSize: 13
                }
            }
        }

        Text {
            visible: page.connectedChats.length === 0
            Layout.fillWidth: true
            Layout.topMargin: 24
            text: qsTr("Nenhum aparelho conectado ainda.\nVolte ao minimapa, toque num aparelho e conecte para começar um chat.")
            color: "#7f93b8"; font.pixelSize: 14
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }

        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 8
            model: page.connectedChats
            delegate: Rectangle {
                required property var modelData
                width: ListView.view.width
                height: 68
                radius: 18
                color: "#10283f"
                border.color: "#2b4a73"; border.width: 1
                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 14
                    anchors.rightMargin: 14
                    spacing: 12
                    Rectangle {
                        implicitWidth: 44; implicitHeight: 44; radius: 22
                        color: "#0a2e22"
                        border.color: page.blip; border.width: 2
                        Text {
                            anchors.centerIn: parent
                            text: modelData.kind === "Celular" ? "▯"
                                : modelData.kind === "Tablet" ? "▭" : "▢"
                            color: "white"; font.pixelSize: 17
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Text {
                            Layout.fillWidth: true
                            text: modelData.deviceName
                            color: "white"; font.pixelSize: 16; font.bold: true
                            elide: Text.ElideRight
                        }
                        Text {
                            Layout.fillWidth: true
                            text: modelData.lastMessage !== ""
                                  ? modelData.lastMessage
                                  : qsTr("Conectado — sem mensagens ainda")
                            color: "#7f93b8"; font.pixelSize: 13
                            elide: Text.ElideRight
                        }
                    }
                    Text {
                        text: "›"; color: "#7f93b8"
                        font.pixelSize: 24; font.bold: true
                        verticalAlignment: Text.AlignVCenter
                    }
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: page.chatRequested(modelData.deviceName,
                                                  modelData.kind)
                }
            }
        }
    }
}
