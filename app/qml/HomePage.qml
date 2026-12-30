import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Página principal do Colaí: minimapa de aparelhos próximos,
// inspirado nos minimapas de jogos (GTA, RPGs, battle royale).
//
// Você fica sempre no centro, como a seta do jogador. Os aparelhos
// são "blips" ao redor, na posição física estimada: distância do
// centro = distância real (anéis de 2 m, 5 m, 10 m), ângulo =
// direção em relação a você. Bússola N/L/S/O na borda, varredura
// de radar girando, grade de mapa e moldura circular com brilho.
//
// Posição física por plataforma (ordem de precisão): UWB, Wi-Fi
// RTT (Android), força de sinal Bluetooth/Wi-Fi, GPS ao ar livre.
// Sem direção, o blip entra no anel certo num ângulo estável.
//
// Aparelhos de exemplo até ligarmos a descoberta da rede local.
Item {
    id: home

    readonly property color brand: "#1d6ff2"
    readonly property color brand2: "#00c2ff"
    readonly property color blip: "#2ee6a8"

    property string selectedInfo: qsTr("Toque num aparelho para ver os detalhes.")
    property var selectedDevice: null
    property bool showChats: false
    property var connectedChats: []
    function refreshChats() { connectedChats = accountStore.connections() }
    Component.onCompleted: refreshChats()
    onVisibleChanged: if (visible) refreshChats()
    signal chatRequested(string deviceName, string deviceKind)
    property real zoom: 1.0   // botões + / - do minimapa

    property var devices: [
        { name: "PC do quarto",   kind: "PC",      angleDeg: 35,  distanceM: 3.2 },
        { name: "Celular da Ana", kind: "Celular", angleDeg: 140, distanceM: 1.5 },
        { name: "Notebook sala",  kind: "PC",      angleDeg: 225, distanceM: 6.8 },
        { name: "Tablet",         kind: "Tablet",  angleDeg: 305, distanceM: 9.5 }
    ]

    function radiusFor(distanceM, maxRadius) {
        const clamped = Math.max(0.4, Math.min(distanceM, 12))
        return Math.min(maxRadius * Math.sqrt(clamped / 12) * zoom, maxRadius)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 6

        RowLayout {
            Layout.fillWidth: true
            Text {
                text: qsTr("Aparelhos por perto")
                color: "white"; font.pixelSize: 24; font.bold: true
            }
            Item { Layout.fillWidth: true }
            Rectangle {
                implicitWidth: chatsLabel.implicitWidth + 34
                implicitHeight: 42
                radius: 21
                color: home.showChats ? home.brand : "#10283f"
                border.color: home.brand2; border.width: 1
                Text {
                    id: chatsLabel
                    anchors.centerIn: parent
                    text: qsTr("💬 Chats (%1)").arg(home.connectedChats.length)
                    color: "white"; font.pixelSize: 14; font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        home.refreshChats()
                        home.showChats = !home.showChats
                    }
                }
            }
        }

        // Só os chats já conectados (registros de conexões)
        Rectangle {
            Layout.fillWidth: true
            visible: home.showChats
            implicitHeight: visible
                ? Math.min(64 + home.connectedChats.length * 64, 320) : 0
            radius: 18
            color: "#10283f"
            border.color: "#2b4a73"; border.width: 1
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 6
                Text {
                    text: qsTr("Chats conectados")
                    color: "white"; font.pixelSize: 16; font.bold: true
                }
                Text {
                    visible: home.connectedChats.length === 0
                    Layout.fillWidth: true
                    text: qsTr("Nenhum aparelho conectado ainda. Toque num aparelho no minimapa e conecte para começar um chat.")
                    color: "#7f93b8"; font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 6
                    model: home.connectedChats
                    delegate: Rectangle {
                        required property var modelData
                        width: ListView.view.width
                        height: 58
                        radius: 14
                        color: "#0a1f38"
                        border.color: "#2b4a73"; border.width: 1
                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 12
                            spacing: 12
                            Rectangle {
                                implicitWidth: 40; implicitHeight: 40; radius: 20
                                color: "#0a2e22"
                                border.color: home.blip; border.width: 2
                                Text {
                                    anchors.centerIn: parent
                                    text: modelData.kind === "Celular" ? "▯"
                                        : modelData.kind === "Tablet" ? "▭" : "▢"
                                    color: "white"; font.pixelSize: 16
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 1
                                Text {
                                    Layout.fillWidth: true
                                    text: modelData.deviceName
                                    color: "white"; font.pixelSize: 15; font.bold: true
                                    elide: Text.ElideRight
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: modelData.lastMessage !== ""
                                          ? modelData.lastMessage
                                          : qsTr("Conectado — sem mensagens ainda")
                                    color: "#7f93b8"; font.pixelSize: 12
                                    elide: Text.ElideRight
                                }
                            }
                            Text {
                                text: "›"; color: "#7f93b8"
                                font.pixelSize: 22; font.bold: true
                                verticalAlignment: Text.AlignVCenter
                            }
                        }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: home.chatRequested(modelData.deviceName,
                                                          modelData.kind)
                        }
                    }
                }
            }
        }
        Text {
            Layout.fillWidth: true
            text: qsTr("Você no centro do minimapa. Os aparelhos são os pontos ao redor, na posição física estimada.")
            color: "#aab0d4"; font.pixelSize: 13
            wrapMode: Text.WordWrap
        }

        Item {
            id: radar
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 340

            readonly property real cx: width / 2
            readonly property real cy: height / 2
            readonly property real mapRadius: Math.min(width, height) / 2 - 34
            readonly property real maxRadius: mapRadius - 30

            // ----- Moldura do minimapa (anel externo com brilho) -----
            Rectangle {
                x: radar.cx - radar.mapRadius - 7
                y: radar.cy - radar.mapRadius - 7
                width: (radar.mapRadius + 7) * 2
                height: width; radius: width / 2
                color: "transparent"
                border.color: "#0e2c4d"; border.width: 7
            }
            Rectangle {
                x: radar.cx - radar.mapRadius
                y: radar.cy - radar.mapRadius
                width: radar.mapRadius * 2
                height: width; radius: width / 2
                color: "#081a30"
                border.color: home.brand2; border.width: 2
                clip: true

                // Grade do mapa
                Repeater {
                    model: 9
                    delegate: Item {
                        required property int index
                        readonly property real step: radar.mapRadius * 2 / 8
                        Rectangle {
                            x: index * step; y: 0
                            width: 1; height: radar.mapRadius * 2
                            color: "#12304f"
                        }
                        Rectangle {
                            x: 0; y: index * step
                            width: radar.mapRadius * 2; height: 1
                            color: "#12304f"
                        }
                    }
                }

                // Varredura de radar girando (cone de luz)
                Canvas {
                    id: sweep
                    anchors.fill: parent
                    rotation: 0
                    onPaint: {
                        const ctx = getContext("2d")
                        const c = width / 2
                        ctx.clearRect(0, 0, width, height)
                        const grad = ctx.createConicGradient
                            ? ctx.createConicGradient(0, c, c) : null
                        ctx.beginPath()
                        ctx.moveTo(c, c)
                        ctx.arc(c, c, radar.mapRadius, -Math.PI / 2, -Math.PI / 2 + 0.9)
                        ctx.closePath()
                        ctx.fillStyle = "rgba(0,194,255,0.16)"
                        ctx.fill()
                        ctx.beginPath()
                        ctx.moveTo(c, c)
                        ctx.lineTo(c, c - radar.mapRadius)
                        ctx.strokeStyle = "rgba(0,194,255,0.85)"
                        ctx.lineWidth = 2
                        ctx.stroke()
                    }
                    RotationAnimation on rotation {
                        from: 0; to: 360
                        duration: 5000
                        loops: Animation.Infinite
                    }
                }
            }

            // ----- Anéis de distância -----
            Repeater {
                model: [2, 5, 10]
                delegate: Item {
                    required property real modelData
                    readonly property real r: home.radiusFor(modelData, radar.maxRadius)
                    Rectangle {
                        x: radar.cx - r; y: radar.cy - r
                        width: r * 2; height: r * 2; radius: r
                        color: "transparent"
                        border.color: "#2b4a73"; border.width: 1
                    }
                    Text {
                        x: radar.cx + 4; y: radar.cy - r - 8
                        text: modelData + " m"
                        color: "#7f93b8"; font.pixelSize: 11
                    }
                }
            }

            // ----- Bússola -----
            Repeater {
                model: [
                    { label: "N", angle: 0 }, { label: "L", angle: 90 },
                    { label: "S", angle: 180 }, { label: "O", angle: 270 }
                ]
                delegate: Text {
                    required property var modelData
                    readonly property real rad: modelData.angle * Math.PI / 180
                    x: radar.cx + (radar.mapRadius + 16) * Math.sin(rad) - width / 2
                    y: radar.cy - (radar.mapRadius + 16) * Math.cos(rad) - height / 2
                    text: modelData.label
                    color: modelData.label === "N" ? home.brand2 : "#7f93b8"
                    font.pixelSize: 14; font.bold: true
                }
            }

            // ----- Você: seta do jogador no centro -----
            Canvas {
                id: playerArrow
                width: 44; height: 44
                x: radar.cx - 22; y: radar.cy - 22
                onPaint: {
                    const ctx = getContext("2d")
                    ctx.clearRect(0, 0, width, height)
                    ctx.beginPath()
                    ctx.moveTo(22, 3)      // ponta (frente / norte)
                    ctx.lineTo(38, 38)
                    ctx.lineTo(22, 29)
                    ctx.lineTo(6, 38)
                    ctx.closePath()
                    ctx.fillStyle = "#ffffff"
                    ctx.strokeStyle = home.brand
                    ctx.lineWidth = 3
                    ctx.fill()
                    ctx.stroke()
                }
            }
            Text {
                x: radar.cx - width / 2; y: radar.cy + 26
                text: accountStore.accountName.length > 0
                      ? accountStore.accountName.split(/\s+/)[0]
                      : qsTr("Você")
                color: "white"; font.pixelSize: 13; font.bold: true
            }

            // ----- Blips dos aparelhos -----
            Repeater {
                model: home.devices
                delegate: Item {
                    required property var modelData
                    readonly property real r: home.radiusFor(modelData.distanceM, radar.maxRadius)
                    readonly property real rad: modelData.angleDeg * Math.PI / 180
                    readonly property real px: radar.cx + r * Math.sin(rad)
                    readonly property real py: radar.cy - r * Math.cos(rad)

                    // Halo pulsante do blip
                    Rectangle {
                        property real hr: 14
                        x: px - hr; y: py - hr
                        width: hr * 2; height: hr * 2; radius: hr
                        color: "transparent"
                        border.color: home.blip; border.width: 1
                        opacity: 0.6
                        SequentialAnimation on hr {
                            loops: Animation.Infinite
                            NumberAnimation { from: 13; to: 24; duration: 1600 }
                        }
                        SequentialAnimation on opacity {
                            loops: Animation.Infinite
                            NumberAnimation { from: 0.6; to: 0.0; duration: 1600 }
                        }
                    }
                    Rectangle {
                        x: px - 17; y: py - 17
                        width: 34; height: 34; radius: 17
                        color: "#0a2e22"
                        border.color: home.blip; border.width: 2
                        Text {
                            anchors.centerIn: parent
                            text: modelData.kind === "Celular" ? "▯"
                                : modelData.kind === "Tablet" ? "▭" : "▢"
                            color: "white"; font.pixelSize: 15
                        }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: {
                                home.selectedDevice = modelData
                                home.selectedInfo =
                                    modelData.name + " · " + modelData.kind + " · a ~"
                                    + modelData.distanceM.toFixed(1).replace(".", ",") + " m de você"
                                    + (accountStore.isConnected(modelData.name)
                                       ? qsTr(" · já conectado") : "")
                            }
                        }
                    }
                    Text {
                        x: px - width / 2; y: py + 20
                        text: modelData.name
                        color: "#dbe7f7"; font.pixelSize: 12; font.bold: true
                    }
                    Text {
                        x: px - width / 2; y: py + 35
                        text: "~" + modelData.distanceM.toFixed(1).replace(".", ",") + " m"
                        color: "#7f93b8"; font.pixelSize: 11
                    }
                }
            }

            // ----- Zoom do minimapa -----
            Column {
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                spacing: 8
                Repeater {
                    model: ["+", "−"]
                    delegate: Rectangle {
                        required property string modelData
                        width: 40; height: 40; radius: 20
                        color: "#10283f"
                        border.color: home.brand2; border.width: 1
                        Text {
                            anchors.centerIn: parent
                            text: modelData
                            color: "white"; font.pixelSize: 20; font.bold: true
                        }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: home.zoom = modelData === "+"
                                ? Math.min(2.2, home.zoom * 1.3)
                                : Math.max(0.55, home.zoom / 1.3)
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: home.selectedDevice ? 108 : 54
            radius: 14
            color: "#10283f"
            border.color: "#2b4a73"; border.width: 1
            ColumnLayout {
                anchors.centerIn: parent
                width: parent.width - 24
                spacing: 10
                Text {
                    Layout.fillWidth: true
                    text: home.selectedInfo
                    color: "#dbe7f7"; font.pixelSize: 14
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }
                Button {
                    Layout.fillWidth: true
                    implicitHeight: 46
                    visible: home.selectedDevice !== null
                    text: home.selectedDevice
                          && accountStore.isConnected(home.selectedDevice.name)
                          ? qsTr("Abrir chat com %1").arg(home.selectedDevice.name)
                          : qsTr("Conectar ao aparelho")
                    font.pixelSize: 15; font.bold: true
                    background: Rectangle {
                        radius: 12
                        gradient: Gradient {
                            orientation: Gradient.Horizontal
                            GradientStop { position: 0; color: home.brand }
                            GradientStop { position: 1; color: "#0090ff" }
                        }
                    }
                    contentItem: Text {
                        text: parent.text; color: "white"; font: parent.font
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: {
                        // Salva nos registros de conexões (SQLite local)
                        // e abre o chat com o aparelho.
                        accountStore.connectDevice(home.selectedDevice.name,
                                                   home.selectedDevice.kind)
                        home.chatRequested(home.selectedDevice.name,
                                           home.selectedDevice.kind)
                    }
                }
            }
        }
        Text {
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("Aparelhos de exemplo — a descoberta real entra na próxima etapa.")
            color: "#7f93b8"; font.pixelSize: 12
        }
    }
}
