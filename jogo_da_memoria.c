// Jogo da memoria em console
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

// carta do tabuleiro
typedef struct {
    int figura;
    int encontrada;
} Carta;

// dados do jogo e a matriz de cartas
typedef struct {
    int linhas, colunas, pontos;
    Carta **matrizDeCartas;
} Jogo;

// pula varias linhas para tirar as cartas abertas da tela
void esconderCartasPulandoLinhas(void) {
    int linhasPuladas;
    for (linhasPuladas = 0; linhasPuladas < 40; linhasPuladas++) {
        printf("\n");
    }
}

// descarta o que sobrou na linha digitada, ate o Enter
void descartarRestoDaLinhaDigitada(void) {
    char caractere;
    caractere = ' ';
    while (caractere != '\n' && scanf("%c", &caractere) == 1);
}

// le um inteiro e repete se o usuario digitar letras, devolve -1 no fim da entrada
int lerNumeroDigitado(void) {
    int numero, resultadoDoScanf;
    resultadoDoScanf = scanf("%d", &numero);
    while (resultadoDoScanf != 1) {
        if (resultadoDoScanf == EOF) {
            return -1;
        }
        descartarRestoDaLinhaDigitada();
        printf("Digite um numero: ");
        resultadoDoScanf = scanf("%d", &numero);
    }
    descartarRestoDaLinhaDigitada();
    return numero;
}

// diz se linhas e colunas formam um dos tabuleiros permitidos
int linhasEColunasSaoValidas(int linhas, int colunas) {
    if (linhas == 3 && colunas == 6) {
        return 1;
    }
    if (linhas == 4 && colunas == 5) {
        return 1;
    }
    if (linhas == 2 && colunas == 11) {
        return 1;
    }
    return 0;
}

// escolhe linhas e colunas de acordo com o total de cartas
void definirLinhasEColunasPeloTotal(Jogo *jogo, int totalDeCartas) {
    if (totalDeCartas == 18) {
        jogo->linhas = 3;
        jogo->colunas = 6;
    } else if (totalDeCartas == 20) {
        jogo->linhas = 4;
        jogo->colunas = 5;
    } else {
        jogo->linhas = 2;
        jogo->colunas = 11;
    }
}

// aloca a matriz de cartas linha por linha
int alocarMatrizDeCartas(Jogo *jogo) {
    int linha, linhaJaAlocada;
    jogo->matrizDeCartas = malloc(jogo->linhas * sizeof(Carta *));
    if (jogo->matrizDeCartas == NULL) {
        return 0;
    }
    for (linha = 0; linha < jogo->linhas; linha++) {
        jogo->matrizDeCartas[linha] = malloc(jogo->colunas * sizeof(Carta));
        if (jogo->matrizDeCartas[linha] == NULL) {
            // libera as linhas que ja tinham sido alocadas
            for (linhaJaAlocada = 0; linhaJaAlocada < linha; linhaJaAlocada++) {
                free(jogo->matrizDeCartas[linhaJaAlocada]);
            }
            free(jogo->matrizDeCartas);
            return 0;
        }
    }
    return 1;
}

// libera a matriz de cartas
void liberarMatrizDeCartas(Jogo *jogo) {
    int linha;
    for (linha = 0; linha < jogo->linhas; linha++) {
        free(jogo->matrizDeCartas[linha]);
    }
    free(jogo->matrizDeCartas);
}

// coloca os pares na matriz de cartas e embaralha com Fisher-Yates
void colocarParesEEmbaralhar(Jogo *jogo) {
    int posicao, posicaoSorteada, totalDeCartas;
    Carta cartaTemporaria;
    totalDeCartas = jogo->linhas * jogo->colunas;
    for (posicao = 0; posicao < totalDeCartas; posicao++) {
        jogo->matrizDeCartas[posicao / jogo->colunas][posicao % jogo->colunas].figura = posicao / 2;
        jogo->matrizDeCartas[posicao / jogo->colunas][posicao % jogo->colunas].encontrada = 0;
    }
    for (posicao = totalDeCartas - 1; posicao > 0; posicao--) {
        posicaoSorteada = rand() % (posicao + 1);
        cartaTemporaria = jogo->matrizDeCartas[posicao / jogo->colunas][posicao % jogo->colunas];
        jogo->matrizDeCartas[posicao / jogo->colunas][posicao % jogo->colunas] = jogo->matrizDeCartas[posicaoSorteada / jogo->colunas][posicaoSorteada % jogo->colunas];
        jogo->matrizDeCartas[posicaoSorteada / jogo->colunas][posicaoSorteada % jogo->colunas] = cartaTemporaria;
    }
    jogo->pontos = 0;
}

// mostra o tabuleiro, carta fechada aparece como [?] com o numero dela ao lado
// as posicoes primeiraAberta e segundaAberta (de 1 em diante) aparecem com a figura
void mostrarPontosEMatriz(Jogo *jogo, int primeiraAberta, int segundaAberta) {
    int linha, coluna, numeroDaCarta;
    printf("Pontos: %d\n\n", jogo->pontos);
    for (linha = 0; linha < jogo->linhas; linha++) {
        for (coluna = 0; coluna < jogo->colunas; coluna++) {
            numeroDaCarta = linha * jogo->colunas + coluna + 1;
            if (numeroDaCarta == primeiraAberta || numeroDaCarta == segundaAberta) {
                printf("%2d[%c] ", numeroDaCarta, 'A' + jogo->matrizDeCartas[linha][coluna].figura);
            } else if (jogo->matrizDeCartas[linha][coluna].encontrada) {
                printf("  --  ");
            } else {
                printf("%2d[?] ", numeroDaCarta);
            }
        }
        printf("\n");
    }
    printf("\n");
}

// confere se todos os pares ja foram encontrados
int todosOsParesForamEncontrados(Jogo *jogo) {
    int linha, coluna;
    for (linha = 0; linha < jogo->linhas; linha++) {
        for (coluna = 0; coluna < jogo->colunas; coluna++) {
            if (jogo->matrizDeCartas[linha][coluna].encontrada == 0) {
                return 0;
            }
        }
    }
    return 1;
}

// grava o jogo no arquivo memoria.bin
void salvarJogoNoArquivo(Jogo *jogo) {
    int linha;
    FILE *arquivo = fopen("memoria.bin", "wb");
    if (arquivo == NULL) {
        printf("Nao foi possivel salvar o jogo.\n");
        return;
    }
    fwrite(&jogo->linhas, sizeof(int), 1, arquivo);
    fwrite(&jogo->colunas, sizeof(int), 1, arquivo);
    fwrite(&jogo->pontos, sizeof(int), 1, arquivo);
    for (linha = 0; linha < jogo->linhas; linha++) {
        fwrite(jogo->matrizDeCartas[linha], sizeof(Carta), jogo->colunas, arquivo);
    }
    fclose(arquivo);
}

// le o jogo salvo, devolve 1 se conseguiu carregar
int carregarJogoDoArquivo(Jogo *jogo) {
    int linha, cartasLidas;
    FILE *arquivo = fopen("memoria.bin", "rb");
    if (arquivo == NULL) {
        return 0;
    }
    if (fread(&jogo->linhas, sizeof(int), 1, arquivo) != 1 ||
        fread(&jogo->colunas, sizeof(int), 1, arquivo) != 1 ||
        fread(&jogo->pontos, sizeof(int), 1, arquivo) != 1 ||
        !linhasEColunasSaoValidas(jogo->linhas, jogo->colunas)) {
        printf("Nao foi possivel carregar o jogo salvo.\n");
        fclose(arquivo);
        return 0;
    }
    if (!alocarMatrizDeCartas(jogo)) {
        printf("Nao foi possivel carregar o jogo salvo.\n");
        fclose(arquivo);
        return 0;
    }
    for (linha = 0; linha < jogo->linhas; linha++) {
        // cada linha precisa ser lida por inteiro
        cartasLidas = fread(jogo->matrizDeCartas[linha], sizeof(Carta), jogo->colunas, arquivo);
        if (cartasLidas != jogo->colunas) {
            printf("Nao foi possivel carregar o jogo salvo.\n");
            liberarMatrizDeCartas(jogo);
            fclose(arquivo);
            return 0;
        }
    }
    fclose(arquivo);
    // jogo ja terminado nao pode ser carregado
    if (todosOsParesForamEncontrados(jogo)) {
        liberarMatrizDeCartas(jogo);
        return 0;
    }
    return 1;
}

// pergunta uma carta, devolve 0 (menu), -1 (sair) ou o numero da carta
int pedirNumeroDaCarta(Jogo *jogo, int primeiraCartaEscolhida) {
    int numeroEscolhido, totalDeCartas, linha, coluna;
    totalDeCartas = jogo->linhas * jogo->colunas;
    while (1) {
        printf("Escolha uma carta (0 menu, -1 sair): ");
        numeroEscolhido = lerNumeroDigitado();
        if (numeroEscolhido == 0 || numeroEscolhido == -1) {
            return numeroEscolhido;
        }
        if (numeroEscolhido < 1 || numeroEscolhido > totalDeCartas) {
            printf("Numero fora do tabuleiro.\n");
        } else {
            linha = (numeroEscolhido - 1) / jogo->colunas;
            coluna = (numeroEscolhido - 1) % jogo->colunas;
            if (jogo->matrizDeCartas[linha][coluna].encontrada) {
                printf("Essa carta ja foi encontrada.\n");
            } else if (numeroEscolhido == primeiraCartaEscolhida) {
                printf("Escolha uma carta diferente da primeira.\n");
            } else {
                return numeroEscolhido;
            }
        }
    }
}

// espera o Enter, devolve 1 para continuar, 0 se digitou 0 (menu) ou -1 se digitou -1 (sair)
int esperarEnterOuMenuOuSair(void) {
    char textoDigitado[10];
    char caractere;
    int tamanho, resultadoDoScanf;
    printf("Pressione Enter para continuar (0 menu, -1 sair): ");
    tamanho = 0;
    resultadoDoScanf = scanf("%c", &caractere);
    while (resultadoDoScanf == 1 && caractere != '\n') {
        if (tamanho < 9) {
            textoDigitado[tamanho] = caractere;
            tamanho++;
        }
        resultadoDoScanf = scanf("%c", &caractere);
    }
    if (resultadoDoScanf != 1 && tamanho == 0) {
        return -1;
    }
    if (tamanho == 1 && textoDigitado[0] == '0') {
        return 0;
    }
    if (tamanho == 2 && textoDigitado[0] == '-' && textoDigitado[1] == '1') {
        return -1;
    }
    return 1;
}

// joga uma rodada (duas cartas), devolve 1 para continuar, 0 para ir ao menu ou -1 para sair
int jogarUmaRodada(Jogo *jogo) {
    int primeiraCarta, segundaCarta, linhaPrimeira, colunaPrimeira, linhaSegunda, colunaSegunda;
    int escolhaNaPausa;
    esconderCartasPulandoLinhas();
    mostrarPontosEMatriz(jogo, 0, 0);
    primeiraCarta = pedirNumeroDaCarta(jogo, 0);
    if (primeiraCarta <= 0) {
        return primeiraCarta;
    }
    esconderCartasPulandoLinhas();
    mostrarPontosEMatriz(jogo, primeiraCarta, 0);
    segundaCarta = pedirNumeroDaCarta(jogo, primeiraCarta);
    if (segundaCarta <= 0) {
        return segundaCarta;
    }
    linhaPrimeira = (primeiraCarta - 1) / jogo->colunas;
    colunaPrimeira = (primeiraCarta - 1) % jogo->colunas;
    linhaSegunda = (segundaCarta - 1) / jogo->colunas;
    colunaSegunda = (segundaCarta - 1) % jogo->colunas;
    // mostra as duas cartas abertas antes de seguir
    esconderCartasPulandoLinhas();
    mostrarPontosEMatriz(jogo, primeiraCarta, segundaCarta);
    if (jogo->matrizDeCartas[linhaPrimeira][colunaPrimeira].figura == jogo->matrizDeCartas[linhaSegunda][colunaSegunda].figura) {
        printf("Acertou! +1 ponto\n");
        jogo->pontos++;
        jogo->matrizDeCartas[linhaPrimeira][colunaPrimeira].encontrada = 1;
        jogo->matrizDeCartas[linhaSegunda][colunaSegunda].encontrada = 1;
    } else {
        printf("Errou! -1 ponto\n");
        jogo->pontos--;
    }
    if (todosOsParesForamEncontrados(jogo)) {
        return 1;
    }
    salvarJogoNoArquivo(jogo);
    escolhaNaPausa = esperarEnterOuMenuOuSair();
    return escolhaNaPausa;
}

// repete as rodadas ate acabar, devolve 1 (jogar de novo), 0 (menu) ou -1 (sair)
int jogarAteTerminarPartida(Jogo *jogo) {
    int proximaAcao, opcaoEscolhida;
    proximaAcao = 1;
    while (proximaAcao == 1 && !todosOsParesForamEncontrados(jogo)) {
        proximaAcao = jogarUmaRodada(jogo);
    }
    if (proximaAcao != 1) {
        salvarJogoNoArquivo(jogo);
        return proximaAcao;
    }
    salvarJogoNoArquivo(jogo);
    printf("Fim de jogo! Pontuacao final: %d\n", jogo->pontos);
    opcaoEscolhida = 0;
    while (opcaoEscolhida < 1 || opcaoEscolhida > 3) {
        printf("1 - Jogar novamente\n2 - Menu inicial\n3 - Sair\n");
        opcaoEscolhida = lerNumeroDigitado();
        if (opcaoEscolhida == -1) {
            return -1;
        }
        if (opcaoEscolhida < 1 || opcaoEscolhida > 3) {
            printf("Opcao invalida.\n");
        }
    }
    if (opcaoEscolhida == 1) {
        return 1;
    }
    if (opcaoEscolhida == 2) {
        return 0;
    }
    return -1;
}

// pede a quantidade de cartas, cria o jogo e joga, devolve o mesmo valor de jogarAteTerminarPartida
int comecarNovoJogo(Jogo *jogo) {
    int totalDeCartas, proximaAcao;
    totalDeCartas = 0;
    while (totalDeCartas != 18 && totalDeCartas != 20 && totalDeCartas != 22) {
        printf("Quantas cartas (18, 20 ou 22)? ");
        totalDeCartas = lerNumeroDigitado();
        if (totalDeCartas == -1) {
            return -1;
        }
        if (totalDeCartas != 18 && totalDeCartas != 20 && totalDeCartas != 22) {
            printf("Quantidade invalida.\n");
        }
    }
    definirLinhasEColunasPeloTotal(jogo, totalDeCartas);
    if (!alocarMatrizDeCartas(jogo)) {
        printf("Sem memoria para criar o jogo.\n");
        return 0;
    }
    colocarParesEEmbaralhar(jogo);
    proximaAcao = jogarAteTerminarPartida(jogo);
    liberarMatrizDeCartas(jogo);
    return proximaAcao;
}

// mostra o menu inicial e devolve 1, 2 ou 3
int mostrarMenuEEscolherOpcao(int existeJogoSalvo) {
    int opcaoEscolhida;
    opcaoEscolhida = 0;
    while (1) {
        printf("\n1 - Novo jogo\n");
        if (existeJogoSalvo) {
            printf("2 - Carregar jogo\n");
        }
        printf("3 - Sair\n");
        opcaoEscolhida = lerNumeroDigitado();
        if (opcaoEscolhida == -1) {
            return 3;
        }
        if (opcaoEscolhida == 1 || opcaoEscolhida == 3 || (opcaoEscolhida == 2 && existeJogoSalvo)) {
            return opcaoEscolhida;
        }
        printf("Opcao invalida.\n");
    }
}

int main(void) {
    Jogo jogo;
    int existeJogoSalvo, opcaoEscolhida, proximaAcao;
    srand(time(NULL));
    proximaAcao = 0;
    while (proximaAcao != -1) {
        existeJogoSalvo = carregarJogoDoArquivo(&jogo);
        opcaoEscolhida = mostrarMenuEEscolherOpcao(existeJogoSalvo);
        if (opcaoEscolhida == 2) {
            proximaAcao = jogarAteTerminarPartida(&jogo);
            liberarMatrizDeCartas(&jogo);
        } else {
            // o jogo salvo nao sera usado, entao libera
            if (existeJogoSalvo) {
                liberarMatrizDeCartas(&jogo);
            }
            if (opcaoEscolhida == 1) {
                proximaAcao = comecarNovoJogo(&jogo);
            } else {
                proximaAcao = -1;
            }
        }
        // jogar novamente volta para um novo jogo
        while (proximaAcao == 1) {
            proximaAcao = comecarNovoJogo(&jogo);
        }
    }
    return 0;
}
