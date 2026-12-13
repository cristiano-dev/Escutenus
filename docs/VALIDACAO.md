# Registro de validação

**Última execução em 13/12/2026.** A verificação local do manifesto passou nos dois perfis. Consulte as evidências por cenário abaixo.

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
| [B · Sessões e WAV](ACEITE.md#cenario-b) | Pendente | Relógios, busca, pausa, cancelamento e isolamento das gerações |
| [C · Voz e texto](ACEITE.md#cenario-c) | Pendente | Regra de publicação simulada e medições com áudio anotado |
| [Interface e ajustes](ACEITE.md#interface-e-ajustes) | Pendente | Testes da janela e cobertura do catálogo do SDK |
| [D · Entrada](ACEITE.md#cenario-d) | Pendente | Multicanal simulado, captura do sistema e DeckLink discriminados |
| [E · Legendas e saída](ACEITE.md#cenario-e) | Pendente | Grade decodificada e transporte simulado |
| [E · Bancada](ACEITE.md#cenario-e) | Pendente | Recepção física no equipamento e serviços testados |
| [F · Continuidade](ACEITE.md#cenario-f) | Pendente | Carga sustentada, recuperação, latências e perdas por fluxo |
| [G · Distribuição](ACEITE.md#cenario-g) | Pendente | Instalação offline verificada por plataforma e variante |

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
