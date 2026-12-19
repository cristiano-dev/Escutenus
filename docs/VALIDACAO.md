# Registro de validação

**Última execução em 14/12/2026.** Versão de avaliação em prévia, Linux x64 CPU. O motor executou o reconhecimento e a identificação de vozes com os dois modelos locais. A estação testada não sustentou duas entradas contínuas em tempo real. Não há homologação de transmissão.

## Evidências da base

| Item | Resultado |
| --- | --- |
| Ambiente | Linux x86_64, GNU C++ 15.2.0, CMake 4.2.3, Ninja 1.13.2 |
| `dev` | Configuração concluída. CTest aprovou `base.manifesto` (1/1) |
| `release` | Configuração concluída. CTest aprovou `base.manifesto` (1/1) |
| Testes negativos manuais | Sete cópias temporárias do manifesto foram rejeitadas, cada uma com uma alteração isolada |

Reprodução pelos [comandos de compilação](COMPILACAO.md). As alterações negativas foram versão diferente do SDK, revisão truncada, identificador ASR incorreto, hash com caractere inválido, URL divergente, nome de arquivo incompatível com Q8_0 e tamanho zero.

**Alcance da evidência.** Os testes conferem a estrutura e a coerência dos metadados. Na revisão inicial ainda não havia binários do aplicativo. A integridade dos downloads, a compilação nativa, a inferência e a comunicação com equipamentos dependem de ensaios próprios.

## Prontidão por requisito

| Critério | Estado | Evidência necessária |
| --- | --- | --- |
| [A · Motor](ACEITE.md#cenario-a) | Aprovado no ensaio sintético em CPU | [Inferência real](#motor-cpu) |
| [B · Sessões e WAV](ACEITE.md#cenario-b) | Parcial em Linux | 1× sem alto-falante, rápido, pausa, retomada, troca de painel e cancelamento. Falta sincronismo audível |
| [C · Voz e texto](ACEITE.md#cenario-c) | Trocas aprovadas no conjunto sintético em inglês | [Trocas e tempos](#trocas). [Omissões em português](#portugues). [Pontuação em português](#pontuacao). Falta corpus humano anotado |
| [Interface e ajustes](ACEITE.md#interface-e-ajustes) | Parcial em Linux e [Windows](#windows-vulkan) | Janela, persistência, [seletor de dispositivo](#seletor-dispositivo) e conferência das opções nativas. Faltam efeitos individuais |
| [D · Entrada](ACEITE.md#cenario-d) | Parcial | [DeckLink Studio 4K no Windows](#sdi-windows), [captura virtual no Linux](#entradas-linux) e reconexão simulada. Faltam sinais físicos distinguíveis, compartilhamento e reconexão em bancada |
| [E · Legendas e saída](ACEITE.md#cenario-e) | Aprovado nos ensaios simulados | [Monitor CC](#monitor-cc) em CC1 a CC4, controle de fluxo, reconexão e um WAV com inferência real em CC1 |
| [E · Bancada](ACEITE.md#cenario-e) | Pendente | Recepção física no equipamento e serviços testados |
| [F · Continuidade](ACEITE.md#cenario-f) | Perfil inicial reprovado. Ajuste parcial | [Ensaios em CPU](#capacidade). Um fluxo por dois minutos sem fila cheia. Dois fluxos abaixo de 1× |
| [G · Distribuição](ACEITE.md#cenario-g) | Parcial em Linux CPU e [Windows CPU/Vulkan](#windows-vulkan) | Pacotes locais verificados. Faltam instalador Windows, sistema limpo e CUDA |

## Como registrar uma execução

Acrescente uma entrada datada para cada ensaio. Atualize a linha correspondente com o resultado e o link para a evidência. Conserve os resultados anteriores quando o ambiente ou a revisão mudarem.

- Identifique cenário, tipo de teste, revisão do código e versão efetiva do motor.
- Registre sistema, processador, RAM, acelerador, VRAM, driver, quantidade de fluxos e ajustes relevantes.
- Informe comandos, identificação dos dados de teste, duração e comportamento esperado.
- Registre o observado, métricas por fluxo, divergências e limitações. Exclua do relatório mídia, falas e credenciais.
- Classifique o resultado como **aprovado**, **reprovado** ou **pendente**. Para ensaios parciais, identifique exatamente os casos executados e aqueles que ficaram de fora.

<a id="motor-cpu"></a>

## 13/12/2026 · Motor em CPU, cenário A

**Aprovado para os dois WAVs sintéticos.** Ubuntu 26.04 x64, Xeon E3-1240 V2, 30 GiB de RAM, quatro threads, R=1, sem lote. Sem GPU disponível. SDK 0.3.1 na revisão e pesos Q8_0 do manifesto verificados por SHA-256. O adaptador ativou palavras nas parciais, tempos e diarização. Um processo, um construtor de Recognizer, um objeto de cada modelo confirmado pelos acessores nativos. A contagem de cargas decorre do caminho único do construtor na revisão fixada, sem instrumentar o carregador interno. Aberturas cumulativas 1 e 2 isoladas, 3 e 4 simultâneas, 5 e 6 com parada manual.

Reprodução a partir da raiz após compilar em dev, com FFmpeg/Flite.

```sh
python3 tests/integracao/gerar.py data/testes/fontes
python3 tests/integracao/cenario_a.py build/dev/escutenus-motor data/testes/fontes data/testes/a1
```

Vozes sintéticas slt/rms em inglês, PCM16 mono 16 kHz. A tem 11,981 s (SHA-256 `e23227b50901acdaea6950b0438880b7f3af8a88b578b10d7f96d0bbc16000ef`), B tem 18,521 s (`ec27e1bbf751f2f7c0cb536bf4965e29449641e46a7d895ebb83098b96c1f820`). Arquivos privados por fluxo e geração, logs separados. Primeira voz positiva em parcial nos dois aos 1.280 ms de entrada, antes do fim das primeiras falas de 5.025 e 6.225 ms. Os 28 e 41 itens temporizados finais, inclusive vozes, coincidiram integralmente com as referências. B continuou até a sequência 59 após o fechamento de A na 39 e também após a parada na 14, sem trocar de geração.

| Execução | Tempo A / B (s) | RTF A / B | Pico RSS do motor (MiB) |
| --- | --- | --- | --- |
| Isoladas | 9,621 / 17,538 | 0,803 / 0,947 | 1.012,7 / 1.040,9 |
| Simultâneas | 20,248 / 27,872 | 1,690 / 1,505 | 1.041,7 |
| Cancelar A após 4,16 s | 4,719 / 18,216 | parcial / 0,984 | 1.042,2 |

RSS antes de alimentar os fluxos 3 e 4, com pesos aquecidos, foi 1.040,9 MiB nas duas aberturas. Sobreposição de processamento de aproximadamente 20,25 s. Blocos de 320 ms em barreira por rodada. O p95 de inferência do par foi 1.090 e 1.064 ms por bloco. Esse perfil não sustentou dois sinais em tempo real. Não extrapolar para operação contínua ou fala humana.

## 13/12/2026 · Lote, sessões e simulação

- Repetição do cenário A com `--lote` e saída em `data/testes/lote`. Referências e fluxos coincidiram novamente. Na CPU, o par levou 23,695 e 33,868 s, RTF 1,978 e 1,829, p95 de inferência por bloco 1.438 e 1.235 ms. Mantido desligado. Ensaio único com barreira entre blocos, sem comprovação de agrupamento efetivo em GPU.
- `ctest --preset dev` em Linux com acesso a loopback, 2/2 aprovados em 1,56 s. Gerações, cópia, áudio estéreo sintético e arquivo truncado, liberação de palavras independentemente da voz, reconstrução da grade para CC1–4, RU2–4 e bases 4–15 no subconjunto testado. TCP em 127.0.0.1, prévia sem reserva, conflito, cabeçalho C1/C2, XOFF/XON, expiração, reconexão e isolamento. O sandbox sem loopback rejeitou a abertura do servidor. Sem ensaio físico.

## 13/12/2026 · Janela com inferência real

Qt 6.10.2 em Linux x64, teste `teste_janela` com plataforma offscreen. Acompanhamento de A em 1×, B rápido, C preparado, troca de painel, pausa/retomada individual, parada de A e drenagem de B. O temporizador de 20 ms na interface teve intervalo máximo de 114 ms durante 33,997 s. Em A, mediana 679 ms e p95 1.212 ms de espera entre o envio do bloco e a publicação mais a diferença de tempos entre a hipótese e a palavra. Esta estimativa não inclui captura física ou receptor. Teste com compilação concorrente. A fila tinha um bloco em A na parada manual. Zero perdas registradas. Aferição do motor em prévia.

Na primeira tentativa a inicialização do áudio pelo PipeWire/PulseAudio ficou bloqueada pelas permissões do ambiente. O ensaio foi repetido com `ESC_SEM_AUDIO_FISICO=1`, sem enumeração física e sem som, com relógio por amostras e indicação explícita na tela. O teste grava as cinco abas e as janelas de 1240×790 e 900×600 no diretório privado da execução. A primeira inspeção identificou um rótulo cortado na barra lateral em tamanho compacto, encurtado na revisão seguinte. A sincronização com alto-falantes reais, os drivers, escalas do Windows e a operação de longa duração continuam pendentes.

<a id="trocas"></a>

## 13/12/2026 · Vozes, canais e configurações

A prova em release repetiu A, passou na síntese e no ensaio da janela. Quatro testes em 151,30 s, com o teste TCP executado separadamente. A reprodução das hipóteses na classe Publicacao confirmou os 28 e 41 itens sem divergência no perfil original. Um marcador vale como acerto se a palavra que disparou a troca começa a até 1.000 ms de uma fronteira sintética ainda não usada. A e B tiveram respectivamente 1/1 e 2/2 acertos, sem omissões, extras ou voz zero na publicação. Esses resultados não medem precisão em entrevista humana. A comparação das palavras com as finais do SDK mede a composição, sem estimar WER pelo texto do sintetizador.

O teste `motor.canais_recuperacao` recebe `estereo.wav` com A à esquerda e B à direita e completa o canal curto com silêncio. Cada sequência de palavras coincidiu com a referência mono. O controlador abriu outra geração após a busca e restabeleceu o processo depois de uma falha provocada no motor filho do teste. O ensaio não usou microfone, saída de som, SDI ou equipamento de transmissão.

`interface.parametros` e `motor.parametros` aprovados em 9,24 s no perfil dev. A conferência inclui os valores lidos do Recognizer e das opções de dois fluxos (pt-BR com termos e pt-PT sem reforço). Foram processados blocos de silêncio a 16 kHz e 48 kHz. O catálogo e as limitações de abrangência estão em [SDK](SDK.md).

<a id="capacidade"></a>

## 13/12/2026 · Capacidade, cenário F

Áudio A em repetição, mono a 16 kHz, envio por relógio monotônico em blocos de até 320 ms, máximo de dez blocos pendentes. O controlador de carga aguarda vaga sem descartar áudio. A espera é contabilizada quando excede 20 ms. O atraso abaixo é medido do instante de entrega previsto até a resposta do motor, inclui o atraso acumulado e exclui o transporte externo. CPU de 100% corresponde a um núcleo. O perfil de quatro threads permite uso acima de 100%.

| Ensaio | Áudio | Esperas | Fila máxima no motor | Mediana / p95 da resposta | RSS final | CPU média |
| --- | --- | --- | --- | --- | --- | --- |
| R=1, voz 13/80/264, com contenção por outras tarefas | 120,13 s | 305 | 9 | 34.812 / 125.980 ms | 1.074,9 MiB | 355,5% |
| R=1, voz 13/80/264, isolado | 60,225 s | 110 | 8 | 7.040 / 22.482 ms | 1.065,6 MiB | 365,3% |
| R=3, voz 26/32/128, isolado | 60,225 s | 0 | 2 | 216 / 736 ms | 1.020,3 MiB | 271,5% |
| R=3, voz 26/32/128, isolado | 120,13 s | 0 | 3 | 213 / 752 ms | 1.021,7 MiB | 279,7% |

Voz em ordem bloco/FIFO/cache. O primeiro perfil falhou também quando isolado. No primeiro minuto isolado, a média por bloco passou de 227 ms nos 38 primeiros blocos para 471 ms nos blocos 115 a 152. Foram observados picos periódicos. O ensaio seguinte mudou os quatro ajustes em conjunto, sem atribuir causalidade a um único parâmetro.

O perfil ajustado preservou as referências isoladas em A e B e a continuidade após a parada. RTF do par de 1,196 e 1,082, p95 de inferência de 844 e 844 ms. A primeira voz positiva nas parciais surgiu aos 2.240 ms. O teste de marcadores teve 1 e 2 acertos, zero omissões e zero extras. A proporção desconhecida na publicação foi 2/28 (7,14%) e 1/41 (2,44%). Essa configuração é a inicial para novas estações. O perfil anterior continua reproduzível nos testes A e D.

```sh
python3 tests/desempenho/continuidade.py build/dev/escutenus-motor data/testes/fontes/A.wav data/testes/f-isolado --segundos 60
python3 tests/desempenho/continuidade.py build/dev/escutenus-motor data/testes/fontes/A.wav data/testes/f-ajuste --segundos 60 --contexto 3 --chunk 26 --fifo 32 --cache 128
python3 tests/integracao/cenario_a.py build/dev/escutenus-motor data/testes/fontes data/testes/perfil/a --contexto 3 --chunk 26 --fifo 32 --cache 128
```

O ensaio ajustado de 120,13 s processou 381 blocos, atingiu 1.429,4 ms de atraso máximo e terminou após 121,056 s incluindo drenagem. RSS aos 20% de 1.012,9 MiB. Em `data/testes/f-ajuste120` ficam os eventos, as métricas CSV e o resumo. Para repetir, troque a pasta e use `--segundos 120`.

A reprodução do teste de 24 h usa outra pasta e `--segundos 86400` no hardware de destino. Esse ensaio não foi concluído. Um fluxo sintético por minutos não qualifica uma estação de broadcast.

## 13/12/2026 · Distribuição local, cenário G

O arquivo `dist/Escutenus-0.1.0-linux-x64-cpu.tar.gz` contém a compilação release Linux x64 CPU com a correção de recuperação do motor e os dois modelos. Tamanho de 849.077.129 bytes e SHA-256 `4acc6a446af2cbb7de3d240c7860ba7d8438bf3246b9157d299a96824a4c0ca2`. A verificação do SHA-256 externo e dos 87 itens internos passou. O empacotamento removeu os caminhos de bibliotecas da estação de desenvolvimento e verificou a resolução dos binários e plugins com `ldd`. O teste separado `motor.integridade` rejeitou o modelo ASR ausente e uma cópia esparsa com o tamanho correto e conteúdo inválido. Os modelos instalados permaneceram intactos.

Na mesma máquina, a partir de uma pasta de preferências vazia, o iniciador confirmou a carga dos pesos em prévia. O motor extraído concluiu o cenário A com o perfil manual ajustado. As finais das execuções simultâneas coincidiram com as referências isoladas, inclusive tempos e vozes. A reprodução da composição registrou 3/3 trocas corretas e 3/69 palavras com voz ainda desconhecida na publicação. RTF de 1,528 e 1,562 com outras verificações em execução. As transcrições por fluxo e geração estão em `data/testes/offline-r2/a`. Os registros técnicos ficam em `data/testes/recuperacao/instalacao.log` e `data/testes/recuperacao/vozes.log`.

Repita pelos [comandos de instalação](COMPILACAO.md#pacotes-locais) e por `build/dev/teste_vozes data/testes/instalacao-01`. O ensaio usa PATH restrito e não exige downloads do aplicativo. A máquina dispõe de bibliotecas do sistema e ferramentas de desenvolvimento. Continuam pendentes a instalação em máquina limpa com rede externa desconectada, o instalador Windows e as variantes CUDA e Vulkan.

## 13/12/2026 · Recuperação, interface e simulação

A primeira execução agregada foi interrompida durante o teste 7. A repetição isolada revelou que o supervisor perdia a configuração padrão da CPU na segunda partida. A consulta de GPU inseria um valor nulo em uma chave ausente. A revisão `93a02cb` corrigiu a leitura e acrescentou uma verificação de igualdade dos argumentos antes e depois da falha.

- **Inferência real.** A e B produziram respectivamente 28 e 41 palavras correspondentes aos seus canais. No ensaio de busca para 5.400 ms, o processo foi interrompido na geração 3. A segunda partida confirmou prontidão após 10.381 ms. A geração 4 publicou 14 palavras entre 6.200 e 10.920 ms e chegou ao fim. Evidência em `data/testes/recuperacao/detalhes.log` e arquivos por canal em `data/testes/ctest-20261213-203448`.
- **Janela Qt em Linux.** A revisão `9e5cef2` ampliou o teste. O erro de arquivo ausente apareceu na lista sem tirar o foco de A. A seta esquerda deslocou a consulta cinco segundos em B, mantendo o processamento rápido em andamento. Após reabrir a janela, a seleção, identidades e opções de IA permaneceram, com as instâncias paradas, em prévia e sem histórico. No teste isolado da janela com outros processos ativos, o maior intervalo do temporizador foi 91 ms. Evidência em `data/testes/janela-reabertura`.
- **Entrada simulada.** Uma fonte estéreo de 48 kHz e um processo de eco exercitaram o controlador de produção. A enumeração não abriu a captura. Uma aquisição alimentou duas instâncias com picos de 0,25 e 0,50. Ao desconectar, ambas trocaram de geração e recuperaram os mesmos canais. Parar A preservou B sem reabrir a fonte.
- **Saída simulada.** O receptor local em TCP conferiu o início e o término de C1 a C4, a negociação Telnet recebida em fragmentos e os pares de dados após o escape de IAC. O decodificador de teste cobre uma amostra de caracteres e linhas. Ainda falta confrontar a grade no receptor independente em cada instante de exibição. O cliente atual não implementa autenticação Telnet.

**Suíte completa após a correção.** Configuração `cmake --preset dev -DESC_INFERENCIA=ON`, compilação `cmake --build --preset dev` e `ctest --preset dev` com loopback local. Os 11 testes passaram em 222,03 s, sem ignorados. A janela teve intervalo máximo de 162 ms no temporizador de 20 ms. O processo real voltou a indicar prontidão 8.093 ms após a falha. Resumo e detalhes em `data/testes/completa/{ctest,detalhes}.log`, hipóteses, históricos por instância e imagens em `data/testes/ctest-20261213-204315`.

O ensaio adicional `build/dev/regras grade` da revisão `7d01909` passou. Foram 312 combinações de serviço, caixa, rolagem e linha-base, com 16 verificações de texto por combinação. O decodificador do teste reconstruiu a grade a partir dos pares CEA-608, inclusive diacríticos, marcador de troca e palavra maior que a largura. Evidência em `data/testes/completa/grade.log`.

<a id="portugues"></a>

## 13/12/2026 · Fala sintética em português e carga crescente

O [ensaio adicional](../tests/desempenho/carga_pt.py) usa o motor extraído do pacote Linux, com `pt-BR` confirmado no fluxo, quatro threads, sem lote e geometria de voz 26/32/128. A, B e C são três frases novas com a mesma voz do eSpeak NG em português brasileiro, velocidade 150. Os áudios têm 5,930, 7,581 e 6,303 segundos, incluindo um segundo de silêncio acrescentado ao final. Uma única pendência por fluxo, sem barreira entre blocos de canais diferentes. Este ensaio mede vazão e texto. O ensaio de trocas de locutor usa outros arquivos.

A taxa de erro por palavra (WER) conta edições entre o texto do sintetizador e a hipótese final, com letras em minúsculas e sem pontuação. A comparação entre fluxos usa as palavras originais do SDK com tempos e locutores. Uma hipótese vazia conta como omissão de todas as palavras da frase. Mesmo nessa situação o controlador mede todas as cargas e termina com código de falha. Estes 43 termos de fala artificial não permitem estimar a precisão em programação real.

| Perfil | Palavras produzidas A / B / C | WER | RTF isolado A / B / C | RTF em dupla A / B | RTF em trio A / B / C | Pico RSS no trio |
| --- | --- | --- | --- | --- | --- | --- |
| R=3, 22.050 Hz | 12 / 0 / 0 | 35/43 (81,4%) | 0,620 / 0,499 / 0,506 | 1,298 / 0,965 | 2,059 / 1,377 / 1,543 | 1.015,7 MiB |
| R=6, 22.050 Hz | 14 / 0 / 9 | 25/43 (58,1%) | 0,582 / 0,431 / 0,519 | 1,146 / 0,703 | 1,928 / 0,945 / 1,766 | 1.018,1 MiB |
| R=3, FFmpeg a 16.000 Hz | 0 / 0 / 13 | 33/43 (76,7%) | 0,540 / 0,513 / 0,519 | 0,935 / 0,930 | 1,493 / 1,339 / 1,905 | 1.017,6 MiB |
| R=13, 22.050 Hz | 14 / 0 / 0 | 33/43 (76,7%) | 0,566 / 0,418 / 0,419 | 1,074 / 0,552 | 1,732 / 1,073 / 1,241 | 1.023,7 MiB |

**Reprovado para transcrição das três frases.** Nas quatro execuções, os resultados das duplas e dos trios coincidiram com os respectivos isolados, inclusive as omissões. A frase B ficou sem texto em todos os perfis. O ensaio com dois fluxos a 16 kHz devolveu duas hipóteses vazias, mesmo com RTF inferior a 1. Não é evidência de capacidade útil. O perfil com seis quadros reduziu as omissões nesta amostra. Mantivemos o padrão da estação até verificar a precisão, a cadência e a identificação de locutores em material representativo.

Reprodução com o eSpeak NG 1.52.0 e o pacote extraído conforme o teste de instalação. Use uma pasta nova por execução. Para repetir a partir da raiz com o binário de desenvolvimento, use o comando abaixo. Repita com as opções `--contexto 6`, `--converter` e `--contexto 13` separadamente. A conversão exige FFmpeg.

```sh
python3 tests/desempenho/carga_pt.py build/dev/escutenus-motor data/testes/portugues-01 --espeak .tools/qt/usr/bin/espeak-ng
```

Para usar o binário de distribuição, forneça caminhos absolutos ao script, à pasta de saída e ao sintetizador. Execute a partir de `bin` do pacote com `LD_LIBRARY_PATH="$PWD/../lib"` e motor `./escutenus-motor`. Os registros com os hashes dos WAVs e as métricas estão em `data/testes/completa/pt-{padrao,r6,convertido,r13}.log`. Nas pastas homônimas ficam os WAVs e as hipóteses temporizadas em arquivos separados por canal e geração.

## Próximas verificações antes de operar

1. **B e C.** Em Linux com saída de áudio disponível, medir o desvio de som, cursor e legenda no início, pausa, retomada, busca e último bloco. Repetir com fala humana em português autorizada, com referência de palavras e trocas anotadas. Distinguir omissões do motor, revisões de parciais e atrasos de composição.
2. **D.** Registrar dispositivo, driver, formato e identificação dos canais. Usar dois sinais distinguíveis, trocar a ordem da enumeração, interromper a fonte e comparar níveis, perdas e retomada. Repetir em SDI com o SDK e o hardware DeckLink identificados conforme [compilação](COMPILACAO.md#executáveis-e-testes).
3. **E.** Em bancada autorizada e isolada do sinal de programação, registrar HD9084, firmware, configuração da porta e receptor. Medir por serviço CC a legenda decodificada após a inserção, inclusive tempo de chegada, quebras, acentos e rolagem. Conferir os serviços simultâneos, perda de conexão e expiração.
4. **F e G.** Qualificar cada perfil de CPU ou GPU com áudio ao vivo concorrendo com WAV rápido, depois realizar o ensaio contínuo de 24 h no hardware de destino. Conferir os instaladores em Windows e Linux limpos e sem rede externa conforme os [critérios de aceite](ACEITE.md#cenario-g).

<a id="entradas-linux"></a>

## 13/12/2026 · Interfaces de áudio no Linux, versão 0.1.1

**Enumeração no computador de desenvolvimento.** Antes da revisão `fa609fa`, o Qt retornava uma entrada e o PipeWire-Pulse publicava três. Depois da correção, `build/dev/Escutenus --listar-entradas` e o iniciador extraído retornaram a mesma lista. Os identificadores coincidiram com os três nomes técnicos informados por `pactl`, preservando o identificador anterior. A entrada analógica ALC221 e os monitores das saídas ALC221 e DELL S2216H apresentaram dois canais a 48 kHz cada. A imagem local `data/testes/interfaces/entrada-linux.png` mostra a aba preenchida com essa consulta. Nenhuma dessas fontes físicas foi aberta para captura.

**Captura virtual e interface.** Com `-DESC_TESTE_PIPEWIRE=ON`, foram aprovados cinco testes direcionados em 6,80 s. O primeiro ensaio em sandbox não pôde abrir o socket local. A repetição usou um servidor privado com PipeWire, PipeWire-Pulse e WirePlumber em perfil de política, sem descoberta de hardware. O teste confirmou a ausência de fluxos de gravação antes e depois da consulta. Após iniciar a captura do monitor da saída virtual, três blocos estéreo apresentaram picos próximos de 0,25 e 0,50 nos respectivos canais. A interface preservou a seleção após reordenação, ausência e retorno da fonte. O ensaio de compartilhamento simulou desconexão e reconexão, e os testes de parâmetros e regras também passaram. Registros em `data/testes/interfaces/{privado,detalhes}.log`.

```sh
cmake --preset dev -DESC_TESTE_PIPEWIRE=ON
cmake --build --preset dev
ctest --preset dev -R '^(audio.monitor|audio.compartilhamento|interface.entradas|interface.parametros|estacao.regras)$' --output-on-failure
```

**Pacote Linux CPU.** O arquivo `dist/Escutenus-0.1.1-linux-x64-cpu.tar.gz` tem 849.106.437 bytes, SHA-256 `a401189ce4a0480692df8c0f8fe86498ec2085d13db44707813bee794fe593f3`. A conferência do pacote e dos 87 itens internos passou. O motor extraído abriu em prévia e repetiu a prova com os dois WAVs. Texto, tempos e vozes coincidiram com as referências isoladas. Resultados em `data/testes/interfaces/instalacao.log`. A captura física de microfone, linha e SDI continua pendente de bancada.

<a id="monitor-cc"></a>

## 14/12/2026 · Cenário E com Monitor CC

**Simulação aprovada.** Escutenus em Linux x64, Qt 6.10.2, Monitor CC `cb46413` e Node.js 22.22.1. A autoverificação `npm run verificar` aprovou o emissor de referência em `^A2` e `^A3`. O teste [`saida.monitor_cc`](COMPILACAO.md#saída-simulada-com-monitor-cc) exerceu o gerador do Escutenus em `^A3`, variante 4, com paridade ímpar, ritmo de 29 pares/s e uma conexão por simulador. Cada caso começou com grade vazia e portas locais temporárias. A captura que já existia na porta padrão foi preservada.

| Serviço | Roll-Up, base e largura | Caso sintético | RX | Pares sem as repetições do encoder | Prévias conferidas |
| --- | --- | --- | ---: | ---: | ---: |
| CC1 | 3, 15, 14 | Revisão da última palavra, linha anterior preservada | 45 bytes | 18 | 4 |
| CC2 | 2, 14, 32 | Apóstrofo, quadrado, acentos e quebra | 59 bytes | 25 | 8 |
| CC3 | 4, 4, 32 | Caractere estendido na margem e linha completa | 131 bytes | 61 | 4 |
| CC4 | 3, 12, 8 | Troca de voz com `>>`, rolagem e pontuação | 79 bytes | 35 | 8 |

**Reprodução e correções.** Em `eccb5d5`, CC1 recebeu `01 33 20 34 20 43 31 0d 94 2c 94 26 94 e0` antes do primeiro prompt. Ao fim dos quatro casos faltaram o último par e `03`. Em CC1 a tela terminou em `O BRASI`. Com `76e5693`, o cliente aguardou `2a` após o cabeçalho e escoou a escrita final. Na repetição, os eventos 41 a 46 de CC1 registraram RX `4c 80`, texto completo, RX `03`, comando `^C`, TX `2a` e desconexão. As parciais `O BRASIO` e `O BRASIL` produziram apenas a forma confirmada na linha 15, preservando `LINHA ANTERIOR` na 14, sem BS.

Em CC3, após 31 letras A, o evento `EXTENDED` 44 do primeiro ensaio substituiu a 31ª letra por Ã. O fim da sequência era `c1 20 13 20`. Após `ec104d3`, os bytes `c1 80 94 ad 92 e0 20 80 13 20` preservaram as 31 letras, rolaram a grade e colocaram Ã na primeira coluna. A prévia passou a usar os mesmos símbolos que o receptor em CC2. O primeiro gabarito de CC3 previa uma quebra a mais. A linha com Ã, um espaço e 30 letras B ocupa exatamente 32 colunas. A revisão `7cc3372` inclui a expectativa corrigida.

**Repetição por TCP.** Os bytes recebidos coincidiram com o cabeçalho, os pares gerados e o encerramento. Os eventos foram contínuos, com campo, serviço, texto e posição correspondentes às 24 prévias, sem erros de protocolo ou paridade. Gravações JSONL e prévias JSON por canal em `data/testes/monitor-cc-zrRLTs` antes e `data/testes/monitor-cc-0UCEoF` depois. O receptor Qt de `estacao.regras` testou prévia, reserva duplicada, Telnet fragmentado, recusa, porta ocupada, silêncio de dois segundos, XOFF/XON, segundo destino ativo e descarte de itens vencidos na pausa e na reconexão.

**Decodificação em memória.** O ensaio local `sh data/testes/monitor-cc/matriz.sh` ligou a composição do Escutenus aos módulos Direct e Decoder do Monitor CC. As 7.800 combinações de CC1 a CC4, duas opções de caixa, larguras de 8 a 32, Roll-Up de 2 a 4 e todas as bases compatíveis passaram. Foram 27 publicações por combinação, 210.600 comparações de grade e 1.800.552 pares antes das repetições. Registro em `data/testes/monitor-cc/matriz.log`.

**Inferência real e receptor simulado.** Um controlador local abriu o WAV sintético A de 11.981 ms do cenário A na `Estacao` a 1×, com áudio físico desabilitado. SHA-256 `e23227b50901acdaea6950b0438880b7f3af8a88b578b10d7f96d0bbc16000ef`. Xeon E3-1240 V2, 30 GiB, CPU, NeMo-Speech.cpp 0.3.1, pesos Q8_0 conferidos, R=1, uma instância, CC1, Roll-Up 3, base 15, largura 32, 29 pares/s e idade máxima de 60 s. O ensaio incluindo carga levou 19,421 s. Foram 28 palavras, uma troca de voz, 233 bytes RX e 112 pares. As 27 mudanças de prévia apareceram em ordem na decodificação, com grade final idêntica, sem perdas, descartes ou erros. Resultado em `data/testes/monitor-cc/wav.log`. Eventos temporizados da instância e gravação do receptor em `data/testes/monitor-cc/wav-JeZ4Ax/{A,CC1}.jsonl`, fora do Git.

Os dois ensaios adicionais usam controladores locais em `data/testes/monitor-cc`. Para repetir o WAV nesta cópia, execute `sh data/testes/monitor-cc/compilar-wav.sh` na raiz do Escutenus. Na raiz do Monitor CC, execute `node --import tsx ../Escutenus/data/testes/monitor-cc/estacao-wav.mjs ../Escutenus/data/testes/ctest-20261214-224240/fontes/A.wav`. O teste de quatro canais no CTest dispensa esses controladores locais.

**Suíte final em `7cc3372`.** Após `python3 scripts/preparar.py --offline`, o perfil `dev` foi configurado com `ESC_INFERENCIA=ON`, `ESC_TESTE_PIPEWIRE=ON` e `ESC_MONITOR_CC` apontando para o simulador. A compilação passou e `ctest --preset dev -V` aprovou os 14 testes em 205,95 s, sem ignorados. Registro em `data/testes/monitor-cc/suite-final.log` e arquivos de inferência por instância em `data/testes/ctest-20261214-224706`.

**Limite da evidência.** O cliente fecha cada conexão depois de enviar `03`. O segundo prompt foi registrado pelo simulador. Os quatro serviços usaram portas distintas. A temporização dos campos, a inserção no sinal SDI, o compartilhamento da porta e a equivalência com um HD9084 físico continuam pendentes de bancada autorizada.

<a id="windows-vulkan"></a>

## 19/12/2026 · Compilação local em Windows x64, CPU e Vulkan

**Ambiente.** Fontes do aplicativo em `da27885`, com ajuste da distribuição Windows para incluir o plugin Qt `offscreen` e o OpenMP. Windows 10 x64 build 19045, Xeon E5-2687W com AVX, 64 GiB de RAM, GTX 1650 de 4 GiB com driver 560.94. MSVC 19.44, Qt 6.10.2, CMake 3.31.6, Vulkan SDK 1.4.363.0 e NeMo-Speech.cpp 0.3.1. O preparo conferiu o SDK e os dois modelos do manifesto.

**Compilação e testes aprovados.** O CTest passou em 5/5 no perfil `dev` (9,55 s) e em 12/12 no `release` com `ESC_INFERENCIA=ON` (233,54 s, dois testes em paralelo). Houve uma falha sem diagnóstico em `audio.compartilhamento` numa execução intermediária de `dev`. Passou na execução anterior, na repetição e em Release. Os registros ficam em `data/testes/win64-20261219/`.

**Cenário A aprovado no conjunto sintético em inglês.** As duas fontes do FFmpeg/Flite produziram finais idênticas às respectivas execuções isoladas, inclusive tempos e vozes, em cada dispositivo. Em CPU, com contexto 1 e geometria de voz 13/80/264, o fator de tempo real foi 1,905 e 1,761 nos fluxos simultâneos. Arquivos por geração em `data/testes/ctest-20261219-185452/a`.

O motor da pasta distribuída repetiu a prova em Vulkan com GPU 0, quatro threads, lote desligado, contexto 3 e geometria 26/32/128. A primeira execução isolada de A levou 19,51 s para 11,98 s de áudio. Depois, em simultâneo, A levou 4,33 s e B levou 5,75 s para 18,52 s de áudio. Os fatores foram 0,361 e 0,311. Os perfis diferem e a prova curta não qualifica operação contínua. O controlador local `cenario_vulkan.py` adapta `tests/integracao/cenario_a.py` para usar o motor e os pesos de `dist` e confirmar o índice da GPU. Registro em `gpu-final.log` e resultados em `vulkan-final/` na pasta da execução.

**Cenário G parcial.** A [pasta local](COMPILACAO.md#windows-x64-com-msvc-e-vulkan) abriu com `--verificar` tanto no modo normal quanto com `QT_QPA_PLATFORM=offscreen`, com preferências isoladas, sem áudio físico e com o PATH limitado ao Windows. Ambos retornaram “Motor pronto em prévia” e código 0. O teste `motor.integridade` rejeitou pesos ausentes e adulterados. Falta repetir em Windows limpo, sem rede externa, com o instalador. Não houve ensaio físico.

<a id="sdi-windows"></a>

## 19/12/2026 · Cenário D, DeckLink Studio 4K no Windows

**Captura física aprovada para leitura de níveis.** Sobre `807371c`, na mesma estação Windows x64, o MSVC importou a biblioteca COM do Blackmagic Desktop Video 12.7.0.0. O executável atualizado listou a DeckLink Studio 4K com 16 canais em 0,31 s. O driver informou SDI 1080i59,94 com áudio embutido. As consultas anteriores e posteriores indicaram placa livre e configuração inalterada.

A bancada autorizou até 15 s de medição. A primeira captura de 10 s retornou sucesso, sem detalhes de níveis na saída redirecionada do Qt. Com a saída do medidor corrigida, a segunda captura de 3 s entregou 36 blocos de 80 ms, PCM de 48 kHz e 16 bits, sem descontinuidade detectada. Os canais 1 e 2 atingiram pico linear de 0,235535. Os demais ficaram em zero nesse intervalo. Não houve gravação, transcrição nem envio do sinal físico. Consulte [como executar o medidor](COMPILACAO.md#captura-decklink) e os registros locais em `data/testes/sdi-20261219/`, especialmente `bancada2.log`, `listar-final.log` e `pacote.log`.

**Simulação e regressão.** O teste de compartilhamento falhou na primeira compilação incremental. O Ninja reutilizou um objeto anterior à mudança de `Captura`. O prefixo de inclusões do MSVC em português apareceu com codificação divergente. Após recompilar o simulador com o identificador SDI e aguardar o primeiro bloco de cada geração, as duas rotas passaram em oito repetições. O perfil `dev` passou em 6/6. Em Release, 12/13 passaram na primeira execução, incluindo inferência com WAVs sintéticos. O teste corrigido, `audio.sdi` e `interface.entradas` passaram nas três repetições em Release. Registros em `ctest-dev2.log`, `ctest-release.log` e `ctest-release-sdi.log`.

**Pendente.** Repetir em bancada com sinais diferentes em cada canal, duas instâncias simultâneas e desconexão e retomada controladas. A prova física mediu apenas a entrada de áudio. O adaptador Linux não foi ensaiado nesta estação.

<a id="seletor-dispositivo"></a>

## 19/12/2026 · Seletor de dispositivo no Windows

Sobre `9c3f355`, no [ambiente Windows x64 com Vulkan](#windows-vulkan), com NeMo-Speech.cpp 0.3.1, Qt 6.10.2 e GeForce GTX 1650. Preparação offline, preferências de teste isoladas e áudio físico desligado.

**Simulação aprovada.** O teste `interface.parametros` conferiu CPU, CUDA e Vulkan, variantes indisponíveis, duas placas Vulkan intercaladas com uma CUDA, restauração do índice salvo e retorno ao padrão CPU.

**Troca com motor real aprovada.** O teste [`janela.dispositivo`](COMPILACAO.md#windows-x64-com-msvc-e-vulkan) abriu a janela em CPU, selecionou Vulkan, verificou a indicação do dispositivo anterior até a aplicação, confirmou a GPU 0 no motor e nas preferências e voltou à CPU. O motor comparou o dispositivo aberto pelo reconhecedor com o índice configurado. O teste não abriu fluxos de áudio nem mediu desempenho.

**Regressão aprovada.** A compilação limpa passou nos seis testes de desenvolvimento e nos 14 de Release com `ESC_INFERENCIA=ON` e `ESC_TESTE_GPU=Vulkan` (258,18 s com dois testes em paralelo). O indicador na barra superior ficou legível em 1240×790 e 900×600. As primeiras capturas do Qt em modo `offscreen` não carregaram as fontes. A repetição com `QT_QPA_FONTDIR` apontando para as fontes do Windows permitiu conferir os rótulos. O CTest do seletor passou a definir esse caminho no Windows. Registros em `data/testes/seletor-dispositivo-20261219230958/` e resultados sintéticos por fluxo em `data/testes/ctest-20261219-201648/`.

**Verificação final aprovada.** Após simplificar o cabeçalho e ampliar a cobertura de teclado e pesquisa, passaram 6/6 em desenvolvimento e 3/3 na repetição direcionada em Release (`janela.dispositivo`, `interface.parametros` e `interface.entradas`). A troca levou 31,58 s com três inicializações. Capturas em `data/testes/ctest-20261219-202356/`. A instalação local em `dist/Escutenus-win64` conservou os dois executáveis idênticos aos compilados. Com o PATH limitado ao Windows, `Escutenus.exe --verificar` retornou “Motor pronto em prévia” e código 0.

**Pendente.** Repetir com um pacote CUDA em hardware compatível e validar a seleção física entre várias placas. A simulação cobre a interface dessas configurações.

<a id="pontuacao"></a>

## 19/12/2026 · Pontuação nativa em português

Sobre `7b36785`, no [Windows com Vulkan](#windows-vulkan), NeMo-Speech.cpp 0.3.1 e pesos Q8_0 verificados offline. GPU 0, quatro threads, contexto RNNT 3, geometria de voz 26/32/128, silêncio de 800 ms, sem lote ou vocabulário adicional. Os cinco WAVs originais de teste usam Microsoft Maria Desktop em português brasileiro, PCM16 mono a 16 kHz. Velocidades SAPI 0 em A e B, 1 em C e 2 em D e E. Nenhuma entrada ou saída física.

**Inferência real com fala sintética.** Nos dois primeiros WAVs, o adaptador anterior entregou quatro vírgulas nas palavras temporizadas e zero no texto final. Ligar `enable_automatic_punctuation` preservou as quatro no texto final com `pt-BR`. O ganho nas legendas veio da escolha de idioma do modelo. Nos mesmos dois WAVs, aumentar o contexto de 3 para 6 ou 13 com `pt-BR` produziu cinco ou quatro vírgulas, respectivamente. Mantivemos o contexto 3.

| Idioma | Vírgulas corretas em A, B, C, D e E | Pontos corretos | Interrogações corretas | Edições de palavras |
| --- | --- | --- | --- | --- |
| Referência | 11, 7, 4, 0 e 6 | 27 | 2 | — |
| `pt-BR` | 0, 4, 2, 0 e 1 | 6 | 0 | 2/287 |
| `auto` | 11, 7, 4, 0 e 6 | 24 | 2 | 2/287 |
| `pt` | 11, 7, 4, 0 e 6 | 24 | 2 | 2/287 |

Cada acerto requer o mesmo sinal após a palavra alinhada com a referência do sintetizador. O alinhamento usa `SequenceMatcher` sem `autojunk` sobre palavras em minúsculas, com os sinais tardios anexados à fala anterior. Nenhum perfil gerou vírgulas extras. Tanto `auto` como `pt` produziram uma exclamação ausente da referência. No dicionário de idiomas dos pesos fixados, `pt` e `pt-PT` usam o mesmo índice 13. O padrão `auto` deixa o modelo detectar o idioma. O operador pode manter o idioma fixo por instância.

**Janela com inferência real.** A prova local abriu os cinco WAVs em prévia rápida com preferências isoladas e idioma padrão. As 288 palavras publicadas, incluindo sete sinais recebidos à parte, coincidiram com as finais do motor obtidas com blocos de entrada de 80 ms. O histórico exibiu as 28 vírgulas nas cinco instâncias. O teste unitário verifica que a mesma pausa pode resultar em texto com ou sem vírgula conforme a hipótese.

Os registros locais em `data/testes/pontuacao-20261219-203507/` separam as hipóteses por instância em `teste3/`, a publicação em `janela/` e as métricas e hashes em `medir.log`. Para repetir a comparação na mesma estação, use o ambiente de [compilação Windows](COMPILACAO.md#windows-x64-com-msvc-e-vulkan) na raiz, copie os WAVs, os textos e os controladores para uma pasta de execução nova e execute `py -3.13 <pasta>/repetir.py teste 3 A Aauto Apt B Bauto Bpt C Cauto Cpt D Dauto Dpt E Eauto Ept`. O controlador da janela está em `prova/`. Compile-o em Release na nova pasta e execute `prova.exe` com o caminho absoluto dessa pasta antes de `py -3.13 <pasta>/medir.py`.

**Regressão aprovada.** O CTest passou em 6/6 no perfil `dev` e 14/14 no `release` com `ESC_INFERENCIA=ON`, `ESC_TESTE_GPU=Vulkan` e dois testes em paralelo (265,05 s). O cenário A conferiu o texto final com as palavras temporizadas. A prova de canais incluiu os sinais tardios na comparação. Registros da suíte em `ctest-dev1.log` e `ctest-release1.log`, com resultados por geração em `data/testes/ctest-20261219-204207/`. Os dois executáveis instalados em `dist/Escutenus-win64` coincidiram com os de Release. Com preferências isoladas e PATH limitado ao Windows, `Escutenus.exe --verificar` retornou “Motor pronto em prévia” e código 0.

**Pendente no cenário C.** Medir omissões e inserções em fala humana autorizada, com pontuação de referência e trocas de voz anotadas. Os cinco textos sintéticos com uma única voz não permitem estimar o desempenho em programação ao vivo.
