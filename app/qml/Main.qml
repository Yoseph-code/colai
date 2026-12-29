import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Colaí — tela de cadastro/login.
// Mesmo código para Windows, macOS, Linux, Android e iOS (Qt 6 / QML).
// Protótipo: nenhum dado sai do aparelho. A conta real será local,
// com identidade própria do dispositivo, sem servidor central.
ApplicationWindow {
    id: root
    visible: true
    width: 420
    height: 760
    minimumWidth: 340
    minimumHeight: 560
    title: qsTr("Colaí")

    readonly property color brand: "#1d6ff2"
    readonly property color brand2: "#00c2ff"
    readonly property color ink: "#171a2e"
    readonly property color muted: "#6b7089"
    readonly property color err: "#d93a4e"

    property bool signupMode: true
    property string successTitle: ""
    property string successText: ""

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

                Rectangle {
                    Layout.alignment: Qt.AlignHCenter
                    width: 64; height: 64; radius: 18
                    gradient: Gradient {
                        GradientStop { position: 0; color: root.brand }
                        GradientStop { position: 1; color: root.brand2 }
                    }
                    Text {
                        anchors.centerIn: parent
                        text: "C"; color: "white"
                        font.pixelSize: 32; font.bold: true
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
                    radius: 22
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
                            height: 48; radius: 14; color: "#e8f1fe"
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
                                            radius: 10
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
                            padding: 13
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
                            padding: 13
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
                                padding: 13
                            }
                            Button {
                                text: passwordField.echoMode === TextInput.Password
                                      ? qsTr("Mostrar") : qsTr("Ocultar")
                                flat: true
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
                            padding: 13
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
                            implicitHeight: 52
                            text: root.signupMode ? qsTr("Criar minha conta")
                                                  : qsTr("Entrar")
                            font.pixelSize: 16; font.bold: true
                            background: Rectangle {
                                radius: 14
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
                                    const first = nameField.text.trim().split(/\s+/)[0]
                                    root.showSuccess(
                                        qsTr("Conta criada, %1!").arg(first),
                                        qsTr("Sua conta Colaí foi criada com o e-mail %1.\nAgora é só parear seus aparelhos pra começar a transferir.")
                                            .arg(emailField.text.trim()))
                                } else {
                                    root.showSuccess(
                                        qsTr("Você entrou!"),
                                        qsTr("Login feito com %1.\nSeus aparelhos próximos vão aparecer aqui.")
                                            .arg(emailField.text.trim()))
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
                    text: qsTr("Protótipo da interface — nenhum dado sai deste aparelho.")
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
                    implicitHeight: 52
                    text: qsTr("Continuar")
                    font.pixelSize: 16; font.bold: true
                    background: Rectangle { radius: 14; color: root.brand }
                    contentItem: Text {
                        text: parent.text; color: "white"; font: parent.font
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: {
                        root.signupMode = false
                        stack.currentIndex = 0
                    }
                }
            }
        }
    }
}
