# Compilação e distribuição

## Preparar o desenvolvimento

Instale Qt 6.10+ com Core, Network, Widgets, Svg, Multimedia e Test, Git, Python 3.11+, CMake, Ninja e um compilador C++20. Use `python3 scripts/preparar.py` na raiz. O script valida o ZIP da revisão 0.3.1, confere o submódulo llama.cpp, prepara SentencePiece pelo script fixado do SDK no Linux e compila a biblioteca em Release. No Windows disponibilize SentencePiece e as bibliotecas de execução no ambiente de compilação. Use `--offline` para conferir o cache e reconstruir sem baixar. Para variantes separadas, escolha `--backend cuda` ou `--backend vulkan` com o kit correspondente. Reconfigure o aplicativo após trocar de variante.

Para Qt extraído no projeto, o CMake também consulta `.tools/qt/usr`. Os artefatos do SDK ficam em `.tools/sdk`, `build/nemo` e `models`. A biblioteca nativa é otimizada para a CPU de compilação. Para distribuição, compile no perfil de CPU de destino.

No Linux, instale os cabeçalhos de desenvolvimento do PulseAudio (`libpulse-dev` no Ubuntu) ou extraia o pacote em `.tools/pulse`. Em execução, o sistema fornece `libpulse.so.0` e o servidor PulseAudio ou PipeWire com `pipewire-pulse`. Compilar com `-DESC_PULSE=OFF` limita as entradas do sistema à lista do Qt, que pode omitir monitores de saída.

O teste opcional `-DESC_TESTE_PIPEWIRE=ON` habilita `audio.monitor`. Requer Python 3.11+, PipeWire, pipewire-pulse, WirePlumber com perfil `policy`, pactl, paplay e permissão para sockets locais. O teste usa uma sessão privada com uma saída nula e sinal estéreo sintético.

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
| Captura | Integração de áudio do sistema. Para SDI, Desktop Video no Windows com MSVC ou SDK e driver DeckLink no Linux |
| Aceleração | Bibliotecas e ferramentas correspondentes à variante CPU, CUDA ou Vulkan selecionada |
| Testes | CTest, entradas controladas e destinos simulados. Manter a prova do motor executável sem a janela |

1. Obter o código do SDK e os pesos usando os endereços do manifesto. Conferir SHA-256 de cada arquivo e tamanho dos modelos antes da ativação. Preservar a instalação válida se houver divergência.
2. Compilar a biblioteca e o adaptador C++ na mesma revisão, com arquitetura e ferramentas compatíveis. O acesso a palavras nas parciais depende da integração descrita no [contrato do motor](SDK.md).
3. Registrar os alvos e testes pelos módulos da [arquitetura](ARQUITETURA.md). Fazer os perfis acima cobrirem os componentes disponíveis. Identificar dependências ausentes e testes ignorados no [registro de validação](VALIDACAO.md).
4. Manter em `.tools/`, `models/`, `data/` e `local/` as ferramentas locais, os pesos, os arquivos de ensaio e as configurações da máquina. Usar `CMakeUserPresets.json` para caminhos individuais.

## Distribuição

O ambiente de desenvolvimento ou integração contínua compila o aplicativo, o motor e o adaptador para cada plataforma. O operador recebe os binários e as dependências de execução. A instalação prepara os modelos verificados para uso offline.

Empacotar separadamente por plataforma e variante. Identificar a versão do aplicativo, as revisões e licenças das dependências, os drivers necessários e os hashes dos artefatos. Manter o pacote gerado em `dist/`. Verificar em máquina limpa pelo [cenário G](ACEITE.md#cenario-g) antes de declarar uma combinação compatível.

## Executáveis e testes

Rode `build/dev/Escutenus` com os modelos preparados. A janela localiza o motor ao lado do executável. Para ensaios sem áudio físico use `ESC_SEM_AUDIO_FISICO=1` e `QT_QPA_PLATFORM=offscreen`. O primeiro desativa consulta e captura de dispositivos e o retorno sonoro. O teste de rede precisa abrir um servidor em 127.0.0.1, sem roteamento para equipamentos externos.

### Captura DeckLink

No Windows x64, instale o Blackmagic Desktop Video antes da configuração do CMake. Confira se a configuração mostra `DeckLink COM`. O MSVC importa a biblioteca de tipos de `DeckLinkAPI64.dll` do driver instalado. Se necessário, indique o arquivo com `-DESC_DECKLINK_TLB="C:/caminho/DeckLinkAPI64.dll"`. A máquina de execução também precisa do driver. A [bancada Windows](VALIDACAO.md#sdi-windows) usou a versão 12.7.

Para ativar o adaptador experimental no Linux, indique `-DESC_DECKLINK_INCLUDE=/caminho/Blackmagic/Linux/include` contendo DeckLinkAPI.h e DeckLinkAPIDispatch.cpp. Consulte a documentação de [captura](https://sdk-doc.blackmagicdesign.com/decklink-sdk/HighLevel/capture.html) e dos [pacotes de áudio](https://sdk-doc.blackmagicdesign.com/decklink-sdk/DeckLinkAPI/interfaces/idecklinkaudioinputpacket.html).

O CTest usa amostras sintéticas e captura simulada. Com o ambiente de compilação ativo, `cmake --build --preset release --target medir_sdi` gera um medidor separado. Somente em bancada autorizada, sem `ESC_SEM_AUDIO_FISICO`, consulte os identificadores com `build/release/Escutenus.exe --listar-entradas` e execute `build/release/medir_sdi.exe sdi:ID 3` com o identificador da placa. O último argumento indica a duração de 1 a 10 segundos. O medidor informa o formato, a quantidade de blocos e o pico por canal, sem salvar áudio.

## Saída simulada com Monitor CC

O teste opcional `saida.monitor_cc` requer Node.js 22.13 ou posterior e a raiz do projeto `monitor-cc` com `examples/verificar.mjs`. Na primeira instalação, execute `npm ci` nessa raiz. Confira o simulador com `npm run verificar`. Para exercitar o gerador do Escutenus, execute na raiz do Escutenus, ajustando o caminho do simulador se necessário.

```sh
cmake --preset dev -DESC_MONITOR_CC="$PWD/../monitor-cc"
cmake --build --preset dev
ctest --preset dev -R '^(estacao.regras|saida.monitor_cc)$' -V
```

O ensaio usa hipóteses sintéticas, os componentes de produção `Publicacao`, `Cea` e `Evertz` e quatro instâncias isoladas do simulador com paridade ativa. Cada uma abre portas HTTP e TCP temporárias em `127.0.0.1`. O CTest informa a pasta `data/testes/monitor-cc-*` com as prévias em JSON e as gravações do receptor em JSONL por serviço. Não é necessário iniciar o servidor padrão. Para desativar o teste opcional, reconfigure com `-DESC_MONITOR_CC=`.

## Pacotes locais

No Linux x64, compile em release e execute `python3 packaging/linux/empacotar.py`. O script coleta o motor CPU, o Qt e os codecs utilizados, os modelos, licenças e o manifesto. Para outros layouts use `QT_LIB_DIR` e `QT_PLUGINS_DIR`. O pacote destina-se ao mesmo perfil de distribuição e CPU. Depende das bibliotecas de sistema compatíveis, incluindo glibc, X11, áudio e dependências dos codecs. O script de partida testa AVX e F16C. A compilação nativa pode requerer instruções adicionais. Antes de redistribuir, revise os termos das bibliotecas e dos modelos.

```sh
cd dist
sha256sum -c Escutenus-0.1.1-linux-x64-cpu.tar.gz.sha256
tar -xzf Escutenus-0.1.1-linux-x64-cpu.tar.gz
cd Escutenus-0.1.1-linux-x64-cpu
sha256sum -c SHA256SUMS
./Escutenus --verificar
./Escutenus
```

Para ensaiar uma distribuição gerada localmente, execute na raiz `bash tests/integracao/pacote.sh data/testes/instalacao-01` com uma pasta nova. O script verifica o arquivo e o conteúdo extraído, inicia a janela em prévia sem som e usa o motor do pacote na prova com duas fontes sintéticas. O controlador de teste requer Python e FFmpeg/Flite. O aplicativo extraído roda com uma pasta de preferências vazia e apenas `grep` e `dirname` disponíveis pelo PATH. O script não desliga a rede do hospedeiro nem substitui o ensaio em uma instalação limpa.

Para atualizar, extraia em outra pasta e confira a nova versão antes de substituir a ativa. As preferências ficam no diretório de configuração do usuário.

### Windows x64 com MSVC e Vulkan

Abra o PowerShell de desenvolvimento x64 do Visual Studio 2022 na raiz do projeto. Use CMake 3.26 ou posterior para o SDK, Ninja, Vulkan SDK com `glslc` e Qt 6.10 para MSVC. O exemplo usa os prefixos locais do Qt e do SentencePiece 0.2.1 com Abseil, Protobuf e utf8-range do vcpkg (`x64-windows-static-md`). Ajuste os dois caminhos conforme a instalação. Os testes de inferência usam FFmpeg com Flite.

```powershell
$qt = "$PWD\.tools\qt\6.10.2\msvc2022_64"
$env:CMAKE_PREFIX_PATH = "$PWD\.tools\spm;$qt"
$env:Path = "$qt\bin;$PWD\build\nemo\bin;$env:Path"
$env:ESC_SEM_AUDIO_FISICO = "1"
py -3.13 scripts/preparar.py --backend vulkan
cmake --preset release -DESC_INFERENCIA=ON
cmake --build --preset release
ctest --preset release
cmake --install build/release --prefix "$PWD/dist/Escutenus-win64"
& .\dist\Escutenus-win64\bin\Escutenus.exe --verificar
```

Abra `dist\Escutenus-win64\bin\Escutenus.exe` pelo Explorador para usar o áudio físico em uma sessão normal. Mantenha a pasta inteira, incluindo `plugins\platforms`, `bin\models` e `bin\qt.conf`. O pacote inclui os plugins `windows` e `offscreen` e a biblioteca OpenMP. A CPU é o padrão. Para usar Vulkan, escolha **Ajustes globais → Dispositivo → GPU (Vulkan)** e clique em **Aplicar e recarregar**. Consulte o [guia de operação](OPERACAO.md#escolher-o-dispositivo-do-motor).

Para testar a troca pela janela em hardware compatível, configure com `cmake --preset release -DESC_INFERENCIA=ON -DESC_TESTE_GPU=Vulkan`, compile e rode `ctest --preset release -R janela.dispositivo`. Para o pacote CUDA, use `-DESC_TESTE_GPU=CUDA`. O teste usa preferências temporárias, verifica a troca de CPU para a placa escolhida e retorna à CPU. Para desabilitar o teste opcional, configure com `-DESC_TESTE_GPU=`.

O [ensaio local em Windows](VALIDACAO.md#windows-vulkan) usou essa pasta. A geração do instalador NSIS com `cpack --config build/release/CPackConfig.cmake -B dist` e o ensaio em máquina limpa continuam pendentes.
