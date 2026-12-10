# WAPhone

Softphone SIP para Windows baseado no [MicroSIP](https://www.microsip.org/)
(GPL v2), com identidade visual, recursos e mecanismo de atualização próprios.

O repositório é organizado para que **as atualizações do MicroSIP e as
personalizações do WAPhone não interfiram umas nas outras**.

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
WAPhone/                  <- este repositório (código do app)
  wap/                    <- TODO o código e arquivos próprios do WAPhone
  scripts/                <- ferramentas (atualização do MicroSIP)
  *.cpp, *.h, lib/, res/  <- código do MicroSIP (com ganchos mínimos)
../pjlib, ../pjsip, ...   <- dependências (fora do repositório)
../third_party, ../lib    <- dependências (fora do repositório)
```

O projeto espera as dependências **na pasta pai** (`..\pjlib`, `..\pjsip`,
`..\pjmedia`, `..\pjnath`, `..\pjlib-util`, `..\third_party`, `..\lib`), como no
MicroSIP original.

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
| `mainDlg.cpp`      | include do updater, message map, `WAPhoneBeforeCreate()`, `WAPhoneAdjustInitialSize()`, `WAPhoneAfterInitUI()`, `WAPhoneAppendMenuItems()`, `CheckUpdates()`, `OnUpdateCheckerLoaded()`, guarda do site |
| `microsip.cpp`     | crash report desativado (`WAPHONE_SEND_CRASH_REPORTS`)         |
| `global.cpp`       | guarda do link de ajuda                                        |
| `BaseDialog.*`     | `OnCtlColor` com o tema (todos os diálogos)                    |
| `lib/langpack.cpp` | carrega `langpack_pt-BR.txt` por padrão                        |
| `WAPhone.vcxproj`  | renomeado de `microsip.vcxproj`; toolset v143, SDK 10, sem `opus.lib`, `<Import>` de `wap\WAPhone.targets` |

Personalizações **visuais** que mudam o desenho de controles do MicroSIP
(`ButtonBottom.cpp`, `ButtonDialer.cpp`, `ButtonEx.cpp`, `Dialer.cpp`,
`res/dialog.rc2`, `res/main.rc2`) ficam no próprio arquivo, porque não há
alternativa. São os pontos com mais chance de conflito numa atualização.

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
4. **Confira as dependências.** O MicroSIP costuma atualizar o PJSIP
   (ex.: 3.22.3 usa pjproject 2.15.1, e a 3.23.4 passou para 2.17). Atualize e
   recompile `..\pjlib`, `..\pjsip` etc. conforme a versão nova.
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

1. Aumente `WAPHONE_VERSION` em `wap/WAPhoneBranding.h` (ex.: `1.1.0`).
2. Compile em Release, faça commit e crie a tag: `git tag v1.1.0`, `git push --tags`.
3. No GitHub, crie uma **Release** a partir da tag `v1.1.0`, anexe o instalador
   ou o `.zip`, e escreva as novidades na descrição. Esse texto aparece no aviso.

A frequência da verificação segue a configuração original do MicroSIP
(Configurações > Atualizações). O menu "Verificar atualizações" força a checagem.

> Observação: a API do GitHub aceita 60 consultas por hora por IP sem
> autenticação. Em escritórios com muitos computadores atrás do mesmo IP, evite
> configurar a verificação como "sempre".

---

## Build

- Visual Studio 2022 com o componente **MFC para v143** e o Windows SDK 10.0.19041.0
- A partir do MicroSIP 3.23, o projeto deve ficar **dentro da árvore do pjproject**
  (usa `..\build\vs\pjproject-vs14-common-config.props` para escolher toolset/SDK).
  Layout esperado da pasta pai:

  ```
  pjproject/                 <- árvore do pjproject (versão usada pelo MicroSIP)
    build/vs/                <- props de build do pjproject
    pjlib/ pjsip/ pjmedia/ pjnath/ pjlib-util/
    third_party/             <- inclui SQLiteCpp, bcg729, opus, sdl, ...
    lib/                     <- libpjproject-*.lib compilada
    WAPhone/                 <- este repositório
  ```

```
MSBuild WAPhone.vcxproj /p:Configuration=Release /p:Platform=Win32 /m
```

Saída: `Release\WAPhone.exe` (+ `langpack_pt-BR.txt`).

---

## Licença

Ver [LICENSE](LICENSE) (GNU GPL v2).

O MicroSIP é distribuído sob a **GNU GPL v2**, e o WAPhone, como trabalho derivado,
também. Quem distribuir o `WAPhone.exe` precisa disponibilizar o código-fonte
correspondente, incluindo as alterações, sob a mesma licença.
