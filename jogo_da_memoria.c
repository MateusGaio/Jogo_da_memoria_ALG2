/* Jogo da memoria - Algoritmos II. Interface Win32 em C.
   gcc jogo_da_memoria.c -mwindows -lgdi32 -o jogo_da_memoria.exe */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

enum {
    ID_TAMANHO = 100, ID_SEMENTE, ID_NOVO, ID_CARREGAR, ID_MENU,
    ID_CARTA = 200, TEMPO_CARTAS = 1
};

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

typedef struct {
    Jogo jogo;
    HWND cartas[22];
    HFONT texto, titulo, simbolo;
    const wchar_t *mensagem;
    int emJogo, temSalvo;
    int primeiraVisivel, segundaVisivel;
} Interface;

/* O campo aceita ate quatro digitos. */
int lerNumero(HWND campo) {
    wchar_t texto[5];
    int i, numero = 0;
    int digitos = GetWindowTextW(campo, texto, 5);
    if (digitos == 0) return -1;
    for (i = 0; i < digitos; i++) {
        if (texto[i] < L'0' || texto[i] > L'9') return -1;
        numero = numero * 10 + (texto[i] - L'0');
    }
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
    j->mesa = NULL;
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

void mostrarMesa(Interface *ui, HWND janela, HDC tela, const DRAWITEMSTRUCT *item) {
    static const wchar_t figuras[] = L"\u25C6\u25B2\u2605\u2665\u25CF\u25A0\u271A\u273F\u263E\u2600\u2663";
    static const COLORREF cores[] = {
        RGB(83, 50, 143), RGB(138, 55, 20), RGB(128, 80, 0),
        RGB(153, 40, 79), RGB(2, 104, 111), RGB(38, 79, 148),
        RGB(148, 51, 38), RGB(129, 50, 124), RGB(70, 57, 126),
        RGB(153, 68, 0), RGB(23, 96, 60)
    };
    const COLORREF fundo = RGB(20, 22, 34);
    const COLORREF painel = RGB(30, 33, 50);
    const COLORREF texto = RGB(240, 241, 252);
    const COLORREF suave = RGB(178, 185, 212);
    const COLORREF destaque = RGB(169, 241, 204);
    Jogo *j = &ui->jogo;
    wchar_t rotulo[64];
    RECT area;
    int dc = SaveDC(tela);
    SetBkMode(tela, TRANSPARENT);
    SelectObject(tela, GetStockObject(DC_BRUSH));
    SelectObject(tela, GetStockObject(DC_PEN));

    if (item != NULL) {
        int i = (int)item->CtlID - ID_CARTA;
        COLORREF face, borda, tinta;
        int foco = (item->itemState & ODS_FOCUS) != 0;
        int pressionado = (item->itemState & ODS_SELECTED) != 0;
        area = item->rcItem;

        SetDCBrushColor(tela, painel);
        FillRect(tela, &area, GetStockObject(DC_BRUSH));
        SelectObject(tela, ui->texto);
        if (i >= 0 && i < j->total && ui->emJogo) {
            Carta carta = j->mesa[i / 2][i % 2];
            int aberta = carta.encontrada || i == j->primeira ||
                         i == ui->primeiraVisivel || i == ui->segundaVisivel;
            face = pressionado ? RGB(74, 72, 123) : RGB(53, 53, 90);
            borda = RGB(103, 100, 160);
            tinta = RGB(214, 202, 255);
            if (aberta) {
                face = carta.encontrada ? RGB(209, 246, 226) : RGB(245, 240, 255);
                borda = carta.encontrada ? RGB(107, 187, 146) : RGB(187, 158, 250);
                tinta = cores[carta.figura];
            }
            SetDCBrushColor(tela, face);
            SetDCPenColor(tela, foco ? destaque : borda);
            RoundRect(tela, area.left + 1, area.top + 1, area.right - 1, area.bottom - 1, 16, 16);
            SetTextColor(tela, tinta);
            swprintf(rotulo, 64, L"%02d", i + 1);
            TextOutW(tela, area.left + 9, area.top + 5, rotulo, 2);
            if (carta.encontrada)
                TextOutW(tela, area.right - 18, area.top + 4, L"\u2713", 1);
            SelectObject(tela, ui->simbolo);
            area.top += 8;
            DrawTextW(tela, aberta ? &figuras[carta.figura] : L"?", 1, &area,
                      DT_SINGLELINE | DT_CENTER | DT_VCENTER);
        } else {
            int indisponivel = (item->itemState & ODS_DISABLED) != 0;
            int principal = item->CtlID == ID_NOVO;
            face = RGB(48, 52, 75);
            borda = RGB(80, 88, 119);
            tinta = indisponivel ? RGB(126, 135, 166) : texto;
            if (principal) {
                face = pressionado ? RGB(125, 203, 164) : destaque;
                tinta = fundo;
            } else if (pressionado) {
                face = RGB(62, 68, 98);
            }
            SetDCBrushColor(tela, face);
            SetDCPenColor(tela, foco ? RGB(205, 181, 255) : borda);
            RoundRect(tela, area.left, area.top, area.right, area.bottom, 10, 10);
            GetWindowTextW(item->hwndItem, rotulo, 64);
            SetTextColor(tela, tinta);
            DrawTextW(tela, rotulo, -1, &area, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
        }
        RestoreDC(tela, dc);
        return;
    }

    GetClientRect(janela, &area);
    SetDCBrushColor(tela, fundo);
    FillRect(tela, &area, GetStockObject(DC_BRUSH));
    SetDCBrushColor(tela, painel);
    SetDCPenColor(tela, RGB(55, 61, 88));
    RoundRect(tela, 24, 105, 220, 525, 18, 18);
    RoundRect(tela, 238, 105, 876, 525, 18, 18);
    RoundRect(tela, 642, 26, 751, 68, 16, 16);
    RoundRect(tela, 765, 26, 876, 68, 16, 16);

    SelectObject(tela, ui->titulo);
    SetTextColor(tela, texto);
    TextOutW(tela, 24, 25, L"Jogo da mem\u00F3ria", 15);
    SelectObject(tela, ui->texto);
    SetTextColor(tela, suave);
    TextOutW(tela, 43, 137, L"Quantidade de cartas", 20);
    TextOutW(tela, 43, 215, L"Embaralhar (100\u20139999)", 21);
    SetTextColor(tela, destaque);
    {
        int pares = 0;
        RECT pontos = {642, 26, 751, 68};
        RECT placar = {765, 26, 876, 68};
        if (ui->emJogo) {
            for (int i = 0; i < j->total; i++)
                pares += j->mesa[i / 2][i % 2].encontrada;
        }
        swprintf(rotulo, 64, L"Pontos  %d", ui->emJogo ? j->pontos : 0);
        DrawTextW(tela, rotulo, -1, &pontos, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
        swprintf(rotulo, 64, L"Pares  %d/%d", pares / 2, ui->emJogo ? j->total / 2 : 0);
        DrawTextW(tela, rotulo, -1, &placar, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
    }
    if (!ui->emJogo) {
        RECT mesa = {238, 105, 876, 525};
        SelectObject(tela, ui->titulo);
        SetTextColor(tela, texto);
        DrawTextW(tela, L"Mesa de jogo", -1, &mesa, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
    }
    SelectObject(tela, ui->texto);
    SetTextColor(tela, suave);
    TextOutW(tela, 24, 548, ui->mensagem, lstrlenW(ui->mensagem));
    RestoreDC(tela, dc);
}

int terminou(Jogo *j) {
    int i;
    for (i = 0; i < j->total; i++)
        if (j->mesa[i / 2][i % 2].encontrada == 0) return 0;
    return 1;
}

/* O arquivo guarda uma identificacao, tres inteiros e, para cada carta,
   sua figura e seu estado. Assim a matriz pode ser reconstruida ao carregar. */
int salvar(Jogo *j) {
    int i, ok;
    int dados[3] = {j->total, j->pontos, j->primeira};
    wchar_t temporario[48];
    FILE *arq;
    swprintf(temporario, 48, L"memoria.%lu.tmp", (unsigned long)GetCurrentProcessId());
    arq = _wfopen(temporario, L"wb");
    if (arq == NULL) return 0;
    ok = fwrite("MEM1", sizeof(char), 4, arq) == 4;
    if (ok) ok = fwrite(dados, sizeof(int), 3, arq) == 3;
    for (i = 0; ok && i < j->total; i++) {
        Carta c = j->mesa[i / 2][i % 2];
        if (fputc(c.figura, arq) == EOF || fputc(c.encontrada, arq) == EOF)
            ok = 0;
    }
    if (fclose(arq) == 0 && ok &&
        MoveFileExW(temporario, L"memoria.bin", MOVEFILE_REPLACE_EXISTING)) return 1;
    DeleteFileW(temporario);
    return 0;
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

int novoJogo(Interface *ui, int n, int numero) {
    Jogo nova;
    if (!tamanhoValido(n) || numero < 100 || numero > 9999) {
        ui->mensagem = L"Escolha a quantidade de cartas e um n\u00FAmero entre 100 e 9999.";
        return 0;
    }
    if (!criarMesa(&nova, n)) {
        ui->mensagem = L"Mem\u00F3ria insuficiente para iniciar a partida.";
        return 0;
    }
    distribuir(&nova, numero);
    if (ui->emJogo) liberarMesa(&ui->jogo);
    ui->jogo = nova;
    ui->mensagem = salvar(&ui->jogo) ? L"Escolha a primeira carta."
                                   : L"Falha ao salvar. A partida pode continuar.";
    return 1;
}

/* Trata cliques, resolve pares e mantem cartas diferentes abertas por um instante. */
LRESULT CALLBACK jogar(HWND janela, UINT mensagem, WPARAM wParam, LPARAM lParam) {
    Interface *ui = (Interface *)GetWindowLongPtrW(janela, GWLP_USERDATA);
    int mudarMesa = 0;
    HWND proximoFoco = NULL;
    Jogo *j;

    if (mensagem == WM_NCCREATE) {
        const CREATESTRUCTW *criacao = (const CREATESTRUCTW *)lParam;
        SetWindowLongPtrW(janela, GWLP_USERDATA, (LONG_PTR)criacao->lpCreateParams);
    }
    if (ui == NULL) return DefWindowProcW(janela, mensagem, wParam, lParam);
    j = &ui->jogo;

    switch (mensagem) {
    case WM_CREATE: {
        static const struct {
            const wchar_t *classe, *rotulo;
            DWORD estilo, borda;
            int id, y, altura;
        } controles[] = {
            {L"COMBOBOX", L"", CBS_DROPDOWNLIST, 0, ID_TAMANHO, 163, 145},
            {L"EDIT", L"", ES_NUMBER | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, ID_SEMENTE, 240, 28},
            {L"BUTTON", L"Novo jogo", BS_OWNERDRAW, 0, ID_NOVO, 296, 41},
            {L"BUTTON", L"Carregar partida", BS_OWNERDRAW, 0, ID_CARREGAR, 347, 41},
            {L"BUTTON", L"Voltar ao menu", BS_OWNERDRAW, 0, ID_MENU, 398, 41}
        };
        const CREATESTRUCTW *criacao = (const CREATESTRUCTW *)lParam;
        HINSTANCE instancia = criacao->hInstance;
        wchar_t semente[5];
        HWND tamanho, campo;
        ui->texto = CreateFontW(-16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
        ui->titulo = CreateFontW(-32, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
        ui->simbolo = CreateFontW(-34, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                  0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI Symbol");
        ui->primeiraVisivel = ui->segundaVisivel = -1;
        for (size_t i = 0; i < sizeof controles / sizeof controles[0]; i++) {
            HWND controle = CreateWindowExW(controles[i].borda, controles[i].classe, controles[i].rotulo,
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | controles[i].estilo,
                43, controles[i].y, 158, controles[i].altura, janela,
                (HMENU)(INT_PTR)controles[i].id, instancia, NULL);
            if (controle == NULL) return -1;
            SendMessageW(controle, WM_SETFONT, (WPARAM)ui->texto, FALSE);
        }
        tamanho = GetDlgItem(janela, ID_TAMANHO);
        SendMessageW(tamanho, CB_ADDSTRING, 0, (LPARAM)L"18");
        SendMessageW(tamanho, CB_ADDSTRING, 0, (LPARAM)L"20");
        SendMessageW(tamanho, CB_ADDSTRING, 0, (LPARAM)L"22");
        SendMessageW(tamanho, CB_SETCURSEL, 0, 0);
        campo = GetDlgItem(janela, ID_SEMENTE);
        SendMessageW(campo, EM_SETLIMITTEXT, 4, 0);
        swprintf(semente, 5, L"%u", (unsigned)(GetTickCount64() % 9900 + 100));
        SetWindowTextW(campo, semente);
        for (int i = 0; i < 22; i++) {
            ui->cartas[i] = CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW,
                0, 0, 0, 0, janela, (HMENU)(INT_PTR)(ID_CARTA + i), instancia, NULL);
            if (ui->cartas[i] == NULL) return -1;
        }
        ui->temSalvo = carregar(j);
        if (ui->temSalvo) liberarMesa(j);
        ui->mensagem = ui->temSalvo ? L"Inicie um jogo ou carregue a partida salva."
                                    : L"Escolha a quantidade de cartas e inicie um novo jogo.";
        EnableWindow(GetDlgItem(janela, ID_CARREGAR), ui->temSalvo);
        EnableWindow(GetDlgItem(janela, ID_MENU), FALSE);
        return 0;
    }
    case WM_COMMAND: {
        int comando = LOWORD(wParam);
        if (HIWORD(wParam) != BN_CLICKED) return 0;
        if (comando == ID_NOVO) {
            int escolha = (int)SendDlgItemMessageW(janela, ID_TAMANHO, CB_GETCURSEL, 0, 0);
            int numero = lerNumero(GetDlgItem(janela, ID_SEMENTE));
            if (!novoJogo(ui, escolha < 0 ? 0 : 18 + 2 * escolha, numero)) {
                InvalidateRect(janela, NULL, FALSE);
                return 0;
            }
            ui->emJogo = 1;
            mudarMesa = 1;
            proximoFoco = ui->cartas[0];
        } else if (comando == ID_CARREGAR && !ui->emJogo) {
            ui->temSalvo = carregar(j);
            ui->emJogo = ui->temSalvo;
            ui->mensagem = L"Nenhuma partida dispon\u00EDvel para carregar.";
            if (ui->emJogo) {
                SendDlgItemMessageW(janela, ID_TAMANHO, CB_SETCURSEL, (j->total - 18) / 2, 0);
                ui->mensagem = j->primeira < 0 ? L"Partida carregada. Escolha a primeira carta."
                                              : L"Partida carregada. Escolha a segunda carta.";
                for (int i = 0; i < j->total; i++) {
                    if (!j->mesa[i / 2][i % 2].encontrada && i != j->primeira) {
                        proximoFoco = ui->cartas[i];
                        break;
                    }
                }
            } else {
                proximoFoco = GetDlgItem(janela, ID_NOVO);
            }
            mudarMesa = 1;
        } else if (comando == ID_MENU && ui->emJogo) {
            ui->temSalvo = !terminou(j);
            if (ui->temSalvo && !salvar(j)) {
                ui->mensagem = L"Falha ao salvar. A partida continua aberta.";
                InvalidateRect(janela, NULL, FALSE);
                return 0;
            }
            liberarMesa(j);
            ui->emJogo = 0;
            ui->mensagem = ui->temSalvo ? L"Partida salva. Voc\u00EA pode continuar quando quiser."
                                        : L"Escolha a quantidade de cartas e inicie um novo jogo.";
            mudarMesa = 1;
            proximoFoco = GetDlgItem(janela, ui->temSalvo ? ID_CARREGAR : ID_NOVO);
        } else if (ui->emJogo && comando >= ID_CARTA && comando < ID_CARTA + j->total) {
            int b = comando - ID_CARTA;
            Carta *segunda = &j->mesa[b / 2][b % 2];
            if (ui->segundaVisivel >= 0 || b == j->primeira || segunda->encontrada) return 0;
            if (j->primeira < 0) {
                j->primeira = b;
                ui->mensagem = L"Escolha a segunda carta.";
            } else {
                int a = j->primeira;
                Carta *primeira = &j->mesa[a / 2][a % 2];
                j->primeira = -1;
                if (primeira->figura == segunda->figura) {
                    primeira->encontrada = segunda->encontrada = 1;
                    j->pontos++;
                    ui->mensagem = L"Par encontrado. +1 ponto.";
                    proximoFoco = GetDlgItem(janela, ID_NOVO);
                    for (int i = 0; i < j->total; i++) {
                        int seguinte = (b + 1 + i) % j->total;
                        if (!j->mesa[seguinte / 2][seguinte % 2].encontrada) {
                            proximoFoco = ui->cartas[seguinte];
                            break;
                        }
                    }
                    if (terminou(j)) ui->mensagem = L"Voc\u00EA encontrou todos os pares!";
                } else {
                    j->pontos--;
                    ui->mensagem = L"Cartas diferentes. -1 ponto.";
                    if (SetTimer(janela, TEMPO_CARTAS, 950, NULL)) {
                        ui->primeiraVisivel = a;
                        ui->segundaVisivel = b;
                    }
                }
            }
            if (!salvar(j)) ui->mensagem = L"Falha ao salvar. A partida pode continuar.";
        } else {
            return 0;
        }
        break;
    }
    case WM_TIMER:
        if (wParam != TEMPO_CARTAS || ui->segundaVisivel < 0) return 0;
        KillTimer(janela, TEMPO_CARTAS);
        ui->primeiraVisivel = ui->segundaVisivel = -1;
        break;
    case WM_DRAWITEM: {
        const DRAWITEMSTRUCT *item = (const DRAWITEMSTRUCT *)lParam;
        mostrarMesa(ui, janela, item->hDC, item);
        return TRUE;
    }
    case WM_PAINT: {
        PAINTSTRUCT area;
        HDC tela = BeginPaint(janela, &area);
        mostrarMesa(ui, janela, tela, NULL);
        EndPaint(janela, &area);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_CLOSE:
        if (ui->emJogo && !salvar(j) &&
            MessageBoxW(janela, L"Falha ao salvar. Sair mesmo assim?", L"Jogo da mem\u00F3ria",
                        MB_OKCANCEL | MB_ICONWARNING) != IDOK) return 0;
        DestroyWindow(janela);
        return 0;
    case WM_DESTROY:
        if (ui->emJogo) liberarMesa(j);
        DeleteObject(ui->texto);
        DeleteObject(ui->titulo);
        DeleteObject(ui->simbolo);
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(janela, mensagem, wParam, lParam);
    }

    if (mudarMesa) {
        KillTimer(janela, TEMPO_CARTAS);
        ui->primeiraVisivel = ui->segundaVisivel = -1;
        EnableWindow(GetDlgItem(janela, ID_CARREGAR), !ui->emJogo && ui->temSalvo);
        EnableWindow(GetDlgItem(janela, ID_MENU), ui->emJogo);
        for (int i = 0; i < 22; i++) {
            if (ui->emJogo && i < j->total) {
                int colunas = j->total == 20 ? 5 : 6;
                int linhas = (j->total + colunas - 1) / colunas;
                int restantes = j->total - (i / colunas) * colunas;
                int naLinha = restantes < colunas ? restantes : colunas;
                int largura = naLinha * 86 + (naLinha - 1) * 10;
                int altura = linhas * 83 + (linhas - 1) * 11;
                int x = 557 - largura / 2 + (i % colunas) * 96;
                int y = 315 - altura / 2 + (i / colunas) * 94;
                MoveWindow(ui->cartas[i], x, y, 86, 83, FALSE);
                ShowWindow(ui->cartas[i], SW_SHOWNA);
            } else {
                ShowWindow(ui->cartas[i], SW_HIDE);
            }
        }
    }
    if (ui->emJogo) {
        for (int i = 0; i < j->total; i++) {
            const Carta *carta = &j->mesa[i / 2][i % 2];
            const wchar_t *estado = L"oculta";
            wchar_t rotulo[48];
            if (carta->encontrada) estado = L"par encontrado";
            else if (i == j->primeira || i == ui->primeiraVisivel || i == ui->segundaVisivel)
                estado = L"aberta";
            swprintf(rotulo, 48, L"Carta %d, %ls", i + 1, estado);
            SetWindowTextW(ui->cartas[i], rotulo);
            EnableWindow(ui->cartas[i], !carta->encontrada);
            InvalidateRect(ui->cartas[i], NULL, FALSE);
        }
    }
    if (proximoFoco != NULL) SetFocus(proximoFoco);
    InvalidateRect(janela, NULL, FALSE);
    return 0;
}

int main(void) {
    Interface ui = {0};
    HINSTANCE instancia = GetModuleHandleW(NULL);
    WNDCLASSW classe = {0};
    DWORD estilo = WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    RECT area = {0, 0, 900, 585};
    MSG evento;
    HWND janela;
    BOOL resultado;

    classe.lpfnWndProc = jogar;
    classe.hInstance = instancia;
    classe.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));
    classe.lpszClassName = L"JogoDaMemoriaALG2";
    if (!RegisterClassW(&classe)) return 1;
    AdjustWindowRect(&area, estilo, FALSE);
    janela = CreateWindowExW(0, classe.lpszClassName, L"Jogo da mem\u00F3ria", estilo,
                            CW_USEDEFAULT, CW_USEDEFAULT, area.right - area.left, area.bottom - area.top,
                            NULL, NULL, instancia, &ui);
    if (janela == NULL) return 1;
    ShowWindow(janela, SW_SHOW);
    SetFocus(GetDlgItem(janela, ID_NOVO));
    while ((resultado = GetMessageW(&evento, NULL, 0, 0)) > 0) {
        if (!IsDialogMessageW(janela, &evento)) {
            TranslateMessage(&evento);
            DispatchMessageW(&evento);
        }
    }
    return resultado < 0 ? 1 : (int)evento.wParam;
}
