# Relatório de testes
| ID | Missão | Função/contrato | Entrada/cenário | Resultado esperado | Resultado obtido | Status |
|---|---|---|---|---|---|---|
| T01 | M01 | musica_criar | dados válidos | ponteiro não nulo e campos corretos | idêntico ao esperado | ok |
| T02 | M01 | musica_criar | título/artista com 299 caracteres | truncado em 79 e terminado em `\0` | `strlen == 79` | ok |
| T03 | M01 | musica_criar | título ou artista `NULL` | `NULL` | `NULL` | ok |
| T04 | M01 | musica_destruir / imprimir | `NULL` | sem efeito, sem falha | sem falha | ok |
| T05 | M02 | lse_criar/tamanho/primeiro/destruir | lista recém-criada | tamanho 0, primeiro `NULL` | idêntico | ok |
| T06 | M03 | lse_inserir_inicio + percurso | 1 e 3 elementos | ordem inversa à inserção (LIFO) | idêntico | ok |
| T07 | M03 | carga genérica | `int` e `t_musica` | percurso correto | idêntico | ok |
| T08 | M03 | lse_inserir_inicio | lista `NULL`; carga `NULL` | 0; 1 e `tamanho == 1` | idêntico | ok |
| T09 | M03 | lse_percorrer | lista `NULL`, callback `NULL`, vazia | nenhuma visita, sem falha | idêntico | ok |
| T10 | M03 | lse_destruir | sem callback (cargas automáticas) | cargas intactas | idêntico | ok |
| T11 | M03 | lse_destruir | com callback, 3 cargas no heap | 3 chamadas, uma por carga | idêntico | ok |
| T12 | M04 | lse_inserir_fim | lista vazia e não vazia | ordem de inserção preservada | idêntico | ok |
| T13 | M04 | lse_buscar | primeiro/meio/último/ausente | carga ou `NULL`; lista inalterada | idêntico | ok |
| T14 | M04 | lse_remover | cabeça, meio, cauda, único | nó religado, `tamanho` correto | idêntico | ok |
| T15 | M04 | lse_remover | chave duplicada; inexistente | só a 1ª ocorrência; `NULL` | idêntico | ok |
| T16 | M04 | lse_remover_inicio | vazia, `NULL`, com elementos | `NULL` / cargas em ordem | idêntico | ok |
| T17 | M04 | remoção + reinserção | esvaziar e reinserir | lista consistente | idêntico | ok |
| T18 | M04 | args. inválidos | lista/callback `NULL` | `0`/`NULL`, sem acesso inválido | idêntico | ok |
| T19 | M04 | lse_destruir após remoções | callback contador | só cargas presentes destruídas | 2 chamadas | ok |

## Casos-limite
- Estrutura vazia: T05, T09, T16.
- Estrutura com um elemento: T06, T14, T16, T17.
- Chave inexistente: T13, T15.
- Falha de alocação: tratada no código (`elem_criar`/`lse_criar` devolvem `NULL`, as inserções devolvem 0 sem alterar a lista). Não há teste automatizado; uma estratégia seria um `malloc` "envolvido" por macro nos testes, a discutir.

## Memória
Compilação: `gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -g -Iinclude -fsanitize=address,undefined`.
Ferramentas: AddressSanitizer e UndefinedBehaviorSanitizer (sem vazamentos nem acessos inválidos nos testes M02/M03/M04, `test_lse` e `test_musica`).
Comandos: `make test_m02 test_m03 test_m04`, `make build/test_musica && ./build/test_musica`.
Problemas corrigidos: ver `docs/diario-de-bordo.md` (M01–M04).
`make test` ainda falha em `test_fila`: esperado, é stub da missão M08 (`test_pilha` passa desde a M06).

## Estado dos testes antes da correção (como entregue)
- `make build/test_musica`: não linkava (`assert` sem `#include <assert.h>`).
- M02, M03, M04: `src/lse.c` não compilava (conflitos de tipo e redefinição).




## M05 — `lse_inserir_ordenado`
| ID | Missão | Função/contrato | Entrada/cenário | Resultado esperado | Resultado obtido | Status |
|---|---|---|---|---|---|---|
| T20 | M05 | inserção em lista vazia, início, meio e fim | inserir 10, 5, 20 e 15 (int), depois 1 e 30 | lista ordenada a cada passo; ao fim `1,5,10,15,20,30`; `tamanho` correto | idêntico ao esperado | ok |
| T21 | M05 | empates estáveis | músicas `a`,`b`,`d` com id 10 e `c` com id 5, inseridas na ordem a, b, c, d | `c, a, b, d` (menor no início; iguais em ordem de chegada) | idêntico ao esperado | ok |
| T22 | M05 | argumentos inválidos | lista `NULL`; comparador `NULL` com lista válida | retorno 0 e lista inalterada (mesmo `tamanho` e mesma ordem) | idêntico ao esperado | ok |
| T23 | M05 | esvaziar e reinserir; convivência com outras operações | remover tudo com `lse_remover_inicio`, reinserir; `lse_remover` por chave e nova inserção ordenada | `inicio` e `tamanho` coerentes; ordem correta | idêntico ao esperado | ok |

Comandos: `make test_m05` e regressão com `make test_m03 test_m04`.
Memória: `gcc -std=c11 -Wall -Wextra -Wpedantic -g -Iinclude -fsanitize=address,undefined missoes/M05/test_m05.c src/lse.c -o /tmp/t && /tmp/t` — sem erros nem vazamentos.
Verificação dos testes por mutação: trocar `<= 0` por `< 0` faz o teste de empates (T21) falhar; remover `tamanho++` faz o `conferir` falhar na primeira inserção.



## M06 — Pilha
| ID | Missão | Função/contrato | Entrada/cenário | Resultado esperado | Resultado obtido | Status |
|---|---|---|---|---|---|---|
| T24 | M06 | LIFO e topo (`test_m06.c`) | topo/desempilhar em vazia; empilhar a,b; topo duas vezes; desempilhar; intercalar | ordem LIFO; topo não remove; `NULL` em vazia | idêntico | ok |
| T25 | M06 | instâncias independentes | duas pilhas, cargas struct | operar em uma não afeta a outra | idêntico | ok |
| T26 | M06 | propriedade das cargas | 3 cargas no heap; desempilhar 1 e liberar; destruir com callback; destruir pilha vazia | callback chamado 2 vezes; 0 vezes em pilha vazia | `liberadas == 2` | ok |
| T27 | M06 | entradas inválidas | pilha `NULL` em empilhar/topo/desempilhar/destruir | 0 / `NULL` / sem efeito | idêntico | ok |
| T28 | M06 | `tests/test_pilha.c` (kit) | a,b empilhados e desempilhados | LIFO e `NULL` ao esvaziar | `test_pilha: OK` | ok |
| T29 | M06 | **teste próprio**: atividade 1 | A,B,C; topo; desempilhar; D | saída restante D,B,A | idêntico | ok |
| T30 | M06 | **teste próprio**: intercalação | 1000 empilhadas, desempilhando 2 a cada 3 | itens restantes saem em ordem decrescente; vazia ao fim | idêntico | ok |
| T31 | M06 | **teste próprio**: destruir após intercalar | 5 cargas, 2 desempilhadas e liberadas, destruir com callback | callback chamado 3 vezes | `liberadas == 3` | ok |

## M07 — Player
| ID | Missão | Função/contrato | Entrada/cenário | Resultado esperado | Resultado obtido | Status |
|---|---|---|---|---|---|---|
| T32 | M07 | navegação e ramificação (`test_m07.c`) | A,B,C; anterior ×3; avançar ×3; reproduzir B (mesma); reproduzir D | estados da tabela do enunciado; 0 nos limites | idêntico | ok |
| T33 | M07 | instâncias independentes | dois players compartilhando músicas | destruir um não afeta o outro | idêntico | ok |
| T34 | M07 | entradas inválidas | player/música `NULL`; destruir `NULL`; criar e destruir sem uso | 0 / `NULL` / sem efeito; estado preservado | idêntico | ok |
| T35 | M07 | **próprio**: mesma música em posições diferentes | A,B,A,B e voltar 3 vezes | A, B, A; depois 0 | idêntico | ok |
| T36 | M07 | **próprio**: mesma música preserva avanço | voltar uma vez, reproduzir a atual, avançar | avanço intacto | idêntico | ok |
| T37 | M07 | **próprio**: ramificação | A,B,C; voltar 2; reproduzir D | avanço descartado (`avançar` → 0); voltar chega a A e avançar a D | idêntico | ok |
| T38 | M07 | **próprio**: músicas no heap | 4 músicas via `musica_criar`; navegar; destruir o player | músicas intactas; liberadas só pelo dono (ASan) | idêntico | ok |
| T39 | M07 | **próprio**: sequência longa | 500 músicas; voltar até o início e avançar até o fim | cada passo na ordem correta; 0 nos limites | idêntico | ok |
| T40 | M07 | **falha de alocação**: `player_criar` | `malloc` falha na 1ª…5ª chamada | `NULL` e nenhum vazamento | idêntico | ok |
| T41 | M07 | **falha de alocação**: `reproduzir` | `malloc` falha ao empilhar a atual | 0; atual, histórico e avanço intactos | idêntico | ok |
| T42 | M07 | **falha de alocação**: `reproduzir` com avanço | idem, com avanço não vazio | 0; o avanço **não** foi perdido | idêntico | ok |
| T43 | M07 | **falha de alocação**: `anterior`/`avançar` | `malloc` falha ao empilhar no destino | 0; nada removido da origem; operação funciona na tentativa seguinte | idêntico | ok |

Comandos: `make test_m06`, `make test_m07`, `make test_missoes` (M02–M07) e `make test_proprios` (T29–T31, T35–T43).
Memória: todos compilados com `-std=c11 -Wall -Wextra -Wpedantic -Werror -g -Iinclude -fsanitize=address,undefined`; sem erros nem vazamentos (LeakSanitizer ativo junto ao AddressSanitizer). Os testes de falha (T40–T43) usam `-Wl,--wrap=malloc` (GNU ld, Linux), que roteia `malloc` por `__wrap_malloc` e permite falhar na N-ésima chamada.

Verificação por mutação (cada mutação aplicada no código e depois desfeita):
| Mutação | Detectada por |
|---|---|
| `transferir`: desempilhar a origem **antes** de empilhar no destino | só T43 (os testes do kit passam) |
| `reproduzir`: esvaziar o avanço **antes** de empilhar no histórico | só T42 (os testes do kit passam) |
| `reproduzir`: tratar a mesma música como nova (sempre empilhar) | T32 e T36 |
| `pilha_criar` sem `free(pilha)` na falha parcial | T40 (LeakSanitizer) |
| `pilha_destruir` sem `free(pilha)` | T24–T27 (LeakSanitizer) |

Observação: os testes fornecidos não simulam falha de alocação; por isso as duas primeiras mutações só são pegas pelos testes próprios T42 e T43.
Estado de `make test`: só `test_fila` falha (stub da M08).

## M08 — Fila e ponteiro `fim`
| ID | Missão | Função/contrato | Entrada/cenário | Resultado esperado | Resultado obtido | Status |
|---|---|---|---|---|---|---|
| T44 | M08 | FIFO e frente (`test_m08.c`) | frente/desenfileirar em vazia; enfileirar a,b; frente duas vezes; desenfileirar; enfileirar c; esvaziar; reutilizar | ordem de entrada = ordem de saída; frente não remove; `NULL` em vazia | idêntico | ok |
| T45 | M08 | instâncias independentes | duas filas (f e g) | operar em uma não afeta a outra | idêntico | ok |
| T46 | M08 | entradas inválidas | fila `NULL` em enfileirar/frente/desenfileirar/destruir | 0 / `NULL` / `NULL` / sem efeito | idêntico | ok |
| T47 | M08 | propriedade das cargas | 2 cargas no heap; desenfileirar 1 e liberar; destruir com callback | callback chamado 1 vez | `liberadas == 1` | ok |
| T48 | M08 | LSE mista (`test_m08.c`) | `inserir_inicio`, `inserir_fim`, `remover`, `inserir_ordenado` (com empate) e `remover_inicio` até esvaziar; reinserir | ordem e `tamanho` corretos; lista reutilizável | idêntico | ok |
| T49 | M08 | `tests/test_fila.c` (kit) | a,b enfileirados e desenfileirados | FIFO e `NULL` ao esvaziar | `test_fila: OK` | ok |
| T50 | M08 | **próprio**: invariantes do `fim` | vazia→1 nó; remover o único; inserir início em vazia; remover o último; remover o primeiro; ordenado em vazia, no final e em empate | invariantes (vazia, 1 nó, `fim->prox == NULL`, contagem) valem após cada passo | idêntico | ok |
| T51 | M08 | **próprio**: sequência aleatória | 200 listas × 500 operações (`inserir_inicio/fim/ordenado`, `remover_inicio`, `remover`), `srand(7)` | invariantes valem após **cada** operação | idêntico | ok |

Comandos: `make test_m08`, `make test_missoes` (M02–M08), `make test` e `make test_proprios` (T29–T31, T35–T43, T50–T51).
Memória: compilados com `-std=c11 -Wall -Wextra -Wpedantic -g -Iinclude -fsanitize=address,undefined`; sem avisos, erros nem vazamentos (LeakSanitizer ativo junto ao AddressSanitizer).

Antes e depois da otimização (item 3 do enunciado):
| Etapa | `make test_m08` | Observação |
|---|---|---|
| A — fila sobre a LSE sem `fim` | aprovado | `lse_inserir_fim` percorre n nós: enfileirar O(n) |
| B — LSE com `fim` | aprovado, e M02–M07 sem regressão | enfileirar O(1) (justificativa por inspeção em `arquitetura.md`) |
Testes funcionais não medem complexidade; a prova de que não há percurso é a leitura de `lse_inserir_fim`.

Verificação por mutação (cada mutação aplicada em `lse.c` e depois desfeita; todas compilam):
| Mutação | Detectada por |
|---|---|
| `lse_remover_inicio`: não zerar `fim` ao remover o único nó | `test_m08` (`fifo`) e T50/T51 |
| `lse_remover`: não recuar `fim` ao remover o último | `test_m08` (`lista_mista`) e T50/T51 |
| `lse_inserir_ordenado`: não atualizar `fim` ao inserir no final | `test_m08` (`lista_mista`) e T50/T51 |
| `lse_inserir_inicio`: não definir `fim` na lista vazia | `test_m08` (`lista_mista`) e T50/T51 |

Observações: a falha de alocação da fila não é simulada (a fila só repassa o retorno 0 da LSE, que não altera ponteiros antes de alocar o nó). `fila_criar` com falha parcial (lista não alocada) também não tem teste automático.
Estado de `make test`: todos os testes passam (`test_musica`, `test_lse`, `test_pilha`, `test_fila`).

## M09 — Integração da fila ao player
| ID | Missão | Função/contrato | Entrada/cenário | Resultado esperado | Resultado obtido | Status |
|---|---|---|---|---|---|---|
| T52 | M09 | simulação do enunciado (`test_m09.c`) | reproduzir A; enfileirar B, C; próximo; anterior; próximo; avançar | estados da tabela do enunciado após cada passo; o último `avançar` retorna 0 sem alterar nada | idêntico | ok |
| T53 | M09 | `player_enfileirar` | referência válida; duplicata; `p` `NULL`; `m` `NULL` | 1 / 1 (duplicata aceita) / 0 / 0; atual e pilhas inalteradas | idêntico | ok |
| T54 | M09 | `player_proxima` | fila vazia; fila com B, C; `p` `NULL` | `NULL` / B (sem retirar, duas consultas seguidas) / `NULL` | idêntico | ok |
| T55 | M09 | `player_proximo` com fila vazia ou `NULL` | fila vazia; `p` `NULL` | 0; atual, histórico, avanço e fila inalterados | idêntico | ok |
| T56 | M09 | primeira reprodução pela fila | player novo; enfileirar A; próximo | atual = A; histórico vazio (não empilha `NULL`); fila vazia | idêntico | ok |
| T57 | M09 | frente igual à atual | atual A, avanço não vazio; enfileirar A; próximo | 1; consome 1 entrada; histórico e avanço intactos | idêntico | ok |
| T58 | M09 | frente diferente invalida o avanço | A, B; anterior (avanço = B); enfileirar C; próximo | atual C; histórico A; avanço vazio (`avançar` → 0) | idêntico | ok |
| T59 | M09 | navegação e seleção não consomem a fila | fila B, C; `anterior`, `avançar`, `reproduzir(D)` | fila continua B, C (frente B) | idêntico | ok |
| T60 | M09 | entradas inválidas e destruição | `player_destruir(NULL)`; criar e destruir com a fila cheia | sem efeito; sem falha | idêntico | ok |
| T61 | M09 | **próprio**: duplicatas na fila | enfileirar B, B, C; próximo ×3 | B (entra no histórico), B (mesma: só consome), C; fila vazia ao fim | idêntico | ok |
| T62 | M09 | **próprio**: músicas no heap | músicas via `musica_criar`, enfileiradas e reproduzidas; destruir o player | músicas intactas e liberadas só pela biblioteca (ASan) | idêntico | ok |
| T63 | M09 | **próprio**: sequência longa | 500 músicas enfileiradas; próximo ×500; anterior até o início | ordem FIFO; histórico com 499 entradas; 0 nos limites | idêntico | ok |
| T64 | M09 | **falha de alocação**: `player_criar` | `malloc` falha em cada chamada de `player_criar` (incluindo as da fila) | `NULL` e nenhum vazamento | idêntico | ok |
| T65 | M09 | **falha de alocação**: `player_enfileirar` | `malloc` falha ao criar o nó da fila | 0; fila, atual e pilhas intactas | idêntico | ok |
| T66 | M09 | **falha de alocação**: `player_proximo` | `malloc` falha ao empilhar a atual no histórico, com avanço não vazio | 0; a fila **não** perde a frente; atual, histórico e avanço intactos; funciona na tentativa seguinte | idêntico | ok |

Comandos: `make test_m09`, `make test_missoes` (M02–M09), `make test` e `make test_proprios` (T29–T31, T35–T43, T50–T51, T61–T66).
Memória: compilados com `-std=c11 -Wall -Wextra -Wpedantic -Werror -g -Iinclude -fsanitize=address,undefined`; sem avisos, erros nem vazamentos (LeakSanitizer ativo junto ao AddressSanitizer). Os testes de falha (T64–T66) reutilizam o `-Wl,--wrap=malloc` da M07.

Verificação por mutação (cada mutação aplicada em `player.c` e depois desfeita):
| Mutação | Detectada por |
|---|---|
| `player_proximo`: desenfileirar **antes** de reproduzir | só T66 (os testes do kit passam) |
| `player_proximo`: não consumir a fila quando a frente é a atual | T57 e T61 |
| `player_proximo`: empilhar no histórico mesmo quando a frente é a atual | T57 e T61 |
| `player_anterior`/`avançar` consumindo a fila | T52 e T59 |
| `player_criar` sem destruir as pilhas quando `fila_criar` falha | T64 (LeakSanitizer) |
| `player_destruir` sem `fila_destruir` | T60 e T62 (LeakSanitizer) |

Observações: os testes fornecidos não simulam falha de alocação; a preservação do estado em `player_proximo` vem da ordem consultar → reproduzir → retirar (o único passo que aloca é empilhar no histórico, antes de qualquer alteração; desenfileirar de fila não vazia não aloca). A exclusão de músicas referenciadas pela fila/pilhas continua fora do escopo (biblioteca é a dona; tratar quando houver exclusão).
Estado de `make test`: todos os testes passam (`test_musica`, `test_lse`, `test_pilha`, `test_fila`).

## M10 — Persistência
| ID | Missão | Função/contrato | Entrada/cenário | Resultado esperado | Resultado obtido | Status |
|---|---|---|---|---|---|---|
| T67 | M10 | salvar e carregar (`test_m10.c`) | lista vazia; 3 músicas com uma duplicata | arquivo no formato; ordem, campos e duplicata preservados | idêntico | ok |
| T68 | M10 | quebras de linha | CRLF, LF e última linha sem quebra | 3 músicas carregadas | idêntico | ok |
| T69 | M10 | arquivos inválidos | duração negativa, número inválido ou fora do intervalo, campo vazio, extra ou ausente, linha vazia, erro na 2ª linha | `NULL` | `NULL` | ok |
| T70 | M10 | linha longa e NUL | título com 300 bytes; NUL no título | `NULL` | `NULL` | ok |
| T71 | M10 | salvar registro inválido | título com `;` sobre arquivo existente | 0; arquivo preservado | idêntico | ok |
| T72 | M10 | argumentos e arquivo inexistente | `NULL`; arquivo removido | 0 / `NULL` | idêntico | ok |
| T73 | M10 | **próprio**: valores extremos | `INT_MIN`, `INT_MAX`, textos com 79 bytes | ida e volta sem alteração | idêntico | ok |
| T74 | M10 | **próprio**: limites | caminho vazio; título com 80 bytes | 0 / `NULL` | idêntico | ok |
| T75 | M10 | **próprio**: NUL após registro completo | `1;A;B;1` seguido de NUL e mais texto | `NULL` | `NULL` | ok |
| T76 | M10 | **próprio**: erro de escrita | salvar em `/dev/full` (Linux) | 0 | 0 | ok |
| T77 | M10 | **próprio**: falha de alocação na carga | `malloc` falha na 1ª…5ª chamada | `NULL` e nenhum vazamento | idêntico | ok |
| T78 | M10 | **próprio**: duas execuções (`demo_m10`) | `salvar` e depois `carregar` | 2 músicas, na ordem salva | idêntico | ok |

Comandos: `make test_m10`, `make test_missoes` (M02–M10) e `make test`. Teste próprio (T73–T77) e demonstração (T78):
```bash
mkdir -p build
gcc -std=c11 -Wall -Wextra -Wpedantic -g -Iinclude -fsanitize=address,undefined tests/test_persistencia_proprio.c src/persistencia.c src/lse.c src/musica.c -Wl,--wrap=malloc -o build/test_persistencia_proprio && ./build/test_persistencia_proprio
gcc -std=c11 -Wall -Wextra -Wpedantic -g -Iinclude -fsanitize=address,undefined tests/demo_m10.c src/persistencia.c src/player.c src/fila.c src/pilha.c src/lse.c src/musica.c -o build/demo_m10
./build/demo_m10 salvar biblioteca.txt
./build/demo_m10 carregar biblioteca.txt
```
Memória: teste próprio e demonstração compilados com `-std=c11 -Wall -Wextra -Wpedantic -g -Iinclude -fsanitize=address,undefined`; `test_m10` também executado com `-Werror` e os sanitizers. Sem erros nem vazamentos. A falha de alocação usa `-Wl,--wrap=malloc` (GNU ld, Linux).

Verificação por mutação (cada mutação aplicada em uma cópia de `persistencia.c`):
| Mutação | Detectada por |
|---|---|
| não destruir a música quando a inserção falha | T77 |
| ignorar o retorno de `fclose` ao salvar | T76 |
| não destruir a lista parcial | `test_m10` e teste próprio |
| abrir o arquivo sem validar os registros antes | T71 |
| deixar de rejeitar NUL | só T75 (o teste do kit passa) |


## M11 — Integração e testes finais
Ambiente: Ubuntu 24.04, gcc 13.3.0, `-std=c11 -Wall -Wextra -Wpedantic -g -Iinclude`. Commit: ______ (preencher depois do commit).

| Caso/comando | Esperado | Obtido | Status | Evidência |
|---|---|---|---|---|
| `make` | compila a aplicação ligando todos os módulos | compilou sem avisos | ok | `build/miniplayer` |
| `make test` | aprovação | `test_musica`, `test_lse`, `test_pilha`, `test_fila`: OK | ok | saída do make |
| `make test_missoes` | aprovação M02–M11 | todas aprovadas | ok | "M11: integracao aprovada" |
| `make test_m11` | aprovação | "M11: integracao aprovada" | ok | saída do make |
| `make test_m11_san` | sem diagnósticos | sem erros nem vazamentos | ok | ASan + UBSan + LeakSanitizer |
| `make test_missoes` com ASan/UBSan | sem diagnósticos | M02–M11 sem erros | ok | `CFLAGS="-fsanitize=address,undefined"` |
| duas execuções | biblioteca recuperada | 2 músicas salvas na 1ª execução aparecem na listagem da 2ª | ok | T88 |
| arquivo inválido | sessão preservada | atual, fila e histórico intactos | ok | T85 |
| teste próprio | definir | `make test_m11_proprio` → "test_m11_proprio: OK" | ok | T79–T90 |

| ID | Missão | Função/contrato | Entrada/cenário | Resultado esperado | Resultado obtido | Status |
|---|---|---|---|---|---|---|
| T79 | M11 | integração por API (`test_m11.c`) | A, B, C: reproduzir A; enfileirar B, C; próximo; anterior; avançar; ...; salvar, destruir, carregar, criar player vazio | cenário do enunciado, campos e ordem conferidos | idêntico | ok |
| T80 | M11 | **próprio**: estruturas vazias | listar, atual, próxima, próximo, anterior, avançar com tudo vazio | mensagens de vazio; nada falha | idêntico | ok |
| T81 | M11 | **próprio**: entradas inválidas | opção 99, texto, número fora do int, linha vazia, posição inexistente | "Opção inválida" / "Posição inexistente"; volta ao menu | idêntico | ok |
| T82 | M11 | **próprio**: fim da entrada | entrada acaba sem a opção 0 | sai normalmente e salva (arquivo vazio válido) | idêntico | ok |
| T83 | M11 | **próprio**: cadastro | ID repetido, `;` no título, duração negativa, título vazio, ID inválido; ID negativo e duração 0 | só os dois últimos são aceitos | idêntico | ok |
| T84 | M11 | **próprio**: cenário do enunciado pelo menu | tocar A; enfileirar B, C; próximo; anterior; próxima; avançar; anterior; próximo; avançar | mesmo resultado do T79; último avançar falha; fila vazia | idêntico | ok |
| T85 | M11 | **próprio**: carga inválida preserva a sessão | tocando, histórico e fila preenchidos; carregar arquivo com linha quebrada e arquivo inexistente | "A sessão atual foi mantida"; atual, fila e histórico intactos | idêntico | ok |
| T86 | M11 | **próprio**: carga válida reinicia o player | carregar com música tocando e fila cheia | atual, fila e histórico vazios | idêntico | ok |
| T87 | M11 | **próprio**: IDs duplicados vindos do arquivo | arquivo com dois registros de ID 5 | busca avisa "há 2 músicas"; posição 2 distingue | idêntico | ok |
| T88 | M11 | **próprio**: duas execuções | 1ª: cadastrar 2 músicas e sair; 2ª: listar | as 2 músicas, na ordem | idêntico | ok |
| T89 | M11 | **próprio**: arquivo inválido ao iniciar | arquivo existente e inválido; cadastrar e sair | "NÃO será sobrescrito"; conteúdo original intacto; salvar em outro nome funciona | idêntico | ok |
| T90 | M11 | **próprio**: erro ao salvar na saída | arquivo da sessão em diretório inexistente | retorno 1 e mensagem de erro; encerra normalmente | idêntico | ok |
| T91 | M11 | **próprio**: argumentos inválidos | `NULL` em entrada, saída e caminho; caminho vazio | retorno 1 | idêntico | ok |

Cenário manual com o programa real (`./build/miniplayer biblioteca.txt`), em duas execuções: na primeira, cadastrar *Aquarela* e *Asa Branca* e sair (0); o arquivo ficou com `1;Aquarela;Toquinho;240` e `2;Asa Branca;Luiz Gonzaga;180`. Na segunda, o programa informou "2 música(s) carregada(s)", listou as duas, tocou a de posição 2, enfileirou a 1 e consumiu a fila. Também rodou com AddressSanitizer sem erros.

Comandos: `make test`, `make test_missoes`, `make test_m11`, `make test_m11_san`, `make test_m11_proprio`.
Memória: `test_m11_proprio` e `test_m11_san` com `-fsanitize=address,undefined` e LeakSanitizer ativo; as missões M02–M11 também foram recompiladas com os sanitizadores. Sem erros nem vazamentos. Asserts ativos (sem `NDEBUG`). Os sanitizadores não provam ausência de todos os defeitos.

Verificação por mutação (cada alteração aplicada em uma cópia de `miniplayer.c`):
| Mutação | Detectada por |
|---|---|
| não bloquear a sobrescrita do arquivo inválido ao iniciar | T89 |
| aceitar ID duplicado no cadastro | T83 |
| carregar reaproveitando o player antigo | T85/T86 |
| remover o aviso de ID duplicado na busca | T87 |
| não propagar o erro de gravação ao sair | T90 |
| descartar o player antes de validar a carga | T85 |

### Defeitos e correções
- O alvo `build/miniplayer` do Makefile não ligava os módulos necessários: corrigido (`APP_SRC`).
- Ao tratar `/dev/full` como arquivo da sessão, a aplicação o via como inválido: o teste de erro de gravação passou a usar um diretório inexistente.
- Não foram encontrados defeitos nos módulos M01–M10 durante a integração; nenhum teste anterior foi alterado.

### Revisão de estilo (11/12)
Removidos `<limits.h>`, `<errno.h>`, `strtol`, `switch` e `break` de `src/` e `tests/`. `test_persistencia_proprio` ganhou as fronteiras do intervalo de `int` escritas à mão no arquivo (`2147483647`, `-2147483648`, `+7`, `-0` aceitos; `2147483648`, `-2147483649`, 11 dígitos e `-` sozinho rejeitados). Resultado: `make test_missoes`, `make test_m11_san` e `make test_proprios` continuam passando.

### Limitações e pendências
- Os arquivos `tests/test_pilha_intercalacao.c`, `tests/test_player_proprio.c`, `tests/test_player_falhas.c` e `tests/test_lse_fim.c` não estavam no repositório. Em 10/12 eles foram **reescritos** a partir das descrições deste relatório (T29–T31, T35–T43, T50–T51 e T61–T66) e podem diferir dos originais. Com eles, `make test_proprios` passa (também os próprios da M10 e da M11), e seis defeitos plantados em `player.c` e `lse.c` foram detectados. Os resultados "ok" antigos dessas linhas vêm dos originais, que não foram reexecutados. As regras do Makefile do `player` estavam sem `fila.c` desde a M09 e foram corrigidas.
- Os testes da M10 e da M11 foram executados em Linux (nuvem); o teste de falha de alocação da M10 e o de erro de gravação usam recursos do Linux (`--wrap=malloc`, `fmemopen`, `/dev/full`).
- Sem exclusão de músicas. O menu não testa falha de alocação (o `player` já tem testes próprios para isso).
- Contexto estático nos percursos: não reentrante.
- `tests/test_miniplayer.c` (kit) continua sendo um aviso, fora do Makefile.

### Roteiro de demonstração M12
1. `make` e `./build/miniplayer biblioteca.txt` (arquivo ainda inexistente: sessão vazia).
2. Opção 1: cadastrar A, B, C; opção 2: listar (posições 1 a 3).
3. Opção 4 (posição 1) para tocar A; opção 6 (posições 2 e 3) para enfileirar B e C; opção 7 mostra B.
4. Opção 8 (B), 9 (A), 7 (continua C), 10 (B), 9 (A), 8 (C), 10 (falha), 8 (fila vazia).
5. Opção 0: salva e encerra. Mostrar `cat biblioteca.txt`.
6. Rodar de novo: "3 música(s) carregada(s)"; opção 2 lista na mesma ordem; opção 5 mostra "nenhuma" (player vazio).
7. Criar um arquivo inválido (`echo "lixo" > ruim.txt`), opção 12 com `ruim.txt`: "A sessão atual foi mantida"; conferir com a opção 5.
8. Mostrar `make test_missoes` e `make test_m11_san`.
