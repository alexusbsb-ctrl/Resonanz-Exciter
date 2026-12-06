# Validação desta entrega

- PASSOU: testes C++17 do núcleo modal e proteção de saída, compilados com g++ e warnings tratados como erros.
- PASSOU: testes NaN, Inf, denormal, teto exato -0.3 dBFS, limiter bipolar, joelho do clipper, seis taxas de amostragem (8/44.1/48/96/192/768 kHz), recuperação após entrada inválida, atividade do modelo e excitação zero.
- PASSOU: verificação sintática das fontes completas PluginProcessor.cpp e PluginEditor.cpp contra headers oficiais JUCE 8.0.12.
- NÃO EXECUTADO: compilação/link final com MSVC no Windows, execução do GitHub Actions, validator VST3 e teste em DAW.

O workflow está pronto para executar no seu repositório GitHub. Os testes do núcleo não provam comportamento do host ou resultado sonoro profissional; valide o binário na sua DAW antes de distribuir ou usar em produção.
