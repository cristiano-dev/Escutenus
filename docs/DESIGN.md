# Escutenus — interface de operação

A prévia das legendas ocupa a maior área da janela. A lista lateral mantém todas as programações à vista. O operador acompanha o sinal selecionado e percebe falhas nos demais sem sair da tela principal.

![Referência visual da aba Operação com a instância Entrevista selecionada, prévia CEA-608 e linha do tempo do WAV](imagens/operacao.png)

A imagem é a referência visual do produto. Nomes, horários, níveis de atraso e textos de legenda são exemplos de apresentação.

## Janela principal

| Área | Conteúdo e comportamento |
| --- | --- |
| Barra superior | Logotipo, nome Escutenus, estado do motor, engrenagem para as configurações globais e controles da janela |
| Lista de instâncias | Nome e indicador discreto de estado por linha. O botão `+` cria uma instância. O menu da linha oferece renomear, duplicar e excluir. |
| Cabeçalho da seleção | Nome da instância, modo de saída e controles de iniciar, pausar quando aplicável, retomar e parar |
| Abas | **Operação**, **Entrada**, **IA**, **Legendas** e **Saída**, nessa ordem. Os controles atuam sobre a instância selecionada. |

A seleção recebe fundo verde-menta discreto. A aba ativa recebe um sublinhado. O estado operacional é independente da seleção. Diferenciar operação, pausa, parada, ausência de sinal e falha de saída por símbolo e texto acessível, além da cor. Se outra instância perder o sinal, destacar a linha afetada e preservar o foco atual.

## Operação

A prévia tem fundo preto, texto branco monoespaçado e proporções compatíveis com a grade CEA-608. A posição do texto acompanha a linha-base e a rolagem configuradas. Ao redimensionar, ajustar a escala da grade sem mudar as quebras de linha.

Exibir o locutor atual e o atraso abaixo da prévia. Usar “Voz não identificada” quando a informação estiver ausente. Distinguir o modo de saída selecionado do estado da conexão. Em caso de falha, mostrar qual destino requer atenção.

O **Histórico** começa recolhido. Ao abrir, apresenta horário, locutor e texto de cada trecho confirmado, em ordem cronológica. A consulta do histórico mantém o reconhecimento ativo.

### Linha do tempo de WAV

Mostrar apenas quando a fonte for um arquivo. Posicionar entre a prévia e o histórico. Exibir nome do arquivo, seletor **Tempo real** ou **Processamento rápido**, forma de onda, cursor, posição e duração. Usar minutos e segundos, acrescentando horas para arquivos longos.

- **Tempo real** acompanha a reprodução. Permitir pausar, retomar, avançar, retroceder e buscar uma posição na forma de onda.
- **Processamento rápido** distingue visualmente até onde a análise chegou e qual ponto o operador está consultando. Clicar em um trecho analisado seleciona sua transcrição. A consulta preserva o avanço da análise.
- Oferecer zoom e seleção de trechos nos dois modos. Manter posição, escala e histórico próprios de cada instância.

## Entrada

A árvore lista os dispositivos com a quantidade de canais. A seleção de uma entrada mono ocorre diretamente na linha.

O checkbox **Mostrar todos os canais** fica acima da árvore e começa desmarcado. Desmarcado, as linhas de canal ficam ocultas e um clique no dispositivo seleciona o primeiro canal. Marcado, cada dispositivo multicanal ganha uma seta; um clique nela expande só aquele dispositivo, e a escolha do canal ocorre na linha correspondente.

```text
☐ Mostrar todos os canais
▾ Áudio SDI
    DeckLink A · 16 canais
    DeckLink B · 2 canais
▸ Áudio do sistema
▸ Arquivo WAV
```

Com o checkbox marcado, a mesma árvore passa a oferecer a expansão por dispositivo:

```text
☑ Mostrar todos os canais
▾ Áudio SDI
    ▸ DeckLink A · 16 canais
    ▾ DeckLink B · 2 canais
        Canal 1 · Jornal Local
        Canal 2 · Livre
▸ Áudio do sistema
▸ Arquivo WAV
```

Apresentar o nível do canal, o estado do sinal e as informações da fonte nesta aba. Ao atualizar a lista, preservar a seleção e indicar uma fonte indisponível pelo nome.

## Ajustes da instância

| Aba | Controles |
| --- | --- |
| IA | Idioma, termos e expressões, reforço, silêncio de fim de fala e demais opções da sessão. Mostrar os nomes dos modelos em uso somente para leitura. |
| Legendas | Largura, linhas de rolagem, linha-base, maiúsculas, ritmo e limite de idade |
| Saída | Somente prévia ou Enviar ao Evertz, endereço, porta, serviço CC, estado da conexão, reconexão e diagnóstico de comunicação |

A seção básica exibe os ajustes mais usados. A seção avançada torna pesquisáveis os parâmetros por nome em português e por chave nativa. A ajuda contextual informa a finalidade, a unidade, os valores válidos, o padrão e o momento de aplicação. Mostrar erros junto ao campo. A restauração de padrões identifica o grupo afetado.

## Motor e diagnóstico

A engrenagem abre os recursos compartilhados de inferência e o diagnóstico geral. Exibir versão do SDK, modelos carregados, dispositivo e instâncias em uso. Quando uma alteração exigir recarregar o motor, listar as sessões afetadas antes da aplicação.

Agrupar métricas detalhadas de latência, vazão, recursos, filas e conexões na área de diagnóstico. A tela de operação exibe somente os indicadores essenciais e os alertas que pedem ação.

## Padrão visual e interação

- Usar Qt 6 Widgets, componentes reutilizáveis e QPainter para a grade de legendas, os medidores e a forma de onda.
- Usar grafite e cinza nas superfícies, texto claro, verde-menta em destaques e cores de alerta com contraste legível. Centralizar cores, tipografia, espaçamentos e estados de interação no tema.
- Adotar ícones SVG, bordas discretas, espaços consistentes e rótulos curtos em português do Brasil. Garantir navegação por teclado, foco visível e nomes acessíveis nos botões com ícones.
- Adaptar o conteúdo à resolução e à escala do sistema. Em janelas menores, preservar a leitura da prévia e o acesso aos controles. Verificar cortes de texto e sobreposição em Windows e Linux.

As regras de comportamento estão na [especificação do produto](PRODUTO.md). Consulte o [contrato do SDK](SDK.md) para determinar o escopo dos controles.
