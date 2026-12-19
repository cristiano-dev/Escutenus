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
| `asr.backend` | `gpu` seleciona CPU com −1 ou GPU pelo índice. `threads` controla as threads de CPU. O adaptador lista as placas dedicadas e integradas na ordem do SDK em `motor.gpus` e confere `motor.gpu` com o dispositivo aberto pelo reconhecedor. A interface identifica CUDA e Vulkan pelo registro da placa no GGML. |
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

## Inventário da integração 0.3.1

Revisão `abb0523d8c9cd47737ebf0f6cbe389e5537ff0f8`. O [catálogo dos controles](../src/configuracao/catalogo.h) reúne chave, nome, função, faixa do produto, unidade, tipo numérico e padrões. As faixas da janela são limites do aplicativo. O [adaptador](../src/motor/nemo/adaptador.cpp) recebe as chaves pelo último componente, exceto `postproc_depth` para a segunda fila homônima. A chave `enabled` é de lote e `enable` de fim de fala. As opções de fluxo ficam em `ia`. O teste `motor.parametros` consulta a configuração do Recognizer, a geometria resolvida e as opções de cada RecognitionStream. Também passa silêncio de 16 e 48 kHz. Essa verificação demonstra encaminhamento e isolamento. Falta medir o efeito individual na qualidade para todas as combinações.

| Controles adicionais | Tipo e valores | Padrão SDK / estação | Escopo, aplicação e impacto |
| --- | --- | --- | --- |
| `asr.endpointing.enable` | booleano | falso / verdadeiro | Recarga global. Detecta silêncio entre falas para fechar trechos e limitar hipóteses |
| `asr.batching.enabled` | booleano | falso / falso | Recarga global. Pode aumentar a espera. Limites de lote só se aplicam ligado |
| `asr.diar.preset` | vazio, v3-streaming, v3-offline | vazio / manual | Recarga global. Perfil substitui a geometria. O perfil offline amplia a janela e atrasa as vozes |
| `language_code` | item de supported_languages(), incluindo auto | vazio / auto | Abertura de fluxo. A detecção automática ou o idioma fixo orientam o reconhecimento, inclusive a pontuação. O idioma salvo tem precedência |
| `speech_contexts[].phrases` | lista de textos | vazia / vazia | Abertura de fluxo. Uma expressão por linha com reforço comum. Pode favorecer falsos positivos |

Os [contextos treinados do modelo](https://huggingface.co/nvidia/nemotron-3.5-asr-streaming-0.6b) são 0, 1, 3, 6 e 13. A opção −1 herda o máximo. Na voz, −1 interno significa usar o padrão V3 para aquele campo. Os padrões resolvidos são bloco 13, contextos 0 e 1, FIFO 80, cache 264 e atualização 40. A janela expressa os valores diretamente. O SDK confere o orçamento de memória de vozes e a extensão posicional.

Na estação, `opcoesMotor` preenche os campos ausentes pelo catálogo. O [ensaio em CPU](VALIDACAO.md#capacidade) motivou o perfil manual inicial de quatro threads, contexto RNNT 3, bloco de voz 26, FIFO 32, cache 128 e lote desligado. O tempo até a primeira voz positiva subiu de 1.280 para 2.240 ms de áudio no par sintético. O perfil `v3-streaming` usa a geometria de voz do SDK. O contexto RNNT é ajustado separadamente.

| Grupo da referência e estruturas C++ | Classificação no caminho de streaming RNNT |
| --- | --- |
| `asr.enabled`, `model.path`, `model.name`, `diar.model_path`, `log_status` | Fixos. Um reconhecedor, identidade e caminhos do manifesto, estado apresentado em português |
| `streaming.chunk_size`, `ctc_left_padding`, `ctc_right_padding` | Só CTC com janela. O RNNT deriva a duração do contexto |
| `decoder.kind`, `lm_path`, `lexicon_path`, `tokenizer_path`, `beam_size`, `beam_size_token`, `beam_threshold`, `lm_weight`, `word_insertion_score`, `max_boost` | Greedy fixo. Os demais são opções CTC/Flashlight. O tokenizador RNNT está nos pesos |
| `batching.ingress_cohort_delay_us`, `offline_bucket_ms` | Inativos. O cliente local não usa coordenação de ingresso e sempre alimenta o fluxo por blocos |
| `vad.model_path`, `endpointing.vad_based`, `vad.masker.{mask_enable,onset,offset,pad_ms,pad_onset_ms,pad_offset_ms,min_duration_off_ms,stddev_floor,mask_value}` | Condicionados ao modelo VAD ausente. O fim de fala usa tempos de tokens |
| `postproc.{profanity_list_path,itn_model_dir,pnc_model_path}`, `profanity_filter`, `verbatim_transcripts` | Recursos auxiliares ausentes |
| `enable_automatic_punctuation` | Booleano fixo por fluxo. SDK desligado, Escutenus ligado. Preserva a capitalização e a pontuação nativas do texto final, sem modelo PnC adicional |
| `enable_word_time_offsets`, `enable_speaker_diarization`, `set_interim_words` | Fixos e ligados em todos os fluxos. `max_speaker_count` é ignorado, `max_alternatives` é um. Cancelamento controlado pelo proprietário do fluxo |
| `salm.*`, `speechlm.*`, callbacks de tradução, instruções, temperatura, amostragem, texto em tokens e caminhos de rascunhos | Fora do modelo RNNT selecionado. Não oferecer à operação |

Na [finalização do SDK](https://github.com/NVIDIA/NeMo-Speech.cpp/blob/abb0523d8c9cd47737ebf0f6cbe389e5537ff0f8/src/asr/postproc/pipeline.cpp#L301-L308), desligar `enable_automatic_punctuation` remove a formatação de `transcript`. A opção preserva os sinais que o modelo já emitiu. As legendas usam as [palavras temporizadas do RNNT](https://github.com/NVIDIA/NeMo-Speech.cpp/blob/abb0523d8c9cd47737ebf0f6cbe389e5537ff0f8/src/asr/decoders/rnnt_greedy_decoder.cpp#L149-L204). O campo `late_punctuation` completa a fala anterior antes da próxima palavra. O [ensaio de pontuação](VALIDACAO.md#pontuacao) separa a preservação do texto final do efeito do idioma na inferência.

Consulte o [registro do reconhecedor](https://github.com/NVIDIA/NeMo-Speech.cpp/blob/v0.3.1/src/asr/recognizer.h), a [configuração ASR](https://github.com/NVIDIA/NeMo-Speech.cpp/blob/v0.3.1/docs/asr/configuration.md) e os [parâmetros de lote](https://github.com/NVIDIA/NeMo-Speech.cpp/blob/v0.3.1/docs/development/asr-batching.md) para repetir a auditoria.
