param([string]$OutputDirectory='')
$ErrorActionPreference='Stop'
$taskRoot=Split-Path $PSScriptRoot -Parent
if(!$OutputDirectory){$OutputDirectory=Join-Path $taskRoot 'tools/native-ui-build/zlplay-native-prototype_artefacts/Release/runtime'}
$version='22.23.5'
$expected='4a191082e9706866830379d577d2cc8a50c776fcd9436a8d061b063ed0d9a0e3'
$cache=Join-Path $taskRoot 'tools/native-helper-runtime'
New-Item -ItemType Directory -Force -Path $cache,$OutputDirectory | Out-Null
$archive=Join-Path $cache "node-v$version-win-x64.zip"
if(!(Test-Path -LiteralPath $archive)){Invoke-WebRequest -Uri "https://nodejs.org/dist/v$version/node-v$version-win-x64.zip" -OutFile $archive}
if((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash.ToLowerInvariant() -ne $expected){throw 'Checksum do runtime remoto inválido.'}
Expand-Archive -LiteralPath $archive -DestinationPath $cache -Force
$nodeRoot=Join-Path $cache "node-v$version-win-x64"
Copy-Item -LiteralPath (Join-Path $nodeRoot 'node.exe') -Destination $OutputDirectory
Copy-Item -LiteralPath (Join-Path $nodeRoot 'LICENSE') -Destination (Join-Path $OutputDirectory 'Node-LICENSE.txt')
Copy-Item -LiteralPath (Join-Path $taskRoot 'native-ui/remote-helper.cjs') -Destination $OutputDirectory
Copy-Item -LiteralPath (Join-Path $taskRoot 'native-ui/speech-helper.cjs') -Destination $OutputDirectory
$worker=Join-Path $taskRoot 'tools/native-ui-build/zlplay-native-worker_artefacts/Release/zlplay-audio.exe'
if(Test-Path -LiteralPath $worker){Copy-Item -LiteralPath $worker -Destination $OutputDirectory}
Copy-Item -LiteralPath (Join-Path $taskRoot 'app/Meuclick.wav') -Destination $OutputDirectory
New-Item -ItemType Directory -Force -Path (Join-Path $OutputDirectory 'native'),(Join-Path $OutputDirectory 'app') | Out-Null
Copy-Item -LiteralPath (Join-Path $taskRoot 'native/speech') -Destination (Join-Path $OutputDirectory 'native') -Recurse -Force
foreach($file in @('queue-model.mjs','beat-grid.mjs','performance-model.mjs')){Copy-Item -LiteralPath (Join-Path $taskRoot "app/$file") -Destination (Join-Path $OutputDirectory 'app')}
foreach($file in @('remote-host.cjs','remote-tls.cjs','speech.cjs','native-audio.cjs','guide-segments.cjs','runtime-paths.cjs','pad-folder.cjs')){Copy-Item -LiteralPath (Join-Path $taskRoot "desktop/$file") -Destination $OutputDirectory}
Push-Location $taskRoot
try{& (Join-Path $nodeRoot 'node.exe') (Join-Path $taskRoot 'scripts/copy-native-helper-dependencies.cjs') (Join-Path $OutputDirectory 'node_modules');if($LASTEXITCODE -ne 0){throw 'Falha ao copiar dependências do controle remoto.'}}
finally{Pop-Location}
@{version=$version;archiveSHA256=$expected;source="https://nodejs.org/dist/v$version/"} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $OutputDirectory 'runtime-source.json') -Encoding utf8
Write-Output 'Runtime opcional do controle remoto preparado.'
