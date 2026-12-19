# Escutenus

**Versão de desenvolvimento para avaliação local em Linux e Windows x64.** O motor reconheceu dois fluxos de fala sintética em inglês e identificou as trocas de voz. No ensaio adicional em português brasileiro, o perfil inicial omitiu duas de três frases do eSpeak NG. Em CPU, os equipamentos ensaiados não acompanharam duas entradas simultâneas a 1×. No [ensaio curto em Windows com Vulkan](docs/VALIDACAO.md#windows-vulkan), os dois fluxos acompanharam esse ritmo após a primeira execução. O envio ao HD9084 foi testado com receptor simulado. Ainda faltam fala humana anotada, bancada física, ensaio de 24 h e instalação em máquina limpa.

Consulte [validação](docs/VALIDACAO.md) para os resultados, [compilação e pacotes](docs/COMPILACAO.md) para preparar o ambiente e [operação](docs/OPERACAO.md) para usar a versão atual. Com o ambiente preparado, execute `build/dev/Escutenus`. No pacote Linux extraído, rode `./Escutenus`. A opção `--verificar` testa a partida e a carga offline dos pesos sem iniciar uma sessão.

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

Cada programação ocupa uma **instância** na lista lateral. Por exemplo, você pode abrir dois WAVs, acompanhar o *Jornal Local* a 1× e consultar uma entrevista em processamento rápido. A velocidade da análise depende da capacidade livre no motor.

Cada instância mantém seu próprio vocabulário, contexto de reconhecimento, locutores, histórico, estilo de legenda e destino. Os modelos de IA são carregados uma única vez e compartilhados entre as instâncias. A lista lateral mantém os alertas de todas as programações visíveis enquanto você trabalha na selecionada.

## Entradas de áudio

| Fonte | Como usar |
| --- | --- |
| **Áudio SDI** | Em Windows, use o Desktop Video e selecione a [DeckLink e o canal](docs/OPERACAO.md#entrada-sdi). Captura testada na Studio 4K. O adaptador Linux continua experimental. |
| **Áudio do sistema** | Escolha um microfone, uma entrada de linha ou uma fonte virtual. No Linux, **Monitor da saída** recebe o áudio enviado à saída correspondente. A captura física ainda requer ensaio. |
| **Arquivo WAV** | Abra a gravação e use a forma de onda, o zoom e o histórico para localizar uma fala. |

### Dois modos para arquivos WAV

- **Tempo real** reproduz o áudio a 1× com o cursor e as legendas sincronizados. Você pode pausar, retomar, buscar um trecho ou enviar as legendas ao Evertz.
- **Processamento rápido** transcreve o arquivo na velocidade disponível. Você pode consultar os trechos já analisados enquanto o processamento continua. O resultado fica disponível para consulta local.

O Escutenus dá prioridade aos sinais ao vivo durante a análise de arquivos.

## Locutores e legendas

A identificação de locutores é integrada ao reconhecimento de fala. Quando o Escutenus identifica uma troca de voz a tempo de publicar a legenda, marca a nova fala com `>>`. Se a voz ainda for desconhecida, o texto segue sem espera adicional.

O modelo decide onde pontuar. O padrão **IA → Idioma → auto** melhorou o uso de vírgulas no [ensaio com fala sintética em português](docs/VALIDACAO.md#pontuacao). As instâncias salvas mantêm o idioma anterior. Para testar a detecção automática, pare a instância, selecione **auto** e inicie novamente.

Em **IA**, reforce nomes próprios, siglas e expressões da programação. Em **Legendas**, configure a largura do texto, a posição, o ritmo de exibição e a rolagem *Roll-Up* de duas, três ou quatro linhas. A prévia mostra as quebras de linha, os acentos e a rolagem na grade CEA-608.

## Envio ao Evertz

Em bancada autorizada, com a instância parada, informe o endereço e a porta do **Evertz HD9084** em **Saída**, escolha **CC1**, **CC2**, **CC3** ou **CC4**, marque **Enviar ao Evertz ao iniciar** e inicie a instância. Confira o estado da conexão e verifique a legenda no receptor. A comunicação usa Control-A em Direct Control Mode 4 sobre TCP/Telnet.

Para interromper apenas o envio, volte a **Somente prévia**. Se um destino perder a conexão, a prévia local e as demais programações continuam ativas.

## Requisitos e processamento local

As compilações locais foram testadas em Linux x64 com CPU e Windows x64 com CPU e Vulkan. No [pacote local de Windows](docs/COMPILACAO.md#windows-x64-com-msvc-e-vulkan), execute `dist\Escutenus-win64\bin\Escutenus.exe`. Confira os requisitos no [guia de compilação](docs/COMPILACAO.md#pacotes-locais). A variante CUDA ainda não foi validada.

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
