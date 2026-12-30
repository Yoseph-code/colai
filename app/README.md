# Colaí — aplicativo

Interface do Colaí em **Qt 6 + QML**, com o núcleo em **C++20**.
O mesmo código roda em:

- Windows
- macOS
- Linux
- Android
- iOS (Apple)

## Por que Qt

- Um código só para desktop e celular, sem reescrever a tela 5 vezes.
- A interface (QML) conversa direto com o núcleo C++20 que já existe
  na raiz do projeto (descoberta na rede local e transferência direta).
- Gratuito para desenvolver; empacotamento de cada plataforma é
  gerado pelas ferramentas do Qt/CMake.

## Estado atual

- `qml/Main.qml` — tela de **cadastro** (nome, e-mail, senha e
  confirmação) e tela de **login** (e-mail e senha), com validação
  e mostrar/ocultar senha.
- `accountstore.cpp` — a conta é salva **localmente em SQLite**
  (`colai.db` na pasta de dados do app de cada sistema). A senha
  nunca é salva em texto puro: só o hash PBKDF2-HMAC-SHA256 com
  salt aleatório. Nenhum dado sai do aparelho e não há servidor
  central de contas. Se já existe conta no aparelho, o app abre
  direto na tela de login.
## Build do Windows (pronto para baixar)

O GitHub compila o app para Windows automaticamente
(`.github/workflows/windows.yml`). Para baixar:

1. Abra a aba **Actions** do repositório.
2. Entre no build **Build Windows** mais recente com ✓ verde.
3. Baixe o artefato **colai-windows**, extraia o ZIP e abra
   `colai-app.exe` — não precisa instalar nada.

## Como compilar (desktop)

Pré-requisito: Qt 6.5+ instalado (Qt Online Installer, gratuito)
com o componente Qt Quick, e CMake.

```sh
cmake -S app -B build-app -DCMAKE_PREFIX_PATH=<pasta-do-Qt>
cmake --build build-app
```

Android e iOS usam o mesmo projeto: o Qt Creator gera o APK/AAB e o
projeto do Xcode a partir deste `CMakeLists.txt`. Publicar nas lojas
exige conta de desenvolvedor (Google Play e Apple) — etapa posterior.
