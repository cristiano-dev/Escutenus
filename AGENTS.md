# Escutenus — instruções de desenvolvimento

O desenvolvimento está autorizado e a especificação está aprovada. Trabalhe na entrega solicitada e use os critérios de aceite para verificar o resultado. Para o desenvolvimento completo, comece pelo cenário A e siga a ordem dos [critérios de aceite](docs/ACEITE.md). Em uma tarefa específica, limite as mudanças ao escopo pedido.

## Entrada no projeto

1. Leia o [README](README.md), o [produto](docs/PRODUTO.md) e a [arquitetura](docs/ARQUITETURA.md). Confira as evidências em [VALIDACAO](docs/VALIDACAO.md) e o estado dos arquivos antes de escolher a próxima tarefa.
2. Consulte o [contrato do SDK](docs/SDK.md), o [design](docs/DESIGN.md) e o [aceite](docs/ACEITE.md) conforme o componente. Use as fontes oficiais na revisão fixada. Esta raiz contém o contexto necessário.
3. Comece pela primeira capacidade ainda sem evidência. Implemente, teste, corrija e registre o resultado. Prossiga entre etapas sem pedir nova confirmação para trabalho já autorizado. Explique bloqueios reais e avance nas partes que puder validar.

## Convenções e módulos

- Separe a interface, o controle das sessões e o processo do motor conforme [ARQUITETURA](docs/ARQUITETURA.md). Use RAII para recursos nativos, tipos explícitos para unidades de tempo e nomes descritivos. Cubra mudanças de comportamento no CTest.
- Prepare o ambiente com `python3 scripts/preparar.py` conforme [COMPILACAO](docs/COMPILACAO.md). Não altere dependências baixadas para adaptar o produto.

## Decisões técnicas

- C++20, Qt 6 Widgets, CMake, Ninja e CTest. Compilação e distribuição para Windows e Linux x64. Use português do Brasil na interface, na ajuda e nos diagnósticos do operador.
- NeMo-Speech.cpp 0.3.1 e modelos GGUF Q8_0 definidos em [motor.lock.json](config/motor.lock.json). Concentre o acesso ao SDK em `src/motor/nemo/`. Mostre a identidade dos modelos para consulta.
- Um reconhecedor compartilhado no processo do motor. Cada instância tem um fluxo com um único proprietário serial, locutores integrados ao ASR, contexto, relógio, histórico, filas e destino próprios.
- Identifique eventos por instância, geração e sequência. Descarte resultados de gerações encerradas. Limite as filas, priorize áudio ao vivo e preserve a cadência do texto, inclusive quando a voz ainda for desconhecida.
- Mantenha inferência, captura e operações de rede fora da thread gráfica. Centralize os parâmetros de IA e teste seu alcance e efeito. Use a [referência visual](docs/imagens/operacao.png) para a tela principal.
- Inicie em prévia. Use mídia autorizada e receptores simulados nos testes automatizados. Reserve ensaios físicos para uma bancada identificada e autorizada. Evite registrar áudio, transcrições e credenciais em diagnósticos.

## Verificação e continuidade

Execute na raiz com o ambiente de compilação ativo.

```sh
cmake --preset dev
cmake --build --preset dev
ctest --preset dev
```

Consulte [COMPILACAO](docs/COMPILACAO.md) para outras configurações. Registre testes no CTest conforme criar componentes. Mantenha separadas as evidências de estrutura, simulação, inferência real e bancada. Um teste ignorado continua pendente.

Preserve alterações existentes. Ao executar o [prompt de início](prompts/INICIO.md), verifique a raiz do Git. Se esta pasta estiver fora de qualquer repositório, inicialize aqui com `git init -b main`. Faça commits locais atômicos em português. Mantenha pesos, gravações, configurações locais, credenciais e binários fora do Git.

Ao fechar uma entrega, atualize a documentação afetada e o registro dos testes. Informe o que funciona, como reproduzir, as limitações e o próximo critério pendente. Mantenha estas instruções curtas, deixando os detalhes em `docs/`.
