$ErrorActionPreference='Stop'
$taskRoot=Split-Path $PSScriptRoot -Parent
$gitRoot=$taskRoot.Replace('\','/')
$hasRepo=Test-Path -LiteralPath (Join-Path $taskRoot '.git')
if($hasRepo){
    $revision=(& git -c "safe.directory=$gitRoot" -C $taskRoot rev-parse HEAD).Trim()
    & git -c "safe.directory=$gitRoot" -C $taskRoot diff --quiet HEAD -- .gitignore native-ui scripts/build-native-ui.ps1 scripts/package-installer.ps1
    if($LASTEXITCODE -ne 0){throw 'Registre o código do teste antes de empacotar os fontes correspondentes.'}
    $sourceGit=@('-c',"safe.directory=$gitRoot",'-C',$taskRoot)
    $sourceTree=$revision
}else{
    # Cópia sem .git: o snapshot de fontes segue o .gitignore (allowlist pública) e usa um repositório
    # temporário fora da pasta do projeto, sem criar commit nem alterar o workspace.
    $snapshotGit=Join-Path ([IO.Path]::GetTempPath()) ('zlplay-source-'+[guid]::NewGuid().ToString('N')+'.git')
    & git init --bare --quiet $snapshotGit
    if($LASTEXITCODE -ne 0){throw 'Falha ao preparar o repositório temporário de fontes.'}
    $sourceGit=@("--git-dir=$snapshotGit","--work-tree=$taskRoot",'-c','core.autocrlf=false')
    & git @sourceGit add -A
    if($LASTEXITCODE -ne 0){throw 'Falha ao listar os fontes correspondentes.'}
    $sourceTree=(& git @sourceGit write-tree).Trim()
    $revision="workspace-$sourceTree (base 9303e921ed79337fe22d513b2034136390c5db0d, sem commit)"
}
$output=Join-Path $taskRoot 'dist/ZLPlay-0.2.20'
$payload=Join-Path $output 'payload'
$licenses=Join-Path $payload 'licenses'
New-Item -ItemType Directory -Force -Path $licenses | Out-Null
$built=Join-Path $taskRoot 'tools/native-ui-release-build/zlplay-native-prototype_artefacts/Release'
$qa=Join-Path $taskRoot 'tools/native-ui-build/zlplay-native-prototype_artefacts/Release'
$binary=Join-Path $built 'ZLPlay.exe'
if((Get-Item -LiteralPath $binary).VersionInfo.FileVersion -ne '0.2.20'){throw 'O executável deve ter a versão 0.2.20.'}
$cache=Get-Content (Join-Path $taskRoot 'tools/native-ui-release-build/CMakeCache.txt') -Raw
if($cache -notmatch 'ZLPLAY_RELEASE:BOOL=ON'){throw 'Este pacote exige a compilação de distribuição (-Release).'}
Copy-Item -LiteralPath $binary -Destination $payload
Copy-Item -LiteralPath (Join-Path $taskRoot 'app/Meuclick.wav') -Destination $payload
Copy-Item -LiteralPath (Join-Path $taskRoot 'native-ui/icon.ico') -Destination (Join-Path $payload 'ZLPlay-logo.ico')
# Pads sao importados pelo cliente: nenhum banco tonal vai no instalador.
foreach($name in @('guide-banks','shaker','runtime')){
    Copy-Item -LiteralPath (Join-Path $built $name) -Destination $payload -Recurse -Force
}
# The helper runtime is unchanged; reuse the verified local Node/speech resources.
foreach($name in @('node.exe','Node-LICENSE.txt','node_modules','native','runtime-source.json')){
    Copy-Item -LiteralPath (Join-Path $qa "runtime/$name") -Destination (Join-Path $payload 'runtime') -Recurse -Force
}
foreach($name in @('node.exe','zlplay-audio.exe','native/speech/ggml-base-q5_1.bin','remote-helper.cjs','speech-helper.cjs')){
    if(!(Test-Path -LiteralPath (Join-Path $payload "runtime/$name"))){throw "Runtime ausente: $name"}
}
$files=@{
 'LICENSE'='ZLPlay-AGPL-3.0.txt';'docs/licenses/GPL-3.0.txt'='GPL-3.0.txt';'docs/licenses/ASIO-LICENSE.txt'='ASIO-LICENSE.txt';
 'docs/LICENSING.md'='LICENSING.md';'THIRD_PARTY_NOTICES.md'='THIRD_PARTY_NOTICES.md';
 
 'native/vendor/signalsmith-stretch-main/LICENSE.txt'='Signalsmith-Stretch-LICENSE.txt';
 'native/vendor/linear-main/LICENSE.txt'='Signalsmith-Linear-LICENSE.txt';'native/vendor/libebur128/COPYING'='libebur128-LICENSE.txt';'native/vendor/dr_libs/LICENSE'='dr-mp3-LICENSE.txt'
}
foreach($entry in $files.GetEnumerator()){Copy-Item -LiteralPath (Join-Path $taskRoot $entry.Key) -Destination (Join-Path $licenses $entry.Value)}
Copy-Item -LiteralPath (Join-Path $payload 'runtime/Node-LICENSE.txt') -Destination $licenses
foreach($file in Get-ChildItem -LiteralPath (Join-Path $taskRoot 'native/speech') -File -Filter '*LICENSE*'){Copy-Item -LiteralPath $file.FullName -Destination $licenses}
$juce=Join-Path $taskRoot '.cache/JUCE-ae9ad0d7bc5f7a96d11c69b23c1560132aadb99a'
Copy-Item -LiteralPath (Join-Path $juce 'LICENSE.md') -Destination (Join-Path $licenses 'JUCE-LICENSE.md')
Copy-Item -LiteralPath (Join-Path $juce 'JUCE.spdx.json') -Destination $licenses
foreach($module in @('juce_core','juce_events','juce_data_structures','juce_graphics','juce_gui_basics','juce_audio_basics','juce_audio_devices','juce_audio_formats','juce_cryptography')){
    $moduleRoot=Join-Path $juce "modules/$module"
    Get-ChildItem -LiteralPath $moduleRoot -Recurse -File | Where-Object {$_.Name -match '^(LICENSE|LICENCE|COPYING|NOTICE|PATENTS|README|AUTHORS)(\.|$)'} | ForEach-Object {
        $relative=$_.FullName.Substring($moduleRoot.Length).TrimStart('\','/')
        $target=Join-Path $licenses ("JUCE-third-party/$module/"+$relative)
        New-Item -ItemType Directory -Force -Path (Split-Path $target -Parent) | Out-Null
        Copy-Item -LiteralPath $_.FullName -Destination $target
    }
}
& git @sourceGit archive --format=zip "--output=$(Join-Path $licenses 'CorrespondingSource.zip')" $sourceTree -- . ':(exclude)commercial' ':(exclude)docs/releases'
if($LASTEXITCODE -ne 0){throw 'Falha ao arquivar os fontes correspondentes.'}
if(-not $hasRepo){Remove-Item -LiteralPath $snapshotGit -Recurse -Force -ErrorAction SilentlyContinue}
@"
ZLPlay 0.2.20
Source commit: $revision
CorrespondingSource.zip contains the exact committed source snapshot.
Free software distributed under AGPL-3.0-only.
JUCE pinned source: https://github.com/juce-framework/JUCE/tree/ae9ad0d7bc5f7a96d11c69b23c1560132aadb99a
Node.js helper source: https://nodejs.org/dist/v22.23.5/node-v22.23.5.tar.gz
Other vendored sources and speech provenance: native/vendor/ and native/speech/README.md.
"@ | Set-Content -LiteralPath (Join-Path $licenses 'SOURCE_CODE.txt') -Encoding utf8
Copy-Item -LiteralPath (Join-Path $taskRoot 'native-ui/LEIA-ME.txt') -Destination (Join-Path $payload 'LEIA-ME.txt') -Force
$compiler=Join-Path $env:LOCALAPPDATA 'Programs\Inno Setup 6\ISCC.exe'
if(!(Test-Path -LiteralPath $compiler)){throw 'Inno Setup 6 ausente.'}
# instalador no padrao dos programas ZL (native-ui/installer/zlplay.iss)
& (Join-Path $PSScriptRoot 'make-installer-side.ps1') -Versao '0.2.20'
$mb=[math]::Ceiling((Get-ChildItem -LiteralPath $payload -Recurse -File | Measure-Object Length -Sum).Sum/1MB)
$iss=Join-Path $taskRoot 'native-ui/installer/zlplay.iss'
$gerado=Join-Path $taskRoot 'native-ui/installer/zlplay.build.iss'
[IO.File]::WriteAllText($gerado,([IO.File]::ReadAllText($iss).Replace('@TAMANHO@',"$mb MB")),(New-Object Text.UTF8Encoding($true)))
$installer=Join-Path $output 'ZLPlay-Setup-0.2.20.exe'
& $compiler '/Qp' "/DPublish=$payload" "/DSaida=$output" "/DIcone=$(Join-Path $taskRoot 'native-ui/icon.ico')" '/FZLPlay-Setup-0.2.20' $gerado
$codigo=$LASTEXITCODE; Remove-Item -LiteralPath $gerado
if($codigo -ne 0){throw 'Falha ao gerar instalador.'}
$hash=(Get-FileHash -LiteralPath $installer -Algorithm SHA256).Hash.ToLowerInvariant()
"$hash  $([IO.Path]::GetFileName($installer))" | Set-Content -LiteralPath (Join-Path $output 'SHA256SUMS.txt') -Encoding ascii
Write-Output $installer
