/* Jogo da memoria - Algoritmos II.
   As casas sao numeradas de 1 ate a quantidade de cartas.
   Durante a partida, 0 volta ao menu e 99 encerra o programa. */
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    int figura;
    int encontrada;
} Carta;

typedef struct {
    int total;
    int pontos;
    int primeira;       /* Indice da carta aberta, ou -1 quando nenhuma esta aberta. */
    Carta **mesa;       /* Matriz com duas colunas, alocada linha por linha. */
} Jogo;

/* Le uma escolha por linha. Todos os comandos e numeros usados tem ate 4 digitos.
   Uma entrada invalida devolve -1. O fim da entrada equivale a sair. */
int lerNumero(void) {
    int c = fgetc(stdin);
    int numero = 0, digitos = 0, valido = 1;
    while (c != '\n' && c != EOF) {
        if (c >= '0' && c <= '9' && digitos < 4) {
            numero = numero * 10 + (c - '0');
            digitos++;
        } else {
            valido = 0;
        }
        c = fgetc(stdin);
    }
    if (c == EOF && digitos == 0) return 99;
    if (digitos == 0 || valido == 0) return -1;
    return numero;
}

int tamanhoValido(int n) {
    return n == 18 || n == 20 || n == 22;
}

/* A linha i existe somente depois do seu malloc.
   Se faltar memoria, libera as linhas que ja foram criadas. */
int criarMesa(Jogo *j, int n) {
    int i, k;
    j->total = n;
    j->mesa = malloc(n / 2 * sizeof(Carta *));
    if (j->mesa == NULL) return 0;
    for (i = 0; i < n / 2; i++) {
        j->mesa[i] = malloc(2 * sizeof(Carta));
        if (j->mesa[i] == NULL) {
            for (k = 0; k < i; k++) free(j->mesa[k]);
            free(j->mesa);
            return 0;
        }
    }
    return 1;
}

void liberarMesa(Jogo *j) {
    int i;
    for (i = 0; i < j->total / 2; i++) free(j->mesa[i]);
    free(j->mesa);
}

/* Comeca com um par por linha. O numero escolhido pelo jogador inicia uma
   sequencia de restos de divisao. A cada passo ela escolhe uma casa para
   trocar com a ultima casa ainda nao embaralhada. */
void distribuir(Jogo *j, int numero) {
    int i, outra;
    Carta aux;
    for (i = 0; i < j->total; i++) {
        j->mesa[i / 2][i % 2].figura = i / 2;
        j->mesa[i / 2][i % 2].encontrada = 0;
    }
    for (i = j->total - 1; i > 0; i--) {
        numero = (numero * 37 + 17) % 10007;
        outra = numero % (i + 1);
        aux = j->mesa[i / 2][i % 2];
        j->mesa[i / 2][i % 2] = j->mesa[outra / 2][outra % 2];
        j->mesa[outra / 2][outra % 2] = aux;
    }
    j->pontos = 0;
    j->primeira = -1;
}

void mostrarMesa(Jogo *j, int segunda) {
    int i;
    char face;
    printf("\nPontos: %d\n", j->pontos);
    for (i = 0; i < j->total; i++) {
        face = '?';
        if (j->mesa[i / 2][i % 2].encontrada) face = '-';
        if (i == j->primeira || i == segunda)
            face = 'A' + j->mesa[i / 2][i % 2].figura;
        printf("%2d [%c]    ", i + 1, face);
        if (i % 2 == 1) printf("\n");
    }
}

int terminou(Jogo *j) {
    int i;
    for (i = 0; i < j->total; i++)
        if (j->mesa[i / 2][i % 2].encontrada == 0) return 0;
    return 1;
}

/* O arquivo guarda uma identificacao, tres inteiros e, para cada carta,
   sua figura e seu estado. Assim a matriz pode ser reconstruida ao carregar. */
void salvar(Jogo *j) {
    int i, ok;
    int dados[3] = {j->total, j->pontos, j->primeira};
    FILE *arq = fopen("memoria.bin", "wb");
    if (arq == NULL) {
        printf("Nao foi possivel abrir o arquivo para salvar.\n");
        return;
    }
    ok = fwrite("MEM1", sizeof(char), 4, arq) == 4;
    if (ok) ok = fwrite(dados, sizeof(int), 3, arq) == 3;
    for (i = 0; ok && i < j->total; i++) {
        Carta c = j->mesa[i / 2][i % 2];
        if (fputc(c.figura, arq) == EOF || fputc(c.encontrada, arq) == EOF)
            ok = 0;
    }
    if (fclose(arq) != 0 || ok == 0) printf("Falha ao gravar a partida.\n");
}

/* Retorna 1 apenas se houver uma partida completa no arquivo e ainda em jogo. */
int carregar(Jogo *j) {
    int i, figura, estado, dados[3];
    int quantidade[11] = {0}, encontradas[11] = {0};
    char marca[4];
    FILE *arq = fopen("memoria.bin", "rb");
    if (arq == NULL) return 0;
    if (fread(marca, sizeof(char), 4, arq) != 4 ||
        marca[0] != 'M' || marca[1] != 'E' || marca[2] != 'M' || marca[3] != '1' ||
        fread(dados, sizeof(int), 3, arq) != 3 || !tamanhoValido(dados[0]) ||
        dados[2] < -1 || dados[2] >= dados[0]) {
        fclose(arq);
        return 0;
    }
    if (!criarMesa(j, dados[0])) {
        fclose(arq);
        printf("Memoria insuficiente para carregar a partida.\n");
        return 0;
    }
    j->pontos = dados[1];
    j->primeira = dados[2];
    int ok = 1;
    for (i = 0; ok && i < j->total; i++) {
        figura = fgetc(arq);
        estado = fgetc(arq);
        if (figura < 0 || figura >= j->total / 2 || (estado != 0 && estado != 1)) {
            ok = 0;
        } else {
            j->mesa[i / 2][i % 2].figura = figura;
            j->mesa[i / 2][i % 2].encontrada = estado;
            quantidade[figura]++;
            encontradas[figura] += estado;
            if (i == j->primeira && estado == 1) ok = 0;
        }
    }
    fclose(arq);
    for (i = 0; i < j->total / 2; i++)
        if (quantidade[i] != 2 || encontradas[i] == 1) ok = 0;
    if (!ok || terminou(j)) {
        liberarMesa(j);
        return 0;
    }
    return 1;
}

/* A primeira escolha fica no registro. A segunda resolve a jogada. */
int jogar(Jogo *j) {
    int escolha, a, b;
    printf("\n[?] carta oculta   [-] par removido   0: menu   99: sair\n");
    while (!terminou(j)) {
        mostrarMesa(j, -1);
        if (j->primeira == -1) printf("Primeira carta: ");
        else printf("Segunda carta: ");
        escolha = lerNumero();
        if (escolha == 0 || escolha == 99) {
            salvar(j);
            return escolha;
        }
        b = escolha - 1;
        if (b < 0 || b >= j->total || b == j->primeira ||
            j->mesa[b / 2][b % 2].encontrada) {
            printf("Escolha outra casa que esteja oculta.\n");
        } else {
            if (j->primeira == -1) {
                j->primeira = b;
            } else {
                a = j->primeira;
                mostrarMesa(j, b);
                if (j->mesa[a / 2][a % 2].figura == j->mesa[b / 2][b % 2].figura) {
                    printf("Par encontrado! +1 ponto.\n");
                    j->pontos++;
                    j->mesa[a / 2][a % 2].encontrada = 1;
                    j->mesa[b / 2][b % 2].encontrada = 1;
                } else {
                    printf("Cartas diferentes. -1 ponto.\n");
                    j->pontos--;
                }
                j->primeira = -1;
            }
            salvar(j);
        }
    }
    printf("\nTodos os pares encontrados! Pontuacao final: %d\n", j->pontos);
    do {
        printf("1: jogar novamente   0: menu   99: sair\n");
        escolha = lerNumero();
    } while (escolha != 1 && escolha != 0 && escolha != 99);
    return escolha;
}

/* Prepara a partida e devolve a opcao escolhida ao terminar ou interromper. */
int novoJogo(Jogo *j) {
    int n, numero, opcao;
    do {
        printf("Quantas cartas? 18, 20 ou 22 (0: menu, 99: sair): ");
        n = lerNumero();
        if (n == 0 || n == 99) return n;
    } while (!tamanhoValido(n));
    do {
        printf("Numero para embaralhar, de 100 a 9999 (0: menu, 99: sair): ");
        numero = lerNumero();
        if (numero == 0 || numero == 99) return numero;
    } while (numero < 100);
    if (!criarMesa(j, n)) {
        printf("Memoria insuficiente.\n");
        return 0;
    }
    distribuir(j, numero);
    salvar(j);
    opcao = jogar(j);
    liberarMesa(j);
    return opcao;
}

int main(void) {
    Jogo jogo;
    int opcao = 0, temSalvo;
    while (opcao != 99) {
        temSalvo = carregar(&jogo);
        printf("\nJOGO DA MEMORIA\n1: Novo jogo\n");
        if (temSalvo) printf("2: Carregar jogo\n");
        printf("99: Sair\n");
        opcao = lerNumero();
        if (opcao == 2 && temSalvo) {
            opcao = jogar(&jogo);
            liberarMesa(&jogo);
        } else {
            if (temSalvo) liberarMesa(&jogo);
            if (opcao != 1 && opcao != 99) printf("Opcao invalida.\n");
        }
        /* A opcao 1 tambem pode vir da tela de vitoria. */
        while (opcao == 1) opcao = novoJogo(&jogo);
    }
    return 0;
}
