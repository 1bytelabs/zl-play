# Licenciamento

O código próprio do ZL Play é AGPL-3.0-only. O projeto usa o JUCE sob AGPLv3 e, no Windows, os headers do ASIO SDK sob a alternativa GPLv3 oferecida pela Steinberg. A seção 13 da GPLv3 permite a combinação com a AGPLv3, mantendo as condições de cada parte.

ASIO is a registered trademark of Steinberg Media Technologies GmbH. A licença do código não concede direitos de marca. Não há certificação nem aprovação da Steinberg.

O ASIO permite falar com drivers instalados separadamente. O ZL Play não inclui ASIO4ALL nem drivers de fabricantes.

O instalador traz a pasta `licenses`, com as licenças dos componentes, `SOURCE_CODE.txt` e o código-fonte correspondente. Quem redistribuir o programa precisa cumprir as mesmas condições de fontes da GPL/AGPL.

## Fontes das dependências

- JUCE: commit `ae9ad0d7bc5f7a96d11c69b23c1560132aadb99a`
- Signalsmith Stretch, Signalsmith Linear, libebur128 e dr_mp3: em `native/vendor/`
- whisper.cpp: revisão `9386f239401074690479731c1e41683fbbeac557`, fixada em `scripts/build-speech.mjs`
- Modelo Whisper: endereço e SHA-256 em `scripts/download-model.mjs`

## English

ZL Play's own code is AGPL-3.0-only. JUCE is used under AGPLv3 and the ASIO SDK headers under the GPLv3 alternative offered by Steinberg. Redistributors must provide the corresponding source.
