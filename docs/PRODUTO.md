# Escutenus — especificação do produto

O Escutenus é uma estação de legendagem automática para emissoras de televisão. Um operador acompanha várias programações na mesma janela e controla cada uma do áudio de entrada ao destino de Closed Caption.

O produto atende Windows e Linux x64, com interface em português do Brasil. A estação opera sem acesso à internet após a instalação dos componentes e modelos. A distribuição inclui as bibliotecas nativas compiladas. O computador de operação dispensa ferramentas de desenvolvimento.

## Instâncias

Uma instância representa uma programação. O operador pode criar, renomear, duplicar, excluir, selecionar, iniciar, parar e reiniciar instâncias. A pausa e a retomada estão disponíveis para arquivos WAV.

- Cada instância tem identidade persistente, fonte, canal de áudio, contexto de reconhecimento, locutores, histórico com tempos, regras de legenda, destino, filas, métricas e estado próprios.
- O aplicativo restaura as configurações e abre em **Somente prévia**. O envio físico exige uma ação explícita do operador.
- A duplicação copia as configurações para uma nova identidade. A cópia começa parada, com histórico vazio, sem ocupar o destino e com a saída a confirmar.
- A seleção altera apenas o painel visível. Pausar, encerrar ou reiniciar uma sessão preserva as demais. Um alerta em qualquer instância permanece visível na lista lateral.
- A capacidade simultânea depende de medições no equipamento de operação. A referência inicial de validação é executar dois fluxos distintos sobre o mesmo motor.

## Motor de fala

O **NeMo-Speech.cpp 0.3.1** mantém um reconhecedor compartilhado, com uma única carga dos pesos por motor e um fluxo de reconhecimento RNNT por instância. A diarização é integrada ao ASR. O processamento local funciona em CPU e nas distribuições de GPU compatíveis com CUDA ou Vulkan.

| Função | Identificador fixo | Formato |
| --- | --- | --- |
| Fala | `nvidia/nemotron-3.5-asr-streaming-0.6b` | GGUF Q8_0 |
| Locutores | `nvidia/Nemotron-3-Diarization` | GGUF Q8_0 |

O aplicativo prepara e verifica os artefatos pelo [manifesto da distribuição](../config/motor.lock.json). Os nomes dos modelos são informativos. A abertura de uma nova instância reutiliza os modelos carregados.

O motor fornece hipóteses parciais e finais, palavras com tempos, pontuação, capitalização e identificação de locutores. A pontuação vem exclusivamente do modelo de fala. O aplicativo preserva os sinais, inclusive os tardios, sem inserir vírgulas ou pontos por duração de pausa, quantidade de palavras ou regras gramaticais.

Os identificadores de voz valem dentro do fluxo. Por exemplo, “Locutor 1” em dois canais não estabelece relação entre as pessoas.

O painel de IA oferece todos os parâmetros efetivos para o perfil fixado, com pesquisa, ajuda, validação e restauração de padrões. O [contrato do SDK](SDK.md) distingue os ajustes do motor, compartilhados por todas as instâncias, dos ajustes da sessão, como idioma e vocabulário. Cada controle informa seu alcance e quando entra em vigor.

## Entradas de áudio

A árvore de fontes reúne **Áudio SDI**, **Áudio do sistema** e **Arquivo WAV**. O áudio SDI usa placas Blackmagic DeckLink. As fontes do sistema incluem microfones, entradas de linha e dispositivos virtuais.

- Enumerar dispositivos e abrir a lista de canais não inicia captura. Preservar a seleção pelo identificador do dispositivo e pelo número do canal, mesmo se a ordem da lista mudar.
- Quando o driver e o formato permitirem, abrir a interface física uma vez e distribuir canais diferentes às instâncias. Por exemplo, o canal 1 da mesma placa alimenta “Jornal Local” e o canal 2 alimenta “Estúdio B”.
- Monitorar o nível e a continuidade do sinal. Sinalizar uma desconexão na instância afetada e tentar recuperar a fonte selecionada sem mudar de dispositivo ou canal.
- Processar blocos contínuos, preservar os tempos de captura e manter o estado da conversão de taxa de amostragem.

## Arquivos WAV

A linha do tempo apresenta a forma de onda, duração, posição, zoom, seleção e navegação por trecho. O índice de amostras por canal determina a posição na mídia. Os horários do histórico remetem ao trecho correspondente.

| Ação | Tempo real | Processamento rápido |
| --- | --- | --- |
| Iniciar | Reproduzir e reconhecer em blocos a 1× | Analisar blocos contínuos na velocidade disponível |
| Acompanhar | Sincronizar som, cursor e legendas | Mostrar o progresso da análise separado do cursor de consulta |
| Pausar e retomar | Conservar posição e contexto | Suspender e continuar a análise sem perder os trechos concluídos |
| Navegar | Ao buscar outra posição, reiniciar o contexto da instância e descartar respostas pendentes da posição anterior | Consultar texto, horário e locutor dos trechos analisados sem repetir a inferência |
| Concluir | Processar o último bloco e finalizar a fala | Manter o histórico navegável. Permitir cancelar antes do fim. |
| Destino | Prévia ou envio em tempo real ao destino configurado | Consulta local. A reprodução posterior a 1× permite o envio sincronizado. |

A análise rápida cede recursos às programações ao vivo. O tempo de análise do arquivo e o atraso de uma transmissão são medidas distintas.

## Legendas e saída

O sistema publica o texto confirmado na cadência normal do reconhecimento, sem espera adicional pela voz. Se a mudança de locutor estiver identificada na publicação, a nova fala recebe o prefixo `>>`. O identificador zero representa voz desconhecida. O histórico registra o texto confirmado e os horários da sessão.

A montagem preserva pontuação e palavras, evita duplicações e omissões e respeita a largura da linha. Cada instância configura o serviço CC1 a CC4, a largura, o modo Roll-Up de duas, três ou quatro linhas, a linha-base, o uso de maiúsculas, a velocidade e a idade máxima das legendas. A prévia reproduz a grade CEA-608, com acentos, posições e rolagem.

**Somente prévia** mantém o fluxo local. **Enviar ao Evertz** utiliza o HD9084 em Control-A, Direct Control Mode 4, sobre TCP/Telnet. Cada instância configura endereço, porta, serviço CC, limites de comunicação e reconexão. Impedir a reserva simultânea da mesma combinação de equipamento, porta e serviço.

Uma falha de saída mantém a prévia da instância e a operação dos outros destinos. Informar a perda de conexão, respeitar o controle de fluxo e descartar conteúdo vencido durante a recuperação.

## Continuidade e privacidade

O objetivo operacional é a execução contínua, 24 horas por dia. Monitorar consumo de recursos, latência, filas, perdas e conexões. Manter o histórico em memória por padrão. Excluir áudio, transcrições e credenciais dos registros de diagnóstico.

Consulte a [interface](DESIGN.md), a [arquitetura](ARQUITETURA.md) e os [critérios de aceite](ACEITE.md) para os detalhes de implementação e verificação.
