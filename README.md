# WAPhone

Softphone SIP para Windows baseado no [MicroSIP](https://www.microsip.org/)
(GPL v2), com identidade visual, recursos e mecanismo de atualização próprios.

O repositório é organizado para que **as atualizações do MicroSIP e as
personalizações do WAPhone não interfiram umas nas outras**.

## Download

Os links abaixo são fixos e sempre entregam a versão mais recente:

- **Instalador:** <https://github.com/wasc1/WAPhone/releases/latest/download/WAPhone-Setup.exe>
- **Portátil (zip):** <https://github.com/wasc1/WAPhone/releases/latest/download/WAPhone-Portable.zip>

O instalador é por usuário e não pede permissão de administrador. As configurações
ficam em `%APPDATA%\WAPhone` e são mantidas nas atualizações. Na versão portátil,
elas ficam ao lado do `WAPhone.exe`.

---

## Como o repositório está organizado

### Branches

| Branch     | Conteúdo                                                        | Quem altera                         |
|------------|-----------------------------------------------------------------|-------------------------------------|
| `upstream` | Código **original** do MicroSIP, sem nenhuma alteração          | Só o script `Update-MicroSIP.ps1`   |
| `main`     | WAPhone = `upstream` + personalizações                          | Desenvolvimento do WAPhone          |

Cada versão importada do MicroSIP recebe uma tag `microsip-X.Y.Z`.
Para ver **tudo** que o WAPhone muda em relação ao MicroSIP, a qualquer momento:

```
git diff upstream main --stat
git diff upstream main -- . ":!wap"     # só as mudanças nos arquivos do MicroSIP
```

### Pastas

```
<pasta de trabalho>/      <- árvore do pjproject (montada por Setup-Dependencies.ps1)
  build/vs/ pjlib/ pjsip/ pjmedia/ pjnath/ pjlib-util/
  third_party/ lib/       <- bibliotecas compiladas
  _deps/                  <- downloads e builds intermediários
  WAPhone/                <- este repositório
    wap/                  <- TODO o código e arquivos próprios do WAPhone
    scripts/              <- ferramentas (dependências, atualização, versão)
    *.cpp, *.h, lib/, res/  <- código do MicroSIP (com ganchos mínimos)
```

---

## Regras para personalizar o WAPhone

O objetivo é que um `git merge upstream` gere o mínimo possível de conflitos.

1. **Código novo vai em `wap/`.** Todo `.cpp`/`.h` criado em `wap/` entra no
   build automaticamente (via `wap/WAPhone.targets`), sem editar o `.vcxproj`.
2. **Nos arquivos do MicroSIP, só ganchos curtos**: uma linha que chama código
   de `wap/`, marcada com o comentário `// WAPHONE`. Não reescreva, reformate
   nem reordene código original.
3. **Não mude o que dá para sobrescrever.** Nome, empresa, versão e links ficam
   em `wap/WAPhoneBranding.h` e `wap/WAPhoneOverrides.h`, que redefinem os
   `#define` do MicroSIP sem alterar as linhas originais.
4. **Preferências novas** ficam na seção `[WAPhone]` do `.ini`
   (`wap/WAPhoneSettings.*`), e não em `settings.h`/`settings.cpp`.
5. **IDs de comando novos** ficam em `wap/WAPhoneMainDlg.h` (faixa 45000+), e
   não em `Resource.h`.
6. **Preserve o fim de linha CRLF** e a formatação dos arquivos originais.

### Ganchos existentes nos arquivos do MicroSIP

| Arquivo            | Gancho                                                         |
|--------------------|----------------------------------------------------------------|
| `const.h`          | `#include "wap/WAPhoneBranding.h"` no final                    |
| `define.h`         | `#include "wap/WAPhoneOverrides.h"` no final                   |
| `mainDlg.h`        | `WAPHONE_MAINDLG_MEMBERS` no fim da classe                    |
| `mainDlg.cpp`      | include do updater, message map, `WAPhoneBeforeCreate()`, `WAPhoneAdjustInitialSize()`, `WAPhoneAfterInitUI()`, `WAPhoneApplyTheme()` em `ApplyTheme()`, `WAPhoneAppendMenuItems()`, presença da discagem rápida (`WAPhoneSpeedDial::` em `onBuddyState`, `Subscribe`, `Unsubscribe`), `CheckUpdates()`, `OnUpdateCheckerLoaded()`, guarda do site |
| `microsip.cpp`     | crash report desativado (`WAPHONE_SEND_CRASH_REPORTS`)         |
| `global.cpp`       | guarda do link de ajuda                                        |
| `BaseDialog.*`     | `OnCtlColor` com o tema (todos os diálogos)                    |
| `ThemeDialog.cpp`  | `WAPhoneTheme::ResolveDark()`: claro/escuro segue a escolha do menu Tema |
| `lib/langpack.cpp` | carrega `langpack_pt-BR.txt` por padrão                        |
| `WAPhone.vcxproj`  | renomeado de `microsip.vcxproj`; `<Import>` de `wap\WAPhone.targets` |

Ganchos **visuais**: uma linha que entrega o desenho do controle ao
`wap/WAPhoneTheme.cpp`.

| Arquivo                | Gancho                                                   |
|------------------------|----------------------------------------------------------|
| `ButtonDialer.cpp`     | início de `DrawItem` → `WAPhoneTheme::DrawDialerKey()`    |
| `ButtonEx.h/.cpp`      | `DrawItem` → `WAPhoneTheme::DrawActionButton()` (Ligar/Desligar) |
| `ButtonBottom.cpp`     | início de `DrawItem` → `WAPhoneTheme::DrawChipButton()` (DND, AA...) |
| `LevelsSliderCtrl.cpp` | início de `OnCustomDraw` → `WAPhoneTheme::DrawSlider()`   |
| `StatusBar.cpp`        | fundo e cor do texto do tema                             |
| `Dialer.cpp`           | fonte Segoe UI e cor dos sinais de volume                |
| `res/dialog.rc2`       | fonte Segoe UI nos diálogos                              |
| `res/main.rc2`         | copyright da WAP                                         |

A barra de abas, o botão de menu e os botões de ícone (vídeo, mensagem, mudo)
são redesenhados por subclass em `WAPhoneTheme::AttachTabControl()` e
`AttachIconButton()`, sem tocar nos arquivos do MicroSIP.

Discagem rápida: `wap/WAPhoneSpeedDial.cpp` (painel com até 20 atalhos,
aberto pelo botão de estrela ao lado do menu). Os atalhos ficam em
`[WAPhone] SpeedDialNName/SpeedDialNNumber` no `.ini`. Com o painel aberto,
`MainDlg` recebe no `WM_SIZE` a largura sem o painel, então o layout do
MicroSIP não muda.

Ícones: `wap/res/WAPhone.ico` e `WAPhone-inactive.ico` (bandeja sem conta)
são gerados do W da marca (`wap/res/logo-w.png`) por
`scripts\Build-Icons.ps1` e ligados em `wap/WAPhoneOverrides.h`.

---

## Como atualizar para uma nova versão do MicroSIP

1. Baixe o código-fonte em <https://www.microsip.org/source>
   (ex.: `MicroSIP-3.23.7-src.7z`).
2. Na branch `main`, sem alterações pendentes, execute:

   ```powershell
   .\scripts\Update-MicroSIP.ps1 -Source C:\Downloads\MicroSIP-3.23.7-src.7z -Version 3.23.7
   ```

   O script atualiza a branch `upstream`, cria a tag `microsip-3.23.7` e faz
   o merge na `main`. É preciso ter o 7-Zip instalado. Sem ele, extraia o arquivo
   manualmente e passe a pasta em `-Source`.
3. Se houver conflitos, o script lista os arquivos. Resolva cada um mantendo
   o código novo do MicroSIP e reaplicando o gancho `// WAPHONE`.
4. **Confira as dependências.** Se a versão nova do MicroSIP usar um pjproject
   mais novo ou outra biblioteca, ajuste as versões em
   `scripts/Setup-Dependencies.ps1` e rode o script de novo.
5. Compile, teste e finalize (`git add -A`, `git commit`).

---

## Como publicar uma nova versão do WAPhone (atualização automática)

O WAPhone verifica novas versões pelas **Releases do GitHub**. Se houver versão
nova, ele avisa o usuário e abre a página da Release; nada é instalado sem o
usuário aceitar.

Repositório configurado em `wap/WAPhoneBranding.h`:

```c
#define WAPHONE_GITHUB_REPO "wasc1/WAPhone"
```

A cada versão:

1. Aumente `WAPHONE_VERSION` em `wap/WAPhoneBranding.h` (ex.: `1.1.0`) e faça commit.
2. Gere e publique:

   ```powershell
   .\scripts\Build-Release.ps1 -Publish -NotesFile .\notas.md
   ```

   O script compila, gera `WAPhone-Setup.exe`, `WAPhone-Portable.zip` e
   `SHA256SUMS.txt` em `dist\`, cria a tag `v1.1.0` e a Release no GitHub com
   esses arquivos. O texto de `notas.md` aparece no aviso de atualização.
   (Requer o GitHub CLI autenticado: `winget install GitHub.cli` e `gh auth login`.)
   Sem `-Publish`, só gera os arquivos em `dist\`.

Os nomes dos arquivos são sempre os mesmos, por isso os links da seção
[Download](#download) nunca mudam.

Requisitos para gerar o instalador: [Inno Setup 6](https://jrsoftware.org/isinfo.php)
(`winget install JRSoftware.InnoSetup`). O script do instalador é
`wap/installer/WAPhone.iss`.

A frequência da verificação segue a configuração original do MicroSIP
(Configurações > Atualizações). O menu "Verificar atualizações" força a checagem.

> Observação: a API do GitHub aceita 60 consultas por hora por IP sem
> autenticação. Em escritórios com muitos computadores atrás do mesmo IP, evite
> configurar a verificação como "sempre".

---

## Build

Requisitos: Visual Studio 2022 ou Build Tools 2022 com **C++ (v143)**, **MFC** e o
Windows SDK 10 (`winget install Microsoft.VisualStudio.2022.BuildTools`, com os
componentes de C++ e MFC).

O projeto fica **dentro da árvore do pjproject**, como no MicroSIP 3.23+. A pasta
pai deste repositório é montada automaticamente por:

```powershell
.\scripts\Setup-Dependencies.ps1
```

O script baixa, compila (Release/Win32) e organiza as dependências, com versões
fixadas no próprio script:

| Biblioteca  | Uso                              |
|-------------|----------------------------------|
| pjproject   | Motor SIP/áudio/vídeo            |
| opus        | Codec Opus                       |
| bcg729      | Codec G.729                      |
| SQLiteCpp   | Banco de contatos e chamadas     |

A configuração do pjproject usada pelo WAPhone fica em `wap/build/config_site.h`.

Depois:

```powershell
.\scripts\Build-Release.ps1      # compila e gera dist\WAPhone-Setup.exe e dist\WAPhone-Portable.zip
```

---

## Licença

Ver [LICENSE](LICENSE) (GNU GPL v2).

O MicroSIP é distribuído sob a **GNU GPL v2**, e o WAPhone, como trabalho derivado,
também. Quem distribuir o `WAPhone.exe` precisa disponibilizar o código-fonte
correspondente, incluindo as alterações, sob a mesma licença.
