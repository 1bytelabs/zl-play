# Compilar o ZL Play no Windows

## Ferramentas

Os scripts esperam, dentro da pasta do projeto:

- `tools/msvc`: compilador MSVC e Windows SDK portáteis
- `tools/cmake-4.1.0` e `tools/ninja`
- `.cache/JUCE-ae9ad0d7bc5f7a96d11c69b23c1560132aadb99a`: fonte do JUCE (o mesmo commit fixado em `CMakeLists.txt`)

## Passos

1. Cópia de testes: `powershell -ExecutionPolicy Bypass -File scripts/build-native-ui.ps1`
2. Reconhecimento de guia: `node scripts/build-speech.mjs` e `node scripts/download-model.mjs`
3. Runtime do controle remoto: `npm install`, depois `powershell -ExecutionPolicy Bypass -File scripts/setup-native-helper.ps1`
4. Programa distribuído: `powershell -ExecutionPolicy Bypass -File scripts/build-native-ui.ps1 -Release`
5. Instalador (Inno Setup 6): `powershell -ExecutionPolicy Bypass -File scripts/package-installer.ps1`

## Testes

`node scripts/test-native-ui.mjs`
