// jogo da memoria no terminal
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

// uma carta: qual e a figura dela e se o par ja foi achado
typedef struct {
    int figura;
    int encontrada;
} Carta;

// tudo do jogo: tamanho do tabuleiro, pontos e as cartas
typedef struct {
    int linhas, colunas, pontos;
    Carta **matrizDeCartas;
} Jogo;

// da varios enters pra empurrar o tabuleiro antigo pra cima e ninguem ver as cartas
void esconderCartasPulandoLinhas(void) {
    int linhasPuladas;
    for (linhasPuladas = 0; linhasPuladas < 40; linhasPuladas++) {
        printf("\n");
    }
}

// joga fora o que sobrou do que a pessoa digitou, ate o enter
void descartarRestoDaLinhaDigitada(void) {
    char caractere;
    caractere = ' ';
    while (caractere != '\n' && scanf("%c", &caractere) == 1);
}

// pede um numero e, se a pessoa digitar letra, pede de novo
int lerNumeroDigitado(void) {
    int numero, resultadoDoScanf;
    resultadoDoScanf = scanf("%d", &numero); // o scanf devolve 1 se leu numero e 0 se veio letra
    while (resultadoDoScanf != 1) { // enquanto nao vier um numero
        descartarRestoDaLinhaDigitada(); // tira a letra que ficou presa
        printf("Digite um numero: ");
        resultadoDoScanf = scanf("%d", &numero);
    }
    descartarRestoDaLinhaDigitada(); // tira o enter que sobrou
    return numero;
}

// ve se o tamanho do tabuleiro e um dos que a gente aceita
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

// 18 cartas vira 3x6, 20 vira 4x5 e 22 vira 2x11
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

// separa memoria pro tabuleiro: primeiro as linhas, depois as cartas de cada linha
int alocarMatrizDeCartas(Jogo *jogo) {
    int linha;
    jogo->matrizDeCartas = malloc(jogo->linhas * sizeof(Carta *)); // um ponteiro pra cada linha
    if (jogo->matrizDeCartas == NULL) { // se der NULL acabou a memoria
        return 0;
    }
    for (linha = 0; linha < jogo->linhas; linha++) {
        jogo->matrizDeCartas[linha] = malloc(jogo->colunas * sizeof(Carta)); // as cartas de cada linha
        if (jogo->matrizDeCartas[linha] == NULL) {
            return 0;
        }
    }
    return 1;
}

// devolve a memoria do tabuleiro: primeiro cada linha, depois o resto
void liberarMatrizDeCartas(Jogo *jogo) {
    int linha;
    for (linha = 0; linha < jogo->linhas; linha++) {
        free(jogo->matrizDeCartas[linha]); // primeiro solta cada linha
    }
    free(jogo->matrizDeCartas); // depois solta o vetor das linhas
}

// coloca as cartas em pares (A A B B...) e depois embaralha com Fisher-Yates
void colocarParesEEmbaralhar(Jogo *jogo) {
    int posicao, posicaoSorteada, totalDeCartas;
    Carta cartaTemporaria;
    totalDeCartas = jogo->linhas * jogo->colunas; // ex: 3 x 6 = 18
    for (posicao = 0; posicao < totalDeCartas; posicao++) {
        jogo->matrizDeCartas[posicao / jogo->colunas][posicao % jogo->colunas].figura = posicao / 2; // posicao / 2 da 0 0 1 1 2 2, entao cada figura aparece 2 vezes
        jogo->matrizDeCartas[posicao / jogo->colunas][posicao % jogo->colunas].encontrada = 0; // ninguem achou nada ainda
    }
    for (posicao = totalDeCartas - 1; posicao > 0; posicao--) { // vai da ultima carta ate a segunda
        posicaoSorteada = rand() % (posicao + 1); // sorteia de 0 ate a posicao atual
        cartaTemporaria = jogo->matrizDeCartas[posicao / jogo->colunas][posicao % jogo->colunas]; // guarda a carta atual
        jogo->matrizDeCartas[posicao / jogo->colunas][posicao % jogo->colunas] = jogo->matrizDeCartas[posicaoSorteada / jogo->colunas][posicaoSorteada % jogo->colunas]; // poe a sorteada no lugar dela
        jogo->matrizDeCartas[posicaoSorteada / jogo->colunas][posicaoSorteada % jogo->colunas] = cartaTemporaria; // poe a guardada no lugar da sorteada
    }
    jogo->pontos = 0; // comeca sem pontos
}

// desenha o tabuleiro: carta fechada aparece [?], carta achada aparece --
// as cartas primeiraAberta e segundaAberta aparecem com a letra (0 = nenhuma)
void mostrarPontosEMatriz(Jogo *jogo, int primeiraAberta, int segundaAberta) {
    int linha, coluna, numeroDaCarta;
    printf("Pontos: %d\n\n", jogo->pontos);
    for (linha = 0; linha < jogo->linhas; linha++) {
        for (coluna = 0; coluna < jogo->colunas; coluna++) {
            numeroDaCarta = linha * jogo->colunas + coluna + 1; // numero que a pessoa ve, comeca em 1
            if (numeroDaCarta == primeiraAberta || numeroDaCarta == segundaAberta) {
                printf("%2d[%c] ", numeroDaCarta, 'A' + jogo->matrizDeCartas[linha][coluna].figura); // 0 vira A, 1 vira B...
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

// ve se ainda tem alguma carta sem par, se nao tiver o jogo acabou
int todosOsParesForamEncontrados(Jogo *jogo) {
    int linha, coluna;
    for (linha = 0; linha < jogo->linhas; linha++) {
        for (coluna = 0; coluna < jogo->colunas; coluna++) {
            if (jogo->matrizDeCartas[linha][coluna].encontrada == 0) { // achou carta sem par, entao nao acabou
                return 0;
            }
        }
    }
    return 1;
}

// salva o jogo no arquivo memoria.bin pra poder continuar depois
void salvarJogoNoArquivo(Jogo *jogo) {
    int linha;
    FILE *arquivo = fopen("memoria.bin", "wb"); // w = escrever, b = binario
    if (arquivo == NULL) {
        printf("Nao foi possivel salvar o jogo.\n");
        return;
    }
    fwrite(&jogo->linhas, sizeof(int), 1, arquivo); // primeiro o tamanho e os pontos
    fwrite(&jogo->colunas, sizeof(int), 1, arquivo);
    fwrite(&jogo->pontos, sizeof(int), 1, arquivo);
    for (linha = 0; linha < jogo->linhas; linha++) {
        fwrite(jogo->matrizDeCartas[linha], sizeof(Carta), jogo->colunas, arquivo); // depois as cartas, uma linha de cada vez
    }
    fclose(arquivo); // fecha o arquivo
}

// abre o jogo salvo, devolve 1 se deu certo e 0 se nao tem ou deu problema
int carregarJogoDoArquivo(Jogo *jogo) {
    int linha, cartasLidas;
    FILE *arquivo = fopen("memoria.bin", "rb"); // r = ler, b = binario
    if (arquivo == NULL) { // nao tem jogo salvo
        return 0;
    }
    if (fread(&jogo->linhas, sizeof(int), 1, arquivo) != 1 ||
        fread(&jogo->colunas, sizeof(int), 1, arquivo) != 1 ||
        fread(&jogo->pontos, sizeof(int), 1, arquivo) != 1 ||
        !linhasEColunasSaoValidas(jogo->linhas, jogo->colunas)) { // tamanho estranho, arquivo estragado
        printf("Nao foi possivel carregar o jogo salvo.\n");
        fclose(arquivo);
        return 0;
    }
    if (!alocarMatrizDeCartas(jogo)) { // monta o tabuleiro com o tamanho lido
        printf("Nao foi possivel carregar o jogo salvo.\n");
        fclose(arquivo);
        return 0;
    }
    for (linha = 0; linha < jogo->linhas; linha++) {
        // se faltar carta na linha, o arquivo ta estragado
        cartasLidas = fread(jogo->matrizDeCartas[linha], sizeof(Carta), jogo->colunas, arquivo);
        if (cartasLidas != jogo->colunas) {
            printf("Nao foi possivel carregar o jogo salvo.\n");
            liberarMatrizDeCartas(jogo);
            fclose(arquivo);
            return 0;
        }
    }
    fclose(arquivo);
    // se o jogo salvo ja tinha acabado, nao tem o que continuar
    if (todosOsParesForamEncontrados(jogo)) {
        liberarMatrizDeCartas(jogo);
        return 0;
    }
    return 1;
}

// pergunta qual carta a pessoa quer abrir e so aceita uma carta valida
int pedirNumeroDaCarta(Jogo *jogo, int primeiraCartaEscolhida) {
    int numeroEscolhido, totalDeCartas, linha, coluna;
    totalDeCartas = jogo->linhas * jogo->colunas;
    while (1) {
        printf("Escolha uma carta (0 menu, -1 sair): ");
        numeroEscolhido = lerNumeroDigitado();
        if (numeroEscolhido == 0 || numeroEscolhido == -1) { // 0 ou -1 volta direto
            return numeroEscolhido;
        }
        if (numeroEscolhido < 1 || numeroEscolhido > totalDeCartas) { // numero que nao existe no tabuleiro
            printf("Numero fora do tabuleiro.\n");
        } else {
            linha = (numeroEscolhido - 1) / jogo->colunas; // acha a linha e a coluna da carta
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

// espera o enter pra seguir, ou 0 pra ir pro menu, ou -1 pra sair
int esperarEnterOuMenuOuSair(void) {
    char textoDigitado[10];
    char caractere;
    int tamanho, resultadoDoScanf;
    printf("Pressione Enter para continuar (0 menu, -1 sair): ");
    tamanho = 0;
    resultadoDoScanf = scanf("%c", &caractere); // le uma letra por vez ate o enter
    while (resultadoDoScanf == 1 && caractere != '\n') {
        if (tamanho < 9) { // guarda no maximo 9 letras pra nao estourar o vetor
            textoDigitado[tamanho] = caractere;
            tamanho++;
        }
        resultadoDoScanf = scanf("%c", &caractere);
    }
    if (tamanho == 1 && textoDigitado[0] == '0') { // digitou so 0
        return 0;
    }
    if (tamanho == 2 && textoDigitado[0] == '-' && textoDigitado[1] == '1') { // digitou -1
        return -1;
    }
    return 1; // so enter ou qualquer outra coisa, continua
}

// uma jogada: abre duas cartas, ve se sao iguais e soma ou tira ponto
int jogarUmaRodada(Jogo *jogo) {
    int primeiraCarta, segundaCarta, linhaPrimeira, colunaPrimeira, linhaSegunda, colunaSegunda;
    int escolhaNaPausa;
    esconderCartasPulandoLinhas();
    mostrarPontosEMatriz(jogo, 0, 0); // tudo fechado
    primeiraCarta = pedirNumeroDaCarta(jogo, 0);
    if (primeiraCarta <= 0) { // pediu menu ou sair
        return primeiraCarta;
    }
    esconderCartasPulandoLinhas();
    mostrarPontosEMatriz(jogo, primeiraCarta, 0); // mostra a primeira aberta
    segundaCarta = pedirNumeroDaCarta(jogo, primeiraCarta);
    if (segundaCarta <= 0) {
        return segundaCarta;
    }
    linhaPrimeira = (primeiraCarta - 1) / jogo->colunas;
    colunaPrimeira = (primeiraCarta - 1) % jogo->colunas;
    linhaSegunda = (segundaCarta - 1) / jogo->colunas;
    colunaSegunda = (segundaCarta - 1) % jogo->colunas;
    // mostra as duas cartas viradas pra pessoa ver
    esconderCartasPulandoLinhas();
    mostrarPontosEMatriz(jogo, primeiraCarta, segundaCarta);
    if (jogo->matrizDeCartas[linhaPrimeira][colunaPrimeira].figura == jogo->matrizDeCartas[linhaSegunda][colunaSegunda].figura) { // as duas tem a mesma figura?
        printf("Acertou! +1 ponto\n");
        jogo->pontos++;
        jogo->matrizDeCartas[linhaPrimeira][colunaPrimeira].encontrada = 1; // marca o par como achado
        jogo->matrizDeCartas[linhaSegunda][colunaSegunda].encontrada = 1;
    } else {
        printf("Errou! -1 ponto\n");
        jogo->pontos--;
    }
    if (todosOsParesForamEncontrados(jogo)) { // achou o ultimo par, vai direto pro fim
        return 1;
    }
    salvarJogoNoArquivo(jogo); // salva depois de toda jogada
    escolhaNaPausa = esperarEnterOuMenuOuSair();
    return escolhaNaPausa;
}

// fica jogando ate achar todos os pares e no fim pergunta o que fazer
int jogarAteTerminarPartida(Jogo *jogo) {
    int proximaAcao, opcaoEscolhida;
    proximaAcao = 1;
    while (proximaAcao == 1 && !todosOsParesForamEncontrados(jogo)) { // joga enquanto nao pediu pra sair e ainda tem par
        proximaAcao = jogarUmaRodada(jogo);
    }
    if (proximaAcao != 1) { // pediu menu ou sair no meio do jogo
        salvarJogoNoArquivo(jogo);
        return proximaAcao;
    }
    salvarJogoNoArquivo(jogo);
    printf("Fim de jogo! Pontuacao final: %d\n", jogo->pontos); // chegou aqui, achou todos os pares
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

// pergunta quantas cartas, monta o tabuleiro e comeca a partida
int comecarNovoJogo(Jogo *jogo) {
    int totalDeCartas, proximaAcao;
    totalDeCartas = 0;
    while (totalDeCartas != 18 && totalDeCartas != 20 && totalDeCartas != 22) { // repete ate digitar 18, 20 ou 22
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
    liberarMatrizDeCartas(jogo); // terminou, solta a memoria
    return proximaAcao;
}

// mostra o menu e so deixa escolher uma opcao que existe
int mostrarMenuEEscolherOpcao(int existeJogoSalvo) {
    int opcaoEscolhida;
    opcaoEscolhida = 0;
    while (1) {
        printf("\n1 - Novo jogo\n");
        if (existeJogoSalvo) { // so mostra carregar se tiver jogo salvo
            printf("2 - Carregar jogo\n");
        }
        printf("3 - Sair\n");
        opcaoEscolhida = lerNumeroDigitado();
        if (opcaoEscolhida == -1) { // -1 tambem sai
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
    srand(time(NULL)); // usa a hora pra cada partida ser diferente
    proximaAcao = 0;
    while (proximaAcao != -1) { // roda ate a pessoa escolher sair
        existeJogoSalvo = carregarJogoDoArquivo(&jogo); // ve se tem jogo salvo
        opcaoEscolhida = mostrarMenuEEscolherOpcao(existeJogoSalvo);
        if (opcaoEscolhida == 2) { // continuar o jogo salvo
            proximaAcao = jogarAteTerminarPartida(&jogo);
            liberarMatrizDeCartas(&jogo);
        } else {
            // a pessoa nao quis continuar o jogo salvo, entao libera a memoria dele
            if (existeJogoSalvo) {
                liberarMatrizDeCartas(&jogo);
            }
            if (opcaoEscolhida == 1) {
                proximaAcao = comecarNovoJogo(&jogo);
            } else {
                proximaAcao = -1;
            }
        }
        // se escolheu jogar de novo, comeca outra partida
        while (proximaAcao == 1) {
            proximaAcao = comecarNovoJogo(&jogo);
        }
    }
    return 0;
}
