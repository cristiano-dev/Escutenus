# Registro de validação

**Última execução em 13/12/2026.** A verificação local do manifesto passou nos dois perfis. O primeiro critério funcional em aberto é o [cenário A](ACEITE.md#cenario-a).

## Evidências da base

| Item | Resultado |
| --- | --- |
| Ambiente | Linux x86_64, GNU C++ 15.2.0, CMake 4.2.3, Ninja 1.13.2 |
| `dev` | Configuração concluída. CTest aprovou `base.manifesto` (1/1) |
| `release` | Configuração concluída. CTest aprovou `base.manifesto` (1/1) |
| Testes negativos manuais | Sete cópias temporárias do manifesto foram rejeitadas, cada uma com uma alteração isolada |

Reprodução pelos [comandos de compilação](COMPILACAO.md). As alterações negativas foram versão diferente do SDK, revisão truncada, identificador ASR incorreto, hash com caractere inválido, URL divergente, nome de arquivo incompatível com Q8_0 e tamanho zero.

**Alcance da evidência.** Os testes conferem a estrutura e a coerência dos metadados. A base ainda não produz binários do aplicativo. A integridade dos downloads, a compilação nativa, a inferência e a comunicação com equipamentos dependem de ensaios próprios.

## Prontidão por requisito

| Critério | Estado | Evidência necessária |
| --- | --- | --- |
| [A · Motor](ACEITE.md#cenario-a) | Pendente | Dois fluxos reais, uma carga dos pesos, parciais com voz, memória e continuidade de B |
| [B · Sessões e WAV](ACEITE.md#cenario-b) | Pendente | Relógios, busca, pausa, cancelamento e isolamento das gerações |
| [C · Voz e texto](ACEITE.md#cenario-c) | Pendente | Regra de publicação simulada e medições com áudio anotado |
| [Interface e ajustes](ACEITE.md#interface-e-ajustes) | Pendente | Testes da janela e cobertura do catálogo do SDK |
| [D · Entrada](ACEITE.md#cenario-d) | Pendente | Multicanal simulado, captura do sistema e DeckLink discriminados |
| [E · Legendas e saída](ACEITE.md#cenario-e) | Pendente | Grade decodificada e transporte simulado |
| [E · Bancada](ACEITE.md#cenario-e) | Pendente | Recepção física no equipamento e serviços testados |
| [F · Continuidade](ACEITE.md#cenario-f) | Pendente | Carga sustentada, recuperação, latências e perdas por fluxo |
| [G · Distribuição](ACEITE.md#cenario-g) | Pendente | Instalação offline verificada por plataforma e variante |

## Como registrar uma execução

Acrescente uma entrada datada para cada ensaio. Atualize a linha correspondente com o resultado e o link para a evidência. Conserve os resultados anteriores quando o ambiente ou a revisão mudarem.

- Identifique cenário, tipo de teste, revisão do código e versão efetiva do motor.
- Registre sistema, processador, RAM, acelerador, VRAM, driver, quantidade de fluxos e ajustes relevantes.
- Informe comandos, identificação dos dados de teste, duração e comportamento esperado.
- Registre o observado, métricas por fluxo, divergências e limitações. Exclua do relatório mídia, falas e credenciais.
- Classifique o resultado como **aprovado**, **reprovado** ou **pendente**. Para ensaios parciais, identifique exatamente os casos executados e aqueles que ficaram de fora.
