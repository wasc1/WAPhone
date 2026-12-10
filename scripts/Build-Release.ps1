<#
.SYNOPSIS
    Compila o WAPhone e gera os arquivos de distribuicao em dist\:
      WAPhone-Setup.exe     instalador (por usuario, sem administrador)
      WAPhone-Portable.zip  versao portatil (configuracao ao lado do .exe)
      SHA256SUMS.txt        hashes para conferencia

.DESCRIPTION
    A versao vem de WAPHONE_VERSION em wap\WAPhoneBranding.h.
    Os nomes dos arquivos sao fixos, entao os links abaixo nunca mudam e
    sempre entregam a ultima Release publicada:
      https://github.com/wasc1/WAPhone/releases/latest/download/WAPhone-Setup.exe
      https://github.com/wasc1/WAPhone/releases/latest/download/WAPhone-Portable.zip

    Com -Publish, cria a Release v<versao> no GitHub e anexa os arquivos
    (requer o GitHub CLI 'gh' autenticado: gh auth login).

.EXAMPLE
    .\scripts\Build-Release.ps1
.EXAMPLE
    .\scripts\Build-Release.ps1 -Publish -NotesFile .\notas.md
#>
param(
    [switch]$Publish,
    [string]$NotesFile
)

$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
Set-Location $repo

# --- Versao ------------------------------------------------------------------
$branding = Get-Content (Join-Path $repo 'wap\WAPhoneBranding.h') -Raw
if ($branding -notmatch '#define\s+WAPHONE_VERSION\s+"([0-9.]+)"') { throw 'WAPHONE_VERSION nao encontrado em wap\WAPhoneBranding.h' }
$version = $Matches[1]
Write-Host "WAPhone $version"

# --- Ferramentas -------------------------------------------------------------
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vsPath = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild -property installationPath
if (-not $vsPath) { throw 'Visual Studio / Build Tools 2022 nao encontrado.' }
$msbuild = Join-Path $vsPath 'MSBuild\Current\Bin\MSBuild.exe'

$iscc = @("$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe", "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe", "$env:ProgramFiles\Inno Setup 6\ISCC.exe") |
    Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $iscc) { throw 'Inno Setup 6 nao encontrado (winget install JRSoftware.InnoSetup).' }

# --- Build -------------------------------------------------------------------
& $msbuild WAPhone.vcxproj /p:Configuration=Release /p:Platform=Win32 /m /nologo /v:minimal
if ($LASTEXITCODE -ne 0) { throw 'Falha no build (se o WAPhone estiver aberto a partir de Release\, feche-o).' }

$release = Join-Path $repo 'Release'
$dist = Join-Path $repo 'dist'
if (Test-Path $dist) { Remove-Item -Recurse -Force $dist }
New-Item -ItemType Directory -Path $dist | Out-Null

# --- Instalador --------------------------------------------------------------
& $iscc /Q "/DAppVersion=$version" "/DSourceDir=$release" "/DOutputDir=$dist" (Join-Path $repo 'wap\installer\WAPhone.iss')
if ($LASTEXITCODE -ne 0) { throw 'Falha ao gerar o instalador.' }

# --- Portatil ----------------------------------------------------------------
$staging = Join-Path $env:TEMP "WAPhone-portable-$(Get-Random)"
New-Item -ItemType Directory -Path $staging | Out-Null
Copy-Item (Join-Path $release 'WAPhone.exe'), (Join-Path $release 'langpack_pt-BR.txt'), (Join-Path $repo 'LICENSE') $staging
Compress-Archive -Path (Join-Path $staging '*') -DestinationPath (Join-Path $dist 'WAPhone-Portable.zip')
Remove-Item -Recurse -Force $staging

# --- Hashes ------------------------------------------------------------------
Get-ChildItem $dist -File | ForEach-Object {
    '{0}  {1}' -f (Get-FileHash $_.FullName -Algorithm SHA256).Hash.ToLower(), $_.Name
} | Set-Content -Encoding ascii (Join-Path $dist 'SHA256SUMS.txt')

Get-ChildItem $dist | Format-Table Name, Length
Write-Host "Arquivos gerados em $dist" -ForegroundColor Green

# --- Publicacao --------------------------------------------------------------
if ($Publish) {
    if (-not (Get-Command gh -ErrorAction SilentlyContinue)) { throw "GitHub CLI nao encontrado (winget install GitHub.cli; depois: gh auth login)." }
    if (& git status --porcelain) { throw 'Ha alteracoes nao commitadas. Faca commit antes de publicar.' }
    $tag = "v$version"
    if (& git tag -l $tag) { throw "A tag $tag ja existe. Aumente WAPHONE_VERSION em wap\WAPhoneBranding.h." }
    & git tag $tag
    & git push origin $tag
    if ($LASTEXITCODE -ne 0) { throw 'Falha ao enviar a tag.' }
    $files = Get-ChildItem $dist -File | ForEach-Object { $_.FullName }
    if ($NotesFile) {
        & gh release create $tag @files --title "WAPhone $version" --notes-file $NotesFile
    }
    else {
        & gh release create $tag @files --title "WAPhone $version" --generate-notes
    }
    if ($LASTEXITCODE -ne 0) { throw 'Falha ao criar a Release no GitHub.' }
    Write-Host "Release $tag publicada." -ForegroundColor Green
}
