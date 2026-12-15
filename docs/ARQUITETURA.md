# Arquitetura do Escutenus

A estação tem dois processos locais. O aplicativo Qt controla a operação, as entradas e as saídas. O processo do motor mantém um reconhecedor com os pesos compartilhados. Cada instância ativa possui um fluxo de reconhecimento exclusivo. A primeira prova usa um controlador de linha de comando no lugar da janela e exercita o mesmo adaptador de produção.

```text
Aplicativo                                           Motor local
  Fonte A → canal → conversão → fila A ──┐         ┌→ fluxo A ─┐
                                         ├─ IPC ───┤          ├─ reconhecedor
  Fonte B → canal → conversão → fila B ──┘         └→ fluxo B ─┘

  Por instância ← resultados identificados por sessão e sequência
    ├─ hipótese parcial → visualização
    └─ texto confirmado → histórico → composição CEA-608
                                         ├─ prévia
                                         └─ fila de saída → Evertz
```

## Limites dos módulos

| Caminho | Responsabilidade |
| --- | --- |
| `src/app/` | Inicialização, ciclo de vida, supervisão do motor e integração entre módulos |
| `src/ui/` | Qt 6 Widgets, apresentação do estado e ações do operador |
| `src/sessoes/` | Identidade, gerações, relógios, histórico e roteamento dos eventos |
| `src/audio/` | Captura do sistema e DeckLink, leitor WAV, seleção de canal, conversão e ritmo |
| `src/motor/` | Processo de inferência, protocolo local, escalonamento e controle de fluxos |
| `src/motor/nemo/` | Adaptador C++ específico do [SDK fixado](SDK.md), criação e liberação dos recursos nativos |
| `src/legendas/` | Confirmação de palavras, mudanças de voz, quebras, caracteres e codificação CEA-608 |
| `src/saida/` | Reserva de destino, fila, transporte Evertz e reconexão |
| `src/configuracao/` | Catálogo de parâmetros, validação, persistência e migração das configurações |
| `src/diagnostico/` | Contadores, latências, saúde dos serviços e registros técnicos |
| `tests/manifesto.cmake` | Verificação dos metadados do SDK e dos modelos |
| `tests/unitarios/` | Regras determinísticas de tempo, publicação, configuração e composição |
| `tests/integracao/` | Fluxos de reconhecimento, fontes, janela e destinos controlados |
| `tests/desempenho/` | Consumo de recursos, atraso e capacidade sustentada por perfil |

O motor e as regras de composição podem ser exercitados sem a janela. A interface recebe eventos de estado e solicita ações assíncronas. Captura, conversão, inferência, arquivos e rede executam fora da thread gráfica. Tipos internos do SDK ficam restritos ao adaptador.

## Recursos compartilhados e isolados

- **Por motor** — par de modelos verificados pelo [manifesto](../config/motor.lock.json), reconhecedor, dispositivo de cálculo e configurações globais. A prova inicial mantém o agrupamento de inferências desligado.
- **Por dispositivo de áudio** — compartilhar uma captura entre assinantes de canais compatíveis. Liberar a fonte após a saída do último assinante. Informar conflitos de formato sem interromper o canal que já está ativo.
- **Por instância** — identidade estável, nome, seleção de entrada, preferências de IA, legendas e destino. Persistir apenas as configurações. Uma duplicação recebe outra identidade.
- **Por sessão ativa** — geração, fluxo nativo, parâmetros efetivos, contexto de fala, locutores, relógios, filas, conversor, histórico e métricas. Uma única thread conduz cada fluxo em ordem. A seleção na interface não altera a execução.
- **Por saída** — reservar a combinação de equipamento, porta e serviço CC de forma atômica. Manter uma fila limitada por instância. Validar em bancada o compartilhamento da porta entre serviços distintos.

## Fluxo de dados e tempo

1. Abrir o motor e conferir a revisão, a integridade dos artefatos e o dispositivo efetivo. Comunicar disponibilidade ao aplicativo antes de aceitar fluxos.
2. Abrir um fluxo com a configuração da instância. Registrar a geração e habilitar palavras nas parciais conforme o [contrato nativo](SDK.md). Carregar os modelos uma vez durante a vida do motor.
3. Selecionar o canal, converter em blocos contínuos para mono a 16 kHz em ponto flutuante de 32 bits e preservar o estado do conversor. Associar cada bloco à posição original na mídia.
4. Transportar por comunicação local entre processos (IPC) mensagens com versão, tipo, instância, geração e sequência. Validar tamanho e ordem. Correlacionar resultados com os intervalos de áudio. Rejeitar mensagens de gerações encerradas.
5. Separar a hipótese variável do trecho confirmado. Conciliar as revisões parciais e o resultado final para publicar cada palavra confirmada uma vez. O locutor é um atributo da palavra. A confirmação do texto independe da disponibilidade da voz.
6. Guardar o trecho confirmado com seus tempos. Compor a legenda segundo as regras de [produto](PRODUTO.md). Usar a mesma sequência CEA-608 na prévia e no transporte, respeitando o ritmo de saída.

O relógio da mídia usa índices de amostra por canal e a taxa original. O relógio monotônico mede espera nas filas e tempo entre captura, reconhecimento, publicação e envio. Em WAV rápido, calcular a razão entre tempo de processamento e duração de áudio separadamente.

## Continuidade

| Evento | Ação |
| --- | --- |
| Fim natural | Consumir o último bloco, drenar os resultados finais, fechar o fluxo e conservar o histórico para consulta |
| Pausa de WAV | Suspender o avanço da fonte e preservar a posição e o fluxo |
| Busca a 1× ou troca de fonte | Invalidar a geração, limpar pendências e iniciar novo contexto na posição escolhida. Uma consulta de trecho já analisado no modo rápido preserva o processamento |
| Parada | Fechar a geração, cancelar pendências e liberar o fluxo e a reserva de saída daquela instância |
| Sobrecarga | Priorizar sinais ao vivo, reduzir o ritmo do WAV rápido e controlar a profundidade das filas. Contabilizar perdas e sinalizar descontinuidades. Reiniciar o contexto afetado em caso de lacuna de áudio |
| Perda de sinal | Identificar a fonte, avisar a instância afetada e tentar recuperar o mesmo dispositivo e canal |
| Falha no Evertz | Manter a prévia e os outros destinos ativos. Descartar conteúdo vencido antes de retomar |
| Falha do motor | Sinalizar as sessões afetadas, encerrar suas gerações e reconstruir os fluxos sob supervisão. Retomar em prévia e exigir ação explícita para o envio físico |

O encerramento da estação interrompe a admissão de áudio, fecha fluxos e libera o reconhecedor por último. Medir a capacidade pelo [cenário F](ACEITE.md#cenario-f) em cada combinação de plataforma, dispositivo e parâmetros.

## Implementação e limites atuais

A enumeração usa um processo auxiliar com `--listar-entradas` e limite de cinco segundos. Sem resposta, a estação permite consultar WAVs e operar em silêncio. O desenho da forma de onda utiliza um trabalho por vez em um QThreadPool, mantendo apenas o pedido mais recente em espera por instância. A captura usa uma fonte compartilhada por identidade do dispositivo e separa os canais para as respectivas sessões.

Em Linux, `src/audio/pulse.cpp` consulta as fontes do servidor PulseAudio ou PipeWire-Pulse, incluindo os monitores das saídas. A consulta nativa tem limite de 1,5 s. Quando não produz uma lista, o auxiliar consulta o Qt Multimedia. Nas demais plataformas, o Qt continua responsável pelas fontes do sistema. A identidade é o nome técnico da fonte em Base64, independente do índice e do rótulo. A estação conserva o descritor mais recente para cada identidade.

Ao iniciar, o adaptador PulseAudio confere a fonte por nome, preserva o mapa de canais e solicita PCM em ponto flutuante sem remistura nem migração de dispositivo. A thread de serviço processa eventos sem esperar pela chegada de áudio, entrega blocos de 80 ms e trata estouro, descontinuidade e perda da fonte como falha da captura. A recuperação atualiza a enumeração e procura novamente a mesma identidade em prévia.

O supervisor reinicia o motor quando o processo termina e interrompe o processo se um bloco aguarda resposta por mais de 30 segundos. Até três tentativas consecutivas de partida são agendadas. Ao receber a confirmação de prontidão, a contagem recomeça. A recuperação reabre sessões com uma nova geração, envio externo desligado e, para WAVs, a partir da posição analisada. A consulta opcional de GPU via `nvidia-smi` informa o uso do dispositivo inteiro. Não houve validação desse caminho em GPU.

`Janela` envia comandos à `Estacao` por conexões Qt enfileiradas. Uma thread de serviço hospeda os dispositivos Qt Multimedia, o relógio dos WAVs, a composição, os sockets e o QProcess. O leitor aceita RIFF PCM 8/16/24/32 e float32 de 8 a 96 kHz. Separa o canal antes da conversão de taxa. A conversão contínua para 16 kHz é feita pelo AudioResampler do próprio SDK em RecognitionStream::push, antes dos dois modelos. O envelope de tela usa até 1.800 janelas de no máximo 512 amostras. Para WAVs extensos, picos entre janelas podem ficar de fora.

O IPC usa pipes locais, JSON por linha, `v=1`, `tipo`, `id`, geração `g`, sequência `s` e PCM mono float32 little endian em base64. O motor admite blocos de até 384.000 bytes, 12 pendências por fluxo e até 64 proprietários incluindo os em retirada. Esses tetos não representam capacidade medida. A estação usa no máximo dez envios em tempo real e um no modo rápido. Enquanto há trabalho em tempo real na fila, a leitura rápida aguarda. A mídia a 1× desacelera sob contrapressão. Ao perder blocos de captura o fluxo é reconstruído em prévia. As preferências são gravadas via QSaveFile ao fechar e ao aplicar o motor.

Cada fluxo possui uma jthread e uma fila protegida. A abertura, o consumo, o fechamento e a destruição do fluxo nativo ocorrem nesse proprietário. A parada invalida a rota mesmo se uma chamada nativa já estiver processando um bloco. O retorno inclui uma lista de hipóteses, pontuação tardia e palavras no formato [texto, início em ms, fim em ms, voz]. A confirmação usa o prefixo comum de duas parciais consecutivas e retém o último item aberto. A final drena o restante. Revisões anteriores ao prefixo já transmitido não são reescritas. A cobertura de revisões que alteram a contagem de palavras ainda precisa de ensaios em fala natural.

O transporte implementa a seção 4.3.14 do [manual HD9084, revisão 1.21](https://manualzz.com/doc/19895475/evertz-hd9084-hdtv-caption-encoder-instruction-manual). A cada conexão, envia apenas o cabeçalho Control-A, comando 3, modo 4, C1 a C4, terminado em CR. Aguarda até dois segundos pelo prompt `*` antes de liberar a inicialização e os pares com paridade ímpar. Uma recusa `?\r\n*`, porta ocupada ou ausência de resposta encerra a tentativa. A recuperação segue a opção de reconexão da instância. O cliente respeita XON/XOFF, recusa opções Telnet e duplica o IAC literal apenas quando há negociação Telnet. Não há autenticação.

O modo 4 delega a repetição de controles ao encoder. O compositor antecipa a quebra quando um caractere estendido precisaria substituir o espaço na coluna 32, onde o cursor já não avança. Caracteres básicos e especiais podem ocupar a última coluna. A prévia reflete os símbolos codificados, inclusive o apóstrofo simples e o quadrado cheio.

No fim do WAV, a estação também espera escoar a escrita pendente no socket. O cliente envia Control-C antes de fechar a conexão, sem reutilizá-la para outro serviço. A prévia local é atualizada na composição, antes do ritmo da fila de envio. Expirações ou desconexões podem produzir diferenças no receptor. A conexão TCP não comprova a inserção no vídeo.
