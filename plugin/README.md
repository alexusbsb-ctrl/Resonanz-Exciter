# Resonanz Exciter — Windows VST3

Plugin nativo C++17/JUCE 8.0.12, versão 1.0.0. Apenas Windows x64 / VST3. A interface é original, inspirada na disposição e paleta da imagem fornecida; não usa marcas nem código do produto de referência.

## Compilar no GitHub

1. Extraia este ZIP e envie seu conteúdo para a raiz de um repositório GitHub (incluindo a pasta oculta `.github`).
2. Abra **Actions → Resonanz Exciter · Windows VST3 → Run workflow**. O workflow também roda ao alterar o código do plugin.
3. Quando terminar, baixe **Resonanz-Exciter-Windows-x64** em Artifacts. Extraia o ZIP de artefato, depois o ZIP do plugin contido nele.
4. Copie a pasta inteira `Resonanz Exciter.vst3` para `C:\Program Files\Common Files\VST3\` e peça à DAW para reexaminar plugins. Não copie apenas a DLL interna.

O ZIP de fontes não contém um binário pré-compilado. A execução do GitHub exige um repositório com Actions habilitado e acesso à internet para obter JUCE. Nenhum workflow foi executado remotamente ao gerar estas fontes.

## Compilação local Windows

Instale Visual Studio 2022 (Desktop development with C++), SDK Windows e CMake 3.22+:

```powershell
cmake -S plugin -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
```

Resultado: `build/ResonanzExciter_artefacts/Release/VST3/Resonanz Exciter.vst3`.

## Modelo e controles

O modelo modal representa seis ressonadores mecânicos amortecidos: três para presença (2.8/4.2/5.9 kHz), três para brilho (7.8/10.2/13.2 kHz), com frequências limitadas conforme a taxa de amostragem. A força não linear assimétrica adiciona harmônicos pares e ímpares; a resposta dos modos usa discretização por invariância ao impulso. Não é uma emulação calibrada de circuito, nem um modelo de instrumento acústico real. Os filtros de entrada são divisores passa-altas de primeira ordem. JUCE fornece oversampling IIR de 4x para reduzir aliasing, sem prometer eliminá-lo.

- **Mid Air / High Air:** 0–100, suavização de 25 ms.
- **Trim:** -18 a +6 dB, padrão -4 dB.
- **Power:** desativa excitação e trim com suavização; conserva oversampling e latência. A segurança permanece ativa.
- **Link:** vincula os controles ao valor alterado; configuração local da interface, não automação nem estado persistente.
- **Soft Clip:** joelho suave a 82% do teto. Desativado, o limitador rígido permanece.
- **Presets:** Default, Vocal Presence, Silk Master, Drum Spark. Os valores dos parâmetros são armazenados pela DAW; o nome selecionado é uma conveniência local.
- Mono e estéreo, estados persistidos via APVTS, sem MIDI. Precisão de processamento float32. Não há redimensionamento da janela.

## Segurança de áudio

O fim de `processBlock`, após downsampling, sanitiza **cada amostra em todos os canais**: NaN/Inf tornam-se zero, valores menores que 1e-20 (incluindo denormals) tornam-se zero e a amplitude nunca excede **-0.3 dBFS**. `ScopedNoDenormals` protege o callback. Entrada inválida reinicia o modelo do canal. Sem alocação dinâmica, mutex, arquivo ou atualização de GUI no callback. Blocos maiores que o tamanho preparado são subdivididos.

O limite é **sample-peak**, não true-peak, e não é um limiter com lookahead/release. Picos intersample podem exceder o teto na conversão analógica ou após processamento posterior. Ao usar bypass da DAW, o callback bypass suaviza excitação/trim para áudio seco pelo mesmo caminho de oversampling e latência; o limitador rígido e a sanitização continuam ativos. Aplique volume inicial baixo durante validação.

## Testes e validação

`plugin/Tests/DspTests.cpp` testa NaN, Inf, denormals, teto, clipper, seis taxas de amostragem, recuperação e atividade do modelo. O núcleo é independente do JUCE e pode ser testado com:

```sh
g++ -std=c++17 -O2 -Iplugin/Source plugin/Tests/DspTests.cpp -o dsp-tests
./dsp-tests
```

Esses testes não substituem validação do binário no Windows/DAW. Antes de distribuir, teste instâncias mono/estéreo, automação, recall, bypass, taxas de amostragem, silêncio, latência e renderização offline no host pretendido. Recomenda-se executar também o validator oficial VST3/plug-in validator após a compilação.

## Licenças

As fontes originais deste projeto são fornecidas sob MIT (LICENSE). **JUCE não está incluído**: o CMake baixa JUCE, cujo uso/distribuição exige cumprimento da licença JUCE (AGPLv3 ou licença comercial aplicável). Para distribuição proprietária, obtenha a licença adequada em https://juce.com/legal/juce-8-licence/. Verifique também os termos do SDK VST3 incluído no JUCE. A licença MIT destas fontes não relicencia dependências.
