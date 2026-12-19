# Operação da estação

Este guia descreve as rotinas do operador e serve de roteiro para testar a interface. Consulte o [registro de validação](VALIDACAO.md) para identificar as funções disponíveis na versão em teste.

## Antes de usar a versão de desenvolvimento

Use a distribuição local em **Somente prévia**. A edição Linux CPU foi ensaiada com fala sintética. A capacidade de operação contínua e o envio a equipamento físico permanecem em validação. Para verificar o carregamento sem abrir uma sessão, execute `./Escutenus --verificar` no diretório extraído. O iniciador na raiz confere a compatibilidade da CPU. A partir do pacote Linux 0.1.2 também é possível executar `./Escutenus` diretamente em `bin`. Mantenha as pastas `bin`, `lib` e `plugins` juntas.

O botão **Gerenciar** no rodapé da lista permite renomear, duplicar e excluir. Ao iniciar a estação, o envio está sempre desligado. Ao fechar a janela, somente as preferências ficam salvas. Um WAV selecionado é reaberto para desenhar a forma de onda. A análise rápida nunca ativa um destino de rede.

O perfil inicial de CPU usa quatro threads, contexto RNNT 3 (bloco de 320 ms), bloco de voz 26, FIFO 32, cache 128 e lote desligado. Configurações anteriores não são sobrescritas. Para adotar os ajustes iniciais, abra a engrenagem, confira as instâncias afetadas, use **Restaurar padrões de IA** e aplique. A primeira identificação de voz pode demorar mais que o primeiro texto. Na prova sintética, algumas palavras saíram sem voz.

## Escolher o dispositivo do motor

A barra superior mostra o dispositivo em uso quando o motor está pronto. Na engrenagem, abra **Ajustes globais → Dispositivo**. Escolha **CPU** (padrão), **GPU (CUDA)** ou **GPU (Vulkan)**. Se houver várias placas para a mesma opção, escolha uma pelo nome na lista. As opções em cinza dependem do pacote instalado, da placa e do driver.

O destaque indica a escolha para a próxima recarga. O campo **Em uso** mantém o dispositivo atual até a troca. Confira as instâncias afetadas e clique em **Aplicar e recarregar**. Aguarde **Motor pronto** e confira o dispositivo na barra superior. As instâncias ativas voltam em prévia.

## Abrir uma programação

1. Confira o estado do motor na barra superior. A engrenagem mostra a versão, os modelos em uso e o dispositivo de processamento.
2. Use `+` na lista lateral, dê um nome à programação e abra **Entrada**. Para áudio SDI ou do sistema, expanda o dispositivo e escolha o canal. Para arquivo, abra um WAV e selecione o modo.
3. Em **IA**, ajuste idioma e vocabulário. Em **Legendas**, confira largura, rolagem, linha-base e ritmo. As configurações compartilhadas ficam na engrenagem.
4. Mantenha **Somente prévia** em **Saída**. Clique em **Iniciar** e acompanhe o sinal, a legenda, o locutor e o atraso em **Operação**.
5. Repita para as demais programações. Selecionar uma linha muda o painel visível. Os indicadores da lista mostram se alguma outra instância precisa de atenção.

A duplicação reaproveita as configurações e cria uma instância parada. Confira a fonte e confirme o destino da cópia antes de habilitar o envio.

### Idioma e pontuação

Em **IA → Idioma**, o padrão **auto** deixa o modelo identificar o idioma. Essa escolha também influencia as vírgulas e os demais sinais que o modelo reconhece. Se a detecção falhar, fixe o idioma da programação.

As instâncias salvas conservam o idioma anterior. Para comparar **pt-BR** e **auto**, reproduza o mesmo WAV em prévia. Clique em **Parar** antes de trocar o idioma e em **Iniciar** após a troca. O histórico pode receber um sinal no fim do trecho anterior quando o modelo começa a reconhecer a fala seguinte.

<a id="entrada-sdi"></a>

## Receber áudio SDI da DeckLink no Windows

1. No Desktop Video Setup, confira se a entrada de vídeo é **SDI** e o áudio está embutido no sinal. O Escutenus preserva as configurações da placa.
2. Em **Entrada → Áudio SDI**, marque **Mostrar todos os canais**, expanda a DeckLink e selecione o canal desejado. Com a opção desmarcada, clicar na placa seleciona o canal 1.
3. Mantenha **Somente prévia**, clique em **Iniciar** e confira o nível. O número de canais da placa indica a capacidade da entrada. Apenas alguns deles podem ter áudio. Duas instâncias na mesma entrada compartilham a captura.

Se a placa não aparecer, confira o driver e clique em **Atualizar dispositivos**. Se a entrada estiver em uso, verifique se outro programa está capturando o sinal. Ao perder o sinal, a estação tenta reabrir a mesma placa e o mesmo canal em prévia.

## Selecionar o som do computador no Linux

Em **Entrada → Áudio do sistema**, escolha **Monitor da saída** para captar o som enviado à saída indicada. Para o microfone ou entrada de linha, use a fonte sem esse prefixo. A lista mostra as fontes publicadas pelo PulseAudio ou pelo PipeWire com compatibilidade PulseAudio. Abrir a aba ou atualizar a lista não inicia a gravação.

Marque **Mostrar todos os canais** para expandir uma fonte estéreo e escolher **Canal 1** ou **Canal 2**. Com a opção desmarcada, clicar na fonte seleciona o primeiro canal. Use **Atualizar dispositivos** após conectar ou habilitar uma saída. A seleção acompanha o identificador da fonte e o número do canal. Se a fonte desaparecer, a aba informa a indisponibilidade e preserva a escolha.

## Consultar um arquivo WAV

- **Tempo real** — acompanhe a reprodução a 1×, pause, retome ou clique em um ponto da forma de onda. Ao buscar outra posição, o reconhecimento começa com um novo contexto naquele ponto.
- **Processamento rápido** — acompanhe o progresso da análise e consulte os trechos reconhecidos pela linha do tempo ou pelo histórico. O cursor de consulta é independente do avanço da análise. O resultado fica local. Para envio sincronizado, use a reprodução a 1×.

Use o zoom para localizar um trecho e abra **Histórico** para consultar horário, locutor e texto. A mensagem **Voz não identificada** indica que a palavra ainda não tem identificação de voz disponível. O texto segue no ritmo normal.

No modo rápido, acompanhe a parte processada em verde. Use o clique, as setas ou o histórico para consultar o intervalo analisado. Os controles − e + alteram o zoom. Volte à extremidade processada para seguir o progresso. Em tempo real, a navegação reinicia a sessão de reconhecimento. A falta de uma saída compatível permite análise silenciosa e gera um aviso.

## Habilitar uma saída

Com o destino autorizado e a prévia conferida, abra **Saída**, informe o endereço e a porta, escolha o serviço CC e confira a reconexão. Com a instância parada, marque **Enviar ao Evertz ao iniciar** e inicie a sessão. Confira o estado da conexão. Verifique no receptor o serviço, os caracteres, o posicionamento e a rolagem.

Para encerrar o envio mantendo o reconhecimento, use **Voltar à prévia**. Para terminar o processamento da instância, use **Parar**. Na abertura do aplicativo, todas as instâncias ficam em prévia.

## Interpretar alertas

| Indicação | Ação do operador |
| --- | --- |
| Motor indisponível | Abrir o diagnóstico e verificar integridade dos modelos, versão e dispositivo. Conferir as instâncias recuperadas antes de habilitar o envio |
| Sem sinal | Verificar o dispositivo, canal, driver e nível. A recuperação procura a fonte selecionada |
| Destino em uso | Conferir qual instância ocupa a combinação de equipamento, porta e serviço CC |
| Saída desconectada | Acompanhar a prévia local, conferir rede e receptor e observar a reconexão. Verificar a retomada no receptor |
| Atraso crescente | Conferir filas, perdas e carga do motor. Pausar análises rápidas e comparar com a capacidade medida para a estação |
