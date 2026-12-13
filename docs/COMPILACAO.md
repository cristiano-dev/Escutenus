# Compilação e distribuição

## Preparar o desenvolvimento

Instale Qt 6.5+ com Core, Network, Widgets, Svg, Multimedia e Test, Git, Python 3.11+, CMake, Ninja e um compilador C++20. Use `python3 scripts/preparar.py` na raiz. O script valida o ZIP da revisão 0.3.1, confere o submódulo llama.cpp, prepara SentencePiece pelo script fixado do SDK no Linux e compila a biblioteca em Release. No Windows disponibilize SentencePiece e as bibliotecas de execução no ambiente de compilação. Use `--offline` para conferir o cache e reconstruir sem baixar. Para variantes separadas, escolha `--backend cuda` ou `--backend vulkan` com o kit correspondente. Reconfigure o aplicativo após trocar de variante.

Para Qt extraído no projeto, o CMake também consulta `.tools/qt/usr`. Os artefatos do SDK ficam em `.tools/sdk`, `build/nemo` e `models`. A biblioteca nativa é otimizada para a CPU de compilação. Para distribuição, compile no perfil de CPU de destino.

## Verificar a base

Use CMake 3.24 ou superior, Ninja e um compilador C++20 disponível no terminal. No Windows, use um ambiente de desenvolvimento x64. Os [perfis do CMake](../CMakePresets.json) escrevem em `build/dev/` e `build/release/`.

Execute na raiz para desenvolvimento.

```sh
cmake --preset dev
cmake --build --preset dev
ctest --preset dev
```

Para a configuração otimizada, execute os três comandos com o perfil de distribuição.

```sh
cmake --preset release
cmake --build --preset release
ctest --preset release
```

O [teste de base](../tests/manifesto.cmake) confere o esquema do [manifesto](../config/motor.lock.json), versão do SDK, identificadores, formato das revisões e dos hashes, URLs, nomes e tamanhos declarados. A execução é local e dispensa downloads. Para incluir a prova de inferência com mídia sintética, instale FFmpeg com Flite e configure com `cmake --preset dev -DESC_INFERENCIA=ON`. O teste salva as hipóteses em `data/testes/ctest-*/a`.

Para testar outra cópia sem alterar o manifesto do projeto, execute `cmake -DMANIFESTO=caminho/para/copia.json -P tests/manifesto.cmake`. Um manifesto rejeitado retorna código de erro. A verificação dos bytes dos artefatos ocorre separadamente durante a preparação do motor.

## Construção do aplicativo

| Componente | Dependências e contrato |
| --- | --- |
| Prova de console e motor | C++20, SDK extraído na revisão do manifesto, adaptador nativo e modelos verificados |
| Interface | Qt 6 Widgets, recursos gráficos e bibliotecas de execução para o sistema |
| Captura | Integração de áudio do sistema. Adicionar o SDK DeckLink para a captura SDI e o driver compatível na bancada |
| Aceleração | Bibliotecas e ferramentas correspondentes à variante CPU, CUDA ou Vulkan selecionada |
| Testes | CTest, entradas controladas e destinos simulados. Manter a prova do motor executável sem a janela |

1. Obter o código do SDK e os pesos usando os endereços do manifesto. Conferir SHA-256 de cada arquivo e tamanho dos modelos antes da ativação. Preservar a instalação válida se houver divergência.
2. Compilar a biblioteca e o adaptador C++ na mesma revisão, com arquitetura e ferramentas compatíveis. O acesso a palavras nas parciais depende da integração descrita no [contrato do motor](SDK.md).
3. Registrar os alvos e testes pelos módulos da [arquitetura](ARQUITETURA.md). Fazer os perfis acima cobrirem os componentes disponíveis. Identificar dependências ausentes e testes ignorados no [registro de validação](VALIDACAO.md).
4. Manter em `.tools/`, `models/`, `data/` e `local/` as ferramentas locais, os pesos, os arquivos de ensaio e as configurações da máquina. Usar `CMakeUserPresets.json` para caminhos individuais.

## Distribuição

O ambiente de desenvolvimento ou integração contínua compila o aplicativo, o motor e o adaptador para cada plataforma. O operador recebe os binários e as dependências de execução. A instalação prepara os modelos verificados para uso offline.

Empacotar separadamente por plataforma e variante. Identificar a versão do aplicativo, as revisões e licenças das dependências, os drivers necessários e os hashes dos artefatos. Manter o pacote gerado em `dist/`. Verificar em máquina limpa pelo [cenário G](ACEITE.md#cenario-g) antes de declarar uma combinação compatível.
