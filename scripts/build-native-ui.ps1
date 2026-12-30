param([int]$Parallel = 2, [switch]$LinkMap, [switch]$Release)
$ErrorActionPreference = 'Stop'
$taskRoot = Split-Path $PSScriptRoot -Parent
$compilerRoot = (Get-ChildItem (Join-Path $taskRoot 'tools/msvc/VC/Tools/MSVC') -Directory | Sort-Object Name -Descending | Select-Object -First 1).FullName
$sdkRoot = Join-Path $taskRoot 'tools/msvc/Windows Kits/10'
$sdkVersion = (Get-ChildItem (Join-Path $sdkRoot 'Include') -Directory | Sort-Object Name -Descending | Select-Object -First 1).Name
$env:PATH = (Join-Path $compilerRoot 'bin/Hostx64/x64') + ';' + (Join-Path $sdkRoot "bin/$sdkVersion/x64") + ';' + $env:PATH
$env:INCLUDE = (Join-Path $compilerRoot 'include') + ';' + (Join-Path $sdkRoot "Include/$sdkVersion/ucrt") + ';' + (Join-Path $sdkRoot "Include/$sdkVersion/shared") + ';' + (Join-Path $sdkRoot "Include/$sdkVersion/um") + ';' + (Join-Path $sdkRoot "Include/$sdkVersion/winrt")
$env:LIB = (Join-Path $compilerRoot 'lib/x64') + ';' + (Join-Path $sdkRoot "Lib/$sdkVersion/ucrt/x64") + ';' + (Join-Path $sdkRoot "Lib/$sdkVersion/um/x64")
$cmake = Join-Path $taskRoot 'tools/cmake-4.1.0/cmake-4.1.0-windows-x86_64/bin/cmake.exe'
$ninja = Join-Path $taskRoot 'tools/ninja/ninja.exe'
$buildDir = Join-Path $taskRoot $(if($Release){'tools/native-ui-release-build'}else{'tools/native-ui-build'})
$juceSource = Join-Path $taskRoot '.cache/JUCE-ae9ad0d7bc5f7a96d11c69b23c1560132aadb99a'
& $cmake -S (Join-Path $taskRoot 'native-ui') -B $buildDir -G Ninja '-DCMAKE_BUILD_TYPE=Release' "-DZLPLAY_RELEASE=$(if($Release){'ON'}else{'OFF'})" "-DCMAKE_EXE_LINKER_FLAGS=$(if ($LinkMap) { '/MAP' } else { '' })" '-DCMAKE_C_COMPILER=cl' '-DCMAKE_CXX_COMPILER=cl' "-DCMAKE_MAKE_PROGRAM=$ninja" "-DFETCHCONTENT_SOURCE_DIR_JUCE=$juceSource"
if ($LASTEXITCODE -ne 0) { throw 'Falha ao configurar o protótipo nativo.' }
& $cmake --build $buildDir --config Release --parallel $Parallel
if ($LASTEXITCODE -ne 0) { throw 'Falha ao compilar o protótipo nativo.' }
