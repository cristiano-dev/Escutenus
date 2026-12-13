# Operação da estação

Este guia descreve as rotinas do operador e serve de roteiro para testar a interface. Consulte o [registro de validação](VALIDACAO.md) para identificar as funções disponíveis na versão em teste.

## Abrir uma programação

1. Confira o estado do motor na barra superior. A engrenagem mostra a versão, os modelos em uso e o dispositivo de processamento.
2. Use `+` na lista lateral, dê um nome à programação e abra **Entrada**. Para áudio SDI ou do sistema, expanda o dispositivo e escolha o canal. Para arquivo, abra um WAV e selecione o modo.
3. Em **IA**, ajuste idioma e vocabulário. Em **Legendas**, confira largura, rolagem, linha-base e ritmo. As configurações compartilhadas ficam na engrenagem.
4. Mantenha **Somente prévia** em **Saída**. Clique em **Iniciar** e acompanhe o sinal, a legenda, o locutor e o atraso em **Operação**.
5. Repita para as demais programações. Selecionar uma linha muda o painel visível. Os indicadores da lista mostram se alguma outra instância precisa de atenção.

A duplicação reaproveita as configurações e cria uma instância parada. Confira a fonte e confirme o destino da cópia antes de habilitar o envio.

## Consultar um arquivo WAV

- **Tempo real** — acompanhe a reprodução a 1×, pause, retome ou clique em um ponto da forma de onda. Ao buscar outra posição, o reconhecimento começa com um novo contexto naquele ponto.
- **Processamento rápido** — acompanhe o progresso da análise e consulte os trechos reconhecidos pela linha do tempo ou pelo histórico. O cursor de consulta é independente do avanço da análise. O resultado fica local. Para envio sincronizado, use a reprodução a 1×.

Use o zoom para localizar um trecho e abra **Histórico** para consultar horário, locutor e texto. A mensagem **Voz não identificada** indica que a palavra ainda não tem identificação de voz disponível. O texto segue no ritmo normal.

## Habilitar uma saída

Com o destino autorizado e a prévia conferida, abra **Saída**, informe o endereço e a porta, escolha o serviço CC e confira a reconexão. Selecione **Enviar ao Evertz** e confira o estado da conexão. Verifique no receptor o serviço, os caracteres, o posicionamento e a rolagem.

Para encerrar o envio mantendo o reconhecimento, selecione **Somente prévia**. Para terminar o processamento da instância, use **Parar**. Na abertura do aplicativo, todas as instâncias ficam em prévia.

## Interpretar alertas

| Indicação | Ação do operador |
| --- | --- |
| Motor indisponível | Abrir o diagnóstico e verificar integridade dos modelos, versão e dispositivo. Conferir as instâncias recuperadas antes de habilitar o envio |
| Sem sinal | Verificar o dispositivo, canal, driver e nível. A recuperação procura a fonte selecionada |
| Destino em uso | Conferir qual instância ocupa a combinação de equipamento, porta e serviço CC |
| Saída desconectada | Acompanhar a prévia local, conferir rede e receptor e observar a reconexão. Verificar a retomada no receptor |
| Atraso crescente | Conferir filas, perdas e carga do motor. Pausar análises rápidas e comparar com a capacidade medida para a estação |
