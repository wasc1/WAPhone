<#
.SYNOPSIS
    Importa uma nova versao do codigo-fonte do MicroSIP na branch 'upstream'
    e faz o merge dela na branch 'main' (WAPhone).

.DESCRIPTION
    1. Confere que nao ha alteracoes pendentes.
    2. Extrai o .7z (se for o caso) baixado de https://www.microsip.org/source
    3. Na branch 'upstream', substitui todo o codigo pelo da nova versao,
       faz commit e cria a tag microsip-<versao>.
    4. Volta para 'main' e executa 'git merge upstream'.
       Se houver conflitos, o script para e lista os arquivos; resolva-os,
       compile, teste e finalize com 'git commit'.

    Dependencias de terceiros (pjproject, third_party) NAO fazem parte do
    repositorio e precisam ser atualizadas a parte (ver README.md).

.EXAMPLE
    .\scripts\Update-MicroSIP.ps1 -Source C:\Downloads\MicroSIP-3.23.7-src.7z -Version 3.23.7

.EXAMPLE
    .\scripts\Update-MicroSIP.ps1 -Source C:\Downloads\MicroSIP-3.23.7-src -Version 3.23.7 -NoMerge
#>
param(
    [Parameter(Mandatory = $true)] [string]$Source,
    [Parameter(Mandatory = $true)] [string]$Version,
    [switch]$NoMerge
)

$ErrorActionPreference = 'Stop'

function Invoke-Git {
    & git @args
    if ($LASTEXITCODE -ne 0) { throw "Falhou: git $($args -join ' ')" }
}

$repo = Split-Path -Parent $PSScriptRoot
Set-Location $repo

# --- 1. Verificacoes ---------------------------------------------------------
$branch = (& git rev-parse --abbrev-ref HEAD).Trim()
if ($branch -ne 'main') { throw "Execute a partir da branch 'main' (atual: $branch)." }
if (& git status --porcelain) { throw "Ha alteracoes nao commitadas. Faca commit (ou git stash) antes de atualizar." }
if (& git tag -l "microsip-$Version") { throw "A versao $Version ja foi importada (tag microsip-$Version existe)." }

# --- 2. Extrair .7z, se necessario -------------------------------------------
$tempDir = $null
if ($Source -like '*.7z') {
    $sevenZip = (Get-Command 7z -ErrorAction SilentlyContinue).Source
    if (-not $sevenZip) {
        foreach ($candidate in @("$env:ProgramFiles\7-Zip\7z.exe", "${env:ProgramFiles(x86)}\7-Zip\7z.exe")) {
            if (Test-Path $candidate) { $sevenZip = $candidate; break }
        }
    }
    if (-not $sevenZip) { throw "7-Zip nao encontrado. Extraia o .7z manualmente e passe a pasta em -Source." }
    $tempDir = Join-Path $env:TEMP "microsip-$Version-src-$(Get-Random)"
    & $sevenZip x $Source "-o$tempDir" -y | Out-Null
    if ($LASTEXITCODE -ne 0) { throw "Falha ao extrair $Source" }
    $Source = $tempDir
}

$project = Get-ChildItem -Path $Source -Filter 'microsip.vcxproj' -Recurse -Depth 3 | Select-Object -First 1
if (-not $project) { throw "microsip.vcxproj nao encontrado em $Source" }
$sourceRoot = $project.DirectoryName
Write-Host "Codigo do MicroSIP encontrado em: $sourceRoot"

try {
    # --- 3. Atualizar branch upstream ----------------------------------------
    Invoke-Git switch upstream

    # remove os arquivos rastreados (exceto configuracao do git)
    & git ls-files | Where-Object { $_ -notin @('.gitattributes', '.gitignore') } | ForEach-Object {
        $path = Join-Path $repo $_
        if (Test-Path -LiteralPath $path) { Remove-Item -LiteralPath $path -Force }
    }

    # copia o codigo novo, sem dependencias de terceiros
    robocopy $sourceRoot $repo /E /NFL /NDL /NJH /NJS /NP `
        /XD .git pjlib pjlib-util pjmedia pjnath pjsip pjsip-apps third_party WAPhone `
        /XF 'libpjproject*.lib' | Out-Null
    if ($LASTEXITCODE -ge 8) { throw "robocopy falhou (codigo $LASTEXITCODE)" }

    Invoke-Git add -A
    Invoke-Git commit -q -m "MicroSIP $Version (codigo original)"
    Invoke-Git tag "microsip-$Version"
    Write-Host "Branch upstream atualizada para MicroSIP $Version (tag microsip-$Version)."
}
catch {
    # desfaz a importacao parcial na branch upstream (a main nao e tocada)
    $current = (& git rev-parse --abbrev-ref HEAD).Trim()
    if ($current -eq 'upstream') {
        & git reset -q --hard
        & git clean -fdq
    }
    throw
}
finally {
    if ($tempDir -and (Test-Path $tempDir)) { Remove-Item -Recurse -Force $tempDir }
    $current = (& git rev-parse --abbrev-ref HEAD).Trim()
    if ($current -ne 'main') { & git switch main | Out-Null }
}

if ($NoMerge) {
    Write-Host "Merge nao executado (-NoMerge). Para integrar: git merge upstream"
    exit 0
}

# --- 4. Merge na main --------------------------------------------------------
& git merge upstream --no-ff -m "Atualiza base para MicroSIP $Version"
if ($LASTEXITCODE -ne 0) {
    Write-Host ""
    Write-Host "Conflitos para resolver:" -ForegroundColor Yellow
    & git diff --name-only --diff-filter=U
    Write-Host ""
    Write-Host "Resolva os arquivos acima (procure por <<<<<<< e pelos ganchos '// WAPHONE'),"
    Write-Host "compile, teste e finalize com: git add -A; git commit"
    Write-Host "Para desistir do merge: git merge --abort"
    exit 1
}
Write-Host "Merge concluido sem conflitos. Compile e teste antes de publicar." -ForegroundColor Green
