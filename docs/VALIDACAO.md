# Registro de validação

**Última execução em 13/12/2026.** Versão de avaliação em prévia, Linux x64 CPU. O motor executou o reconhecimento e a identificação de vozes com os dois modelos locais. A estação testada não sustentou duas entradas contínuas em tempo real. Não há homologação de transmissão.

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
| [C · Voz e texto](ACEITE.md#cenario-c) | Trocas aprovadas no conjunto sintético em inglês | [Trocas e tempos](#trocas). [Omissões em português](#portugues). Falta corpus humano anotado |
| [Interface e ajustes](ACEITE.md#interface-e-ajustes) | Parcial em Linux | Janela, persistência e conferência das opções nativas. Faltam efeitos individuais e Windows |
| [D · Entrada](ACEITE.md#cenario-d) | Parcial | [Enumeração no Linux e captura virtual](#entradas-linux), estéreo com fala sintética e reconhecimento real, compartilhamento e reconexão simulados. Faltam captura física e DeckLink |
| [E · Legendas e saída](ACEITE.md#cenario-e) | Parcial em simulação | Grade e servidor TCP testados, sem equivalência quadro a quadro do receptor físico |
| [E · Bancada](ACEITE.md#cenario-e) | Pendente | Recepção física no equipamento e serviços testados |
| [F · Continuidade](ACEITE.md#cenario-f) | Perfil inicial reprovado. Ajuste parcial | [Ensaios em CPU](#capacidade). Um fluxo por dois minutos sem fila cheia. Dois fluxos abaixo de 1× |
| [G · Distribuição](ACEITE.md#cenario-g) | Parcial em Linux CPU | Arquivo extraído e verificado nesta máquina. Faltam sistema limpo, Windows e GPU |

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
