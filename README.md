# Escutenus

**Em desenvolvimento.** Este guia descreve a operação prevista. Consulte [validação](docs/VALIDACAO.md) para o estado comprovado e [compilação](docs/COMPILACAO.md) para preparar a estação de desenvolvimento.

O **Escutenus** gera legendas automáticas para televisão ao vivo e arquivos WAV. Em uma única janela, você acompanha várias programações, confere as legendas em **CEA-608** e controla o envio de cada uma ao **Evertz HD9084**.

O reconhecimento de fala e a identificação de locutores acontecem no próprio computador. Depois de instalar os modelos, você pode trabalhar sem acesso à internet.

[![Tela de operação do Escutenus com três instâncias, prévia de uma entrevista e linha do tempo do áudio](docs/imagens/operacao.png)](docs/DESIGN.md)

## Primeiras legendas

1. Abra o Escutenus e confira se a barra superior indica **Motor pronto**.
2. Clique em **+** ao lado de **Instâncias** e dê um nome à programação.
3. Em **Entrada**, expanda um dispositivo e escolha o canal de áudio ou abra um arquivo WAV.
4. Mantenha **Somente prévia** em **Saída** e clique em **Iniciar**.
5. Em **Operação**, acompanhe a legenda, o locutor atual e o atraso. Abra **Histórico** para consultar o texto e o horário de cada fala.

Ao abrir o aplicativo, todas as instâncias começam em **Somente prévia**. Você decide quando habilitar o envio de cada programação.

## Várias programações na mesma janela

Cada programação ocupa uma **instância** na lista lateral. Você pode acompanhar o *Jornal Local* no canal 1 de uma placa DeckLink, receber o *Estúdio B* no canal 2 e consultar uma entrevista em WAV enquanto os dois sinais continuam ao vivo.

Cada instância mantém seu próprio vocabulário, contexto de reconhecimento, locutores, histórico, estilo de legenda e destino. Os modelos de IA são carregados uma única vez e compartilhados entre as instâncias. A lista lateral mantém os alertas de todas as programações visíveis enquanto você trabalha na selecionada.

## Entradas de áudio

| Fonte | Como usar |
| --- | --- |
| **Áudio SDI** | Expanda a placa Blackmagic DeckLink e selecione o canal da programação. |
| **Áudio do sistema** | Escolha um microfone, uma entrada de linha ou um dispositivo virtual. |
| **Arquivo WAV** | Abra a gravação e use a forma de onda, o zoom e o histórico para localizar uma fala. |

### Dois modos para arquivos WAV

- **Tempo real** reproduz o áudio a 1× com o cursor e as legendas sincronizados. Você pode pausar, retomar, buscar um trecho ou enviar as legendas ao Evertz.
- **Processamento rápido** transcreve o arquivo na velocidade disponível. Você pode consultar os trechos já analisados enquanto o processamento continua. O resultado fica disponível para consulta local.

O Escutenus dá prioridade aos sinais ao vivo durante a análise de arquivos.

## Locutores e legendas

A identificação de locutores é integrada ao reconhecimento de fala. Quando o Escutenus identifica uma troca de voz a tempo de publicar a legenda, marca a nova fala com `>>`. Se a voz ainda for desconhecida, o texto segue sem espera adicional.

Em **IA**, ajuste o idioma e reforce nomes próprios, siglas e expressões da programação. Em **Legendas**, configure a largura do texto, a posição, o ritmo de exibição e a rolagem *Roll-Up* de duas, três ou quatro linhas. A prévia mostra as quebras de linha, os acentos e a rolagem na grade CEA-608.

## Envio ao Evertz

Em **Saída**, informe o endereço e a porta do **Evertz HD9084**, escolha o serviço **CC1**, **CC2**, **CC3** ou **CC4** e selecione **Enviar ao Evertz**. Confira o estado da conexão e verifique a legenda no receptor. A comunicação usa Control-A em Direct Control Mode 4 sobre TCP/Telnet.

Para interromper apenas o envio, volte a **Somente prévia**. Se um destino perder a conexão, a prévia local e as demais programações continuam ativas.

## Requisitos e processamento local

O Escutenus funciona em **Windows e Linux x64**. Instale o pacote correspondente ao sistema e ao dispositivo de processamento, com suporte a CPU ou GPU compatível com CUDA ou Vulkan. A estação de operação dispensa compiladores. Para capturar áudio SDI, instale também o driver da placa DeckLink.

O motor **NVIDIA NeMo-Speech.cpp 0.3.1** usa dois modelos fixos em formato GGUF Q8_0.

| Função | Modelo |
| --- | --- |
| Reconhecimento de fala | `nvidia/nemotron-3.5-asr-streaming-0.6b` |
| Identificação de locutores | `nvidia/Nemotron-3-Diarization` |

A engrenagem na barra superior mostra o dispositivo em uso, os modelos carregados e os ajustes compartilhados. A quantidade de instâncias simultâneas depende do equipamento e das configurações de reconhecimento.

## Documentação

- [Guia de operação e solução de problemas](docs/OPERACAO.md)
- [Interface e controles](docs/DESIGN.md)
- [Recursos do produto](docs/PRODUTO.md)
- [Motor de IA e parâmetros do SDK](docs/SDK.md)
- [Arquitetura](docs/ARQUITETURA.md) e [compilação](docs/COMPILACAO.md)
- [Critérios de aceite](docs/ACEITE.md) e [resultados de validação](docs/VALIDACAO.md)
