# Critérios de aceite

Cada cenário especifica uma execução reproduzível e a evidência necessária para aprová-la. Registre os resultados em [VALIDACAO.md](VALIDACAO.md). Identifique os ensaios como verificação da base, simulação, inferência real ou bancada física. Uma dependência indisponível deixa apenas o ensaio correspondente pendente.

Use arquivos autorizados, com identificação por hash e anotações de referência fora do Git. Automatize os ensaios com saída local ou simulada. Registre métricas e identificadores técnicos sem incluir gravações ou transcrições nos logs.

<a id="cenario-a"></a>

## Cenário A — Um reconhecedor, dois fluxos

**Desafio inicial de integração.** Demonstrar em linha de comando a execução simultânea de dois WAVs distintos no [SDK 0.3.1](SDK.md), com os modelos fixos e o agrupamento de inferências desativado.

1. Use dois arquivos com expressões distintas e trocas de voz anotadas. Escolha A mais curto, de modo que B ainda contenha fala após o término de A. Execute cada fonte isoladamente como referência.
2. Inicie o motor, abra A e registre a memória. Abra B no mesmo motor, documente o intervalo com ambos em processamento e repita a medição. Conte criações do reconhecedor, cargas de cada modelo e aberturas de fluxos.
3. Colete eventos parciais e finais por instância, com geração, sequência, tempos das palavras e identificadores de voz. Registre quando a primeira atribuição positiva surgiu em relação ao fim da fala.
4. Deixe A chegar ao fim. Confira o último trecho de A e acompanhe B até o fim. Repita com parada manual de A durante a fala de B.

**Aprovar quando** houver um reconhecedor, uma carga de cada modelo, dois fluxos sobrepostos, palavras temporizadas e identificação positiva nas parciais de cada fluxo antes do fim da fala anotada. B conserva geração, sequência e contexto ao encerrar A. Nenhum resultado aparece no histórico do outro fluxo. Registrar RAM e, quando aplicável, VRAM com um e dois fluxos. Atribuições disponíveis apenas no resultado final deixam o requisito de parciais pendente.

<a id="cenario-b"></a>

## Cenário B — Sessões, WAV e linha do tempo

- Execute A a 1× e B em processamento rápido. Pause e retome cada arquivo separadamente. Compare os tempos com os índices de amostra e confira o bloco final incompleto.
- Busque uma nova posição em A e injete uma resposta atrasada da geração anterior. Consulte trechos já analisados de B. Cancele B, reinicie e alterne a seleção na janela.
- Duplique uma instância e reinicie o aplicativo. Confira identidades, parâmetros restaurados, histórico e modo de saída.

**Aprovar quando** a busca isolar a nova geração, a pausa preservar contexto, som e cursor acompanharem a mídia a 1× e a consulta rápida preservar o progresso. A análise rápida permanece local. A duplicação começa parada e com histórico vazio. A reabertura mantém as configurações em prévia.

<a id="cenario-c"></a>

## Cenário C — Mudança de locutor e cadência

Use eventos determinísticos com voz inicial, repetição, troca conhecida, identificador zero e atribuição tardia. Repita o mesmo fluxo de texto com tempos diferentes de chegada da voz. Em seguida execute os WAVs anotados com o motor real.

**Aprovar a regra de publicação quando** a primeira fala sair sem prefixo, a troca conhecida produzir um único `>>` e a voz desconhecida ou repetida não gerar um marcador. Os instantes de liberação do texto confirmado no ensaio determinístico devem coincidir com os da referência. Conferir a transição entre hipóteses parciais e finais, sem duplicação ou perda de palavras.

**Medir o reconhecimento real** comparando as fronteiras anotadas com as palavras publicadas. Informar por fluxo o total de trocas, os acertos a tempo, as omissões, as marcações indevidas e a proporção de palavras com voz desconhecida. Descrever a regra de alinhamento e separar erros de identificação dos erros de composição.

## Interface e ajustes

1. Reproduza o fluxo do [design](DESIGN.md) com duas instâncias. Provoque uma falha na instância fora do foco. Percorra os controles pelo teclado e confira o redimensionamento e a escala nos dois sistemas.
2. Compare o catálogo com as opções do SDK fixado. Verifique padrão, ajuda, unidade, dependências, escopo, limites, persistência e restauração. Para cada chave editável, teste o valor entregue ao SDK e seu efeito.
3. Modifique um ajuste local e confira o outro fluxo. Aplique um ajuste global que exija recarga e observe a indicação das sessões afetadas.

**Aprovar quando** a janela continuar responsiva, a falha estiver visível sem mudança de foco, a prévia mantiver as quebras e todos os parâmetros estiverem classificados e verificados conforme o [contrato](SDK.md).

<a id="cenario-d"></a>

## Cenário D — Entrada multicanal

Alimente dois canais da mesma fonte com sinais distinguíveis. Reordene os dispositivos, expanda os canais, inicie as duas instâncias, pare uma delas e simule uma desconexão. Repita com captura real de áudio do sistema e com DeckLink em bancada.

**Aprovar quando** a enumeração respeitar a seleção sem abrir captura, os canais permanecerem separados, a captura compatível for compartilhada e a recuperação preservar dispositivo e canal. Conferir nível, continuidade e perdas por instância. Identificar o driver e o equipamento de cada ensaio real.

<a id="cenario-e"></a>

## Cenário E — CEA-608 e destino Evertz

**Simulação.** Use um decodificador de referência e um receptor TCP/Telnet de teste para o HD9084, Control-A, Direct Control Mode 4. Verifique CC1 a CC4, Roll-Up com 2, 3 e 4 linhas, linha-base, acentos do português, largura, quebras e prefixo de voz. Teste reserva duplicada, controle de fluxo, atraso, desconexão, expiração e reconexão.

**Aprovar a simulação quando** a grade decodificada coincidir com a prévia para a mesma sequência, o modo de prévia não enviar dados e uma saída lenta preservar as demais. A reserva duplicada deve falhar e a reconexão deve descartar legendas vencidas.

**Bancada física.** Em ambiente autorizado, registrar equipamento, firmware, configuração, serviço e receptor. Verificar a legenda no sinal de saída, caracteres, posição, rolagem, ritmo e operação concorrente dos serviços na mesma porta. Classificar cada combinação comprovada separadamente.

<a id="cenario-f"></a>

## Cenário F — Capacidade e continuidade

Compare um fluxo, dois fluxos e cargas crescentes no mesmo equipamento. Execute áudio ao vivo em paralelo a um WAV rápido. Simule sobrecarga, perda da fonte, falha do motor e indisponibilidade de um destino. Faça um ensaio contínuo de 24 horas para o perfil de operação declarado.

- Medir por fluxo a latência de captura até publicação e até entrega ao transporte, com mediana e p95. Separar a medição no receptor físico. Informar duração, amostragem, profundidade e idade das filas, perdas, descartes, reconexões, CPU, GPU, RAM e VRAM.
- Para WAV rápido, dividir o tempo de processamento pela duração de áudio analisada e informar o fator de tempo real. Registrar pausas e contenção com sinais ao vivo.
- Comparar a evolução da memória e das filas após o aquecimento. Informar o comportamento sob falhas separadamente da operação estável.

**Aprovar o perfil medido quando** os fluxos ao vivo acompanharem a entrada sem perda ou atraso acumulado em operação estável, as filas permanecerem limitadas e as falhas tiverem recuperação observável conforme a [arquitetura](ARQUITETURA.md). Delimitar a capacidade pelo hardware, parâmetros e duração efetivamente ensaiados.

<a id="cenario-g"></a>

## Cenário G — Instalação e operação offline

Instale o pacote em Windows e Linux x64 limpos, sem ferramentas de compilação. Verifique variantes CPU, CUDA e Vulkan no hardware compatível. Simule artefato incompleto e hash divergente. Com os componentes válidos instalados, desligue a rede externa, abra o aplicativo e execute a prova com duas fontes em prévia.

**Aprovar por plataforma e variante quando** o pacote reconhecer a versão e os modelos fixados, detectar corrupção preservando a instalação íntegra, abrir offline e concluir a prova com o dispositivo informado. Registrar versão do pacote, sistema, drivers e resultado de cada combinação.
