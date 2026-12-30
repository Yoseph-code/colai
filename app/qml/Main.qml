import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Colaí — tela de cadastro/login.
// Mesmo código para Windows, macOS, Linux, Android e iOS (Qt 6 / QML).
// A conta é local: nome, e-mail e hash da senha ficam em SQLite
// no próprio aparelho (AccountStore). Nenhum dado sai do dispositivo
// e não há servidor central de contas.
ApplicationWindow {
    id: root
    visible: true
    width: 420
    height: 720
    minimumWidth: 340
    minimumHeight: 560
    title: qsTr("Colaí")

    readonly property color brand: "#1d6ff2"
    readonly property color brand2: "#00c2ff"
    readonly property color ink: "#171a2e"
    readonly property color muted: "#6b7089"
    readonly property color err: "#d93a4e"

    property bool signupMode: !accountStore.hasAccount
    property string successTitle: ""
    property string successText: ""
    property int chatReturnIndex: 2

    function emailOk(v) {
        return /^[^\s@]+@[^\s@]+\.[^\s@]{2,}$/.test(v.trim())
    }
    function showSuccess(title, text) {
        successTitle = title
        successText = text
        stack.currentIndex = 1
    }

    background: Rectangle {
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#0a2a52" }
            GradientStop { position: 0.55; color: "#071426" }
            GradientStop { position: 1.0; color: "#06303f" }
        }
    }

    StackLayout {
        id: stack
        anchors.fill: parent
        currentIndex: 0

        // ---------- Cadastro / Login ----------
        ScrollView {
            contentWidth: availableWidth
            ColumnLayout {
                width: Math.min(parent.width - 40, 400)
                x: (parent.width - width) / 2
                spacing: 0

                Item { Layout.preferredHeight: 36 }

                // Logo do Colaí: triângulo invertido em chroma de azul com degradê
                Canvas {
                    Layout.alignment: Qt.AlignHCenter
                    width: 76; height: 68
                    onPaint: {
                        const ctx = getContext("2d")
                        ctx.clearRect(0, 0, width, height)
                        const grad = ctx.createLinearGradient(0, 0, width, height)
                        grad.addColorStop(0, "#00c2ff")
                        grad.addColorStop(0.45, "#1d6ff2")
                        grad.addColorStop(1, "#0a2a8f")
                        ctx.fillStyle = grad
                        ctx.beginPath()
                        ctx.moveTo(6, 4)
                        ctx.lineTo(width - 6, 4)
                        ctx.lineTo(width / 2, height - 4)
                        ctx.closePath()
                        ctx.fill()
                        // brilho chroma na metade esquerda
                        const shine = ctx.createLinearGradient(0, 0, width / 2, height)
                        shine.addColorStop(0, "rgba(255,255,255,0.45)")
                        shine.addColorStop(1, "rgba(255,255,255,0)")
                        ctx.fillStyle = shine
                        ctx.beginPath()
                        ctx.moveTo(6, 4)
                        ctx.lineTo(width / 2, 4)
                        ctx.lineTo(width / 2, height - 4)
                        ctx.closePath()
                        ctx.fill()
                    }
                }
                Text {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 10
                    text: "Colaí"; color: "white"
                    font.pixelSize: 34; font.bold: true
                }
                Text {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 4
                    Layout.bottomMargin: 20
                    text: qsTr("Seus arquivos, direto de um aparelho pro outro.")
                    color: "#cfd2ea"; font.pixelSize: 14
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }

                Rectangle {
                    Layout.fillWidth: true
                    radius: 28
                    color: "white"
                    implicitHeight: cardCol.implicitHeight + 48

                    ColumnLayout {
                        id: cardCol
                        anchors.fill: parent
                        anchors.margins: 24
                        spacing: 0

                        // Abas Criar conta / Entrar
                        Rectangle {
                            Layout.fillWidth: true
                            height: 52; radius: 26; color: "#e8f1fe"
                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 5
                                spacing: 5
                                Repeater {
                                    model: [qsTr("Criar conta"), qsTr("Entrar")]
                                    Button {
                                        required property int index
                                        required property string modelData
                                        Layout.fillWidth: true
                                        Layout.fillHeight: true
                                        text: modelData
                                        font.bold: true
                                        onClicked: root.signupMode = (index === 0)
                                        background: Rectangle {
                                            radius: 21
                                            color: (root.signupMode === (index === 0))
                                                   ? "white" : "transparent"
                                        }
                                        contentItem: Text {
                                            text: parent.text
                                            horizontalAlignment: Text.AlignHCenter
                                            verticalAlignment: Text.AlignVCenter
                                            font: parent.font
                                            color: (root.signupMode === (index === 0))
                                                   ? root.ink : root.muted
                                        }
                                    }
                                }
                            }
                        }

                        Text {
                            Layout.topMargin: 22
                            text: root.signupMode ? qsTr("Crie sua conta")
                                                 : qsTr("Bem-vindo de volta")
                            color: root.ink
                            font.pixelSize: 22; font.bold: true
                        }
                        Text {
                            Layout.topMargin: 6
                            Layout.fillWidth: true
                            text: root.signupMode
                                  ? qsTr("É rapidinho. Sua conta identifica seus aparelhos no Colaí.")
                                  : qsTr("Entre pra ver seus aparelhos e continuar de onde parou.")
                            color: root.muted; font.pixelSize: 14
                            wrapMode: Text.WordWrap
                        }

                        // Nome (só cadastro)
                        Text {
                            visible: root.signupMode
                            Layout.topMargin: 18; Layout.bottomMargin: 6
                            text: qsTr("Seu nome")
                            color: root.ink; font.bold: true; font.pixelSize: 14
                        }
                        TextField {
                            id: nameField
                            visible: root.signupMode
                            Layout.fillWidth: true
                            placeholderText: qsTr("Como você quer ser chamado?")
                            font.pixelSize: 16
                            padding: 14
                            leftPadding: 18
                            background: Rectangle {
                                radius: 16
                                color: parent.activeFocus ? "white" : "#f4f7fd"
                                border.width: parent.activeFocus ? 2 : 1
                                border.color: parent.activeFocus ? root.brand : "#dbe4f3"
                            }
                        }
                        Text {
                            id: errName
                            visible: root.signupMode && text.length > 0
                            Layout.topMargin: 6
                            text: ""
                            color: root.err; font.pixelSize: 13
                        }

                        // E-mail
                        Text {
                            Layout.topMargin: 16; Layout.bottomMargin: 6
                            text: qsTr("E-mail")
                            color: root.ink; font.bold: true; font.pixelSize: 14
                        }
                        TextField {
                            id: emailField
                            Layout.fillWidth: true
                            placeholderText: "voce@exemplo.com"
                            inputMethodHints: Qt.ImhEmailCharactersOnly
                            font.pixelSize: 16
                            padding: 14
                            leftPadding: 18
                            background: Rectangle {
                                radius: 16
                                color: parent.activeFocus ? "white" : "#f4f7fd"
                                border.width: parent.activeFocus ? 2 : 1
                                border.color: parent.activeFocus ? root.brand : "#dbe4f3"
                            }
                        }
                        Text {
                            id: errEmail
                            visible: text.length > 0
                            Layout.topMargin: 6
                            text: ""
                            color: root.err; font.pixelSize: 13
                        }

                        // Senha
                        Text {
                            Layout.topMargin: 16; Layout.bottomMargin: 6
                            text: qsTr("Senha")
                            color: root.ink; font.bold: true; font.pixelSize: 14
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8
                            TextField {
                                id: passwordField
                                Layout.fillWidth: true
                                placeholderText: root.signupMode
                                                 ? qsTr("Crie uma senha forte")
                                                 : qsTr("Sua senha")
                                echoMode: TextInput.Password
                                font.pixelSize: 16
                                padding: 14
                            leftPadding: 18
                            background: Rectangle {
                                radius: 16
                                color: parent.activeFocus ? "white" : "#f4f7fd"
                                border.width: parent.activeFocus ? 2 : 1
                                border.color: parent.activeFocus ? root.brand : "#dbe4f3"
                            }
                            }
                            Button {
                                text: passwordField.echoMode === TextInput.Password
                                      ? qsTr("Mostrar") : qsTr("Ocultar")
                                flat: true
                                implicitHeight: 48
                                leftPadding: 16; rightPadding: 16
                                background: Rectangle {
                                    radius: 24
                                    color: "#e8f1fe"
                                }
                                contentItem: Text {
                                    text: parent.text
                                    color: root.brand
                                    font.bold: true; font.pixelSize: 13
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                                onClicked: passwordField.echoMode =
                                    passwordField.echoMode === TextInput.Password
                                    ? TextInput.Normal : TextInput.Password
                            }
                        }
                        Text {
                            id: errPassword
                            visible: text.length > 0
                            Layout.topMargin: 6
                            text: ""
                            color: root.err; font.pixelSize: 13
                        }

                        // Confirmar senha (só cadastro)
                        Text {
                            visible: root.signupMode
                            Layout.topMargin: 16; Layout.bottomMargin: 6
                            text: qsTr("Confirmar senha")
                            color: root.ink; font.bold: true; font.pixelSize: 14
                        }
                        TextField {
                            id: password2Field
                            visible: root.signupMode
                            Layout.fillWidth: true
                            placeholderText: qsTr("Repita a senha")
                            echoMode: TextInput.Password
                            font.pixelSize: 16
                            padding: 14
                            leftPadding: 18
                            background: Rectangle {
                                radius: 16
                                color: parent.activeFocus ? "white" : "#f4f7fd"
                                border.width: parent.activeFocus ? 2 : 1
                                border.color: parent.activeFocus ? root.brand : "#dbe4f3"
                            }
                        }
                        Text {
                            id: errPassword2
                            visible: root.signupMode && text.length > 0
                            Layout.topMargin: 6
                            text: ""
                            color: root.err; font.pixelSize: 13
                        }

                        Button {
                            Layout.fillWidth: true
                            Layout.topMargin: 24
                            implicitHeight: 56
                            text: root.signupMode ? qsTr("Criar minha conta")
                                                  : qsTr("Entrar")
                            font.pixelSize: 16; font.bold: true
                            background: Rectangle {
                                radius: 28
                                gradient: Gradient {
                                    orientation: Gradient.Horizontal
                                    GradientStop { position: 0; color: root.brand }
                                    GradientStop { position: 1; color: "#0090ff" }
                                }
                            }
                            contentItem: Text {
                                text: parent.text
                                color: "white"; font: parent.font
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            onClicked: {
                                errName.text = ""
                                errEmail.text = ""
                                errPassword.text = ""
                                errPassword2.text = ""
                                let ok = true
                                if (root.signupMode && nameField.text.trim().length < 2) {
                                    errName.text = qsTr("Digite seu nome."); ok = false
                                }
                                if (!root.emailOk(emailField.text)) {
                                    errEmail.text = qsTr("Digite um e-mail válido."); ok = false
                                }
                                if (root.signupMode && passwordField.text.length < 8) {
                                    errPassword.text = qsTr("A senha precisa ter pelo menos 8 caracteres.")
                                    ok = false
                                }
                                if (!root.signupMode && passwordField.text.length === 0) {
                                    errPassword.text = qsTr("Digite sua senha."); ok = false
                                }
                                if (root.signupMode &&
                                    (password2Field.text !== passwordField.text ||
                                     password2Field.text.length === 0)) {
                                    errPassword2.text = qsTr("As senhas não conferem."); ok = false
                                }
                                if (!ok) return
                                if (root.signupMode) {
                                    const error = accountStore.registerAccount(
                                        nameField.text, emailField.text,
                                        passwordField.text)
                                    if (error !== "") {
                                        errEmail.text = error
                                        return
                                    }
                                    const first = nameField.text.trim().split(/\s+/)[0]
                                    root.showSuccess(
                                        qsTr("Conta criada, %1!").arg(first),
                                        qsTr("Sua conta foi salva neste aparelho (SQLite local), com o e-mail %1.\nAgora é só parear seus aparelhos pra começar a transferir.")
                                            .arg(emailField.text.trim()))
                                } else {
                                    const error = accountStore.login(
                                        emailField.text, passwordField.text)
                                    if (error !== "") {
                                        errPassword.text = error
                                        return
                                    }
                                    root.showSuccess(
                                        qsTr("Você entrou, %1!")
                                            .arg(accountStore.accountName.split(/\s+/)[0]),
                                        qsTr("Login feito com %1.\nSeus aparelhos próximos vão aparecer aqui.")
                                            .arg(accountStore.accountEmail))
                                }
                            }
                        }

                        Text {
                            Layout.alignment: Qt.AlignHCenter
                            Layout.topMargin: 18
                            text: root.signupMode
                                  ? qsTr("Já tem conta? <a href=\"login\">Entrar</a>")
                                  : qsTr("Ainda não tem conta? <a href=\"signup\">Criar conta</a>")
                            color: root.muted; font.pixelSize: 14
                            onLinkActivated: link => root.signupMode = (link === "signup")
                        }
                    }
                }

                Text {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 16
                    Layout.bottomMargin: 28
                    Layout.fillWidth: true
                    text: qsTr("Sua conta fica salva só neste aparelho, sem servidor.")
                    color: "#aab0d4"; font.pixelSize: 12
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }
            }
        }

        // ---------- Sucesso ----------
        Item {
            ColumnLayout {
                anchors.centerIn: parent
                width: Math.min(parent.width - 48, 380)
                spacing: 0
                Rectangle {
                    Layout.alignment: Qt.AlignHCenter
                    width: 76; height: 76; radius: 38
                    color: "#e6f7f0"
                    Text {
                        anchors.centerIn: parent
                        text: "✓"; color: "#0a9d6e"
                        font.pixelSize: 40; font.bold: true
                    }
                }
                Text {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 18
                    Layout.fillWidth: true
                    text: root.successTitle
                    color: "white"
                    font.pixelSize: 26; font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }
                Text {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 10
                    Layout.fillWidth: true
                    text: root.successText
                    color: "#cfd2ea"; font.pixelSize: 15
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }
                Button {
                    Layout.fillWidth: true
                    Layout.topMargin: 26
                    implicitHeight: 56
                    text: qsTr("Continuar")
                    font.pixelSize: 16; font.bold: true
                    background: Rectangle { radius: 28; color: root.brand }
                    contentItem: Text {
                        text: parent.text; color: "white"; font: parent.font
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: stack.currentIndex = 2
                }
            }
        }

        // ---------- Principal: mapa de aparelhos ----------
        HomePage {
            onChatRequested: (deviceName, deviceKind) => {
                chatPage.deviceKind = deviceKind
                chatPage.deviceName = deviceName
                root.chatReturnIndex = 2
                stack.currentIndex = 3
            }
            onChatsRequested: stack.currentIndex = 4
        }

        // ---------- Chats conectados (tela própria) ----------
        ChatsPage {
            onBackRequested: stack.currentIndex = 2
            onChatRequested: (deviceName, deviceKind) => {
                chatPage.deviceKind = deviceKind
                chatPage.deviceName = deviceName
                root.chatReturnIndex = 4
                stack.currentIndex = 3
            }
        }

        // ---------- Chat com o aparelho conectado ----------
        ChatPage {
            id: chatPage
            onBackRequested: stack.currentIndex = root.chatReturnIndex
        }
    }

    // Solicitação de conexão recebida: só conecta com autorização.
    Rectangle {
        anchors.fill: parent
        visible: link.pendingName !== "" || bluetooth.pendingName !== ""
        color: "#b3071426"
        z: 10
        Rectangle {
            anchors.centerIn: parent
            width: Math.min(parent.width - 48, 360)
            implicitHeight: reqCol.implicitHeight + 44
            radius: 28
            color: "white"
            ColumnLayout {
                id: reqCol
                anchors.fill: parent
                anchors.margins: 22
                spacing: 10
                Text {
                    Layout.fillWidth: true
                    text: qsTr("%1 quer se conectar").arg(link.pendingName !== "" ? link.pendingName : bluetooth.pendingName)
                    color: root.ink; font.pixelSize: 20; font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }
                Text {
                    Layout.fillWidth: true
                    text: qsTr("Um aparelho (%1) na sua rede pediu para se conectar ao seu Colaí. Só autorize se você reconhecer quem é.")
                        .arg(link.pendingName !== "" ? link.pendingKind : bluetooth.pendingKind)
                    color: root.muted; font.pixelSize: 14
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }
                Button {
                    Layout.fillWidth: true
                    implicitHeight: 52
                    text: qsTr("Autorizar conexão")
                    font.pixelSize: 16; font.bold: true
                    background: Rectangle {
                        radius: 26
                        gradient: Gradient {
                            orientation: Gradient.Horizontal
                            GradientStop { position: 0; color: root.brand }
                            GradientStop { position: 1; color: "#0090ff" }
                        }
                    }
                    contentItem: Text {
                        text: parent.text; color: "white"; font: parent.font
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: link.pendingName !== "" ? link.answerRequest(true) : bluetooth.answerRequest(true)
                }
                Button {
                    Layout.fillWidth: true
                    implicitHeight: 48
                    text: qsTr("Recusar")
                    font.pixelSize: 15; font.bold: true
                    background: Rectangle { radius: 24; color: "#e8f1fe" }
                    contentItem: Text {
                        text: parent.text; color: root.brand; font: parent.font
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: link.pendingName !== "" ? link.answerRequest(false) : bluetooth.answerRequest(false)
                }
            }
        }
    }

    Connections {
        target: bluetooth
        function onPairingAccepted(deviceName, deviceKind) {
            accountStore.connectDevice(deviceName, deviceKind)
            chatPage.deviceKind = deviceKind
            chatPage.deviceName = deviceName
            root.chatReturnIndex = 2
            stack.currentIndex = 3
        }
    }

    Connections {
        target: link
        function onConnectionAccepted(deviceName, deviceKind) {
            accountStore.connectDevice(deviceName, deviceKind)
            chatPage.deviceKind = deviceKind
            chatPage.deviceName = deviceName
            root.chatReturnIndex = 2
            stack.currentIndex = 3
        }
    }
}
