#Requires -Version 5.1
<#
.SYNOPSIS
  Monta o pacote de distribuição do PS2Recomp Hub (Windows x64, runtime estático).
.DESCRIPTION
  Configura um build limpo em build_dist com runtime MSVC estático (/MT),
  compila ps2xHub, monta build_hub\dist\PS2RecompHub-v<VERSAO>-win64 com
  exe + SDL2.dll + fonte + LICENSE/NOTICE/README, confere com dumpbin que o
  runtime MSVC dinâmico sumiu, e apaga a árvore build_dist ao final
  (disciplina de disco). Reaproveita clones já baixados em build_base, se existirem.
.PARAMETER KeepBuild
  Não apaga a árvore build_dist ao final (útil para depurar o empacotamento).
#>
param(
    [switch]$KeepBuild
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root

# Versão do Hub a partir do project() em ps2xHub/CMakeLists.txt (fonte única).
$hubCMake = Get-Content (Join-Path $root 'ps2xHub\CMakeLists.txt') -Raw
$m = [regex]::Match($hubCMake, 'project\(ps2xHub VERSION\s+([0-9]+\.[0-9]+\.[0-9]+)')
if (-not $m.Success) { throw 'Não consegui ler a versão em ps2xHub/CMakeLists.txt' }
$version = $m.Groups[1].Value
Write-Host "== PS2Recomp Hub v$version — pacote de distribuição =="

$distBuild = Join-Path $root 'build_dist'
$dist = Join-Path $root "build_hub\dist\PS2RecompHub-v$version-win64"

$cmakeArgs = @(
    '-S', $root, '-B', $distBuild,
    '-G', 'Visual Studio 17 2022', '-A', 'x64',
    '-DCMAKE_POLICY_VERSION_MINIMUM=3.5',
    '-DCMAKE_POLICY_DEFAULT_CMP0091=NEW',
    '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded',
    '-DLIBDWARF_CRT=MT',
    '-DPS2X_BUILD_STUDIO=OFF',
    '-DPS2X_BUILD_RUNTIME=ON',
    '-DPS2X_BUILD_TEST=ON',
    '-DPS2X_BUILD_HUB=ON'
)

# Reaproveita clones já baixados quando existirem (economia de disco/rede).
$elfioSrc = Join-Path $root 'build_base\_deps-src\elfio'
if (Test-Path $elfioSrc) {
    $cmakeArgs += "-DFETCHCONTENT_SOURCE_DIR_ELFIO=$elfioSrc"
    Write-Host 'ELFIO: reaproveitando clone de build_base'
}
$raylibSrc = Join-Path $root 'build_base\_deps\raylib-src'
if (Test-Path $raylibSrc) {
    $cmakeArgs += "-DFETCHCONTENT_SOURCE_DIR_RAYLIB=$raylibSrc"
    Write-Host 'raylib: reaproveitando clone de build_base'
}

Write-Host '== Configure ='
& cmake @cmakeArgs
if ($LASTEXITCODE -ne 0) { throw "configure falhou com exit $LASTEXITCODE" }

Write-Host '== Build (ps2xHub, 1 job) ='
& cmake --build $distBuild --target ps2xHub --config Release --parallel 1
if ($LASTEXITCODE -ne 0) { throw "build falhou com exit $LASTEXITCODE" }

$release = Join-Path $distBuild 'ps2xHub\Release'
$exe = Join-Path $release 'ps2xHub.exe'
if (-not (Test-Path $exe)) { throw "exe não encontrado: $exe" }

Write-Host '== Dependências (dumpbin) ='
$dumpbin = Get-ChildItem "${env:ProgramFiles(x86)}\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\*\bin\Hostx64\x64\dumpbin.exe" |
    Select-Object -First 1 -ExpandProperty FullName
if ($dumpbin) {
    $deps = & $dumpbin /dependents $exe | Select-String -Pattern '\.dll' | ForEach-Object { $_.Line.Trim() }
    $deps | ForEach-Object { Write-Host "  $_" }
    $bad = $deps | Where-Object { $_ -match 'MSVCP140|VCRUNTIME|api-ms-win-crt' }
    if ($bad) { throw "Runtime MSVC dinâmico ainda presente: $bad" }
    Write-Host 'OK: nenhum MSVCP/VCRUNTIME no executável.'
} else {
    Write-Warning 'dumpbin não encontrado — verificação de dependências pulada.'
}

Write-Host '== Montando pacote ='
if (Test-Path $dist) { Remove-Item $dist -Recurse -Force }
New-Item -ItemType Directory -Force $dist | Out-Null
Copy-Item $exe (Join-Path $dist 'ps2xHub.exe') -Force
Copy-Item (Join-Path $release 'SDL2.dll') (Join-Path $dist 'SDL2.dll') -Force
Copy-Item (Join-Path $release 'Font_1.ttf') (Join-Path $dist 'Font_1.ttf') -Force
Copy-Item (Join-Path $release 'Font_2.ttf') (Join-Path $dist 'Font_2.ttf') -Force
Copy-Item (Join-Path $root 'LICENSE') (Join-Path $dist 'LICENSE') -Force
Copy-Item (Join-Path $root 'NOTICE') (Join-Path $dist 'NOTICE') -Force

$readme = @"
PS2Recomp Hub v$version

Interface desktop bilíngue (português/en) para o PS2Recomp: analisar, configurar
e recompilar jogos de PS2 sem linha de comando.

COMO USAR
1. Execute ps2xHub.exe
2. Passo 1: escolha o arquivo ELF do seu próprio jogo (ex.: SLUS_212.77)
3. Passo 2: Analisar o jogo
4. Passo 3: (opcional) ajuste a estratégia de funções
5. Passo 4: Salvar configuração
6. Passo 5: Recompilar agora

REQUISITOS
- Windows 10/11 64 bits
- Nenhum redistribuível necessário: o runtime C++ vai estático neste executável
  (verificado com dumpbin — só SDL2.dll e DLLs do próprio Windows).
- Nenhum arquivo de jogo acompanha o pacote: você fornece o seu próprio ELF.

CRÉDITOS E LICENÇA
Criado por RazielSpectro887. Baseado no PS2Recomp de ran-j
(https://github.com/ran-j/PS2Recomp). Licença GPL-3.0 (ver LICENSE e NOTICE).
"@
Set-Content -Path (Join-Path $dist 'README.txt') -Value $readme -Encoding UTF8

$total = (Get-ChildItem $dist -File | Measure-Object Length -Sum).Sum
Write-Host ("Pacote pronto em {0} ({1:N2} MB)" -f $dist, ($total / 1MB))

if (-not $KeepBuild -and (Test-Path $distBuild)) {
    Write-Host '== Limpando árvore build_dist ='
    & cmd /c "attrib -R build_dist\* /S /D" 2>$null | Out-Null
    & cmd /c "rmdir /s /q build_dist"
    Write-Host 'build_dist removida.'
}

Write-Host '== F5c concluído =='
