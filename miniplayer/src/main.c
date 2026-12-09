#include <stdio.h>
#include "miniplayer.h"

int main(int argc, char **argv) {
    const char *caminho = argc > 1 ? argv[1] : "biblioteca.txt";
    return miniplayer_executar(stdin, stdout, caminho);
}
