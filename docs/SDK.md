# Contrato do motor de fala

O Escutenus usa o [NVIDIA NeMo-Speech.cpp 0.3.1](https://github.com/NVIDIA/NeMo-Speech.cpp/releases/tag/v0.3.1) localmente, com reconhecimento RNNT em streaming e diarização integrada ao ASR. A operação funciona offline.

## Identidade e distribuição

O [manifesto do motor](../config/motor.lock.json) é a fonte de verdade para a revisão do SDK, os identificadores dos modelos, os arquivos e os hashes SHA-256.

| Função | Modelo fixo | Formato |
| --- | --- | --- |
| Reconhecimento de fala | [nvidia/nemotron-3.5-asr-streaming-0.6b](https://huggingface.co/nvidia/nemotron-3.5-asr-streaming-0.6b) | GGUF Q8_0 |
| Identificação de locutores | [nvidia/Nemotron-3-Diarization](https://huggingface.co/nvidia/Nemotron-3-Diarization) | GGUF Q8_0 |

- A preparação verifica a integridade de cada artefato antes de ativá-lo. Se houver divergência, informa o arquivo afetado e preserva a última instalação íntegra.
- A distribuição inclui o motor e o adaptador nativo compilados em desenvolvimento ou CI para a plataforma de destino. A estação de operação recebe os binários prontos.
- A interface informa os modelos em uso, a versão do motor e o dispositivo efetivo. A identidade dos modelos é somente para consulta.

## Reconhecedor e fluxos

O processo do motor cria um reconhecedor e carrega os dois modelos uma vez. Cada instância ativa abre seu próprio fluxo. Uma única thread conduz as operações de cada fluxo. Instâncias distintas podem usar o reconhecedor simultaneamente, conforme o [contrato de concorrência do SDK](https://github.com/NVIDIA/NeMo-Speech.cpp/blob/v0.3.1/docs/sdk.md).

1. Ao abrir o fluxo, habilitar `enable_speaker_diarization` e `enable_word_time_offsets`. Solicitar palavras nas parciais antes do primeiro bloco de áudio.
2. Consumir os resultados em ordem. Associar palavra, início, fim e identificador de voz à instância e à geração do fluxo. Uma fala finalizada pode ser seguida de outra no mesmo fluxo.
3. Interpretar o identificador zero como voz desconhecida. Um valor positivo identifica um locutor apenas naquele fluxo. Publicar no ritmo do reconhecimento e usar `>>` quando a mudança estiver identificada na publicação.
4. No fim natural do áudio, processar o último bloco, drenar os resultados finais e fechar o fluxo. Em parada ou busca a 1×, invalidar os resultados pendentes da geração encerrada. Manter o reconhecedor disponível até o encerramento do motor e liberá-lo depois de fechar todos os fluxos.

O processamento em lote é configurável. O compartilhamento dos pesos funciona mesmo com o agrupamento desativado. Medir a vazão e a latência por instância antes de escolher o ajuste de produção. Consulte a [documentação de processamento em lote](https://github.com/NVIDIA/NeMo-Speech.cpp/blob/v0.3.1/docs/development/asr-batching.md).

## Adaptador nativo e resultados parciais

O [adaptador C da versão 0.3.1](https://github.com/NVIDIA/NeMo-Speech.cpp/blob/v0.3.1/src/asr/c_api.cpp#L367-L380) abre o fluxo sem habilitar o detalhamento das palavras nas parciais. O método interno [RecognitionStream::set_interim_words](https://github.com/NVIDIA/NeMo-Speech.cpp/blob/v0.3.1/src/asr/recognizer.h#L150-L180) controla esse comportamento.

Concentrar em `src/motor/nemo/` as chamadas nativas, inclusive `set_interim_words(true)`. Compilar o adaptador C++ contra a revisão exata do motor. Manter tipos e tempos de vida internos do SDK dentro desse módulo.

O adaptador obtém o locutor da primeira hipótese pelo campo `speaker_tag`, exposto na interface C por `nemo_speech_asr_result_word_speaker_tag`. A [montagem das parciais](https://github.com/NVIDIA/NeMo-Speech.cpp/blob/v0.3.1/src/asr/recognizer.cpp#L490-L540) depende da cobertura temporal da voz. A presença de texto parcial, por si só, não comprova a disponibilidade de locutores por palavra.

## Catálogo de parâmetros

O painel avançado expõe todos os ajustes efetivos da combinação fixada. O catálogo deve cruzar a [referência ASR](https://github.com/NVIDIA/NeMo-Speech.cpp/blob/v0.3.1/docs/asr/configuration.md), a [interface pública](https://github.com/NVIDIA/NeMo-Speech.cpp/blob/v0.3.1/include/nemo_speech/asr.h#L61-L222), o [registro C++ do reconhecedor](https://github.com/NVIDIA/NeMo-Speech.cpp/blob/v0.3.1/src/asr/recognizer.h#L122-L147) e as [opções de cada fluxo](https://github.com/NVIDIA/NeMo-Speech.cpp/blob/v0.3.1/src/asr/types.h#L31-L69).

### Ajustes globais

Aplicar na criação do motor. Antes de recriá-lo, identificar todas as instâncias afetadas e informar quais alterações exigem reinício.

| Grupo | Chaves nativas e regras |
| --- | --- |
| `asr.backend` | `gpu` seleciona CPU com −1 ou GPU pelo índice. `threads` controla as threads de CPU. Informar a disponibilidade de CUDA ou Vulkan conforme os binários e o hardware. |
| `asr.streaming` | `rnnt_right_context` usa quadros do codificador. Exibir também o tamanho de bloco correspondente. Esse valor não mede a latência total. |
| `asr.decoder` | `boosting_tree_alpha`, `boosting_max_boost` e `boosting_depth_scaling` controlam o reforço RNNT. |
| `asr.endpointing` | `enable` e `stop_history_eou_ms` definem a detecção de fim da fala e o silêncio padrão. `vad_based` depende da detecção de atividade vocal. |
| `asr.diar` | Usar `preset` compatível ou ajustar `chunk`, `right_context`, `left_context`, `fifo`, `spkcache` e `update_period`. O perfil predefinido substitui os ajustes manuais. |
| `asr.batching` | `enabled`, `max_batch_size`, `max_queue_delay_us`, `max_queue_depth` e `state_arena_slots`. A aplicabilidade de `ingress_cohort_delay_us` depende da coordenação da entrada. `offline_bucket_ms` se aplica à inferência de enunciados completos. |
| `asr.vad` e `asr.postproc` | Classificar os ajustes de detecção de atividade vocal, filtros, normalização e pontuação conforme os recursos auxiliares instalados e o caminho de inferência. |

### Ajustes por instância

Aplicar na abertura do fluxo correspondente. Manter as configurações e o contexto das demais instâncias.

| Função | Chaves nativas e regras |
| --- | --- |
| Idioma | `language_code` conforme o suporte do modelo |
| Vocabulário | `speech_contexts[].phrases` e `speech_contexts[].boost` para expressões e respectivos pesos |
| Fim de fala | `stop_history_eou_ms` positivo substitui o silêncio global naquele fluxo. Valores não positivos herdam o padrão do motor. |
| Tratamento de texto | `enable_automatic_punctuation`, `verbatim_transcripts` e `profanity_filter` conforme os recursos ativos. Distinguir a pontuação nativa do modelo daquela produzida pelo pós-processamento. |

### Critério de cobertura

- Para cada chave, registrar identificador nativo, nome e ajuda em português, finalidade, tipo, unidade, valores válidos, padrões do SDK e do aplicativo, dependências, escopo, momento de aplicação, impacto esperado e teste de efeito.
- Classificar cada opção como editável, fixa pelo produto, condicionada a recurso ou sem efeito neste perfil. Registrar a justificativa das restrições. Uma chave sem classificação representa uma lacuna de cobertura.
- Documentar os casos ignorados pelo SDK. Por exemplo, `max_speaker_count` é aceito e ignorado. A capacidade de até oito vozes do modelo V3 é por fluxo e não determina a quantidade de instâncias. O decodificador greedy devolve uma hipótese mesmo que `max_alternatives` seja maior.
- Testar limites, persistência, restauração de padrões, encaminhamento do valor ao SDK e efeito observado no escopo correto. Repetir a auditoria ao alterar a revisão do motor.

## Primeira prova de integração

Executar dois WAVs de conteúdos distintos em fluxos simultâneos com o processamento em lote desativado. Registrar uma criação do reconhecedor, uma carga de cada modelo e dois fluxos distintos. Medir RAM e, quando aplicável, VRAM com um e dois fluxos.

Usar áudio anotado com troca de voz. Demonstrar palavras temporizadas e identificadores positivos em parciais antes do fim da fala. Medir quantas trocas foram identificadas a tempo da publicação, omitidas ou indicadas incorretamente. Encerrar A durante a fala de B e verificar a continuidade de B, sem mistura de texto, tempos ou locutores.

Registrar o dispositivo, a versão efetiva, os parâmetros, o material de teste e os resultados conforme os [critérios de aceite](ACEITE.md). Separar os resultados de simulação dos obtidos com inferência real.
