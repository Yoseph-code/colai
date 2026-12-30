import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Página principal do Colaí: mapa/radar de aparelhos próximos.
//
// Você fica sempre no centro. Cada aparelho aparece ao redor na
// posição física estimada: a distância do centro é a distância
// real estimada (anéis de 2 m, 5 m e 10 m) e o ângulo é a direção
// em relação a você.
//
// De onde vêm distância e direção (por plataforma, em ordem de
// precisão): UWB nos celulares que têm, Wi-Fi RTT (802.11mc) no
// Android, força do sinal Bluetooth/Wi-Fi como estimativa, e GPS
// ao ar livre. Quando só há distância, sem direção, o aparelho é
// colocado num ângulo estável ao redor do anel da distância dele.
//
// Por enquanto os aparelhos abaixo são de exemplo, até ligarmos a
// descoberta da rede local do núcleo C++ nesta tela.
Item {
    id: home

    readonly property color brand: "#1d6ff2"
    readonly property color brand2: "#00c2ff"

    property string selectedInfo: qsTr("Toque num aparelho para ver os detalhes.")

    // angleDeg: 0 = à frente (norte do mapa), sentido horário.
    // distanceM: distância física estimada, em metros.
    property var devices: [
        { name: "PC do quarto",   kind: "PC",      angleDeg: 35,  distanceM: 3.2 },
        { name: "Celular da Ana", kind: "Celular", angleDeg: 140, distanceM: 1.5 },
        { name: "Notebook sala",  kind: "PC",      angleDeg: 225, distanceM: 6.8 },
        { name: "Tablet",         kind: "Tablet",  angleDeg: 305, distanceM: 9.5 }
    ]

    function radiusFor(distanceM, maxRadius) {
        // Escala com raiz quadrada: perto ganha mais espaço no mapa.
        const clamped = Math.max(0.4, Math.min(distanceM, 12))
        return maxRadius * Math.sqrt(clamped / 12)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 6

        Text {
            text: qsTr("Aparelhos por perto")
            color: "white"; font.pixelSize: 24; font.bold: true
        }
        Text {
            Layout.fillWidth: true
            text: qsTr("Você no centro. Os aparelhos aparecem ao redor, na posição física estimada.")
            color: "#aab0d4"; font.pixelSize: 13
            wrapMode: Text.WordWrap
        }

        Item {
            id: radar
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 320

            readonly property real cx: width / 2
            readonly property real cy: height / 2
            readonly property real maxRadius: Math.min(width, height) / 2 - 46

            // Anéis de distância: 2 m, 5 m, 10 m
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

            // Pulso de busca saindo do centro
            Rectangle {
                id: pulse
                property real r: 10
                x: radar.cx - r; y: radar.cy - r
                width: r * 2; height: r * 2; radius: r
                color: "transparent"
                border.color: home.brand2; border.width: 2
                opacity: 0.5
                SequentialAnimation on r {
                    loops: Animation.Infinite
                    NumberAnimation {
                        from: 10; to: radar.maxRadius
                        duration: 2600; easing.type: Easing.OutQuad
                    }
                    PauseAnimation { duration: 500 }
                }
                SequentialAnimation on opacity {
                    loops: Animation.Infinite
                    NumberAnimation { from: 0.55; to: 0.0; duration: 2600 }
                    PauseAnimation { duration: 500 }
                }
            }

            // Você, sempre no centro
            Rectangle {
                x: radar.cx - 30; y: radar.cy - 30
                width: 60; height: 60; radius: 30
                gradient: Gradient {
                    GradientStop { position: 0; color: home.brand2 }
                    GradientStop { position: 1; color: home.brand }
                }
                border.color: "white"; border.width: 2
                Text {
                    anchors.centerIn: parent
                    text: accountStore.accountName.length > 0
                          ? accountStore.accountName.charAt(0).toUpperCase()
                          : "C"
                    color: "white"; font.pixelSize: 26; font.bold: true
                }
            }
            Text {
                x: radar.cx - width / 2; y: radar.cy + 36
                text: qsTr("Você")
                color: "white"; font.pixelSize: 13; font.bold: true
            }

            // Aparelhos ao redor, na posição física estimada
            Repeater {
                model: home.devices
                delegate: Item {
                    required property var modelData
                    readonly property real r: home.radiusFor(modelData.distanceM, radar.maxRadius)
                    readonly property real rad: modelData.angleDeg * Math.PI / 180
                    readonly property real px: radar.cx + r * Math.sin(rad)
                    readonly property real py: radar.cy - r * Math.cos(rad)

                    Rectangle {
                        x: px - 24; y: py - 24
                        width: 48; height: 48; radius: 24
                        color: "#10283f"
                        border.color: home.brand2; border.width: 2
                        Text {
                            anchors.centerIn: parent
                            text: modelData.kind === "Celular" ? "▯"
                                : modelData.kind === "Tablet" ? "▭" : "▢"
                            color: "white"; font.pixelSize: 20
                        }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: home.selectedInfo =
                                modelData.name + " · " + modelData.kind + " · a ~"
                                + modelData.distanceM.toFixed(1).replace(".", ",") + " m de você"
                        }
                    }
                    Text {
                        x: px - width / 2; y: py + 28
                        text: modelData.name
                        color: "#dbe7f7"; font.pixelSize: 12; font.bold: true
                    }
                    Text {
                        x: px - width / 2; y: py + 44
                        text: "~" + modelData.distanceM.toFixed(1).replace(".", ",") + " m"
                        color: "#7f93b8"; font.pixelSize: 11
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 54
            radius: 14
            color: "#10283f"
            border.color: "#2b4a73"; border.width: 1
            Text {
                anchors.centerIn: parent
                width: parent.width - 24
                text: home.selectedInfo
                color: "#dbe7f7"; font.pixelSize: 14
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
            }
        }
        Text {
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("Aparelhos de exemplo — a descoberta real entra na próxima etapa.")
            color: "#7f93b8"; font.pixelSize: 12
        }
    }
}
