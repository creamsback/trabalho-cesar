# Contratos dos TADs
Para **cada função**, preencher:
- Nome e assinatura:
- Pré-condições:
- Pós-condições:
- Valor de retorno em sucesso/falha:
- Quem aloca/libera a memória:
- Invariantes preservadas:
- Testes associados:

## Invariantes da LSE
- `tamanho >= 0`.
- `tamanho == 0` se e somente se `inicio == NULL`.
- Há exatamente `tamanho` nós alcançáveis a partir de `inicio`.
- O último nó aponta para `NULL` e não há ciclos.

-----------

## M01 — TAD Música (`musica.h` / `musica.c`)
### `t_musica *musica_criar(int id, const char *titulo, const char *artista, int duracao)`
- Pré-condições: nenhuma sobre `id`/`duracao`; `titulo` e `artista` devem ser strings terminadas em `'\0'`.
- Pós-condições: campos preenchidos; textos **copiados** (a música não referencia as strings do chamador), truncados em 79 caracteres e sempre terminados em `'\0'`.
- Retorno: ponteiro novo; `NULL` se `titulo`/`artista` forem `NULL` ou faltar memória.
- Memória: aloca com `malloc`; **o chamador é dono** e deve chamar `musica_destruir`.
- Testes: `tests/test_musica.c` (T01–T04).
### `void musica_destruir(void *carga)`
- Pré: `carga` veio de `musica_criar` ou é `NULL`. Pós: memória liberada. `NULL` é aceito (nada acontece), pois a carga `NULL` é permitida desde a M03 e esta função é usada como callback de `lse_destruir`.
### `void musica_imprimir(void *carga)`
- Imprime id, título, artista e duração em `stdout`; não faz nada se `carga == NULL`. Não altera nem libera a música.

## M02 — Lista vazia (`lse_criar`, `lse_tamanho`, `lse_primeiro`, `lse_destruir`)
- `lse_criar()`: devolve lista vazia (`inicio == NULL`, `tamanho == 0`) ou `NULL` se `malloc` falhar. Memória: aloca só a estrutura `t_lse`.
- `lse_tamanho(lista)`: 0 em lista vazia. **Decisão:** `lista == NULL` devolve 0 (consistente com `lse_primeiro(NULL) == NULL`; não aborta).
- `lse_primeiro(lista)`: `NULL` se a lista for `NULL` ou vazia.
- `lse_destruir(lista, destruir_carga)`: em lista vazia só libera a estrutura; `lista == NULL` não faz nada.
- Invariantes: as da seção "Invariantes da LSE" acima; `t_elem` e `struct lse` continuam privados a `lse.c`.
- Testes: `missoes/M02/TESTE_INCREMENTAL_M02.c`.

## M03 — Inserção no início, percurso e destruição
- `int lse_inserir_inicio(lista, carga)`: novo nó aponta para o antigo `inicio`; `inicio` passa a ser o novo nó; `tamanho++`. Retorna 1 (sucesso) ou 0 (`lista == NULL` ou falta de memória; a lista fica intacta). Custo O(1).
- **Decisão sobre carga `NULL`:** é permitida (um nó ainda é um nó). Consequência: `lse_primeiro` devolve `NULL` tanto para lista vazia quanto para primeiro nó com carga `NULL`; use `lse_tamanho` para distinguir.
- `void lse_percorrer(lista, visitar)`: chama `visitar(carga)` do início ao fim, uma vez por nó; não faz nada se `lista` ou `visitar` forem `NULL` ou se a lista estiver vazia. O callback **não deve** inserir/remover nós da lista durante o percurso.
- `void lse_destruir(lista, destruir_carga)`: libera todos os nós e a lista. Se `destruir_carga != NULL`, chama-a **uma vez por carga, antes de liberar o nó** (o ponteiro `prox` é salvo antes do `free`). Com `NULL`, as cargas não são tocadas (podem ser variáveis automáticas).
- **Quem libera o quê:** a lista libera **nós**; a **carga** é do chamador, exceto se ele passar o destrutor.
- Tipos: `t_lse_visitar` (alias `t_visitar`, nome usado no enunciado).
- Testes: `missoes/M03/test_m03.c`.

## M04 — Inserção no fim, busca e remoção
- `int lse_inserir_fim(lista, carga)`: percorre até o último nó (O(n), sem ponteiro `fim`) e liga o novo nó; em lista vazia equivale a `inserir_inicio`. Retorna 1/0 como acima.
- `void *lse_buscar(lista, chave, comparar)`: primeira carga com `comparar(carga, chave) == 0`; `NULL` se não encontrar ou se `lista`/`comparar` forem `NULL`. Não altera a lista.
- `void *lse_remover(lista, chave, comparar)`: remove só o **primeiro** nó correspondente, religa o anterior (ou `inicio`), `tamanho--`, libera **apenas o nó** e devolve a carga; `NULL` se não encontrar/argumento inválido.
- `void *lse_remover_inicio(lista)`: remove o primeiro nó e devolve a carga; `NULL` se lista `NULL` ou vazia.
- `comparar` não pode alterar carga nem chave. Para músicas, compara-se por `id` **fora** de `lse.c` (a lista não conhece `t_musica`). Tipo: `t_comparador` (alias `t_comparador_lse`).
- **Ambiguidade do `NULL`:** como `NULL` também significa "não encontrado/vazio", cargas `NULL` não devem ser usadas em busca/remoção. Uma API futura poderia devolver o status por valor de retorno (`int`) e a carga por parâmetro de saída (`void **out`), ou usar um nó sentinela.
- Invariantes preservadas em todas as operações: `tamanho == nós alcançáveis`, último `prox == NULL`, `tamanho == 0 ⇔ inicio == NULL`.
- Testes: `missoes/M04/test_m04.c`; regressão com M02/M03 e `tests/test_lse.c`.



---
## M05 — `lse_inserir_ordenado`
- Assinatura: `int lse_inserir_ordenado(t_lse *lista, void *carga, t_comparador comparar)`.
- Pré-condições: `lista != NULL` e `comparar != NULL`. A lista deve estar **previamente ordenada pelo mesmo critério** de comparação; a operação não corrige uma lista desordenada.
- Comparação: `comparar(carga_existente, carga_nova)`. Os dois argumentos são **cargas** (diferente da busca da M04, que compara carga com chave). O resultado é negativo, zero ou positivo conforme a primeira carga seja menor, igual ou maior que a segunda.
- Empates: o novo elemento entra **depois** dos elementos já existentes com a mesma chave, preservando a ordem de chegada (inserção **estável**). Por isso o laço avança enquanto `comparar(atual->carga, carga_nova) <= 0`.
- Retorno: `1` quando a inserção é concluída; `0` para argumentos inválidos (`lista` ou `comparar` `NULL`) ou falha de alocação.
- Em caso de falha: a lista **não muda**. O nó é alocado antes de qualquer ligação de ponteiros, então uma falha de `malloc` acontece antes de a lista ser tocada.
- Pós-condições: `tamanho` aumenta exatamente 1; a lista continua ordenada; `inicio` aponta para o primeiro nó (ou `NULL` se vazia); nenhum nó fica inacessível nem forma ciclo.
- Memória: aloca apenas o nó (`t_elem`). **Não copia** a carga nem assume a propriedade dela: quem criou a carga continua responsável por liberá-la (ou o destrutor passado a `lse_destruir`).
- Complexidade: tempo O(n) no pior caso (inserir um elemento maior que todos obriga a percorrer a lista inteira) e O(1) no melhor caso (inserir no início); espaço adicional O(1) além do nó.
- Testes: `missoes/M05/test_m05.c`.


---
## M06 — TAD Pilha (`pilha.h` / `pilha.c`)
Tipo opaco; `struct pilha { t_lse *lista; };` privada. Composição sobre a LSE; topo = início da lista.

**Invariantes:** a pilha sempre tem uma lista válida; `topo` é o último empilhado ainda não removido; ordem de saída é o inverso da de entrada; instâncias não compartilham estado.

| Função | Pré-condições | Pós-condições / retorno | Memória | Custo |
|---|---|---|---|---|
| `t_pilha *pilha_criar(void)` | — | pilha vazia; `NULL` em falta de memória, sem deixar alocação parcial | aloca objeto pilha + lista | O(1) |
| `int pilha_empilhar(p, carga)` | `p` válida; carga **não nula** (NULL é ambíguo com "vazia") | 1 = carga no topo; 0 = `p` NULL ou falta de memória, pilha **inalterada** | aloca 1 nó; não copia a carga | O(1) |
| `void *pilha_desempilhar(p)` | — | devolve o topo e o remove; `NULL` se vazia ou `p` NULL | libera só o nó; a carga passa ao chamador | O(1) |
| `void *pilha_topo(const p)` | — | devolve o topo **sem remover**; `NULL` se vazia ou `p` NULL | nenhuma | O(1) |
| `void pilha_destruir(p, destruir_carga)` | — | libera nós e objeto pilha; callback (se não nulo) é chamado **uma vez por carga restante**; com `NULL` as cargas não são tocadas; `p` NULL = sem efeito | libera nós + pilha | O(n) sem contar callback |

- Propriedade: a pilha não é dona das cargas, salvo se o chamador passar callback ao destruir (válido só se cada carga tem dono exclusivo). Cargas desempilhadas passam a ser do chamador.
- Delegação: `lse_inserir_inicio`, `lse_remover_inicio`, `lse_primeiro`, `lse_destruir`. Sem acesso a `t_elem`/campos de `t_lse`.
- Testes: `missoes/M06/test_m06.c`, `tests/test_pilha.c`, `tests/test_pilha_intercalacao.c`.

---
## M07 — TAD Player (`player.h` / `player.c`)
Tipo opaco: `struct player { t_musica *atual; t_pilha *historico; t_pilha *avanco; }` privada; usa só a interface pública de `pilha.h`.

**Invariantes:** (1) `atual == NULL` ⇒ histórico e avanço vazios; (2) as pilhas nunca guardam `NULL`; (3) o player nunca libera músicas; (4) todas as operações com falha de alocação preservam o estado anterior.

| Função | Contrato | Retorno | Custo |
|---|---|---|---|
| `t_player *player_criar(void)` | sem atual, duas pilhas vazias; libera alocações parciais em falha | ponteiro ou `NULL` | O(1) |
| `int player_reproduzir(p, m)` | `p`/`m` NULL → 0. `m == atual` → 1 sem alterar nada (**preserva o avanço**). Outra música: empilha a atual no histórico (não empilha NULL na 1ª vez), seleciona `m` e **esvazia o avanço**. Se empilhar falhar: 0, estado intacto | 1 / 0 | O(1); O(k) se descarta k do avanço |
| `int player_anterior(p)` | histórico vazio ou `p` NULL → 0 sem alteração. Senão: atual vai ao avanço, topo do histórico vira atual | 1 / 0 | O(1) |
| `int player_avancar(p)` | simétrica: origem = avanço, destino = histórico | 1 / 0 | O(1) |
| `t_musica *player_atual(const p)` | referência atual (emprestada) | música ou `NULL` (sem música ou `p` NULL) | O(1) |
| `void player_destruir(p)` | libera as duas pilhas (callback `NULL`) e o controlador; **não** libera músicas; `NULL` aceito | — | O(h + a) |

- Ordem das operações em navegação: consultar topo da origem → empilhar na destino → só então desempilhar a origem e trocar a atual (garante estado intacto se `malloc` falhar).
- Propriedade: biblioteca (ou chamador, nos testes) é dona das músicas; não excluí-las enquanto o player as referencia (exclusão segura fica para missões posteriores).
- Testes: `missoes/M07/test_m07.c`, `tests/test_player_proprio.c`, `tests/test_player_falhas.c`.

---
## M08 — TAD Fila (`fila.h` / `fila.c`)
Tipo opaco; `struct fila { t_lse *lista; };` privada. Composição sobre a LSE; frente = início da lista, traseira = fim.

**Invariantes:** a fila sempre tem uma lista válida; `frente` é o elemento inserido há mais tempo ainda não removido; a ordem de saída é a mesma da entrada (FIFO); instâncias não compartilham estado.

| Função | Pré-condições | Pós-condições / retorno | Memória | Custo |
|---|---|---|---|---|
| `t_fila *fila_criar(void)` | — | fila vazia; `NULL` em falta de memória, sem deixar alocação parcial | aloca objeto fila + lista | O(1) |
| `int fila_enfileirar(f, carga)` | `f` válida; carga **não nula** (NULL é ambíguo com "vazia") | 1 = carga na traseira; 0 = `f` NULL ou falta de memória, fila **inalterada** | aloca 1 nó; não copia a carga | O(1) |
| `void *fila_desenfileirar(f)` | — | devolve a frente e a remove; `NULL` se vazia ou `f` NULL | libera só o nó; a carga passa ao chamador | O(1) |
| `void *fila_frente(const f)` | — | devolve a frente **sem remover**; `NULL` se vazia ou `f` NULL | nenhuma | O(1) |
| `void fila_destruir(f, destruir_carga)` | — | libera nós e objeto fila; callback (se não nulo) é chamado **uma vez por carga restante**; com `NULL` as cargas não são tocadas; `f` NULL = sem efeito | libera nós + fila | O(n) sem contar callback |

- Propriedade: a fila não é dona das cargas, salvo se o chamador passar callback ao destruir. Cargas desenfileiradas passam a ser do chamador.
- Delegação: `lse_criar`, `lse_inserir_fim`, `lse_remover_inicio`, `lse_primeiro`, `lse_destruir`. Sem acesso a `t_elem` nem aos campos de `t_lse`.
- Carga `NULL`: mesma política da LSE (aceita pela lista) e ambígua com "fila vazia" no retorno de `fila_frente`/`fila_desenfileirar`. Os testes usam cargas não nulas; não há validação na fila.
- Testes: `missoes/M08/test_m08.c`, `tests/test_fila.c`.

## M08 — LSE: ponteiro `fim` (contratos anteriores inalterados)
Nenhuma assinatura nem retorno mudou; `lse.h` não foi alterado. Só mudou a representação privada (`t_elem *fim` em `struct lse`) e o custo de `lse_inserir_fim`.

**Invariantes da LSE acrescidos:**
- lista vazia: `inicio == NULL`, `fim == NULL`, `tamanho == 0`;
- lista não vazia: `fim` é o último nó alcançável a partir de `inicio` e `fim->prox == NULL`;
- com um nó: `inicio == fim`.

| Função | Contrato (inalterado) | O que mudou internamente | Custo |
|---|---|---|---|
| `lse_inserir_fim` | 1 em sucesso; 0 se `lista` NULL ou sem memória (lista inalterada) | liga o novo nó em `fim->prox` e atualiza `fim`, sem percorrer | O(n) → **O(1)** |
| `lse_inserir_inicio` | idem | se a lista estava vazia, `fim = novo` | O(1) |
| `lse_inserir_ordenado` | empate entra **depois** dos iguais | se entrou no final, `fim = novo` | O(n) |
| `lse_remover_inicio` | devolve a carga; `NULL` se vazia/NULL | se esvaziou a lista, `fim = NULL` | O(1) |
| `lse_remover` | remove a 1ª ocorrência; libera só o nó | se removeu o último, `fim = anterior` (`NULL` se era o único) | O(n) |
| `lse_destruir`, `lse_buscar`, `lse_percorrer`, `lse_primeiro`, `lse_tamanho` | — | sem mudança | — |

Testes: `missoes/M02`–`M08`, `tests/test_lse.c` e o teste próprio `tests/test_lse_fim.c`.

---
## M09 — Player com fila de reprodução (`player.h` / `player.c`)
Tipo opaco: `struct player { t_musica *atual; t_pilha *historico; t_pilha *avanco; t_fila *fila; }` privada. Usa somente as interfaces públicas de `pilha.h` e `fila.h`. Todas as operações da M07 foram preservadas com a mesma assinatura e o mesmo contrato.

**Invariantes:** (1) `atual == NULL` ⇒ histórico e avanço vazios (a fila **pode** ter itens antes da 1ª reprodução); (2) pilhas e fila nunca guardam `NULL` (o `player` valida antes de delegar, já que `fila_enfileirar` não valida); (3) o player nunca libera músicas; (4) toda operação que falha preserva o estado anterior (atual, histórico, avanço e fila); (5) a fila só é consumida por `player_proximo`.

| Função | Contrato | Retorno | Custo |
|---|---|---|---|
| `t_player *player_criar(void)` | sem atual; duas pilhas e uma fila vazias. Em falha, libera tudo o que já foi alocado (fila, pilhas, controlador) | ponteiro ou `NULL` | O(1) |
| `int player_enfileirar(t_player *p, t_musica *m)` | `p`/`m` NULL → 0. Acrescenta a referência ao **final** da fila; duplicatas são permitidas. Não muda atual nem pilhas. Falta de memória → 0, fila inalterada | 1 / 0 | O(1) |
| `t_musica *player_proxima(const t_player *p)` | consulta a frente **sem retirar**; não altera nada | música ou `NULL` (fila vazia ou `p` NULL) | O(1) |
| `int player_proximo(t_player *p)` | `p` NULL ou fila vazia → 0 sem alteração. Ordem: **consultar** a frente → `player_reproduzir(p, frente)` → só em sucesso **desenfileirar** uma entrada. Segue o contrato de `player_reproduzir`: se a frente for a atual, consome 1 entrada sem mudar histórico nem avanço; se for diferente, empilha a atual (nunca `NULL`) e **esvazia o avanço**. Se a reprodução falhar: 0, fila e estado intactos | 1 / 0 | O(k+1), k = entradas do avanço descartadas |
| `int player_reproduzir(p, m)` | **inalterado** (M07). Seleção direta **não consome** a fila | 1 / 0 | O(1); O(k) |
| `int player_anterior(p)` / `int player_avancar(p)` | **inalterados** (M07). Navegam só pelas pilhas, **sem consumir** a fila | 1 / 0 | O(1) |
| `t_musica *player_atual(const p)` | **inalterado** | música ou `NULL` | O(1) |
| `void player_destruir(t_player *p)` | libera as duas pilhas e a fila (callback `NULL`) e o controlador; **não** libera músicas; `NULL` aceito | — | O(h + a + q) |

- **Por que o estado é preservado em `player_proximo`:** o único passo que aloca é empilhar a atual no histórico, dentro de `player_reproduzir`, e ele acontece antes de qualquer alteração. Desenfileirar de uma fila não vazia não aloca, então não falha. Retirar antes de reproduzir perderia a música da frente em caso de falha.
- **Próximo ≠ Avançar:** `player_avancar` usa a pilha de avanço (músicas já tocadas e desfeitas com "anterior"). `player_proximo` usa a fila (músicas agendadas). Na simulação do enunciado, o último "avançar" falha porque o avanço foi esvaziado pela reprodução de C, mesmo que a fila já tenha sido usada.
- **Propriedade:** a biblioteca é dona das músicas. Fila e pilhas guardam apenas referências emprestadas. Uma música enfileirada ou no histórico não pode ser excluída enquanto o player existir (a exclusão segura fica para missões posteriores).
- **Delegação:** `fila_criar`, `fila_enfileirar`, `fila_frente`, `fila_desenfileirar` e `fila_destruir`, além das operações de pilha da M07. Não há acesso a `struct fila`, `t_lse` nem `t_elem`.
- **Testes:** `missoes/M09/test_m09.c`, regressão M02–M08 (`make test_missoes`) e os testes próprios T61–T66 (`relatorio-testes.md`).

---
## M10 — Persistência (`persistencia.h` / `persistencia.c`)
| Função | Pré-condições | Pós-condições / retorno | Memória | Custo |
|---|---|---|---|---|
| `int biblioteca_salvar(const t_lse *biblioteca, const char *caminho)` | lista de referências válidas a músicas | 1 se todas as escritas e o fechamento tiverem sucesso; 0 se argumento `NULL`, caminho vazio, registro inválido ou erro de E/S. Não modifica a lista nem as músicas. Com registro inválido, o arquivo existente não é tocado | não aloca músicas nem nós | O(n) |
| `t_lse *biblioteca_carregar(const char *caminho)` | — | lista nova, na ordem do arquivo; arquivo vazio → lista vazia; `NULL` se argumento inválido, arquivo inexistente, linha inválida, falta de memória ou erro de E/S | o chamador é dono da lista e das músicas: `lse_destruir(lista, musica_destruir)` | O(n) |

- **Registro válido:** `id` e `duracao` inteiros no intervalo de `int`, com sinal opcional e só dígitos, sem espaços; `duracao >= 0`; título e artista de 1 a 79 bytes, sem `;`, CR, LF ou NUL.
- **Linhas:** aceita LF, CRLF e última linha sem quebra; rejeita linha vazia, longa ou com número de campos diferente de 4.
- **Invariantes:** a carga é tudo ou nada (nunca devolve lista parcial); a biblioteca em uso não é alterada durante a leitura.
- **Limitações:** erro de E/S pode deixar o arquivo parcial; salvar usa um contexto estático (não reentrante, não thread-safe).
- **Testes:** `missoes/M10/test_m10.c` e `tests/test_persistencia_proprio.c`.


---
## M11 — Aplicação (`miniplayer.h` / `miniplayer.c`)
Nenhum contrato de M01–M10 mudou. Foi acrescentada uma função pública (a existente `miniplayer_exibir_apresentacao` foi mantida):

| Função | Pré-condições | Pós-condições / retorno | Memória | Custo |
|---|---|---|---|---|
| `int miniplayer_executar(FILE *entrada, FILE *saida, const char *caminho)` | os três argumentos não nulos e `caminho` não vazio | roda o menu até a opção 0 ou o fim da entrada. Retorna 0 se encerrou sem erro; 1 se algum argumento era inválido, faltou memória ao iniciar ou falhou o salvamento ao sair | cria e destrói a própria biblioteca e o próprio player; não fecha `entrada` nem `saida` | O(n) por comando, no pior caso |

- **Ao iniciar:** se `caminho` existe e é válido, é carregado; se existe e é inválido, a sessão começa vazia e o arquivo não é sobrescrito ao sair.
- **Ao sair:** salva a biblioteca (se permitido), destrói o player e depois a biblioteca.
- **Entradas inválidas:** opção desconhecida, número malformado ou fora do intervalo, linha com mais de 255 bytes e posição inexistente geram mensagem e voltam ao menu; nada é alterado. Fim da entrada equivale a sair.
- **Falha de alocação:** cadastrar, selecionar, enfileirar e avançar a fila informam o erro sem alterar o estado (herdam os contratos do `player` e da LSE).
- **Invariantes:** o player só guarda referências a músicas que estão na biblioteca; o player nunca sobrevive à biblioteca que o criou; a sessão antiga só é descartada depois que a nova está pronta.
- **Limitações:** o contexto dos percursos é estático (não reentrante, não thread-safe); sem exclusão de músicas.
- **Testes:** `missoes/M11/test_m11.c`, `tests/test_m11_proprio.c` e regressão M02–M10.
