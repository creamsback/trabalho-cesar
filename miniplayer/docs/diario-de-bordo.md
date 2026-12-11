# Diário de bordo

## Missão M01 — 11/11
- Integrantes e papéis: Heitor Oliveira Rocha (criador) / Giovanne (revisador)
- Objetivo: Desenvolvimento de um mini player de música utilizando conceitos de estruturas de dados dinâmicas.
- O que implementamos: `musica_criar` e `musica_destruir`, e `musica_imprimir` (pedida pelo professor ao final da aula).
- Decisão técnica e justificativa: a função de impressão foi requisitada pelo professor. Na revisão final, a cópia de strings passou de `strcpy` para cópia truncada com `'\0'` garantido (o kit pedia "cópia segura de strings"), e `musica_destruir` passou a aceitar `NULL`.
- Problema encontrado e solução: `musica.c` usava `assert`, `strcpy` e `printf` sem os `#include` correspondentes (não linkava); corrigido com `<assert.h>`/`<string.h>`/`<stdio.h>`. `musica_imprimir` não estava declarada em `musica.h`; declarada.
- Evidências de testes: `tests/test_musica.c` passa, inclusive com ASan/UBSan.
- Próxima ação: M02.

## Missão M02 — 13/11
- Integrantes e papéis: Heitor Oliveira Rocha (criador) / Giovanne(revisador)
- Objetivo: lista vazia (`lse_criar`, `lse_tamanho`, `lse_primeiro`, `lse_destruir`).
- O que implementamos: as quatro funções em `src/lse.c`.
- Decisão técnica: `lse_tamanho(NULL)` devolve 0 em vez de abortar com `assert` (um `assert` some com `-DNDEBUG`; devolver 0 é consistente com `lse_primeiro(NULL)`).
- Problema encontrado e solução: o `lse.c` entregue tinha assinaturas sem `const` diferentes de `lse.h` (erro "conflicting types"), `lse_destruir` declarada como `void *` sem retornar valor, `lse_criar` deixava um campo `fim` não inicializado, e `lse_inserir_inicio` estava definida duas vezes. Corrigido alinhando ao `.h` e removendo o `fim` (a M04 proíbe o ponteiro `fim`).
- Evidências de testes: antes — `make -f missoes/M02/Makefile.incremental test_m02` não compilava; depois — "M02: teste de contrato passou."
- Próxima ação: M03.

## Missão M03 — 16/11
- Integrantes e papéis: Heitor Oliveira Rocha (criador) / Giovanne (revisador)
- Objetivo: inserção no início, percurso por callback e destruição com destrutor opcional.
- O que implementamos: `lse_inserir_inicio` (com verificação de `lista == NULL` e de `malloc`), `lse_percorrer`, `lse_destruir` completo; testes de `missoes/M03/test_m03.c` (os `assert(1==0)` do modelo foram substituídos por testes reais).
- Decisão técnica: carga `NULL` é permitida (um nó ainda é um nó), com a ambiguidade documentada em `contratos.md`.
- Problema encontrado e solução: o enunciado declara `typedef ... t_lse_visitar` mas usa `t_visitar` no protótipo. Mantivemos `t_lse_visitar` e adicionamos `typedef t_lse_visitar t_visitar;` para aceitar os dois nomes. Também havia `lse_inserir_inicio` duplicada (stub de M04 sobrando), removida.
- Evidências de testes: "M03: todos os testes passaram."; ASan/UBSan sem erros.
- Quem libera o quê: a lista libera os nós; a carga é do chamador (ou do destrutor, se informado).
- Próxima ação: M04.

## Missão M04 — 18/11
- Integrantes e papéis: Heitor Oliveira Rocha (criador) / Giovanne (revisador)
- Objetivo: `lse_inserir_fim`, `lse_buscar`, `lse_remover`, `lse_remover_inicio`.
- O que implementamos: as quatro operações sem ponteiro `fim` (inserção O(n)); testes completos em `missoes/M04/test_m04.c`, incluindo chave duplicada, remoção de único elemento e reinserção.
- Decisão técnica: `lse_remover` usa ponteiro `anterior` e remove só a primeira ocorrência; libera só o nó.
- Problema encontrado e solução: `test_m04.c` usava `t_musica` sem declará-lo, embora definisse `musica_t` localmente; trocamos o uso para `musica_t` (mantém o teste da lista independente de `musica.h`). As asserções originais foram mantidas.
- Evidências de testes: M02, M03, M04 e `tests/test_lse.c` passam; também com `-Werror`, ASan e UBSan. Mutações no código (esquecer `tamanho--`, não religar `anterior->prox`) são detectadas pelo teste da M04.
- Próxima ação: M05 (`lse_inserir_ordenado`, ainda stub).



## Missão M05 — 23/11
- Integrantes e papéis:  Giovanne (criador) / Heitor Oliveira Rocha (revisador)
- Objetivo: implementar a inserção ordenada genérica (`lse_inserir_ordenado`), estável, sem expor `t_elem` e sem alterar a lista em caso de falha.
- O que implementamos: a função em `src/lse.c` (validação, criação do nó, laço com `anterior`/`atual`, ligação do novo nó e `tamanho++`) e os testes de `missoes/M05/test_m05.c`, substituindo os `assert(1==0)` do modelo por casos reais.
- Decisão técnica e justificativa: o laço avança enquanto `comparar(atual->carga, carga) <= 0`, para que elementos iguais mantenham a ordem de chegada (estabilidade). O nó é criado antes de percorrer a lista, para que uma falha de `malloc` não deixe a lista alterada. Mantivemos o tipo `t_comparador` do kit.
- Problema encontrado e solução: na primeira versão, a linha `anterior->prox = novo` era executada sempre, inclusive quando `anterior == NULL` (lista vazia ou inserção no início), o que acessaria um ponteiro nulo. Corrigimos com um `if/else`: se `anterior == NULL`, `lista->inicio = novo`; caso contrário, `anterior->prox = novo`.
- Evidências de testes: `make test_m05` imprime "M05: todos os testes passaram."; regressão com `make test_m03` e `make test_m04`; execução com `-fsanitize=address,undefined` sem erros.
- Próxima ação: M06 (pilha por composição sobre a lista).



## Missão M06 — 25/11
- Integrantes e papéis: Giovanne (criador) / Heitor Oliveira Rocha (revisador) 
- Objetivo: TAD Pilha genérica (LIFO) por composição sobre a LSE, sem acessar `t_elem` nem duplicar encadeamento.
- O que implementamos: as cinco funções de `src/pilha.c` (`criar`, `empilhar`, `desempilhar`, `topo`, `destruir`) e o teste próprio `tests/test_pilha_intercalacao.c` (cenário da atividade 1, 1000 operações intercaladas contra um modelo de contagem, destruição com callback após desempilhar).
- Decisão técnica e justificativa: o topo é o **início** da lista, pois é lá que a LSE insere/remove em O(1) (não temos ponteiro `fim`). `pilha_criar` libera a pilha se `lse_criar` falhar (falha parcial). A pilha não valida carga `NULL`: documentamos que cargas devem ser não nulas.
- Problema encontrado e solução: o stub retornava `NULL` em `pilha_criar`, então todo teste abortava no primeiro `assert`; além disso `<stdlib.h>` precisava ser incluído para `malloc`/`free`. A regressão (M03–M05, `test_lse`, `test_musica`) segue passando.
- Evidências de testes: `make test_m06` → "M06: todos os testes passaram."; `make test_proprios`; ASan/UBSan sem erros. Mutação (esquecer o `free(pilha)` em `pilha_destruir`) é detectada pelo LeakSanitizer.
- Próxima ação: M07 (player com duas pilhas).

## Missão M07 — 27/11
- Integrantes e papéis: Heitor Oliveira Rocha (criador) / Giovanne (revisador) 
- Objetivo: navegação anterior/avançar com duas instâncias independentes de `t_pilha`, sem violar encapsulamento e sem liberar músicas.
- O que implementamos: `include/player.h` e `src/player.c` (`player_criar`, `player_reproduzir`, `player_anterior`, `player_avancar`, `player_atual`, `player_destruir`); testes próprios `tests/test_player_proprio.c` e `tests/test_player_falhas.c`; alvos `test_proprios` e `test_missoes` no Makefile.
- Decisão técnica e justificativa: `anterior` e `avançar` compartilham a rotina privada `transferir(origem, destino)`, que **consulta o topo, empilha no destino e só depois remove da origem**; assim, se `malloc` falhar, nada foi alterado. Em `reproduzir`, a atual é empilhada **antes** de esvaziar o avanço, para que uma falha não destrua o "futuro". Selecionar a mesma referência é sucesso sem efeito.
- Problema encontrado e solução: o Makefile principal não tinha o alvo `test_missoes` exigido pelos enunciados; criamos `test_missoes: test_m02 $(TESTES_MISSOES)` depois do `-include` (a variável só existe depois dele). Os testes fornecidos **não** detectam a ordem errada das operações (nem simulam falha de `malloc`); por isso criamos um teste com `-Wl,--wrap=malloc` que força falhas.
- Evidências de testes: `make test_m07` → "M07: todos os testes passaram."; `make test_missoes` (M02–M07) e `make test_proprios` passam, com ASan/UBSan e LeakSanitizer. Mutações detectadas: desempilhar a origem antes de empilhar o destino; esvaziar o avanço antes de empilhar no histórico (ambas só pelo teste de falhas); tratar a mesma música como nova (pelos testes de navegação); esquecer o `free` em `pilha_criar` na falha parcial (LeakSanitizer).
- Dificuldade/dúvida em aberto: como evitar referências pendentes quando a biblioteca excluir uma música (ver `arquitetura.md`, M07). Fica para a integração (M09).
- Próxima ação: M08 (fila).

## Missão M08 — 30/11
- Integrantes e papéis: Heitor Oliveira Rocha (criador) / Giovanne (revisador) 
- Objetivo: TAD Fila genérica (FIFO) por composição sobre a LSE (etapa A) e, depois, otimizar `lse_inserir_fim` para O(1) com o ponteiro `fim`, sem mudar a API (etapa B).
- O que implementamos: as cinco funções de `src/fila.c`; em `src/lse.c`, o campo privado `t_elem *fim` e a revisão de todas as funções que alteram a estrutura (`criar`, `inserir_inicio`, `inserir_fim`, `inserir_ordenado`, `remover_inicio`, `remover`); o teste próprio `tests/test_lse_fim.c` e o alvo dele em `test_proprios`.
- Decisão técnica e justificativa: a frente da fila é o **início** da lista e a traseira é o **fim**, porque a remoção no início já era O(1) e só a inserção no fim era O(n). Etapa A antes da B, para provar a fila com a LSE antiga e depois ver que a otimização não quebra nada. `fim` só existe em `lse.c`; o `lse.h` e os contratos anteriores não mudaram. Em `lse_remover`, se o nó removido é o último, `fim` recua para `anterior` (que já é `NULL` quando o nó era o único).
- Problema encontrado e solução: o stub de `fila_criar` retornava `NULL`, então `test_fila` e `test_m08` abortavam no primeiro `assert`. O risco principal da etapa B é esquecer `fim` em alguma mutação, e os testes fornecidos podem não pegar tudo; por isso o teste próprio confere os invariantes (vazia, um nó, `fim->prox == NULL`, contagem de nós) **depois de cada operação**, inclusive numa sequência aleatória de 200 listas × 500 operações.
- Evidências de testes: `make test_m08` antes e depois da otimização → "M08: testes aprovados"; `make test_missoes` (M02–M08), `make test` e `make test_proprios` passam, com ASan/UBSan e LeakSanitizer. Mutações detectadas (ver `relatorio-testes.md`): esquecer `fim = NULL` ao remover o único nó, não recuar `fim` ao remover o último, não atualizar `fim` em `inserir_ordenado` e não definir `fim` em `inserir_inicio` na lista vazia.
- Dificuldade/dúvida em aberto: a falha de `malloc` na fila não é simulada (só `player` tem teste com `--wrap=malloc`); a fila herda o comportamento da LSE, que já retorna 0 antes de alterar ponteiros. Como a fila vai evitar referências pendentes quando a biblioteca excluir uma música enfileirada fica para a integração (M09).
- Próxima ação: M09 (integração da fila com o `player`).

## Missão M09 — 02/12
- Integrantes e papéis: Heitor Oliveira Rocha (criador) / Giovanne (revisador)
- Objetivo: integrar a fila FIFO da M08 ao controlador `player` da M07, com as novas operações `player_enfileirar`, `player_proxima` e `player_proximo`. Histórico, avanço e música atual devem manter os contratos anteriores, e o controlador só guarda referências emprestadas da biblioteca.
- O que implementamos: o campo privado `t_fila *fila` em `src/player.c` e as três funções novas declaradas em `include/player.h`. Em `player_criar`, a fila é criada depois das pilhas; se qualquer alocação falhar, tudo o que já existia é liberado na ordem inversa. `player_destruir` libera histórico, avanço e fila, nunca as músicas. Também revisamos `player_anterior`, `player_avancar` e `player_reproduzir` para confirmar que nenhuma delas consome a fila. `miniplayer_exibir_apresentacao` e os módulos anteriores continuam como estavam.
- Decisão técnica e justificativa: `player_proximo` reutiliza `player_reproduzir` em vez de repetir a regra de reprodução. Assim existe uma única regra para a primeira música sem empilhar NULL, para a referência igual à atual sem mudar nada e para a troca que invalida o avanço. A ordem é **consultar → reproduzir → retirar**: `player_proxima` lê a frente, `player_reproduzir` tenta tocar e só depois de sucesso vem `fila_desenfileirar`. Dentro de `player_reproduzir`, o único passo que aloca (empilhar a atual no histórico) vem antes de limpar o avanço e trocar a atual. Pilha e fila são usadas só pelas interfaces públicas, e `lse.h`, `pilha.h` e `fila.h` não mudaram.
- Problema encontrado e solução: retirar da fila antes de reproduzir perderia a música se o empilhamento no histórico falhasse por falta de memória, e o estado ficaria inconsistente. Por isso a fila só é alterada depois que a reprodução dá certo. Retirar de uma fila não vazia não aloca memória, então esse último passo não falha e o estado anterior fica preservado. Outro ponto de atenção é que "Avançar" (pilha de avanço) e "Próximo" (fila) são operações distintas. O teste da simulação cobre exatamente esse caso: o último Avançar falha sem consumir nada.
- Evidências de testes: `make test_m09` → "M09: testes aprovados". Ele cobre a simulação do enunciado passo a passo (histórico, atual, avanço e fila conferidos após cada operação) e entradas inválidas (`NULL` em `p` ou `m`). Cobre também a fila vazia em `player_proxima` e `player_proximo`, a frente igual à atual (consome uma entrada sem mexer em histórico e avanço), a primeira reprodução pela fila sem empilhar NULL e duplicatas consumidas uma por vez. Por fim, confirma que `player_anterior`, `player_avancar` e `player_reproduzir` não consomem a fila, e que as músicas seguem válidas na biblioteca após `player_destruir`. `make test_missoes` (M02–M09), `make test` e `make test_proprios` passam com ASan/UBSan e LeakSanitizer.
- Próxima ação: M10

## Missão M10 - 04/12
- Integrantes e papéis: Heitor Oliveira Rocha (criador) / Giovanne (revisador)
- Objetivo: salvar a biblioteca em arquivo textual e reconstruí-la em outra execução (`biblioteca_salvar` e `biblioteca_carregar`), sem gravar ponteiros, nós ou structs binárias e sem mudar as interfaces da LSE e do player. Fila, histórico e música atual não são persistidos.
- O que implementamos: `include/persistencia.h` e `src/persistencia.c`; o teste próprio `tests/test_persistencia_proprio.c`; e a demonstração `tests/demo_m10.c`.
- Decisão técnica e justificativa: o formato é uma música por linha (`id;titulo;artista;duracao`). Salvar valida **todos** os registros antes de abrir com `"w"`, para que uma música inválida não apague o arquivo anterior. Como o callback de `lse_percorrer` só recebe a carga, usamos um contexto privado (`FILE *` e indicador de erro), reiniciado a cada chamada. Carregar lê com `fgetc`, para detectar linha longa e NUL embutido, e monta uma lista nova com `lse_inserir_fim`; em qualquer erro, fecha o arquivo e destrói a lista parcial com `musica_destruir`.
- Problema encontrado e solução: `musica_criar` trunca textos longos e o formato proíbe truncar; por isso os campos são validados (1 a 79 bytes) **antes** de criar a música. Um NUL no meio da linha esconderia o resto do texto das funções de string; por isso a leitura é caractere a caractere e rejeita o NUL.
- Evidências de testes: `make test_m10` → "M10: testes passaram"; o teste próprio imprime "test_persistencia_proprio: OK" (ASan/UBSan); `demo_m10` salva em uma execução e carrega em outra; `make test_missoes` (M02–M10) e `make test` passam.
- Dificuldade/dúvida em aberto: uma falha de E/S durante a gravação pode deixar o arquivo parcial (substituição atômica é extensão opcional). A solução de salvar não é reentrante nem thread-safe.
- Próxima ação: M11 (integração e testes finais).

## Missão M11 — 07/12
- Integrantes e papéis: Giovanne (criador) / Heitor Oliveira Rocha (revisador)
- Objetivo: entregar uma versão candidata à apresentação M12, integrando biblioteca, player e persistência em uma aplicação executável com menu textual, sem criar novos TADs e sem mudar as interfaces e os contratos M01–M10.
- O que implementamos: o menu em `src/miniplayer.c` (função `miniplayer_executar`, declarada em `include/miniplayer.h`) e o `src/main.c`, que passa `stdin`, `stdout` e o nome do arquivo (padrão `biblioteca.txt`). O alvo `build/miniplayer` do Makefile passou a ligar todos os módulos. Comandos: cadastrar, listar, buscar por ID, selecionar, ver a atual, enfileirar, ver a próxima da fila, consumir a fila, anterior, avançar, salvar e carregar. Teste próprio: `tests/test_m11_proprio.c`.
- Decisão técnica e justificativa: (1) **IDs duplicados:** o cadastro recusa um ID que já existe; como o arquivo M10 aceita duplicatas, a busca por ID devolve a **primeira** ocorrência e avisa quantas existem. Selecionar e enfileirar usam a **posição** na listagem, que sempre distingue. (2) **Trocar de biblioteca:** carrega a nova, cria o novo player e só então destrói o player antigo e depois a biblioteca antiga; se qualquer passo falhar, a sessão continua como estava. (3) **Ao iniciar:** se o arquivo existe, é carregado; se existe mas é inválido, a sessão começa vazia e o arquivo **não** é sobrescrito ao sair (senão um erro de digitação apagaria os dados). (4) **Ao sair:** salva a biblioteca, trata o erro (retorno 1 e mensagem), destrói o player e depois a biblioteca. (5) Exclusão de músicas não foi oferecida, o que mantém as referências do player seguras. (6) A função recebe `FILE *` de entrada e de saída para que o teste próprio possa dirigir o menu sem teclado.
- Problema encontrado e solução: o alvo `build/miniplayer` do Makefile só compilava `main.c` e `miniplayer.c` e não linkaria com o menu; foi atualizado para todos os módulos. O `tests/test_miniplayer.c` do kit continua sendo apenas um aviso ("TODO M09") e não faz parte do Makefile; o teste da aplicação é o `test_m11_proprio`. No primeiro teste de erro de gravação, usamos `/dev/full` como arquivo da sessão e ele foi tratado como arquivo inválido (ao ser lido, devolve bytes nulos), então o programa não tentou salvar ao sair; corrigimos o teste para usar um diretório inexistente.
- Evidências de testes: ver `docs/relatorio-testes.md` (seção M11). `make test`, `make test_missoes` (M02–M11) e `make test_m11_san` passam, e as missões M02–M11 também passam compiladas com ASan/UBSan. `make test_m11_proprio` → "test_m11_proprio: OK". Execução real em duas vezes do `build/miniplayer`: cadastrar e sair; abrir de novo e listar.
- Dificuldade/dúvida em aberto: (a) os testes próprios `tests/test_pilha_intercalacao.c`, `tests/test_player_proprio.c`, `tests/test_player_falhas.c` e `tests/test_lse_fim.c` (M06–M09) não estavam no repositório; foram reescritos em 10/12 a partir dos relatórios, e agora `make test_proprios` passa; (b) a exclusão de músicas continua não suportada; (c) o menu não distingue "arquivo não existe" de "sem permissão" ao iniciar (ambos começam vazios se não puder abrir).
- Revisão de estilo (11/12): removemos o uso de `<limits.h>` e `<errno.h>` (a leitura de números em `persistencia.c` e no menu agora calcula o limite de `int` e testa o estouro a cada dígito, sem `strtol`), e eliminamos todos os `break` e `switch` do código próprio (laços com condição e `if/else`; nos testes, `assert`). O comportamento do formato M10 não mudou: mais de 10 dígitos continua rejeitado. `make` agora também gera `build/demo_m10`, para que os comandos do README rodem logo após a compilação.
- Próxima ação: M12 (apresentação, 09/12). Roteiro de demonstração no fim de `docs/relatorio-testes.md`.
