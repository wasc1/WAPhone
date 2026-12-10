<#
.SYNOPSIS
    Monta a pasta de trabalho necessaria para compilar o WAPhone:
    pjproject + opus + bcg729 + SQLiteCpp/sqlite3, compilados em Release/Win32.

.DESCRIPTION
    O projeto do WAPhone (como o do MicroSIP 3.23+) fica DENTRO da arvore do
    pjproject e referencia ..\build\vs, ..\pjlib, ..\third_party, ..\lib etc.

        <Workspace>\                  arvore do pjproject
            build\vs\  pjlib\  pjsip\  pjmedia\  ...
            third_party\opus\          opus.h ... + Win32\opus.lib
            third_party\bcg729\        encoder.h decoder.h + Win32\bcg729.lib
            third_party\SQLiteCpp\     SQLiteCpp\*.h + Win32\Release\SQLiteCpp.lib, sqlite3.lib
            third_party\lib\           libs do pjproject + chkstk_ms.lib (vazio)
            lib\                       libpjproject-i386-Win32-vc14-Release-Static.lib
            WAPhone\                   este repositorio

    Por padrao <Workspace> e a pasta pai deste repositorio.
    As versoes ficam fixadas abaixo; para atualizar uma dependencia, altere a
    versao aqui e rode o script de novo.

    Requisitos: Visual Studio 2022 / Build Tools com C++ (v143) e MFC, CMake
    (incluido nas Build Tools) e acesso a internet.

.EXAMPLE
    .\scripts\Setup-Dependencies.ps1
#>
param(
    [string]$Workspace = (Split-Path -Parent (Split-Path -Parent $PSScriptRoot))
)

$ErrorActionPreference = 'Stop'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

# --- Versoes fixadas ---------------------------------------------------------
$PjprojectVersion = '2.18'
$OpusVersion      = '1.5.2'
$Bcg729Version    = '1.1.2'
$SqliteCppVersion = '3.4.0'

$sources = @(
    @{ Name = "pjproject-$PjprojectVersion"; Url = "https://github.com/pjsip/pjproject/archive/refs/tags/$PjprojectVersion.tar.gz" },
    @{ Name = "opus-$OpusVersion";           Url = "https://github.com/xiph/opus/releases/download/v$OpusVersion/opus-$OpusVersion.tar.gz" },
    @{ Name = "bcg729-$Bcg729Version";       Url = "https://github.com/BelledonneCommunications/bcg729/archive/refs/tags/$Bcg729Version.tar.gz" },
    @{ Name = "SQLiteCpp-$SqliteCppVersion"; Url = "https://github.com/SRombauts/SQLiteCpp/archive/refs/tags/$SqliteCppVersion.tar.gz" }
)

$repo = Split-Path -Parent $PSScriptRoot
$Workspace = (Resolve-Path $Workspace).Path
$depsDir = Join-Path $Workspace '_deps'
$downloads = Join-Path $depsDir 'downloads'
$srcDir = Join-Path $depsDir 'src'
$buildDir = Join-Path $depsDir 'build'
$thirdParty = Join-Path $Workspace 'third_party'
Write-Host "Pasta de trabalho: $Workspace"

# --- Ferramentas -------------------------------------------------------------
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vsPath) { throw 'Visual Studio / Build Tools 2022 com C++ nao encontrado.' }
$msbuild = Join-Path $vsPath 'MSBuild\Current\Bin\MSBuild.exe'
$cmake = Join-Path $vsPath 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
if (-not (Test-Path $cmake)) { $cmake = (Get-Command cmake -ErrorAction SilentlyContinue).Source }
if (-not $cmake) { throw 'CMake nao encontrado.' }

function Invoke-Checked([string]$exe, [string[]]$arguments) {
    & $exe @arguments
    if ($LASTEXITCODE -ne 0) { throw "Falhou ($LASTEXITCODE): $exe $($arguments -join ' ')" }
}

# --- Downloads ---------------------------------------------------------------
New-Item -ItemType Directory -Force -Path $downloads, $srcDir, $buildDir | Out-Null
foreach ($s in $sources) {
    $archive = Join-Path $downloads "$($s.Name).tar.gz"
    if (-not (Test-Path $archive)) {
        Write-Host "Baixando $($s.Name)..."
        Invoke-WebRequest -Uri $s.Url -OutFile $archive -UseBasicParsing
    }
    if (-not (Test-Path (Join-Path $srcDir $s.Name))) {
        Invoke-Checked "$env:SystemRoot\System32\tar.exe" @('-xzf', $archive, '-C', $srcDir)
    }
}

# --- pjproject ---------------------------------------------------------------
$pjMarker = Join-Path $depsDir 'pjproject.version'
$pjInstalled = if (Test-Path $pjMarker) { (Get-Content $pjMarker -Raw).Trim() } else { '' }
if ($pjInstalled -ne $PjprojectVersion) {
    if ((Test-Path (Join-Path $Workspace 'pjlib')) -and $pjInstalled -eq '') {
        throw "Ja existe uma arvore do pjproject de versao desconhecida em $Workspace. Mova pjlib, pjsip, pjmedia, pjnath, pjlib-util, third_party e lib para outra pasta e rode de novo."
    }
    Write-Host "Copiando pjproject $PjprojectVersion para $Workspace..."
    robocopy (Join-Path $srcDir "pjproject-$PjprojectVersion") $Workspace /E /NFL /NDL /NJH /NJS /NP | Out-Null
    if ($LASTEXITCODE -ge 8) { throw "robocopy falhou ($LASTEXITCODE)" }
    Set-Content -Path $pjMarker -Value $PjprojectVersion -Encoding ascii
}
Copy-Item (Join-Path $repo 'wap\build\config_site.h') (Join-Path $Workspace 'pjlib\include\pj\config_site.h') -Force

$cmakeCommon = @('-G', 'Visual Studio 17 2022', '-A', 'Win32',
    '-DCMAKE_POLICY_DEFAULT_CMP0091=NEW',
    '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded',
    '-DBUILD_SHARED_LIBS=OFF')

# --- opus --------------------------------------------------------------------
Write-Host 'Compilando opus...'
$b = Join-Path $buildDir 'opus'
Invoke-Checked $cmake (@('-S', (Join-Path $srcDir "opus-$OpusVersion"), '-B', $b) + $cmakeCommon + @('-DOPUS_BUILD_TESTING=OFF', '-DOPUS_BUILD_PROGRAMS=OFF'))
Invoke-Checked $cmake @('--build', $b, '--config', 'Release', '--parallel')
$opusDir = Join-Path $thirdParty 'opus'
New-Item -ItemType Directory -Force -Path (Join-Path $opusDir 'Win32') | Out-Null
Copy-Item (Join-Path $srcDir "opus-$OpusVersion\include\*.h") $opusDir -Force
Copy-Item (Join-Path $b 'Release\opus.lib') (Join-Path $opusDir 'Win32\opus.lib') -Force

# --- bcg729 ------------------------------------------------------------------
Write-Host 'Compilando bcg729...'
$b = Join-Path $buildDir 'bcg729'
Invoke-Checked $cmake (@('-S', (Join-Path $srcDir "bcg729-$Bcg729Version"), '-B', $b) + $cmakeCommon + @('-DENABLE_STRICT=NO', '-DENABLE_UNIT_TESTS=NO'))
Invoke-Checked $cmake @('--build', $b, '--config', 'Release', '--parallel')
$bcgDir = Join-Path $thirdParty 'bcg729'
New-Item -ItemType Directory -Force -Path (Join-Path $bcgDir 'Win32') | Out-Null
Copy-Item (Join-Path $srcDir "bcg729-$Bcg729Version\include\bcg729\*.h") $bcgDir -Force
$bcgLib = Get-ChildItem $b -Recurse -Filter '*bcg729*.lib' | Where-Object { $_.FullName -match '\\Release\\' } | Select-Object -First 1
if (-not $bcgLib) { throw 'bcg729.lib nao encontrado apos o build.' }
Copy-Item $bcgLib.FullName (Join-Path $bcgDir 'Win32\bcg729.lib') -Force

# --- SQLiteCpp + sqlite3 -----------------------------------------------------
Write-Host 'Compilando SQLiteCpp...'
$b = Join-Path $buildDir 'SQLiteCpp'
Invoke-Checked $cmake (@('-S', (Join-Path $srcDir "SQLiteCpp-$SqliteCppVersion"), '-B', $b) + $cmakeCommon + @(
    '-DSQLITECPP_INTERNAL_SQLITE=ON', '-DSQLITECPP_RUN_CPPLINT=OFF', '-DSQLITECPP_RUN_CPPCHECK=OFF',
    '-DSQLITECPP_BUILD_TESTS=OFF', '-DSQLITECPP_BUILD_EXAMPLES=OFF', '-DSQLITECPP_INSTALL=OFF'))
Invoke-Checked $cmake @('--build', $b, '--config', 'Release', '--parallel')
$sqlDir = Join-Path $thirdParty 'SQLiteCpp'
$sqlLibDir = Join-Path $sqlDir 'Win32\Release'
New-Item -ItemType Directory -Force -Path $sqlLibDir, (Join-Path $sqlDir 'SQLiteCpp') | Out-Null
Copy-Item (Join-Path $srcDir "SQLiteCpp-$SqliteCppVersion\include\SQLiteCpp\*.h") (Join-Path $sqlDir 'SQLiteCpp') -Force
foreach ($name in @('SQLiteCpp.lib', 'sqlite3.lib')) {
    $lib = Get-ChildItem $b -Recurse -Filter $name | Where-Object { $_.FullName -match '\\Release\\' } | Select-Object -First 1
    if (-not $lib) { throw "$name nao encontrado apos o build." }
    Copy-Item $lib.FullName (Join-Path $sqlLibDir $name) -Force
}

# --- chkstk_ms.lib -----------------------------------------------------------
# O projeto do MicroSIP lista chkstk_ms.lib (necessaria so quando bibliotecas
# sao compiladas com MinGW). Como tudo aqui e compilado com MSVC, basta uma
# biblioteca vazia para satisfazer o linker.
$tpLib = Join-Path $thirdParty 'lib'
New-Item -ItemType Directory -Force -Path $tpLib | Out-Null
$stubDir = Join-Path $buildDir 'chkstk_ms'
New-Item -ItemType Directory -Force -Path $stubDir | Out-Null
Set-Content -Path (Join-Path $stubDir 'chkstk_ms.c') -Value 'static int wap_chkstk_ms_placeholder;' -Encoding ascii
$vcvars = Join-Path $vsPath 'VC\Auxiliary\Build\vcvars32.bat'
cmd /c "`"$vcvars`" >nul && cd /d `"$stubDir`" && cl /nologo /c /MT chkstk_ms.c && lib /nologo /out:`"$tpLib\chkstk_ms.lib`" chkstk_ms.obj"
if ($LASTEXITCODE -ne 0) { throw 'Falha ao gerar chkstk_ms.lib' }

# --- Compilar pjproject ------------------------------------------------------
Write-Host "Compilando pjproject $PjprojectVersion (pode demorar)..."
Invoke-Checked $msbuild @((Join-Path $Workspace 'pjproject-vs14.sln'), '/t:libpjproject', '/p:Configuration=Release-Static', '/p:Platform=Win32', '/m', '/nologo', '/v:minimal')
$pjLib = Join-Path $Workspace 'lib\libpjproject-i386-Win32-vc14-Release-Static.lib'
if (-not (Test-Path $pjLib)) { throw "Nao encontrado: $pjLib" }

Write-Host ''
Write-Host 'Dependencias prontas. Para compilar o WAPhone:' -ForegroundColor Green
Write-Host '  .\scripts\Build-Release.ps1'
