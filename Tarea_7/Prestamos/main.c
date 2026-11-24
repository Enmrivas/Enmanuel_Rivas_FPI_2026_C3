/*
 * ============================================================================
 *  PRESTAMOS - Gestion de prestamos de vehiculos
 *  Proyecto final - Fundamentos de Programacion
 *
 *  Compilar:  gcc -std=c99 -Wall -Wextra main.c -o Prestamos.exe
 *  Requiere:  Windows 10 o superior con soporte de secuencias ANSI (VT).
 * ============================================================================
 */

#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>
#include <windows.h>
#include <conio.h>

/* ==========================================================================
 * 1. Constantes y tipos base
 * ========================================================================== */

#define MAX_CLIENTES        100
#define MAX_PRESTAMOS       500
#define MAX_MESES           120
#define MAX_LINEAS_REPORTE  5000
#define MAX_ANCHO_REPORTE   200
#define MAX_ADVERTENCIAS    8
#define MAX_CAMPOS_FORM     12
#define MAX_SALIDA          (1024 * 1024)
#define ARCHIVO_DATOS       "datos.json"
#define ARCHIVO_TEMPORAL    "datos.tmp.json"

#define MIN_ANCHO           80
#define MIN_ALTO            24

/* Colores ANSI (16 tonos) */
#define C_RESET       "\x1b[0m"
#define C_BORDE       "\x1b[90m"
#define C_TITULO      "\x1b[1;36m"
#define C_ACENTO      "\x1b[1;35m"
#define C_TEXTO       "\x1b[0;37m"
#define C_TENUE       "\x1b[90m"
#define C_ENCABEZADO  "\x1b[1;37m"
#define C_EXITO       "\x1b[1;32m"
#define C_ERROR       "\x1b[1;31m"
#define C_AVISO       "\x1b[1;33m"
#define C_SELECCION   "\x1b[7;36m"
#define C_CAMPO       "\x1b[100;97m"
#define C_CAMPO_ACT   "\x1b[44;97m"
#define C_ESTADO      "\x1b[46;30m"
#define C_ESTADO_OK   "\x1b[42;30m"
#define C_ESTADO_ERR  "\x1b[41;97m"
#define C_ESTADO_AVI  "\x1b[43;30m"

typedef struct {
    char cedula[20];
    char nombre[60];
    char telefono[20];
    char direccion[100];
    char email[60];
} Cliente;

typedef struct {
    int id;
    char cedula[20];
    char marca[30];
    char modelo[30];
    int anio;
    char placa[15];
    double valorVehiculo;
    double precio;
    double avance;
    int meses;
    double tasaAnual;
} Prestamo;

typedef struct {
    int indice;
    int offset;
} ListaUI;

typedef enum {
    PANTALLA_MENU,
    PANTALLA_CLIENTES,
    PANTALLA_PRESTAMOS,
    PANTALLA_REPORTES,
    PANTALLA_PAGER,
    PANTALLA_SALIR
} Pantalla;

typedef enum {
    MODAL_NINGUNO,
    MODAL_CLIENTE,
    MODAL_CONFIRMAR_CLIENTE,
    MODAL_PRESTAMO,
    MODAL_CONFIRMAR_PRESTAMO,
    MODAL_PICKER,
    MODAL_BUSQUEDA,
    MODAL_ADVERTENCIAS
} Modal;

typedef enum { CAMPO_TEXTO, CAMPO_ENTERO, CAMPO_DECIMAL } TipoCampo;

typedef struct {
    const char *etiqueta;
    char valor[120];
    int maximo;
    TipoCampo tipo;
    int obligatorio;
    int soloLectura;
} Campo;

typedef struct {
    char titulo[80];
    Campo campos[MAX_CAMPOS_FORM];
    int total;
    int activo;
    int cursor;
    char error[180];
    int modo;                 /* 0 cliente nuevo, 1 cliente editar, 2 prestamo */
    int indiceCliente;
} Formulario;

typedef enum {
    MENSAJE_INFO,
    MENSAJE_EXITO,
    MENSAJE_ERROR,
    MENSAJE_AVISO
} TipoMensaje;

typedef enum {
    TECLA_NINGUNA = 0,
    TECLA_ARRIBA,
    TECLA_ABAJO,
    TECLA_IZQUIERDA,
    TECLA_DERECHA,
    TECLA_INICIO,
    TECLA_FIN,
    TECLA_REPAG,
    TECLA_AVPAG,
    TECLA_ENTER,
    TECLA_ESC,
    TECLA_TAB,
    TECLA_BACKSPACE,
    TECLA_DELETE,
    TECLA_TEXTO,
    TECLA_SALIR
} TipoTecla;

typedef struct {
    Cliente clientes[MAX_CLIENTES];
    int totalClientes;
    Prestamo prestamos[MAX_PRESTAMOS];
    int totalPrestamos;
    int siguienteId;

    Pantalla pantalla;
    Pantalla pagerRetorno;
    int seleccionMenu;
    int seleccionReportes;

    ListaUI listaClientes;
    ListaUI listaPrestamos;
    char filtroCedula[20];
    char filtroNombre[60];
    int vistaPrestamos[MAX_PRESTAMOS];
    int totalVistaPrestamos;

    Modal modal;
    Formulario formulario;
    int indiceBorrado;
    int indicePrestamoBorrado;

    int pickerModo;           /* 0 crear prestamo, 1 reporte cliente, 2 filtrar */
    int pickerSeleccion;
    int pickerOffset;
    int pickerTodos;

    int busquedaModo;         /* 0 clientes, 1 prestamos, 2 reporte por ID */
    char busqueda[64];
    int busquedaCursor;
    char busquedaError[150];

    char lineasReporte[MAX_LINEAS_REPORTE][MAX_ANCHO_REPORTE];
    int totalLineasReporte;
    int pagerOffset;
    char pagerTitulo[100];

    char advertencias[MAX_ADVERTENCIAS][220];
    int totalAdvertencias;

    char mensaje[220];
    TipoMensaje tipoMensaje;
    int modificado;

    int ancho;
    int alto;

    char teclaTexto[8];
    int teclaBytes;
} App;

static App g;

/* Terminal */
static HANDLE hSalida = INVALID_HANDLE_VALUE;
static HANDLE hEntrada = INVALID_HANDLE_VALUE;
static DWORD modoSalidaOriginal = 0;
static DWORD modoEntradaOriginal = 0;
static UINT cpSalidaOriginal = 0;
static UINT cpEntradaOriginal = 0;
static int terminalActiva = 0;

/* Salida por cuadro */
static char bufferSalida[MAX_SALIDA];
static size_t lenSalida = 0;

/* Cursor de edición */
static int cursorVisible = 0;
static int cursorFila = 1;
static int cursorColumna = 1;

/* ==========================================================================
 * 2. Utilidades de texto, UTF-8, numeros y dinero
 * ========================================================================== */

static void copiarTexto(char *destino, size_t tam, const char *origen)
{
    if (tam == 0) return;
    if (origen == NULL) origen = "";
    strncpy(destino, origen, tam - 1);
    destino[tam - 1] = '\0';
}

static void recortarEspacios(char *texto)
{
    char *ini;
    char *fin;
    if (texto == NULL) return;
    ini = texto;
    while (*ini && isspace((unsigned char)*ini)) ini++;
    if (ini != texto) memmove(texto, ini, strlen(ini) + 1);
    fin = texto + strlen(texto);
    while (fin > texto && isspace((unsigned char)fin[-1])) fin--;
    *fin = '\0';
}

static int esVacio(const char *texto)
{
    return texto == NULL || texto[0] == '\0';
}

static int minusculaAscii(int c)
{
    if (c >= 'A' && c <= 'Z') return c + ('a' - 'A');
    return c;
}

static int compararSinMayusculas(const char *a, const char *b)
{
    while (*a && *b) {
        int ca = minusculaAscii((unsigned char)*a);
        int cb = minusculaAscii((unsigned char)*b);
        if (ca != cb) return ca - cb;
        a++;
        b++;
    }
    return minusculaAscii((unsigned char)*a) - minusculaAscii((unsigned char)*b);
}

static int contieneSinMayusculas(const char *texto, const char *aguja)
{
    size_t nAguja = strlen(aguja);
    size_t nTexto = strlen(texto);
    size_t i;
    if (nAguja == 0) return 1;
    if (nAguja > nTexto) return 0;
    for (i = 0; i + nAguja <= nTexto; i++) {
        size_t j;
        int igual = 1;
        for (j = 0; j < nAguja; j++) {
            int ca = minusculaAscii((unsigned char)texto[i + j]);
            int cb = minusculaAscii((unsigned char)aguja[j]);
            if (ca != cb) { igual = 0; break; }
        }
        if (igual) return 1;
    }
    return 0;
}

/* Devuelve la cantidad de bytes de la secuencia UTF-8 que empieza en s.
 * Si la secuencia es invalida devuelve 1 para poder avanzar sin bloquear. */
static int utf8BytesDeChar(const char *s)
{
    unsigned char c = (unsigned char)s[0];
    if (c < 0x80) return 1;
    if (c >= 0xC2 && c <= 0xDF) {
        if ((unsigned char)s[1] >= 0x80 && (unsigned char)s[1] <= 0xBF) return 2;
        return 1;
    }
    if (c >= 0xE0 && c <= 0xEF) {
        if ((unsigned char)s[1] >= 0x80 && (unsigned char)s[1] <= 0xBF &&
            (unsigned char)s[2] >= 0x80 && (unsigned char)s[2] <= 0xBF) return 3;
        return 1;
    }
    if (c >= 0xF0 && c <= 0xF4) {
        if ((unsigned char)s[1] >= 0x80 && (unsigned char)s[1] <= 0xBF &&
            (unsigned char)s[2] >= 0x80 && (unsigned char)s[2] <= 0xBF &&
            (unsigned char)s[3] >= 0x80 && (unsigned char)s[3] <= 0xBF) return 4;
        return 1;
    }
    return 1;
}

static int utf8Largo(const char *texto)
{
    int n = 0;
    const char *p = texto ? texto : "";
    while (*p) {
        int b = utf8BytesDeChar(p);
        p += b;
        n++;
    }
    return n;
}

/* Cantidad de bytes antes de la posicion, retrocediendo un caracter. */
static int utf8BytesAntes(const char *texto, int pos)
{
    int i;
    if (pos <= 0) return 0;
    i = pos - 1;
    while (i > 0 && ((unsigned char)texto[i] & 0xC0) == 0x80) i--;
    return pos - i;
}

static int utf8BytesSiguiente(const char *texto, int pos)
{
    if (texto[pos] == '\0') return 0;
    return utf8BytesDeChar(texto + pos);
}

/* Byte en el que comienza el caracter que ocupa la columna indicada. */
static int utf8BytesParaColumnas(const char *texto, int columnas)
{
    int usadas = 0;
    int pos = 0;
    while (texto[pos] && usadas < columnas) {
        pos += utf8BytesDeChar(texto + pos);
        usadas++;
    }
    return pos;
}

static void utf8Recortar(const char *origen, int maxColumnas, char *destino, size_t tam)
{
    int usadas = 0;
    size_t pos = 0;
    if (tam == 0) return;
    if (origen == NULL) origen = "";
    while (origen[pos] && usadas < maxColumnas) {
        int b = utf8BytesDeChar(origen + pos);
        if (pos + (size_t)b >= tam) break;
        memcpy(destino + pos, origen + pos, (size_t)b);
        pos += (size_t)b;
        usadas++;
    }
    destino[pos] = '\0';
}

static double redondear2(double valor)
{
    if (valor >= 0.0) {
        return (double)((long long)(valor * 100.0 + 0.5)) / 100.0;
    }
    return -(double)((long long)(-valor * 100.0 + 0.5)) / 100.0;
}

/* Formatea un monto como RD$ 1,234,567.80 (o -RD$ 2,500.00). */
static void formatearMonto(double monto, char *salida, size_t tam)
{
    long long centavos;
    long long entero;
    int cent;
    int negativo;
    char digitos[32];
    char agrupado[40];
    int nDigitos = 0;
    int i;
    int pos = 0;

    if (tam == 0) return;
    if (monto < 0.0) {
        negativo = 1;
        centavos = (long long)(-monto * 100.0 + 0.5);
    } else {
        negativo = 0;
        centavos = (long long)(monto * 100.0 + 0.5);
    }
    entero = centavos / 100;
    cent = (int)(centavos % 100);

    if (entero == 0) {
        digitos[nDigitos++] = '0';
    } else {
        while (entero > 0 && nDigitos < (int)sizeof(digitos) - 1) {
            digitos[nDigitos++] = (char)('0' + (int)(entero % 10));
            entero /= 10;
        }
    }

    for (i = nDigitos - 1; i >= 0; i--) {
        if (i != nDigitos - 1 && (i + 1) % 3 == 0) agrupado[pos++] = ',';
        agrupado[pos++] = digitos[i];
    }
    agrupado[pos] = '\0';

    snprintf(salida, tam, "%sRD$ %s.%02d", negativo ? "-" : "", agrupado, cent);
}

static int parseEntero(const char *texto, int *resultado)
{
    char *fin = NULL;
    long valor;
    if (texto == NULL || texto[0] == '\0') return 0;
    valor = strtol(texto, &fin, 10);
    if (fin == texto || *fin != '\0') return 0;
    if (valor < -2147483647L || valor > 2147483647L) return 0;
    *resultado = (int)valor;
    return 1;
}

static int parseDecimal(const char *texto, double *resultado)
{
    char copia[80];
    char *fin = NULL;
    double valor;
    size_t i;
    if (texto == NULL || texto[0] == '\0') return 0;
    if (strlen(texto) >= sizeof(copia)) return 0;
    for (i = 0; texto[i] != '\0'; i++) {
        copia[i] = (texto[i] == ',') ? '.' : texto[i];
    }
    copia[i] = '\0';
    if (copia[0] == '\0') return 0;
    valor = strtod(copia, &fin);
    if (fin == copia || *fin != '\0') return 0;
    *resultado = valor;
    return 1;
}

/* ==========================================================================
 * 3. Salida por cuadro y primitivas de dibujo
 * ========================================================================== */

static void salidaIniciar(void)
{
    lenSalida = 0;
}

static void salidaChar(char c)
{
    if (lenSalida + 1 < MAX_SALIDA) {
        bufferSalida[lenSalida++] = c;
    }
}

static void salidaAgregar(const char *texto)
{
    size_t n;
    if (texto == NULL) return;
    n = strlen(texto);
    if (lenSalida + n >= MAX_SALIDA) n = MAX_SALIDA - 1 - lenSalida;
    if (n > 0) {
        memcpy(bufferSalida + lenSalida, texto, n);
        lenSalida += n;
    }
}

static void salidaAgregarN(const char *texto, int n)
{
    size_t tam;
    if (texto == NULL || n <= 0) return;
    tam = (size_t)n;
    if (lenSalida + tam >= MAX_SALIDA) tam = MAX_SALIDA - 1 - lenSalida;
    if (tam > 0) {
        memcpy(bufferSalida + lenSalida, texto, tam);
        lenSalida += tam;
    }
}

static void salidaFormato(const char *formato, ...)
{
    va_list ap;
    int disponible;
    int n;
    if (formato == NULL) return;
    disponible = (int)(MAX_SALIDA - lenSalida);
    if (disponible <= 1) return;
    va_start(ap, formato);
    n = vsnprintf(bufferSalida + lenSalida, (size_t)disponible, formato, ap);
    va_end(ap);
    if (n < 0) return;
    if (n >= disponible) {
        lenSalida = MAX_SALIDA - 1;
    } else {
        lenSalida += (size_t)n;
    }
}

static void presentar(void)
{
    if (lenSalida > 0) {
        fwrite(bufferSalida, 1, lenSalida, stdout);
        fflush(stdout);
    }
    lenSalida = 0;
}

static void mover(int fila, int col)
{
    if (fila < 1) fila = 1;
    if (col < 1) col = 1;
    salidaFormato("\x1b[%d;%dH", fila, col);
}

static void color(const char *codigo)
{
    salidaAgregar(codigo);
}

static void rellenar(int fila, int col, int ancho, int alto)
{
    int f;
    int c;
    for (f = 0; f < alto; f++) {
        mover(fila + f, col);
        for (c = 0; c < ancho; c++) salidaChar(' ');
    }
}

/* Escribe texto recortado a un ancho de columnas y rellena el resto. */
static void textoEn(int fila, int col, int ancho, const char *texto)
{
    int usadas = 0;
    const char *p;
    if (ancho <= 0) return;
    mover(fila, col);
    p = texto ? texto : "";
    while (*p && usadas < ancho) {
        unsigned char c = (unsigned char)*p;
        int b;
        if (c == '\n' || c == '\r') break;
        if (c < 32) { p++; continue; }
        b = utf8BytesDeChar(p);
        if (usadas + 1 > ancho) break;
        salidaAgregarN(p, b);
        p += b;
        usadas++;
    }
    while (usadas < ancho) {
        salidaChar(' ');
        usadas++;
    }
}

static void textoColorEn(int fila, int col, int ancho, const char *codigo, const char *texto)
{
    color(codigo);
    textoEn(fila, col, ancho, texto);
    color(C_RESET);
}

/* Escribe texto con fondo de seleccion y rellena toda la fila. */
static void textoSeleccionEn(int fila, int col, int ancho, const char *texto)
{
    color(C_SELECCION);
    textoEn(fila, col, ancho, texto);
    color(C_RESET);
}

static void dibujarRegla(int fila)
{
    int i;
    color(C_TENUE);
    mover(fila, 1);
    for (i = 0; i < g.ancho; i++) salidaChar('-');
    color(C_RESET);
}

static void dibujarCaja(int fila, int col, int ancho, int alto, const char *titulo)
{
    int i;
    int r;
    if (ancho < 4 || alto < 3) return;

    color(C_BORDE);
    mover(fila, col);
    salidaChar('+');
    if (titulo != NULL && titulo[0] != '\0') {
        char t[80];
        int tv;
        int guiones;
        utf8Recortar(titulo, ancho - 8, t, sizeof(t));
        tv = utf8Largo(t);
        salidaAgregar("-- ");
        color(C_TITULO);
        salidaAgregar(t);
        color(C_BORDE);
        salidaChar(' ');
        guiones = ancho - 6 - tv;
        for (i = 0; i < guiones; i++) salidaChar('-');
    } else {
        for (i = 0; i < ancho - 2; i++) salidaChar('-');
    }
    salidaChar('+');

    for (r = fila + 1; r < fila + alto - 1; r++) {
        mover(r, col);
        salidaChar('|');
        mover(r, col + ancho - 1);
        salidaChar('|');
    }

    mover(fila + alto - 1, col);
    salidaChar('+');
    for (i = 0; i < ancho - 2; i++) salidaChar('-');
    salidaChar('+');
    color(C_RESET);
}

/* ==========================================================================
 * 4. Terminal: inicio, restauracion, tamano y lectura de teclas
 * ========================================================================== */

static void restaurarTerminal(void)
{
    if (!terminalActiva) return;
    salidaIniciar();
    salidaAgregar("\x1b[?25h\x1b[0m\x1b[?1049l");
    presentar();
    if (hEntrada != INVALID_HANDLE_VALUE) SetConsoleMode(hEntrada, modoEntradaOriginal);
    if (hSalida != INVALID_HANDLE_VALUE) SetConsoleMode(hSalida, modoSalidaOriginal);
    if (cpEntradaOriginal != 0) SetConsoleCP(cpEntradaOriginal);
    if (cpSalidaOriginal != 0) SetConsoleOutputCP(cpSalidaOriginal);
    terminalActiva = 0;
}

static int iniciarTerminal(void)
{
    DWORD modoSalida;
    DWORD modoEntrada;

    hSalida = GetStdHandle(STD_OUTPUT_HANDLE);
    hEntrada = GetStdHandle(STD_INPUT_HANDLE);
    if (hSalida == INVALID_HANDLE_VALUE || hSalida == NULL) return 0;
    if (!GetConsoleMode(hSalida, &modoSalidaOriginal)) return 0;

    modoSalida = modoSalidaOriginal | ENABLE_VIRTUAL_TERMINAL_PROCESSING | ENABLE_PROCESSED_OUTPUT;
    if (!SetConsoleMode(hSalida, modoSalida)) {
        return 0;
    }

    if (hEntrada != INVALID_HANDLE_VALUE && hEntrada != NULL) {
        if (GetConsoleMode(hEntrada, &modoEntradaOriginal)) {
            modoEntrada = modoEntradaOriginal;
            modoEntrada &= ~ENABLE_PROCESSED_INPUT;
            modoEntrada &= ~ENABLE_LINE_INPUT;
            modoEntrada &= ~ENABLE_ECHO_INPUT;
            modoEntrada |= ENABLE_EXTENDED_FLAGS;
            modoEntrada &= ~ENABLE_QUICK_EDIT_MODE;
            SetConsoleMode(hEntrada, modoEntrada);
        }
    }

    cpSalidaOriginal = GetConsoleOutputCP();
    cpEntradaOriginal = GetConsoleCP();
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    SetConsoleTitleA("Prestamos - Gestion de vehiculos");

    terminalActiva = 1;
    atexit(restaurarTerminal);
    salidaIniciar();
    salidaAgregar("\x1b[?1049h\x1b[?25l\x1b[2J\x1b[H");
    presentar();
    return 1;
}

static void obtenerTamano(int *ancho, int *alto)
{
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info)) {
        *ancho = info.srWindow.Right - info.srWindow.Left + 1;
        *alto = info.srWindow.Bottom - info.srWindow.Top + 1;
    } else {
        *ancho = 80;
        *alto = 24;
    }
    if (*ancho < 1) *ancho = 1;
    if (*alto < 1) *alto = 1;
}

static int verificarTamano(void)
{
    for (;;) {
        int a;
        int h;
        int fila;
        char linea[100];
        obtenerTamano(&a, &h);
        g.ancho = a;
        g.alto = h;
        if (a >= MIN_ANCHO && h >= MIN_ALTO) return 1;

        salidaIniciar();
        salidaAgregar("\x1b[?25l\x1b[2J\x1b[H");
        fila = h / 2 - 2;
        if (fila < 1) fila = 1;
        textoColorEn(fila, 1, a, C_ERROR, "  TERMINAL DEMASIADO PEQUENA");
        snprintf(linea, sizeof(linea), "  Se requieren al menos %d columnas y %d filas.", MIN_ANCHO, MIN_ALTO);
        textoColorEn(fila + 1, 1, a, C_TEXTO, linea);
        snprintf(linea, sizeof(linea), "  Tamano actual: %d x %d", a, h);
        textoColorEn(fila + 2, 1, a, C_TEXTO, linea);
        textoColorEn(fila + 3, 1, a, C_AVISO, "  Redimensione la ventana y presione una tecla.");
        textoColorEn(fila + 4, 1, a, C_TENUE, "  Ctrl+C para salir.");
        presentar();

        {
            int c = _getch();
            if (c == 3) {
                g.pantalla = PANTALLA_SALIR;
                return 0;
            }
        }
    }
}

static TipoTecla leerTecla(char *texto, int *bytes)
{
    int c;
    *bytes = 0;
    c = _getch();

    if (c == 0 || c == 224) {
        int c2 = _getch();
        if (c == 224 && c2 >= 0x80 && c2 <= 0xBF) {
            int c3 = _getch();
            if (c3 >= 0x80 && c3 <= 0xBF) {
                texto[0] = (char)c;
                texto[1] = (char)c2;
                texto[2] = (char)c3;
                *bytes = 3;
                return TECLA_TEXTO;
            }
            return TECLA_NINGUNA;
        }
        switch (c2) {
            case 72: return TECLA_ARRIBA;
            case 80: return TECLA_ABAJO;
            case 75: return TECLA_IZQUIERDA;
            case 77: return TECLA_DERECHA;
            case 71: return TECLA_INICIO;
            case 79: return TECLA_FIN;
            case 73: return TECLA_REPAG;
            case 81: return TECLA_AVPAG;
            case 83: return TECLA_DELETE;
            default: return TECLA_NINGUNA;
        }
    }

    if (c == 3) return TECLA_SALIR;
    if (c == 13 || c == 10) return TECLA_ENTER;
    if (c == 27) return TECLA_ESC;
    if (c == 9) return TECLA_TAB;
    if (c == 8 || c == 127) return TECLA_BACKSPACE;

    if (c >= 0x80) {
        int extra = 0;
        int i;
        unsigned char uc = (unsigned char)c;
        if (uc >= 0xC2 && uc <= 0xDF) extra = 1;
        else if (uc >= 0xE0 && uc <= 0xEF) extra = 2;
        else if (uc >= 0xF0 && uc <= 0xF4) extra = 3;
        else return TECLA_NINGUNA;

        texto[0] = (char)c;
        for (i = 0; i < extra; i++) {
            int siguiente = _getch();
            if (siguiente < 0x80 || siguiente > 0xBF) return TECLA_NINGUNA;
            texto[i + 1] = (char)siguiente;
        }
        *bytes = extra + 1;
        return TECLA_TEXTO;
    }

    if (c >= 32 && c <= 126) {
        texto[0] = (char)c;
        *bytes = 1;
        return TECLA_TEXTO;
    }

    return TECLA_NINGUNA;
}

/* ==========================================================================
 * 5. Edicion de campos de texto
 * ========================================================================== */

static int textoInsertar(char *buffer, int *cursor, int maximo, const char *entrada, int bytes)
{
    int largo = (int)strlen(buffer);
    if (bytes <= 0) return 0;
    if (largo + bytes >= maximo) return 0;
    memmove(buffer + *cursor + bytes, buffer + *cursor, (size_t)(largo - *cursor + 1));
    memcpy(buffer + *cursor, entrada, (size_t)bytes);
    *cursor += bytes;
    return 1;
}

static void textoBorrarAtras(char *buffer, int *cursor)
{
    int bytes;
    if (*cursor <= 0) return;
    bytes = utf8BytesAntes(buffer, *cursor);
    memmove(buffer + *cursor - bytes, buffer + *cursor, strlen(buffer + *cursor) + 1);
    *cursor -= bytes;
}

static void textoBorrarAdelante(char *buffer, int *cursor)
{
    int largo;
    int bytes;
    if (buffer[*cursor] == '\0') return;
    largo = (int)strlen(buffer);
    bytes = utf8BytesSiguiente(buffer, *cursor);
    memmove(buffer + *cursor, buffer + *cursor + bytes, (size_t)(largo - *cursor - bytes + 1));
}

static void textoMoverIzquierda(const char *buffer, int *cursor)
{
    if (*cursor > 0) *cursor -= utf8BytesAntes(buffer, *cursor);
}

static void textoMoverDerecha(const char *buffer, int *cursor)
{
    if (buffer[*cursor] != '\0') *cursor += utf8BytesSiguiente(buffer, *cursor);
}

static void textoAlInicio(int *cursor)
{
    *cursor = 0;
}

static void textoAlFinal(const char *buffer, int *cursor)
{
    *cursor = (int)strlen(buffer);
}

static int esCaracterNumericoPermitido(const Campo *campo, const char *texto, int bytes, int cursor)
{
    int i;
    if (campo->tipo == CAMPO_TEXTO) return 1;
    for (i = 0; i < bytes; i++) {
        unsigned char c = (unsigned char)texto[i];
        if (campo->tipo == CAMPO_ENTERO) {
            if (c < '0' || c > '9') return 0;
        } else {
            if (c >= '0' && c <= '9') continue;
            if (c == '.' || c == ',') {
                if (strchr(campo->valor, '.') != NULL || strchr(campo->valor, ',') != NULL) return 0;
                continue;
            }
            return 0;
        }
    }
    (void)cursor;
    return 1;
}

/* ==========================================================================
 * 6. Mensajes y utilidades de datos
 * ========================================================================== */

static void ponerMensaje(int tipo, const char *formato, ...)
{
    va_list ap;
    char texto[220];
    va_start(ap, formato);
    vsnprintf(texto, sizeof(texto), formato, ap);
    va_end(ap);
    copiarTexto(g.mensaje, sizeof(g.mensaje), texto);
    g.tipoMensaje = (TipoMensaje)tipo;
}

static void limpiarMensaje(void)
{
    g.mensaje[0] = '\0';
    g.tipoMensaje = MENSAJE_INFO;
}

static int buscarClientePorCedula(const char *cedula)
{
    int i;
    for (i = 0; i < g.totalClientes; i++) {
        if (strcmp(g.clientes[i].cedula, cedula) == 0) return i;
    }
    return -1;
}

static int contarPrestamosDeCliente(const char *cedula)
{
    int i;
    int total = 0;
    for (i = 0; i < g.totalPrestamos; i++) {
        if (strcmp(g.prestamos[i].cedula, cedula) == 0) total++;
    }
    return total;
}

static int indicePrestamoPorId(int id)
{
    int i;
    for (i = 0; i < g.totalPrestamos; i++) {
        if (g.prestamos[i].id == id) return i;
    }
    return -1;
}

static void refrescarVistaPrestamos(void)
{
    int i;
    int total = 0;
    for (i = 0; i < g.totalPrestamos; i++) {
        if (g.filtroCedula[0] == '\0' || strcmp(g.prestamos[i].cedula, g.filtroCedula) == 0) {
            g.vistaPrestamos[total++] = i;
        }
    }
    g.totalVistaPrestamos = total;
    if (total == 0) {
        g.listaPrestamos.indice = 0;
        g.listaPrestamos.offset = 0;
    } else {
        if (g.listaPrestamos.indice >= total) g.listaPrestamos.indice = total - 1;
        if (g.listaPrestamos.indice < 0) g.listaPrestamos.indice = 0;
    }
}

static int indicePrestamoDeVista(int posicion)
{
    if (posicion < 0 || posicion >= g.totalVistaPrestamos) return -1;
    return g.vistaPrestamos[posicion];
}

static void asegurarSeleccion(ListaUI *lista, int total)
{
    if (total <= 0) {
        lista->indice = 0;
        lista->offset = 0;
        return;
    }
    if (lista->indice < 0) lista->indice = 0;
    if (lista->indice >= total) lista->indice = total - 1;
}

static void ajustarOffset(ListaUI *lista, int visibles)
{
    if (visibles < 1) visibles = 1;
    if (lista->indice < lista->offset) lista->offset = lista->indice;
    if (lista->indice >= lista->offset + visibles) lista->offset = lista->indice - visibles + 1;
    if (lista->offset < 0) lista->offset = 0;
}

/* ==========================================================================
 * 7. Declaraciones adelantadas
 * ========================================================================== */

static void dibujar(void);
static void procesarTecla(TipoTecla tecla);
static int guardarDatos(void);
static void cargarDatos(void);
static void dibujarModal(void);
static void manejarModal(TipoTecla tecla);
static void abrirPager(const char *titulo, Pantalla retorno);
static void generarReporteCliente(int indiceCliente);
static void generarReporteGeneral(void);
static void generarReportePrestamo(int indicePrestamo);
static void refrescarVistaPrestamos(void);
static void abrirPicker(int modo);

/* ==========================================================================
 * 8. Constructor de lineas y pantallas principales
 * ========================================================================== */

typedef struct {
    char texto[300];
    size_t largo;
} Linea;

static void lineaIniciar(Linea *linea)
{
    linea->largo = 0;
    linea->texto[0] = '\0';
}

static void lineaAgregar(Linea *linea, const char *texto)
{
    size_t n = strlen(texto);
    if (linea->largo + n >= sizeof(linea->texto)) n = sizeof(linea->texto) - 1 - linea->largo;
    if (n > 0) {
        memcpy(linea->texto + linea->largo, texto, n);
        linea->largo += n;
        linea->texto[linea->largo] = '\0';
    }
}

static void lineaRecorte(Linea *linea, const char *texto, int columnas)
{
    char temp[200];
    utf8Recortar(texto, columnas, temp, sizeof(temp));
    lineaAgregar(linea, temp);
}

static void lineaEspacios(Linea *linea, int columnas)
{
    int i;
    for (i = 0; i < columnas; i++) lineaAgregar(linea, " ");
}

static void lineaHasta(Linea *linea, int columna)
{
    int actual = utf8Largo(linea->texto);
    if (actual < columna) lineaEspacios(linea, columna - actual);
}

static int seccionActual(void)
{
    switch (g.pantalla) {
        case PANTALLA_CLIENTES: return 0;
        case PANTALLA_PRESTAMOS: return 1;
        case PANTALLA_REPORTES: return 2;
        case PANTALLA_PAGER:
            if (g.pagerRetorno == PANTALLA_CLIENTES) return 0;
            if (g.pagerRetorno == PANTALLA_PRESTAMOS) return 1;
            return 2;
        case PANTALLA_MENU:
        default:
            return g.seleccionMenu;
    }
}

static const char *nombrePantalla(void)
{
    switch (g.pantalla) {
        case PANTALLA_CLIENTES: return "Clientes";
        case PANTALLA_PRESTAMOS: return "Préstamos";
        case PANTALLA_REPORTES: return "Reportes";
        case PANTALLA_PAGER: return "Reporte";
        case PANTALLA_MENU:
        default: return "Inicio";
    }
}

static const char *atajosPantalla(void)
{
    if (g.modal == MODAL_CLIENTE || g.modal == MODAL_PRESTAMO)
        return "Tab Campo   Enter Siguiente   Esc Cancelar";
    if (g.modal == MODAL_BUSQUEDA)
        return "Enter Buscar   Esc Cancelar";
    if (g.modal == MODAL_PICKER)
        return "↑↓ Mover   Enter Elegir   Esc Cancelar";
    if (g.modal == MODAL_CONFIRMAR_CLIENTE || g.modal == MODAL_CONFIRMAR_PRESTAMO)
        return "S Confirmar   N / Esc Cancelar";
    if (g.modal == MODAL_ADVERTENCIAS)
        return "Enter / Esc Cerrar";

    switch (g.pantalla) {
        case PANTALLA_CLIENTES:
            return "↑↓ Mover   Enter Ver   n Nuevo   e Editar   d Borrar   / Buscar   Esc Menú";
        case PANTALLA_PRESTAMOS:
            return "↑↓ Mover   Enter Tabla   n Nuevo   d Borrar   f Filtrar   / Buscar   Esc Menú";
        case PANTALLA_REPORTES:
            return "↑↓ Elegir   Enter Abrir   Esc Menú";
        case PANTALLA_PAGER:
            return "↑↓ Mover   PgUp/PgDn   Home/End   Esc Volver";
        case PANTALLA_MENU:
        default:
            return "↑↓ Mover   Enter Abrir   q Salir";
    }
}

static void dibujarEncabezado(void)
{
    char derecha[80];
    int largoDer;
    int largoIzq;
    const char *titulo = "PRÉSTAMOS";

    rellenar(1, 1, g.ancho, 1);
    textoColorEn(1, 2, utf8Largo(titulo), C_TITULO, titulo);
    largoIzq = 2 + utf8Largo(titulo) + 3;
    if (g.ancho > largoIzq + 12) {
        textoColorEn(1, largoIzq, 20, C_TENUE, "· Gestión de vehículos");
    }

    snprintf(derecha, sizeof(derecha), "[ %s ]", nombrePantalla());
    largoDer = utf8Largo(derecha);
    if (g.ancho > largoDer + 4) {
        textoColorEn(1, g.ancho - largoDer, largoDer, C_ACENTO, derecha);
    }
    dibujarRegla(2);
}

static void dibujarSidebar(void)
{
    static const char *items[] = { "Clientes", "Préstamos", "Reportes", "Salir" };
    int altoPanel = g.alto - 4;
    int activo = seccionActual();
    int i;
    int fila;
    char linea[80];

    dibujarCaja(3, 1, 20, altoPanel, "Menú");
    for (i = 0; i < 4; i++) {
        fila = 5 + i * 2;
        if (fila >= 3 + altoPanel - 1) break;
        if (i == activo) {
            snprintf(linea, sizeof(linea), " > %s", items[i]);
            textoSeleccionEn(fila, 2, 18, linea);
        } else {
            snprintf(linea, sizeof(linea), "   %s", items[i]);
            textoColorEn(fila, 2, 18, C_TEXTO, linea);
        }
    }

    fila = 3 + altoPanel - 5;
    if (fila > 13) {
        snprintf(linea, sizeof(linea), " Clientes: %d", g.totalClientes);
        textoColorEn(fila, 2, 18, C_TENUE, linea);
        snprintf(linea, sizeof(linea), " Préstamos: %d", g.totalPrestamos);
        textoColorEn(fila + 1, 2, 18, C_TENUE, linea);
    }
}

static void dibujarMenu(void)
{
    int col = 24;
    int ancho = g.ancho - 25;
    int fila = 5;
    char linea[120];
    char monto[64];
    double totalFinanciado = 0.0;
    int i;

    dibujarCaja(3, 22, g.ancho - 21, g.alto - 4, "Inicio");
    if (ancho < 20) return;

    textoColorEn(fila, col, ancho, C_TITULO, "Sistema de préstamos de vehículos");
    fila++;
    textoColorEn(fila, col, ancho, C_TENUE, "Administre clientes, préstamos y reportes desde la terminal.");
    fila += 2;

    for (i = 0; i < g.totalPrestamos; i++) {
        totalFinanciado += g.prestamos[i].precio - g.prestamos[i].avance;
    }
    formatearMonto(totalFinanciado, monto, sizeof(monto));

    textoColorEn(fila, col, ancho, C_ENCABEZADO, "RESUMEN");
    fila++;
    snprintf(linea, sizeof(linea), "Clientes registrados:  %d", g.totalClientes);
    textoColorEn(fila++, col, ancho, C_TEXTO, linea);
    snprintf(linea, sizeof(linea), "Préstamos registrados: %d", g.totalPrestamos);
    textoColorEn(fila++, col, ancho, C_TEXTO, linea);
    snprintf(linea, sizeof(linea), "Monto financiado:      %s", monto);
    textoColorEn(fila++, col, ancho, C_TEXTO, linea);
    fila++;

    textoColorEn(fila, col, ancho, C_ENCABEZADO, "SECCIONES");
    fila++;
    textoColorEn(fila++, col, ancho, C_TEXTO, "Clientes   Alta, edición, borrado y búsqueda.");
    textoColorEn(fila++, col, ancho, C_TEXTO, "Préstamos  Registro de vehículos y condiciones.");
    textoColorEn(fila++, col, ancho, C_TEXTO, "Reportes   Tablas de amortización y resúmenes.");
    fila++;
    textoColorEn(fila, col, ancho, C_TENUE, "Use las flechas del menú lateral y presione Enter.");
    if (fila + 2 <= g.alto - 3) {
        textoColorEn(fila + 2, col, ancho, C_TENUE, "Los datos se guardan automáticamente en datos.json.");
    }
}

static void dibujarClientes(void)
{
    int col = 24;
    int ancho = g.ancho - 25;
    int visibles = g.alto - 8;
    int i;
    int fila;
    char linea[200];

    dibujarCaja(3, 22, g.ancho - 21, g.alto - 4, "Clientes");
    if (ancho < 30) return;

    textoColorEn(4, col, ancho, C_ENCABEZADO, "CEDULA          NOMBRE                   TELÉFONO");
    if (g.totalClientes == 0) {
        textoColorEn(6, col, ancho, C_AVISO, "No hay clientes registrados.");
        textoColorEn(7, col, ancho, C_TENUE, "Presione 'n' para crear el primero.");
    } else {
        asegurarSeleccion(&g.listaClientes, g.totalClientes);
        ajustarOffset(&g.listaClientes, visibles);
        for (i = g.listaClientes.offset; i < g.totalClientes && i < g.listaClientes.offset + visibles; i++) {
            Linea l;
            fila = 5 + (i - g.listaClientes.offset);
            lineaIniciar(&l);
            lineaRecorte(&l, g.clientes[i].cedula, 15);
            lineaHasta(&l, 16);
            lineaRecorte(&l, g.clientes[i].nombre, 24);
            lineaHasta(&l, 41);
            lineaRecorte(&l, g.clientes[i].telefono, 14);
            lineaHasta(&l, ancho);
            if (i == g.listaClientes.indice) {
                textoSeleccionEn(fila, col, ancho, l.texto);
            } else {
                textoColorEn(fila, col, ancho, C_TEXTO, l.texto);
            }
        }
    }

    snprintf(linea, sizeof(linea), "%d cliente%s registrado%s",
             g.totalClientes, g.totalClientes == 1 ? "" : "s", g.totalClientes == 1 ? "" : "s");
    textoColorEn(g.alto - 3, col, ancho, C_TENUE, linea);
}

static void dibujarPrestamos(void)
{
    int col = 24;
    int ancho = g.ancho - 25;
    int visibles = (g.alto - 8) / 2;
    int i;
    int fila;
    char linea[220];
    char monto[64];
    char cuota[64];
    char plazo[16];
    char tasa[24];

    dibujarCaja(3, 22, g.ancho - 21, g.alto - 4, "Préstamos");
    if (ancho < 30) return;

    if (g.filtroCedula[0] != '\0') {
        snprintf(linea, sizeof(linea), "Filtro: %s   (f para quitar el filtro)", g.filtroNombre);
        textoColorEn(4, col, ancho, C_ACENTO, linea);
    } else {
        textoColorEn(4, col, ancho, C_TENUE, "Mostrando todos los préstamos. Use 'f' para filtrar por cliente.");
    }

    if (g.totalVistaPrestamos == 0) {
        if (g.filtroCedula[0] != '\0') {
            textoColorEn(6, col, ancho, C_AVISO, "Este cliente no tiene préstamos registrados.");
        } else {
            textoColorEn(6, col, ancho, C_AVISO, "No hay préstamos registrados.");
            textoColorEn(7, col, ancho, C_TENUE, "Presione 'n' para crear uno.");
        }
    } else {
        asegurarSeleccion(&g.listaPrestamos, g.totalVistaPrestamos);
        ajustarOffset(&g.listaPrestamos, visibles);
        for (i = g.listaPrestamos.offset; i < g.totalVistaPrestamos && i < g.listaPrestamos.offset + visibles; i++) {
            int idx = g.vistaPrestamos[i];
            int idxCliente = buscarClientePorCedula(g.prestamos[idx].cedula);
            const char *nombre = idxCliente >= 0 ? g.clientes[idxCliente].nombre : g.prestamos[idx].cedula;
            double financiado = g.prestamos[idx].precio - g.prestamos[idx].avance;
            Linea l1;
            Linea l2;

            fila = 5 + (i - g.listaPrestamos.offset) * 2;
            formatearMonto(financiado, monto, sizeof(monto));
            snprintf(plazo, sizeof(plazo), "%dm", g.prestamos[idx].meses);
            snprintf(tasa, sizeof(tasa), "%.2f%%", g.prestamos[idx].tasaAnual);

            lineaIniciar(&l1);
            lineaAgregar(&l1, "#");
            snprintf(linea, sizeof(linea), "%d", g.prestamos[idx].id);
            lineaAgregar(&l1, linea);
            lineaHasta(&l1, 5);
            lineaRecorte(&l1, nombre, 22);
            lineaHasta(&l1, 28);
            snprintf(linea, sizeof(linea), "%s %s %d", g.prestamos[idx].marca,
                     g.prestamos[idx].modelo, g.prestamos[idx].anio);
            lineaRecorte(&l1, linea, ancho - 28);
            lineaHasta(&l1, ancho);

            lineaIniciar(&l2);
            lineaAgregar(&l2, "   ");
            lineaAgregar(&l2, plazo);
            lineaAgregar(&l2, " ");
            lineaAgregar(&l2, tasa);
            lineaAgregar(&l2, " ");
            lineaAgregar(&l2, monto);
            lineaAgregar(&l2, "  Cuota ");
            {
                double p = g.prestamos[idx].precio - g.prestamos[idx].avance;
                int n = g.prestamos[idx].meses;
                double ia = g.prestamos[idx].tasaAnual / 100.0 / 12.0;
                double c;
                if (n <= 0) {
                    c = 0.0;
                } else if (ia == 0.0) {
                    c = p / n;
                } else {
                    double factor = 1.0;
                    int k;
                    for (k = 0; k < n; k++) factor *= (1.0 + ia);
                    c = p * ia * factor / (factor - 1.0);
                }
                formatearMonto(redondear2(c), cuota, sizeof(cuota));
                lineaAgregar(&l2, cuota);
            }
            lineaHasta(&l2, ancho);

            if (i == g.listaPrestamos.indice) {
                textoSeleccionEn(fila, col, ancho, l1.texto);
                textoSeleccionEn(fila + 1, col, ancho, l2.texto);
            } else {
                textoColorEn(fila, col, ancho, C_ENCABEZADO, l1.texto);
                textoColorEn(fila + 1, col, ancho, C_TENUE, l2.texto);
            }
        }
    }

    snprintf(linea, sizeof(linea), "%d préstamo%s en la vista",
             g.totalVistaPrestamos, g.totalVistaPrestamos == 1 ? "" : "s");
    textoColorEn(g.alto - 3, col, ancho, C_TENUE, linea);
}

static void dibujarReportes(void)
{
    static const char *opciones[] = {
        "Préstamos por cliente",
        "Resumen general",
        "Tabla de amortización por ID"
    };
    static const char *descripciones[] = {
        "Datos del cliente, sus préstamos y la tabla completa de pagos.",
        "Préstamos agrupados por cliente con totales generales.",
        "Condiciones y tabla mensual de un préstamo específico."
    };
    int col = 24;
    int ancho = g.ancho - 25;
    int i;

    dibujarCaja(3, 22, g.ancho - 21, g.alto - 4, "Reportes");
    if (ancho < 20) return;

    textoColorEn(4, col, ancho, C_TENUE, "Seleccione un reporte y presione Enter.");
    for (i = 0; i < 3; i++) {
        int fila = 6 + i * 3;
        char texto[140];
        snprintf(texto, sizeof(texto), "  %s", opciones[i]);
        if (i == g.seleccionReportes) {
            textoSeleccionEn(fila, col, ancho, texto);
        } else {
            textoColorEn(fila, col, ancho, C_TEXTO, texto);
        }
        textoColorEn(fila + 1, col, ancho, C_TENUE, descripciones[i]);
    }
}

static void dibujarPager(void)
{
    int visibles = g.alto - 6;
    int col = 3;
    int ancho = g.ancho - 4;
    int i;
    int maxOffset;

    dibujarCaja(3, 1, g.ancho, g.alto - 4, g.pagerTitulo);
    if (ancho < 10) return;

    if (g.totalLineasReporte == 0) {
        textoColorEn(6, col, ancho, C_AVISO, "El reporte no tiene contenido.");
        return;
    }

    if (visibles < 1) visibles = 1;
    maxOffset = g.totalLineasReporte - visibles;
    if (maxOffset < 0) maxOffset = 0;
    if (g.pagerOffset > maxOffset) g.pagerOffset = maxOffset;
    if (g.pagerOffset < 0) g.pagerOffset = 0;

    for (i = 0; i < visibles && g.pagerOffset + i < g.totalLineasReporte; i++) {
        const char *linea = g.lineasReporte[g.pagerOffset + i];
        const char *codigo = C_TEXTO;
        if (linea[0] == '=') codigo = C_TENUE;
        else if (strncmp(linea, "Mes ", 4) == 0) codigo = C_ENCABEZADO;
        else if (strstr(linea, "REPORTE") != NULL) codigo = C_TITULO;
        else if (strncmp(linea, "Prestamo #", 10) == 0 || strncmp(linea, "Préstamo #", 10) == 0)
            codigo = C_ACENTO;
        textoColorEn(4 + i, col, ancho, codigo, linea);
    }
}

static void dibujarBarraEstado(void)
{
    const char *fondo = C_ESTADO;
    char izquierda[260];
    const char *atajos = atajosPantalla();
    int largoAtajos;
    char ayuda[200];

    switch (g.tipoMensaje) {
        case MENSAJE_EXITO: fondo = C_ESTADO_OK; break;
        case MENSAJE_ERROR: fondo = C_ESTADO_ERR; break;
        case MENSAJE_AVISO: fondo = C_ESTADO_AVI; break;
        default: fondo = C_ESTADO; break;
    }

    if (g.mensaje[0] != '\0') {
        copiarTexto(izquierda, sizeof(izquierda), g.mensaje);
    } else if (g.pantalla == PANTALLA_PAGER && g.totalLineasReporte > 0) {
        int visibles = g.alto - 6;
        int fin = g.pagerOffset + visibles;
        if (fin > g.totalLineasReporte) fin = g.totalLineasReporte;
        snprintf(izquierda, sizeof(izquierda), "Líneas %d-%d de %d",
                 g.pagerOffset + 1, fin, g.totalLineasReporte);
    } else {
        snprintf(izquierda, sizeof(izquierda), "%s lista. Los datos se guardan automáticamente.",
                 nombrePantalla());
    }

    mover(g.alto - 1, 1);
    rellenar(g.alto - 1, 1, g.ancho, 1);
    copiarTexto(ayuda, sizeof(ayuda), atajos);
    largoAtajos = utf8Largo(ayuda);
    if (largoAtajos > g.ancho - 4) {
        utf8Recortar(ayuda, g.ancho - 4, ayuda, sizeof(ayuda));
        largoAtajos = utf8Largo(ayuda);
    }
    textoColorEn(g.alto - 1, g.ancho - largoAtajos - 1, largoAtajos + 1, C_TENUE, ayuda);

    mover(g.alto, 1);
    color(fondo);
    {
        int c;
        for (c = 0; c < g.ancho; c++) salidaChar(' ');
    }
    mover(g.alto, 2);
    textoEn(g.alto, 2, g.ancho - 3, izquierda);
    color(C_RESET);
}

static void dibujar(void)
{
    if (!verificarTamano()) return;

    salidaIniciar();
    salidaAgregar("\x1b[?25l\x1b[2J\x1b[H");

    dibujarEncabezado();
    if (g.pantalla == PANTALLA_PAGER) {
        dibujarPager();
    } else {
        dibujarSidebar();
        switch (g.pantalla) {
            case PANTALLA_MENU: dibujarMenu(); break;
            case PANTALLA_CLIENTES: dibujarClientes(); break;
            case PANTALLA_PRESTAMOS: dibujarPrestamos(); break;
            case PANTALLA_REPORTES: dibujarReportes(); break;
            default: break;
        }
    }

    if (g.modal != MODAL_NINGUNO) {
        dibujarModal();
    } else {
        cursorVisible = 0;
    }

    dibujarBarraEstado();
    if (cursorVisible) {
        mover(cursorFila, cursorColumna);
        salidaAgregar("\x1b[?25h");
    } else {
        salidaAgregar("\x1b[?25l");
    }
    presentar();
}

/* ==========================================================================
 * 9. Formularios modales
 * ========================================================================== */

static int utf8ColumnasHasta(const char *texto, int bytes)
{
    int columnas = 0;
    int pos = 0;
    while (texto[pos] != '\0' && pos < bytes) {
        pos += utf8BytesDeChar(texto + pos);
        columnas++;
    }
    return columnas;
}

static void definirCampo(int posicion, const char *etiqueta, const char *valor,
                         int maximo, TipoCampo tipo, int obligatorio, int soloLectura)
{
    Campo *campo = &g.formulario.campos[posicion];
    campo->etiqueta = etiqueta;
    copiarTexto(campo->valor, sizeof(campo->valor), valor);
    campo->maximo = maximo;
    campo->tipo = tipo;
    campo->obligatorio = obligatorio;
    campo->soloLectura = soloLectura;
}

static void abrirFormularioCliente(int indice)
{
    int i;
    memset(&g.formulario, 0, sizeof(g.formulario));
    g.formulario.total = 5;
    g.formulario.modo = (indice >= 0) ? 1 : 0;
    g.formulario.indiceCliente = indice;

    copiarTexto(g.formulario.titulo, sizeof(g.formulario.titulo),
                indice >= 0 ? "Editar cliente" : "Nuevo cliente");
    definirCampo(0, "Cédula *", indice >= 0 ? g.clientes[indice].cedula : "",
                 20, CAMPO_TEXTO, 1, indice >= 0);
    definirCampo(1, "Nombre *", indice >= 0 ? g.clientes[indice].nombre : "",
                 60, CAMPO_TEXTO, 1, 0);
    definirCampo(2, "Teléfono", indice >= 0 ? g.clientes[indice].telefono : "",
                 20, CAMPO_TEXTO, 0, 0);
    definirCampo(3, "Dirección", indice >= 0 ? g.clientes[indice].direccion : "",
                 100, CAMPO_TEXTO, 0, 0);
    definirCampo(4, "Correo", indice >= 0 ? g.clientes[indice].email : "",
                 60, CAMPO_TEXTO, 0, 0);

    if (indice >= 0) {
        g.formulario.activo = 1;
    } else {
        g.formulario.activo = 0;
    }
    g.formulario.cursor = (int)strlen(g.formulario.campos[g.formulario.activo].valor);
    for (i = 0; i < g.formulario.total; i++) {
        if (g.formulario.campos[i].soloLectura && g.formulario.activo == i) {
            g.formulario.activo++;
        }
    }
    g.modal = MODAL_CLIENTE;
}

static void abrirFormularioPrestamo(int indiceCliente)
{
    memset(&g.formulario, 0, sizeof(g.formulario));
    g.formulario.total = 9;
    g.formulario.modo = 2;
    g.formulario.indiceCliente = indiceCliente;
    copiarTexto(g.formulario.titulo, sizeof(g.formulario.titulo), "Nuevo préstamo");

    definirCampo(0, "Marca *", "", 30, CAMPO_TEXTO, 1, 0);
    definirCampo(1, "Modelo *", "", 30, CAMPO_TEXTO, 1, 0);
    definirCampo(2, "Año *", "", 5, CAMPO_ENTERO, 1, 0);
    definirCampo(3, "Placa *", "", 15, CAMPO_TEXTO, 1, 0);
    definirCampo(4, "Valor vehículo *", "", 16, CAMPO_DECIMAL, 1, 0);
    definirCampo(5, "Precio *", "", 16, CAMPO_DECIMAL, 1, 0);
    definirCampo(6, "Avance *", "", 16, CAMPO_DECIMAL, 1, 0);
    definirCampo(7, "Meses *", "", 4, CAMPO_ENTERO, 1, 0);
    definirCampo(8, "Tasa anual (%) *", "", 7, CAMPO_DECIMAL, 1, 0);

    g.formulario.activo = 0;
    g.formulario.cursor = 0;
    g.modal = MODAL_PRESTAMO;
}

static void moverCampoFormulario(int delta)
{
    int nuevo = g.formulario.activo + delta;
    if (nuevo < 0 || nuevo >= g.formulario.total) return;
    g.formulario.activo = nuevo;
    g.formulario.cursor = (int)strlen(g.formulario.campos[nuevo].valor);
    g.formulario.error[0] = '\0';
}

static void editarCampoActivo(TipoTecla tecla)
{
    Campo *campo = &g.formulario.campos[g.formulario.activo];
    if (campo->soloLectura) return;
    switch (tecla) {
        case TECLA_IZQUIERDA:
            textoMoverIzquierda(campo->valor, &g.formulario.cursor);
            break;
        case TECLA_DERECHA:
            textoMoverDerecha(campo->valor, &g.formulario.cursor);
            break;
        case TECLA_INICIO:
            textoAlInicio(&g.formulario.cursor);
            break;
        case TECLA_FIN:
            textoAlFinal(campo->valor, &g.formulario.cursor);
            break;
        case TECLA_BACKSPACE:
            textoBorrarAtras(campo->valor, &g.formulario.cursor);
            g.formulario.error[0] = '\0';
            break;
        case TECLA_DELETE:
            textoBorrarAdelante(campo->valor, &g.formulario.cursor);
            g.formulario.error[0] = '\0';
            break;
        case TECLA_TEXTO:
            if (esCaracterNumericoPermitido(campo, g.teclaTexto, g.teclaBytes, g.formulario.cursor)) {
                if (textoInsertar(campo->valor, &g.formulario.cursor, campo->maximo,
                                  g.teclaTexto, g.teclaBytes)) {
                    g.formulario.error[0] = '\0';
                }
            }
            break;
        default:
            break;
    }
}

static int falloFormulario(int campo, const char *mensaje)
{
    g.formulario.activo = campo;
    g.formulario.cursor = (int)strlen(g.formulario.campos[campo].valor);
    copiarTexto(g.formulario.error, sizeof(g.formulario.error), mensaje);
    return 0;
}

static int validarYGuardarFormulario(void)
{
    int i;
    int guardado;

    for (i = 0; i < g.formulario.total; i++) {
        recortarEspacios(g.formulario.campos[i].valor);
    }

    if (g.formulario.modo == 0 || g.formulario.modo == 1) {
        const char *cedula = g.formulario.campos[0].valor;
        const char *nombre = g.formulario.campos[1].valor;
        if (esVacio(cedula)) return falloFormulario(0, "La cédula es obligatoria.");
        if (esVacio(nombre)) return falloFormulario(1, "El nombre es obligatorio.");
        if (g.formulario.modo == 0) {
            int j;
            if (g.totalClientes >= MAX_CLIENTES)
                return falloFormulario(0, "No se pueden registrar más clientes (límite 100).");
            for (j = 0; j < g.totalClientes; j++) {
                if (compararSinMayusculas(g.clientes[j].cedula, cedula) == 0)
                    return falloFormulario(0, "Ya existe un cliente con esa cédula.");
            }
            copiarTexto(g.clientes[g.totalClientes].cedula,
                        sizeof(g.clientes[g.totalClientes].cedula), cedula);
            copiarTexto(g.clientes[g.totalClientes].nombre,
                        sizeof(g.clientes[g.totalClientes].nombre), nombre);
            copiarTexto(g.clientes[g.totalClientes].telefono,
                        sizeof(g.clientes[g.totalClientes].telefono), g.formulario.campos[2].valor);
            copiarTexto(g.clientes[g.totalClientes].direccion,
                        sizeof(g.clientes[g.totalClientes].direccion), g.formulario.campos[3].valor);
            copiarTexto(g.clientes[g.totalClientes].email,
                        sizeof(g.clientes[g.totalClientes].email), g.formulario.campos[4].valor);
            g.totalClientes++;
            g.listaClientes.indice = g.totalClientes - 1;
            g.listaClientes.offset = 0;
            g.modificado = 1;
            guardado = guardarDatos();
            g.modal = MODAL_NINGUNO;
            if (guardado) ponerMensaje(MENSAJE_EXITO, "Cliente registrado correctamente.");
            else ponerMensaje(MENSAJE_ERROR, "No se pudo guardar datos.json; el cliente queda en memoria.");
            return 1;
        } else {
            int idx = g.formulario.indiceCliente;
            if (idx < 0 || idx >= g.totalClientes)
                return falloFormulario(0, "El cliente ya no existe.");
            copiarTexto(g.clientes[idx].nombre, sizeof(g.clientes[idx].nombre), nombre);
            copiarTexto(g.clientes[idx].telefono, sizeof(g.clientes[idx].telefono),
                        g.formulario.campos[2].valor);
            copiarTexto(g.clientes[idx].direccion, sizeof(g.clientes[idx].direccion),
                        g.formulario.campos[3].valor);
            copiarTexto(g.clientes[idx].email, sizeof(g.clientes[idx].email),
                        g.formulario.campos[4].valor);
            g.modificado = 1;
            guardado = guardarDatos();
            g.modal = MODAL_NINGUNO;
            if (guardado) ponerMensaje(MENSAJE_EXITO, "Cliente actualizado correctamente.");
            else ponerMensaje(MENSAJE_ERROR, "No se pudo guardar datos.json; los cambios quedan en memoria.");
            return 1;
        }
    }

    /* Préstamo */
    {
        Prestamo nuevo;
        int anio = 0;
        int meses = 0;
        double valor = 0.0;
        double precio = 0.0;
        double avance = 0.0;
        double tasa = 0.0;
        double monto;

        if (esVacio(g.formulario.campos[0].valor)) return falloFormulario(0, "La marca es obligatoria.");
        if (esVacio(g.formulario.campos[1].valor)) return falloFormulario(1, "El modelo es obligatorio.");
        if (esVacio(g.formulario.campos[3].valor)) return falloFormulario(3, "La placa es obligatoria.");

        if (!parseEntero(g.formulario.campos[2].valor, &anio) || anio < 1900 || anio > 2100)
            return falloFormulario(2, "Año inválido. Use un valor entre 1900 y 2100.");
        if (!parseDecimal(g.formulario.campos[4].valor, &valor) || valor <= 0.0)
            return falloFormulario(4, "El valor del vehículo debe ser mayor que cero.");
        if (!parseDecimal(g.formulario.campos[5].valor, &precio) || precio <= 0.0)
            return falloFormulario(5, "El precio debe ser mayor que cero.");
        if (!parseDecimal(g.formulario.campos[6].valor, &avance) || avance < 0.0)
            return falloFormulario(6, "El avance debe ser mayor o igual que cero.");
        if (avance >= precio)
            return falloFormulario(6, "El avance debe ser menor que el precio.");
        if (!parseEntero(g.formulario.campos[7].valor, &meses) || meses < 1 || meses > MAX_MESES)
            return falloFormulario(7, "El plazo debe estar entre 1 y 120 meses.");
        if (!parseDecimal(g.formulario.campos[8].valor, &tasa) || tasa < 0.0 || tasa > 100.0)
            return falloFormulario(8, "La tasa anual debe estar entre 0 y 100.");

        monto = precio - avance;
        if (monto <= 0.0) return falloFormulario(6, "No hay monto por financiar.");
        if (g.totalPrestamos >= MAX_PRESTAMOS)
            return falloFormulario(0, "No se pueden registrar más préstamos (límite 500).");
        if (buscarClientePorCedula(g.clientes[g.formulario.indiceCliente].cedula) < 0)
            return falloFormulario(0, "El cliente seleccionado ya no existe.");

        memset(&nuevo, 0, sizeof(nuevo));
        nuevo.id = g.siguienteId++;
        copiarTexto(nuevo.cedula, sizeof(nuevo.cedula), g.clientes[g.formulario.indiceCliente].cedula);
        copiarTexto(nuevo.marca, sizeof(nuevo.marca), g.formulario.campos[0].valor);
        copiarTexto(nuevo.modelo, sizeof(nuevo.modelo), g.formulario.campos[1].valor);
        nuevo.anio = anio;
        copiarTexto(nuevo.placa, sizeof(nuevo.placa), g.formulario.campos[3].valor);
        nuevo.valorVehiculo = redondear2(valor);
        nuevo.precio = redondear2(precio);
        nuevo.avance = redondear2(avance);
        nuevo.meses = meses;
        nuevo.tasaAnual = redondear2(tasa);
        g.prestamos[g.totalPrestamos++] = nuevo;

        g.filtroCedula[0] = '\0';
        g.filtroNombre[0] = '\0';
        refrescarVistaPrestamos();
        g.listaPrestamos.indice = g.totalVistaPrestamos - 1;
        g.listaPrestamos.offset = 0;
        g.modificado = 1;
        guardado = guardarDatos();
        g.modal = MODAL_NINGUNO;
        if (guardado) ponerMensaje(MENSAJE_EXITO, "Préstamo #%d registrado correctamente.", nuevo.id);
        else ponerMensaje(MENSAJE_ERROR, "No se pudo guardar datos.json; el préstamo queda en memoria.");
        return 1;
    }
}

static void abrirConfirmacionCliente(int indice)
{
    if (indice < 0 || indice >= g.totalClientes) return;
    g.indiceBorrado = indice;
    g.modal = MODAL_CONFIRMAR_CLIENTE;
}

static void abrirConfirmacionPrestamo(int indice)
{
    if (indice < 0 || indice >= g.totalPrestamos) return;
    g.indicePrestamoBorrado = indice;
    g.modal = MODAL_CONFIRMAR_PRESTAMO;
}

static void abrirPicker(int modo)
{
    g.pickerModo = modo;
    g.pickerSeleccion = 0;
    g.pickerOffset = 0;
    g.pickerTodos = (modo == 2);
    g.modal = MODAL_PICKER;
}

static void abrirBusqueda(int modo)
{
    g.busquedaModo = modo;
    g.busqueda[0] = '\0';
    g.busquedaCursor = 0;
    g.busquedaError[0] = '\0';
    g.modal = MODAL_BUSQUEDA;
}

static void abrirAdvertencias(void)
{
    if (g.totalAdvertencias > 0) g.modal = MODAL_ADVERTENCIAS;
}

/* ==========================================================================
 * 10. Dibujo de modales
 * ========================================================================== */

static void dibujarCampoModal(int fila, int col, int ancho, const Campo *campo,
                              int activo, int cursorBytes)
{
    char recorte[120];
    int visible = ancho - 2;
    int cursorTexto = utf8ColumnasHasta(campo->valor, cursorBytes);
    int inicio = 0;
    int byteInicio;
    int usadas;
    const char *fondo = campo->soloLectura ? C_CAMPO : (activo ? C_CAMPO_ACT : C_CAMPO);
    int i;

    if (visible < 1) visible = 1;
    if (activo && cursorTexto >= visible) inicio = cursorTexto - visible + 1;
    byteInicio = utf8BytesParaColumnas(campo->valor, inicio);
    utf8Recortar(campo->valor + byteInicio, visible, recorte, sizeof(recorte));

    color(fondo);
    mover(fila, col);
    for (i = 0; i < ancho; i++) salidaChar(' ');
    mover(fila, col + 1);
    salidaAgregar(recorte);
    usadas = utf8Largo(recorte);
    for (i = usadas; i < ancho - 1; i++) salidaChar(' ');
    color(C_RESET);

    if (activo && !campo->soloLectura) {
        cursorVisible = 1;
        cursorFila = fila;
        cursorColumna = col + 1 + (cursorTexto - inicio);
    }
}

static void dibujarFormulario(void)
{
    int ancho = 72;
    int alto = g.formulario.total + 5;
    int fila;
    int col;
    int i;
    int contenido;
    int etiquetaAncho = 18;
    int entradaCol;
    int entradaAncho;
    char subtitulo[180];

    if (ancho > g.ancho - 4) ancho = g.ancho - 4;
    if (alto > g.alto - 2) alto = g.alto - 2;
    fila = (g.alto - alto) / 2 + 1;
    col = (g.ancho - ancho) / 2 + 1;
    if (fila < 1) fila = 1;
    if (col < 1) col = 1;

    rellenar(fila, col, ancho, alto);
    dibujarCaja(fila, col, ancho, alto, g.formulario.titulo);

    contenido = col + 2;
    entradaCol = contenido + etiquetaAncho + 1;
    entradaAncho = ancho - etiquetaAncho - 6;
    if (entradaAncho < 10) entradaAncho = 10;

    if (g.formulario.modo == 2) {
        int idx = g.formulario.indiceCliente;
        if (idx >= 0 && idx < g.totalClientes) {
            snprintf(subtitulo, sizeof(subtitulo), "Cliente: %s (%s)",
                     g.clientes[idx].nombre, g.clientes[idx].cedula);
        } else {
            copiarTexto(subtitulo, sizeof(subtitulo), "Cliente no disponible.");
        }
    } else if (g.formulario.modo == 1) {
        copiarTexto(subtitulo, sizeof(subtitulo),
                    "Editando el cliente. La cédula no se puede modificar.");
    } else {
        copiarTexto(subtitulo, sizeof(subtitulo),
                    "Los campos marcados con * son obligatorios.");
    }
    textoColorEn(fila + 1, contenido, ancho - 4, C_TENUE, subtitulo);

    for (i = 0; i < g.formulario.total; i++) {
        const Campo *campo = &g.formulario.campos[i];
        int f = fila + 2 + i;
        if (f >= fila + alto - 2) break;
        textoColorEn(f, contenido, etiquetaAncho, campo->soloLectura ? C_TENUE : C_TEXTO,
                     campo->etiqueta);
        dibujarCampoModal(f, entradaCol, entradaAncho, campo,
                          i == g.formulario.activo, g.formulario.cursor);
    }

    if (g.formulario.error[0] != '\0') {
        textoColorEn(fila + alto - 3, contenido, ancho - 4, C_ERROR, g.formulario.error);
    } else {
        textoColorEn(fila + alto - 3, contenido, ancho - 4, C_TEXTO, "");
    }
    textoColorEn(fila + alto - 2, contenido, ancho - 4, C_TENUE,
                 "Enter: siguiente/guardar   Tab: siguiente   Esc: cancelar");
}

static void dibujarConfirmacion(void)
{
    int ancho = 64;
    int alto = 9;
    int fila;
    int col;
    int contenido;
    char linea[140];
    int esCliente = (g.modal == MODAL_CONFIRMAR_CLIENTE);

    if (ancho > g.ancho - 4) ancho = g.ancho - 4;
    fila = (g.alto - alto) / 2 + 1;
    col = (g.ancho - ancho) / 2 + 1;
    rellenar(fila, col, ancho, alto);
    dibujarCaja(fila, col, ancho, alto, "Confirmar eliminación");
    contenido = col + 2;

    if (esCliente) {
        const Cliente *c = &g.clientes[g.indiceBorrado];
        int n = contarPrestamosDeCliente(c->cedula);
        textoColorEn(fila + 2, contenido, ancho - 4, C_TEXTO,
                     "¿Desea eliminar a este cliente?");
        snprintf(linea, sizeof(linea), "%s  (%s)", c->nombre, c->cedula);
        textoColorEn(fila + 3, contenido, ancho - 4, C_ENCABEZADO, linea);
        if (n > 0) {
            snprintf(linea, sizeof(linea), "Tiene %d préstamo(s) asociado(s).", n);
            textoColorEn(fila + 4, contenido, ancho - 4, C_ERROR, linea);
        } else {
            textoColorEn(fila + 4, contenido, ancho - 4, C_TENUE, "No tiene préstamos asociados.");
        }
    } else {
        const Prestamo *p = &g.prestamos[g.indicePrestamoBorrado];
        int idx = buscarClientePorCedula(p->cedula);
        textoColorEn(fila + 2, contenido, ancho - 4, C_TEXTO,
                     "¿Desea eliminar este préstamo?");
        snprintf(linea, sizeof(linea), "#%d  %s %s %d  (%s)",
                 p->id, p->marca, p->modelo, p->anio, p->placa);
        textoColorEn(fila + 3, contenido, ancho - 4, C_ENCABEZADO, linea);
        if (idx >= 0) {
            snprintf(linea, sizeof(linea), "Cliente: %s", g.clientes[idx].nombre);
            textoColorEn(fila + 4, contenido, ancho - 4, C_TENUE, linea);
        }
    }

    textoColorEn(fila + 5, contenido, ancho - 4, C_AVISO,
                 "Esta acción no se puede deshacer.");
    textoColorEn(fila + 7, contenido, ancho - 4, C_TENUE,
                 "S: confirmar     N / Esc: cancelar");
}

static void dibujarEntradaModal(int fila, int col, int ancho, const char *texto,
                                int cursor, int soloDigitos)
{
    char recorte[80];
    int visible = ancho - 2;
    int cursorTexto = utf8ColumnasHasta(texto, cursor);
    int inicio = 0;
    int byteInicio;
    int usadas;
    int i;

    (void)soloDigitos;
    if (visible < 1) visible = 1;
    if (cursorTexto >= visible) inicio = cursorTexto - visible + 1;
    byteInicio = utf8BytesParaColumnas(texto, inicio);
    utf8Recortar(texto + byteInicio, visible, recorte, sizeof(recorte));

    color(C_CAMPO_ACT);
    mover(fila, col);
    for (i = 0; i < ancho; i++) salidaChar(' ');
    mover(fila, col + 1);
    salidaAgregar(recorte);
    usadas = utf8Largo(recorte);
    for (i = usadas; i < ancho - 1; i++) salidaChar(' ');
    color(C_RESET);

    cursorVisible = 1;
    cursorFila = fila;
    cursorColumna = col + 1 + (cursorTexto - inicio);
}

static void dibujarBusqueda(void)
{
    int ancho = 64;
    int alto = 8;
    int fila;
    int col;
    const char *titulo;
    const char *etiqueta;

    if (ancho > g.ancho - 4) ancho = g.ancho - 4;
    fila = (g.alto - alto) / 2 + 1;
    col = (g.ancho - ancho) / 2 + 1;
    rellenar(fila, col, ancho, alto);
    dibujarCaja(fila, col, ancho, alto, "Buscar");

    if (g.busquedaModo == 0) {
        titulo = "Cédula exacta o coincidencia en el nombre:";
        etiqueta = "Buscar";
    } else if (g.busquedaModo == 1) {
        titulo = "Número de préstamo (ID):";
        etiqueta = "ID";
    } else {
        titulo = "ID del préstamo para la tabla:";
        etiqueta = "ID";
    }

    textoColorEn(fila + 2, col + 2, ancho - 4, C_TEXTO, titulo);
    textoColorEn(fila + 3, col + 2, 8, C_TENUE, etiqueta);
    dibujarEntradaModal(fila + 3, col + 10, ancho - 12, g.busqueda,
                        g.busquedaCursor, g.busquedaModo != 0);

    if (g.busquedaError[0] != '\0') {
        textoColorEn(fila + 5, col + 2, ancho - 4, C_ERROR, g.busquedaError);
    } else {
        textoColorEn(fila + 5, col + 2, ancho - 4, C_TENUE,
                     "Escriba el criterio y presione Enter.");
    }
    textoColorEn(fila + 6, col + 2, ancho - 4, C_TENUE,
                 "Enter: buscar     Esc: cancelar");
}

static void dibujarPicker(void)
{
    int items = g.totalClientes + (g.pickerTodos ? 1 : 0);
    int ancho = 66;
    int alto;
    int fila;
    int col;
    int visibles;
    int i;
    const char *titulo = g.pickerModo == 0 ? "Seleccionar cliente para el préstamo" :
                         (g.pickerModo == 1 ? "Seleccionar cliente para el reporte" :
                          "Filtrar préstamos por cliente");

    if (ancho > g.ancho - 4) ancho = g.ancho - 4;
    alto = items + 4;
    if (alto > 20) alto = 20;
    if (alto < 6) alto = 6;
    if (alto > g.alto - 2) alto = g.alto - 2;
    fila = (g.alto - alto) / 2 + 1;
    col = (g.ancho - ancho) / 2 + 1;
    rellenar(fila, col, ancho, alto);
    dibujarCaja(fila, col, ancho, alto, titulo);

    visibles = alto - 3;
    if (visibles < 1) visibles = 1;
    if (g.pickerSeleccion < g.pickerOffset) g.pickerOffset = g.pickerSeleccion;
    if (g.pickerSeleccion >= g.pickerOffset + visibles)
        g.pickerOffset = g.pickerSeleccion - visibles + 1;
    if (g.pickerOffset < 0) g.pickerOffset = 0;

    if (items == 0) {
        textoColorEn(fila + 2, col + 2, ancho - 4, C_AVISO,
                     "No hay clientes registrados.");
    } else {
        for (i = g.pickerOffset; i < items && i < g.pickerOffset + visibles; i++) {
            Linea l;
            int f = fila + 1 + (i - g.pickerOffset);
            lineaIniciar(&l);
            if (g.pickerTodos && i == 0) {
                lineaAgregar(&l, "  Todos los clientes (quitar filtro)");
            } else {
                int idx = i - (g.pickerTodos ? 1 : 0);
                lineaRecorte(&l, g.clientes[idx].cedula, 15);
                lineaHasta(&l, 16);
                lineaRecorte(&l, g.clientes[idx].nombre, ancho - 20);
            }
            lineaHasta(&l, ancho - 4);
            if (i == g.pickerSeleccion) {
                textoSeleccionEn(f, col + 2, ancho - 4, l.texto);
            } else {
                textoColorEn(f, col + 2, ancho - 4, C_TEXTO, l.texto);
            }
        }
    }

    textoColorEn(fila + alto - 2, col + 2, ancho - 4, C_TENUE,
                 "↑↓: mover     Enter: elegir     Esc: cancelar");
}

static void dibujarAdvertencias(void)
{
    int ancho = 78;
    int alto = g.totalAdvertencias + 5;
    int fila;
    int col;
    int i;

    if (ancho > g.ancho - 4) ancho = g.ancho - 4;
    if (alto > g.alto - 2) alto = g.alto - 2;
    if (alto < 6) alto = 6;
    fila = (g.alto - alto) / 2 + 1;
    col = (g.ancho - ancho) / 2 + 1;
    rellenar(fila, col, ancho, alto);
    dibujarCaja(fila, col, ancho, alto, "Advertencias");

    textoColorEn(fila + 1, col + 2, ancho - 4, C_TENUE,
                 "Algunos datos no se pudieron cargar desde datos.json:");
    for (i = 0; i < g.totalAdvertencias && i < alto - 4; i++) {
        char linea[240];
        snprintf(linea, sizeof(linea), "- %s", g.advertencias[i]);
        textoColorEn(fila + 2 + i, col + 2, ancho - 4, C_AVISO, linea);
    }
    textoColorEn(fila + alto - 2, col + 2, ancho - 4, C_TENUE,
                 "Enter / Esc: cerrar");
}

static void dibujarModal(void)
{
    cursorVisible = 0;
    switch (g.modal) {
        case MODAL_CLIENTE:
        case MODAL_PRESTAMO:
            dibujarFormulario();
            break;
        case MODAL_CONFIRMAR_CLIENTE:
        case MODAL_CONFIRMAR_PRESTAMO:
            dibujarConfirmacion();
            break;
        case MODAL_BUSQUEDA:
            dibujarBusqueda();
            break;
        case MODAL_PICKER:
            dibujarPicker();
            break;
        case MODAL_ADVERTENCIAS:
            dibujarAdvertencias();
            break;
        default:
            break;
    }
}

/* ==========================================================================
 * 11. Manejo de modales
 * ========================================================================== */

static void cerrarModalCancelado(void)
{
    g.modal = MODAL_NINGUNO;
    ponerMensaje(MENSAJE_INFO, "Operación cancelada.");
}

static void eliminarClienteConfirmado(void)
{
    int idx = g.indiceBorrado;
    int i;
    int guardado;
    char nombre[60];
    if (idx < 0 || idx >= g.totalClientes) {
        g.modal = MODAL_NINGUNO;
        ponerMensaje(MENSAJE_ERROR, "El cliente ya no existe.");
        return;
    }
    if (contarPrestamosDeCliente(g.clientes[idx].cedula) > 0) {
        g.modal = MODAL_NINGUNO;
        ponerMensaje(MENSAJE_ERROR, "No se puede borrar: el cliente tiene préstamos asociados.");
        return;
    }
    copiarTexto(nombre, sizeof(nombre), g.clientes[idx].nombre);
    for (i = idx; i < g.totalClientes - 1; i++) {
        g.clientes[i] = g.clientes[i + 1];
    }
    g.totalClientes--;
    if (g.listaClientes.indice >= g.totalClientes) g.listaClientes.indice = g.totalClientes - 1;
    if (g.listaClientes.indice < 0) g.listaClientes.indice = 0;
    g.modificado = 1;
    guardado = guardarDatos();
    g.modal = MODAL_NINGUNO;
    if (guardado) ponerMensaje(MENSAJE_EXITO, "Cliente %s eliminado.", nombre);
    else ponerMensaje(MENSAJE_ERROR, "No se pudo guardar datos.json; el borrado queda en memoria.");
}

static void eliminarPrestamoConfirmado(void)
{
    int idx = g.indicePrestamoBorrado;
    int i;
    int guardado;
    int id;
    if (idx < 0 || idx >= g.totalPrestamos) {
        g.modal = MODAL_NINGUNO;
        ponerMensaje(MENSAJE_ERROR, "El préstamo ya no existe.");
        return;
    }
    id = g.prestamos[idx].id;
    for (i = idx; i < g.totalPrestamos - 1; i++) {
        g.prestamos[i] = g.prestamos[i + 1];
    }
    g.totalPrestamos--;
    refrescarVistaPrestamos();
    if (g.listaPrestamos.indice >= g.totalVistaPrestamos) g.listaPrestamos.indice = g.totalVistaPrestamos - 1;
    if (g.listaPrestamos.indice < 0) g.listaPrestamos.indice = 0;
    g.modificado = 1;
    guardado = guardarDatos();
    g.modal = MODAL_NINGUNO;
    if (guardado) ponerMensaje(MENSAJE_EXITO, "Préstamo #%d eliminado.", id);
    else ponerMensaje(MENSAJE_ERROR, "No se pudo guardar datos.json; el borrado queda en memoria.");
}

static void ejecutarBusqueda(void)
{
    char criterio[64];
    copiarTexto(criterio, sizeof(criterio), g.busqueda);
    recortarEspacios(criterio);
    if (criterio[0] == '\0') {
        copiarTexto(g.busquedaError, sizeof(g.busquedaError), "Escriba un criterio de búsqueda.");
        return;
    }

    if (g.busquedaModo == 0) {
        int i;
        int encontrado = -1;
        int coincidencias = 0;
        for (i = 0; i < g.totalClientes; i++) {
            if (compararSinMayusculas(g.clientes[i].cedula, criterio) == 0) {
                encontrado = i;
                break;
            }
        }
        if (encontrado < 0) {
            for (i = 0; i < g.totalClientes; i++) {
                if (contieneSinMayusculas(g.clientes[i].nombre, criterio)) {
                    if (encontrado < 0) encontrado = i;
                    coincidencias++;
                }
            }
        }
        if (encontrado < 0) {
            copiarTexto(g.busquedaError, sizeof(g.busquedaError),
                        "No se encontró ningún cliente con ese criterio.");
            return;
        }
        g.modal = MODAL_NINGUNO;
        g.listaClientes.indice = encontrado;
        if (coincidencias > 1) {
            ponerMensaje(MENSAJE_INFO, "%d coincidencias; se seleccionó a %s.",
                         coincidencias, g.clientes[encontrado].nombre);
        } else {
            ponerMensaje(MENSAJE_INFO, "Cliente encontrado: %s (%s).",
                         g.clientes[encontrado].nombre, g.clientes[encontrado].cedula);
        }
    } else {
        int id;
        int idx;
        if (!parseEntero(criterio, &id) || id <= 0) {
            copiarTexto(g.busquedaError, sizeof(g.busquedaError),
                        "Ingrese un ID numérico válido.");
            return;
        }
        idx = indicePrestamoPorId(id);
        if (idx < 0) {
            copiarTexto(g.busquedaError, sizeof(g.busquedaError),
                        "No existe un préstamo con ese ID.");
            return;
        }
        if (g.busquedaModo == 2) {
            g.modal = MODAL_NINGUNO;
            generarReportePrestamo(idx);
            abrirPager("Tabla de amortización", PANTALLA_REPORTES);
        } else {
            int pos;
            g.modal = MODAL_NINGUNO;
            if (g.filtroCedula[0] != '\0') {
                g.filtroCedula[0] = '\0';
                g.filtroNombre[0] = '\0';
                refrescarVistaPrestamos();
            }
            for (pos = 0; pos < g.totalVistaPrestamos; pos++) {
                if (g.vistaPrestamos[pos] == idx) {
                    g.listaPrestamos.indice = pos;
                    break;
                }
            }
            ponerMensaje(MENSAJE_INFO, "Préstamo #%d encontrado.", id);
        }
    }
}

static void elegirEnPicker(void)
{
    int total = g.totalClientes + (g.pickerTodos ? 1 : 0);
    int indice;
    if (total == 0) return;
    if (g.pickerSeleccion < 0) g.pickerSeleccion = 0;
    if (g.pickerSeleccion >= total) g.pickerSeleccion = total - 1;

    if (g.pickerTodos && g.pickerSeleccion == 0) {
        g.filtroCedula[0] = '\0';
        g.filtroNombre[0] = '\0';
        g.modal = MODAL_NINGUNO;
        refrescarVistaPrestamos();
        ponerMensaje(MENSAJE_INFO, "Filtro quitado. Se muestran todos los préstamos.");
        return;
    }

    indice = g.pickerSeleccion - (g.pickerTodos ? 1 : 0);
    if (indice < 0 || indice >= g.totalClientes) return;

    if (g.pickerModo == 0) {
        g.modal = MODAL_NINGUNO;
        abrirFormularioPrestamo(indice);
    } else if (g.pickerModo == 1) {
        g.modal = MODAL_NINGUNO;
        generarReporteCliente(indice);
        abrirPager("Reporte por cliente", PANTALLA_REPORTES);
    } else {
        copiarTexto(g.filtroCedula, sizeof(g.filtroCedula), g.clientes[indice].cedula);
        copiarTexto(g.filtroNombre, sizeof(g.filtroNombre), g.clientes[indice].nombre);
        g.modal = MODAL_NINGUNO;
        refrescarVistaPrestamos();
        g.listaPrestamos.indice = 0;
        ponerMensaje(MENSAJE_INFO, "Filtrando préstamos de %s.", g.clientes[indice].nombre);
    }
}

static void manejarModal(TipoTecla tecla)
{
    if (tecla == TECLA_SALIR) {
        g.pantalla = PANTALLA_SALIR;
        return;
    }

    switch (g.modal) {
        case MODAL_CLIENTE:
        case MODAL_PRESTAMO:
            if (tecla == TECLA_ESC) {
                cerrarModalCancelado();
            } else if (tecla == TECLA_ARRIBA) {
                moverCampoFormulario(-1);
            } else if (tecla == TECLA_ABAJO || tecla == TECLA_TAB || tecla == TECLA_ENTER) {
                if (tecla == TECLA_ENTER && g.formulario.activo == g.formulario.total - 1) {
                    validarYGuardarFormulario();
                } else if (g.formulario.activo < g.formulario.total - 1) {
                    moverCampoFormulario(1);
                }
            } else {
                editarCampoActivo(tecla);
            }
            break;

        case MODAL_CONFIRMAR_CLIENTE:
            if (tecla == TECLA_TEXTO && (g.teclaTexto[0] == 's' || g.teclaTexto[0] == 'S')) {
                eliminarClienteConfirmado();
            } else if (tecla == TECLA_TEXTO && (g.teclaTexto[0] == 'n' || g.teclaTexto[0] == 'N')) {
                cerrarModalCancelado();
            } else if (tecla == TECLA_ESC) {
                cerrarModalCancelado();
            }
            break;

        case MODAL_CONFIRMAR_PRESTAMO:
            if (tecla == TECLA_TEXTO && (g.teclaTexto[0] == 's' || g.teclaTexto[0] == 'S')) {
                eliminarPrestamoConfirmado();
            } else if (tecla == TECLA_TEXTO && (g.teclaTexto[0] == 'n' || g.teclaTexto[0] == 'N')) {
                cerrarModalCancelado();
            } else if (tecla == TECLA_ESC) {
                cerrarModalCancelado();
            }
            break;

        case MODAL_PICKER:
            {
                int total = g.totalClientes + (g.pickerTodos ? 1 : 0);
                if (tecla == TECLA_ESC) {
                    cerrarModalCancelado();
                } else if (tecla == TECLA_ARRIBA) {
                    if (g.pickerSeleccion > 0) g.pickerSeleccion--;
                } else if (tecla == TECLA_ABAJO) {
                    if (g.pickerSeleccion < total - 1) g.pickerSeleccion++;
                } else if (tecla == TECLA_INICIO) {
                    g.pickerSeleccion = 0;
                } else if (tecla == TECLA_FIN) {
                    g.pickerSeleccion = total > 0 ? total - 1 : 0;
                } else if (tecla == TECLA_REPAG) {
                    g.pickerSeleccion -= 10;
                    if (g.pickerSeleccion < 0) g.pickerSeleccion = 0;
                } else if (tecla == TECLA_AVPAG) {
                    g.pickerSeleccion += 10;
                    if (g.pickerSeleccion >= total) g.pickerSeleccion = total > 0 ? total - 1 : 0;
                } else if (tecla == TECLA_ENTER) {
                    elegirEnPicker();
                }
            }
            break;

        case MODAL_BUSQUEDA:
            if (tecla == TECLA_ESC) {
                cerrarModalCancelado();
            } else if (tecla == TECLA_ENTER) {
                ejecutarBusqueda();
            } else if (tecla == TECLA_BACKSPACE) {
                textoBorrarAtras(g.busqueda, &g.busquedaCursor);
                g.busquedaError[0] = '\0';
            } else if (tecla == TECLA_DELETE) {
                textoBorrarAdelante(g.busqueda, &g.busquedaCursor);
                g.busquedaError[0] = '\0';
            } else if (tecla == TECLA_IZQUIERDA) {
                textoMoverIzquierda(g.busqueda, &g.busquedaCursor);
            } else if (tecla == TECLA_DERECHA) {
                textoMoverDerecha(g.busqueda, &g.busquedaCursor);
            } else if (tecla == TECLA_INICIO) {
                textoAlInicio(&g.busquedaCursor);
            } else if (tecla == TECLA_FIN) {
                textoAlFinal(g.busqueda, &g.busquedaCursor);
            } else if (tecla == TECLA_TEXTO) {
                int permitido = 1;
                if (g.busquedaModo != 0) {
                    int i;
                    for (i = 0; i < g.teclaBytes; i++) {
                        if (g.teclaTexto[i] < '0' || g.teclaTexto[i] > '9') permitido = 0;
                    }
                }
                if (permitido) {
                    textoInsertar(g.busqueda, &g.busquedaCursor, (int)sizeof(g.busqueda),
                                  g.teclaTexto, g.teclaBytes);
                    g.busquedaError[0] = '\0';
                }
            }
            break;

        case MODAL_ADVERTENCIAS:
            if (tecla == TECLA_ENTER || tecla == TECLA_ESC) {
                g.modal = MODAL_NINGUNO;
                g.totalAdvertencias = 0;
                ponerMensaje(MENSAJE_AVISO, "Se cargaron los datos; revise los registros omitidos.");
            }
            break;

        default:
            g.modal = MODAL_NINGUNO;
            break;
    }
}

/* ==========================================================================
 * 12. Amortización y reportes
 * ========================================================================== */

typedef struct {
    int mes;
    double cuota;
    double interes;
    double capital;
    double saldo;
} FilaAmortizacion;

typedef struct {
    double monto;
    double cuotaBase;
    double totalInteres;
    double totalPagar;
    int filas;
} ResumenAmortizacion;

static double montoFinanciado(const Prestamo *p)
{
    return redondear2(p->precio - p->avance);
}

static void calcularAmortizacion(const Prestamo *p, FilaAmortizacion filas[],
                                 ResumenAmortizacion *resumen)
{
    int n = p->meses;
    int mes;
    double saldo;
    double tasaMensual;
    double cuotaBase;

    if (n < 1) n = 1;
    if (n > MAX_MESES) n = MAX_MESES;
    saldo = montoFinanciado(p);
    tasaMensual = p->tasaAnual / 100.0 / 12.0;

    if (tasaMensual == 0.0) {
        cuotaBase = saldo / n;
    } else {
        double factor = 1.0;
        int k;
        for (k = 0; k < n; k++) factor *= (1.0 + tasaMensual);
        cuotaBase = saldo * tasaMensual * factor / (factor - 1.0);
    }
    cuotaBase = redondear2(cuotaBase);

    resumen->monto = saldo;
    resumen->cuotaBase = cuotaBase;
    resumen->totalInteres = 0.0;
    resumen->totalPagar = 0.0;
    resumen->filas = n;

    for (mes = 1; mes <= n; mes++) {
        double interes = redondear2(saldo * tasaMensual);
        double capital;
        double cuota;

        if (mes == n) {
            capital = saldo;
            cuota = redondear2(capital + interes);
            saldo = 0.0;
        } else {
            cuota = cuotaBase;
            capital = redondear2(cuota - interes);
            if (capital > saldo) capital = saldo;
            saldo = redondear2(saldo - capital);
        }

        filas[mes - 1].mes = mes;
        filas[mes - 1].cuota = cuota;
        filas[mes - 1].interes = interes;
        filas[mes - 1].capital = capital;
        filas[mes - 1].saldo = saldo;
        resumen->totalInteres += interes;
        resumen->totalPagar += cuota;
    }
    resumen->totalInteres = redondear2(resumen->totalInteres);
    resumen->totalPagar = redondear2(resumen->totalPagar);
}

static void reporteIniciar(void)
{
    g.totalLineasReporte = 0;
}

static void reporteLinea(const char *formato, ...)
{
    va_list ap;
    char texto[MAX_ANCHO_REPORTE];
    if (g.totalLineasReporte >= MAX_LINEAS_REPORTE) return;
    va_start(ap, formato);
    vsnprintf(texto, sizeof(texto), formato, ap);
    va_end(ap);
    copiarTexto(g.lineasReporte[g.totalLineasReporte], MAX_ANCHO_REPORTE, texto);
    g.totalLineasReporte++;
}

static void reporteSeparador(char caracter)
{
    char linea[80];
    int i;
    for (i = 0; i < 70; i++) linea[i] = caracter;
    linea[70] = '\0';
    reporteLinea("%s", linea);
}

static void reporteTabla(const Prestamo *p)
{
    FilaAmortizacion filas[MAX_MESES];
    ResumenAmortizacion resumen;
    int i;
    char cuota[32];
    char interes[32];
    char capital[32];
    char saldo[32];
    char totalInteres[32];
    char totalPagar[32];
    char cuotaBase[32];
    Linea encabezado;
    Linea separador;

    calcularAmortizacion(p, filas, &resumen);

    lineaIniciar(&encabezado);
    lineaAgregar(&encabezado, "Mes");
    lineaHasta(&encabezado, 5);
    lineaAgregar(&encabezado, "Cuota");
    lineaHasta(&encabezado, 22);
    lineaAgregar(&encabezado, "Interés");
    lineaHasta(&encabezado, 39);
    lineaAgregar(&encabezado, "Capital");
    lineaHasta(&encabezado, 56);
    lineaAgregar(&encabezado, "Saldo");
    lineaHasta(&encabezado, 71);
    reporteLinea("%s", encabezado.texto);

    lineaIniciar(&separador);
    for (i = 0; i < 71; i++) lineaAgregar(&separador, "-");
    reporteLinea("%s", separador.texto);

    for (i = 0; i < resumen.filas; i++) {
        formatearMonto(filas[i].cuota, cuota, sizeof(cuota));
        formatearMonto(filas[i].interes, interes, sizeof(interes));
        formatearMonto(filas[i].capital, capital, sizeof(capital));
        formatearMonto(filas[i].saldo, saldo, sizeof(saldo));
        reporteLinea("%3d  %-15s  %-15s  %-15s  %-15s",
                     filas[i].mes, cuota, interes, capital, saldo);
    }

    formatearMonto(resumen.totalInteres, totalInteres, sizeof(totalInteres));
    formatearMonto(resumen.totalPagar, totalPagar, sizeof(totalPagar));
    formatearMonto(resumen.cuotaBase, cuotaBase, sizeof(cuotaBase));
    reporteLinea("");
    reporteLinea("  Total de intereses: %s", totalInteres);
    reporteLinea("  Total a pagar:      %s", totalPagar);
    reporteLinea("  Cuota base:         %s", cuotaBase);
}

static void reporteCondiciones(const Prestamo *p)
{
    int idx = buscarClientePorCedula(p->cedula);
    char monto[32];
    char valor[32];
    char precio[32];
    char avance[32];
    char cuota[32];
    FilaAmortizacion filas[MAX_MESES];
    ResumenAmortizacion resumen;

    calcularAmortizacion(p, filas, &resumen);
    formatearMonto(resumen.monto, monto, sizeof(monto));
    formatearMonto(p->valorVehiculo, valor, sizeof(valor));
    formatearMonto(p->precio, precio, sizeof(precio));
    formatearMonto(p->avance, avance, sizeof(avance));
    formatearMonto(resumen.cuotaBase, cuota, sizeof(cuota));

    reporteLinea("Préstamo #%d", p->id);
    if (idx >= 0) {
        reporteLinea("  Cliente: %s (%s)", g.clientes[idx].nombre, g.clientes[idx].cedula);
    } else {
        reporteLinea("  Cliente: %s", p->cedula);
    }
    reporteLinea("  Vehículo: %s %s %d   Placa: %s", p->marca, p->modelo, p->anio, p->placa);
    reporteLinea("  Valor del vehículo: %s", valor);
    reporteLinea("  Precio: %s", precio);
    reporteLinea("  Avance: %s", avance);
    reporteLinea("  Monto financiado: %s", monto);
    reporteLinea("  Plazo: %d meses   Tasa anual: %.2f%%", p->meses, p->tasaAnual);
    reporteLinea("  Cuota mensual: %s", cuota);
    reporteLinea("");
}

static void generarReporteCliente(int indiceCliente)
{
    int i;
    int total = 0;
    char monto[32];
    double totalFinanciado = 0.0;

    reporteIniciar();
    reporteSeparador('=');
    reporteLinea(" REPORTE DE PRÉSTAMOS POR CLIENTE");
    reporteSeparador('=');
    if (indiceCliente < 0 || indiceCliente >= g.totalClientes) {
        reporteLinea("El cliente seleccionado no existe.");
        reporteLinea("");
        reporteLinea("Fin del reporte.");
        return;
    }

    reporteLinea("Cliente:   %s", g.clientes[indiceCliente].nombre);
    reporteLinea("Cédula:    %s", g.clientes[indiceCliente].cedula);
    reporteLinea("Teléfono:  %s", g.clientes[indiceCliente].telefono[0] ? g.clientes[indiceCliente].telefono : "(no registrado)");
    reporteLinea("Dirección: %s", g.clientes[indiceCliente].direccion[0] ? g.clientes[indiceCliente].direccion : "(no registrada)");
    reporteLinea("Correo:    %s", g.clientes[indiceCliente].email[0] ? g.clientes[indiceCliente].email : "(no registrado)");
    reporteLinea("");

    for (i = 0; i < g.totalPrestamos; i++) {
        if (strcmp(g.prestamos[i].cedula, g.clientes[indiceCliente].cedula) == 0) total++;
    }
    reporteLinea("Préstamos registrados: %d", total);
    reporteLinea("");

    if (total == 0) {
        reporteLinea("Este cliente no tiene préstamos registrados.");
        reporteLinea("");
        reporteLinea("Fin del reporte.");
        return;
    }

    for (i = 0; i < g.totalPrestamos; i++) {
        if (strcmp(g.prestamos[i].cedula, g.clientes[indiceCliente].cedula) == 0) {
            double m = montoFinanciado(&g.prestamos[i]);
            totalFinanciado += m;
            formatearMonto(m, monto, sizeof(monto));
            reporteCondiciones(&g.prestamos[i]);
            reporteTabla(&g.prestamos[i]);
            reporteLinea("");
        }
    }
    formatearMonto(totalFinanciado, monto, sizeof(monto));
    reporteSeparador('-');
    reporteLinea("Monto financiado total del cliente: %s", monto);
    reporteLinea("");
    reporteLinea("Fin del reporte.");
}

static void generarReporteGeneral(void)
{
    int i;
    int clientesConPrestamos = 0;
    double totalFinanciado = 0.0;
    double totalIntereses = 0.0;
    double totalPagar = 0.0;
    char monto[32];
    char interes[32];
    char pagar[32];

    reporteIniciar();
    reporteSeparador('=');
    reporteLinea(" REPORTE GENERAL DE PRÉSTAMOS");
    reporteSeparador('=');
    if (g.totalPrestamos == 0) {
        reporteLinea("");
        reporteLinea("No hay préstamos registrados para reportar.");
        reporteLinea("");
        reporteLinea("Fin del reporte.");
        return;
    }

    for (i = 0; i < g.totalClientes; i++) {
        if (contarPrestamosDeCliente(g.clientes[i].cedula) > 0) clientesConPrestamos++;
    }
    reporteLinea("Clientes con préstamos: %d", clientesConPrestamos);
    reporteLinea("Préstamos registrados:  %d", g.totalPrestamos);
    reporteLinea("");

    for (i = 0; i < g.totalClientes; i++) {
        int j;
        int cantidad = contarPrestamosDeCliente(g.clientes[i].cedula);
        double subtotalFinanciado = 0.0;
        double subtotalIntereses = 0.0;
        double subtotalPagar = 0.0;

        if (cantidad == 0) continue;

        reporteSeparador('-');
        reporteLinea("CLIENTE: %s", g.clientes[i].nombre);
        reporteLinea("Cédula:  %s   Teléfono: %s", g.clientes[i].cedula,
                     g.clientes[i].telefono[0] ? g.clientes[i].telefono : "(no registrado)");
        reporteLinea("Préstamos: %d", cantidad);
        {
            Linea encabezado;
            lineaIniciar(&encabezado);
            lineaAgregar(&encabezado, "ID");
            lineaHasta(&encabezado, 5);
            lineaAgregar(&encabezado, "Vehículo");
            lineaHasta(&encabezado, 27);
            lineaAgregar(&encabezado, "Financiado");
            lineaHasta(&encabezado, 44);
            lineaAgregar(&encabezado, "Plazo");
            lineaHasta(&encabezado, 51);
            lineaAgregar(&encabezado, "Tasa");
            lineaHasta(&encabezado, 60);
            lineaAgregar(&encabezado, "Cuota");
            lineaHasta(&encabezado, 75);
            reporteLinea("%s", encabezado.texto);
        }
        reporteLinea("---  --------------------  ---------------  -----  -------  ---------------");

        for (j = 0; j < g.totalPrestamos; j++) {
            Prestamo *p;
            FilaAmortizacion filas[MAX_MESES];
            ResumenAmortizacion resumen;
            char vehiculo[100];
            char idTexto[16];
            char plazo[16];
            char tasa[16];
            char cuota[32];
            Linea fila;

            if (strcmp(g.prestamos[j].cedula, g.clientes[i].cedula) != 0) continue;
            p = &g.prestamos[j];
            calcularAmortizacion(p, filas, &resumen);
            snprintf(vehiculo, sizeof(vehiculo), "%s %s %d", p->marca, p->modelo, p->anio);
            snprintf(idTexto, sizeof(idTexto), "%d", p->id);
            snprintf(plazo, sizeof(plazo), "%dm", p->meses);
            snprintf(tasa, sizeof(tasa), "%.2f%%", p->tasaAnual);
            formatearMonto(resumen.monto, monto, sizeof(monto));
            formatearMonto(resumen.cuotaBase, cuota, sizeof(cuota));

            lineaIniciar(&fila);
            lineaAgregar(&fila, idTexto);
            lineaHasta(&fila, 5);
            lineaRecorte(&fila, vehiculo, 20);
            lineaHasta(&fila, 27);
            lineaRecorte(&fila, monto, 15);
            lineaHasta(&fila, 44);
            lineaAgregar(&fila, plazo);
            lineaHasta(&fila, 51);
            lineaAgregar(&fila, tasa);
            lineaHasta(&fila, 60);
            lineaRecorte(&fila, cuota, 15);
            lineaHasta(&fila, 75);
            reporteLinea("%s", fila.texto);
            subtotalFinanciado += resumen.monto;
            subtotalIntereses += resumen.totalInteres;
            subtotalPagar += resumen.totalPagar;
        }

        formatearMonto(subtotalFinanciado, monto, sizeof(monto));
        formatearMonto(subtotalIntereses, interes, sizeof(interes));
        formatearMonto(subtotalPagar, pagar, sizeof(pagar));
        reporteLinea("  Subtotal: financiado %s   intereses %s", monto, interes);
        reporteLinea("            total a pagar %s", pagar);
        reporteLinea("");

        totalFinanciado += subtotalFinanciado;
        totalIntereses += subtotalIntereses;
        totalPagar += subtotalPagar;
    }

    formatearMonto(totalFinanciado, monto, sizeof(monto));
    formatearMonto(totalIntereses, interes, sizeof(interes));
    formatearMonto(totalPagar, pagar, sizeof(pagar));
    reporteSeparador('=');
    reporteLinea("TOTAL GENERAL");
    reporteLinea("  Monto financiado: %s", monto);
    reporteLinea("  Intereses:        %s", interes);
    reporteLinea("  Total a pagar:    %s", pagar);
    reporteSeparador('=');
    reporteLinea("");
    reporteLinea("Fin del reporte.");
}

static void generarReportePrestamo(int indicePrestamo)
{
    if (indicePrestamo < 0 || indicePrestamo >= g.totalPrestamos) {
        reporteIniciar();
        reporteLinea("El préstamo solicitado no existe.");
        return;
    }
    reporteIniciar();
    reporteSeparador('=');
    reporteLinea(" TABLA DE AMORTIZACIÓN");
    reporteSeparador('=');
    reporteCondiciones(&g.prestamos[indicePrestamo]);
    reporteTabla(&g.prestamos[indicePrestamo]);
    reporteLinea("");
    reporteLinea("Fin del reporte.");
}

static void abrirPager(const char *titulo, Pantalla retorno)
{
    copiarTexto(g.pagerTitulo, sizeof(g.pagerTitulo), titulo);
    g.pagerRetorno = retorno;
    g.pagerOffset = 0;
    g.pantalla = PANTALLA_PAGER;
    limpiarMensaje();
}

/* ==========================================================================
 * 13. Manejo de teclas por pantalla
 * ========================================================================== */

static int filasClientesVisibles(void)
{
    return g.alto - 8;
}

static int prestamosVisibles(void)
{
    return (g.alto - 8) / 2;
}

static void manejarMenu(TipoTecla tecla)
{
    if (tecla == TECLA_ARRIBA) {
        if (g.seleccionMenu > 0) g.seleccionMenu--;
    } else if (tecla == TECLA_ABAJO) {
        if (g.seleccionMenu < 3) g.seleccionMenu++;
    } else if (tecla == TECLA_ENTER) {
        if (g.seleccionMenu == 0) {
            g.pantalla = PANTALLA_CLIENTES;
            asegurarSeleccion(&g.listaClientes, g.totalClientes);
            limpiarMensaje();
        } else if (g.seleccionMenu == 1) {
            g.pantalla = PANTALLA_PRESTAMOS;
            refrescarVistaPrestamos();
            asegurarSeleccion(&g.listaPrestamos, g.totalVistaPrestamos);
            limpiarMensaje();
        } else if (g.seleccionMenu == 2) {
            g.pantalla = PANTALLA_REPORTES;
            limpiarMensaje();
        } else {
            g.pantalla = PANTALLA_SALIR;
        }
    } else if (tecla == TECLA_TEXTO) {
        int c = minusculaAscii((unsigned char)g.teclaTexto[0]);
        if (c == 'q') g.pantalla = PANTALLA_SALIR;
        else if (c == 'c') {
            g.seleccionMenu = 0;
            g.pantalla = PANTALLA_CLIENTES;
            asegurarSeleccion(&g.listaClientes, g.totalClientes);
            limpiarMensaje();
        } else if (c == 'p') {
            g.seleccionMenu = 1;
            g.pantalla = PANTALLA_PRESTAMOS;
            refrescarVistaPrestamos();
            asegurarSeleccion(&g.listaPrestamos, g.totalVistaPrestamos);
            limpiarMensaje();
        } else if (c == 'r') {
            g.seleccionMenu = 2;
            g.pantalla = PANTALLA_REPORTES;
            limpiarMensaje();
        }
    }
}

static void manejarClientes(TipoTecla tecla)
{
    int visibles = filasClientesVisibles();
    if (tecla == TECLA_ARRIBA) {
        if (g.listaClientes.indice > 0) g.listaClientes.indice--;
    } else if (tecla == TECLA_ABAJO) {
        if (g.listaClientes.indice < g.totalClientes - 1) g.listaClientes.indice++;
    } else if (tecla == TECLA_INICIO) {
        g.listaClientes.indice = 0;
    } else if (tecla == TECLA_FIN) {
        g.listaClientes.indice = g.totalClientes > 0 ? g.totalClientes - 1 : 0;
    } else if (tecla == TECLA_REPAG) {
        g.listaClientes.indice -= visibles;
        if (g.listaClientes.indice < 0) g.listaClientes.indice = 0;
    } else if (tecla == TECLA_AVPAG) {
        g.listaClientes.indice += visibles;
        if (g.listaClientes.indice >= g.totalClientes)
            g.listaClientes.indice = g.totalClientes > 0 ? g.totalClientes - 1 : 0;
    } else if (tecla == TECLA_ESC) {
        g.pantalla = PANTALLA_MENU;
        limpiarMensaje();
    } else if (tecla == TECLA_ENTER) {
        if (g.totalClientes == 0) {
            ponerMensaje(MENSAJE_AVISO, "No hay clientes registrados.");
        } else {
            generarReporteCliente(g.listaClientes.indice);
            abrirPager("Reporte por cliente", PANTALLA_CLIENTES);
        }
    } else if (tecla == TECLA_TEXTO) {
        int c = minusculaAscii((unsigned char)g.teclaTexto[0]);
        if (c == 'n') {
            abrirFormularioCliente(-1);
        } else if (c == 'e') {
            if (g.totalClientes == 0) ponerMensaje(MENSAJE_AVISO, "No hay clientes para editar.");
            else abrirFormularioCliente(g.listaClientes.indice);
        } else if (c == 'd') {
            if (g.totalClientes == 0) {
                ponerMensaje(MENSAJE_AVISO, "No hay clientes para borrar.");
            } else if (contarPrestamosDeCliente(g.clientes[g.listaClientes.indice].cedula) > 0) {
                ponerMensaje(MENSAJE_ERROR,
                             "No se puede borrar: el cliente tiene préstamos asociados.");
            } else {
                abrirConfirmacionCliente(g.listaClientes.indice);
            }
        } else if (c == '/') {
            abrirBusqueda(0);
        }
    }
}

static void manejarPrestamos(TipoTecla tecla)
{
    int visibles = prestamosVisibles();
    if (tecla == TECLA_ARRIBA) {
        if (g.listaPrestamos.indice > 0) g.listaPrestamos.indice--;
    } else if (tecla == TECLA_ABAJO) {
        if (g.listaPrestamos.indice < g.totalVistaPrestamos - 1) g.listaPrestamos.indice++;
    } else if (tecla == TECLA_INICIO) {
        g.listaPrestamos.indice = 0;
    } else if (tecla == TECLA_FIN) {
        g.listaPrestamos.indice = g.totalVistaPrestamos > 0 ? g.totalVistaPrestamos - 1 : 0;
    } else if (tecla == TECLA_REPAG) {
        g.listaPrestamos.indice -= visibles;
        if (g.listaPrestamos.indice < 0) g.listaPrestamos.indice = 0;
    } else if (tecla == TECLA_AVPAG) {
        g.listaPrestamos.indice += visibles;
        if (g.listaPrestamos.indice >= g.totalVistaPrestamos)
            g.listaPrestamos.indice = g.totalVistaPrestamos > 0 ? g.totalVistaPrestamos - 1 : 0;
    } else if (tecla == TECLA_ESC) {
        g.pantalla = PANTALLA_MENU;
        limpiarMensaje();
    } else if (tecla == TECLA_ENTER) {
        int idx = indicePrestamoDeVista(g.listaPrestamos.indice);
        if (idx < 0) ponerMensaje(MENSAJE_AVISO, "No hay préstamos para mostrar.");
        else {
            generarReportePrestamo(idx);
            abrirPager("Tabla de amortización", PANTALLA_PRESTAMOS);
        }
    } else if (tecla == TECLA_TEXTO) {
        int c = minusculaAscii((unsigned char)g.teclaTexto[0]);
        if (c == 'n') {
            if (g.totalClientes == 0) {
                ponerMensaje(MENSAJE_ERROR, "Primero registre un cliente para crear un préstamo.");
            } else {
                abrirPicker(0);
            }
        } else if (c == 'd') {
            int idx = indicePrestamoDeVista(g.listaPrestamos.indice);
            if (idx < 0) ponerMensaje(MENSAJE_AVISO, "No hay préstamos para borrar.");
            else abrirConfirmacionPrestamo(idx);
        } else if (c == 'f') {
            if (g.filtroCedula[0] != '\0') {
                g.filtroCedula[0] = '\0';
                g.filtroNombre[0] = '\0';
                refrescarVistaPrestamos();
                ponerMensaje(MENSAJE_INFO, "Filtro quitado. Se muestran todos los préstamos.");
            } else if (g.totalClientes == 0) {
                ponerMensaje(MENSAJE_AVISO, "No hay clientes para filtrar.");
            } else {
                abrirPicker(2);
            }
        } else if (c == '/') {
            abrirBusqueda(1);
        }
    }
}

static void manejarReportes(TipoTecla tecla)
{
    if (tecla == TECLA_ARRIBA) {
        if (g.seleccionReportes > 0) g.seleccionReportes--;
    } else if (tecla == TECLA_ABAJO) {
        if (g.seleccionReportes < 2) g.seleccionReportes++;
    } else if (tecla == TECLA_ESC) {
        g.pantalla = PANTALLA_MENU;
        limpiarMensaje();
    } else if (tecla == TECLA_ENTER) {
        if (g.seleccionReportes == 0) {
            if (g.totalClientes == 0) {
                ponerMensaje(MENSAJE_ERROR, "No hay clientes registrados para generar el reporte.");
            } else {
                abrirPicker(1);
            }
        } else if (g.seleccionReportes == 1) {
            generarReporteGeneral();
            abrirPager("Reporte general", PANTALLA_REPORTES);
        } else {
            abrirBusqueda(2);
        }
    }
}

static void manejarPager(TipoTecla tecla)
{
    int visibles = g.alto - 6;
    int maxOffset;
    if (visibles < 1) visibles = 1;
    maxOffset = g.totalLineasReporte - visibles;
    if (maxOffset < 0) maxOffset = 0;

    if (tecla == TECLA_ARRIBA) {
        if (g.pagerOffset > 0) g.pagerOffset--;
    } else if (tecla == TECLA_ABAJO) {
        if (g.pagerOffset < maxOffset) g.pagerOffset++;
    } else if (tecla == TECLA_REPAG) {
        g.pagerOffset -= visibles;
        if (g.pagerOffset < 0) g.pagerOffset = 0;
    } else if (tecla == TECLA_AVPAG) {
        g.pagerOffset += visibles;
        if (g.pagerOffset > maxOffset) g.pagerOffset = maxOffset;
    } else if (tecla == TECLA_INICIO) {
        g.pagerOffset = 0;
    } else if (tecla == TECLA_FIN) {
        g.pagerOffset = maxOffset;
    } else if (tecla == TECLA_ESC) {
        g.pantalla = g.pagerRetorno;
        limpiarMensaje();
    }
}

static void procesarTecla(TipoTecla tecla)
{
    if (tecla == TECLA_SALIR) {
        g.pantalla = PANTALLA_SALIR;
        return;
    }
    if (g.modal != MODAL_NINGUNO) {
        manejarModal(tecla);
        return;
    }
    switch (g.pantalla) {
        case PANTALLA_MENU: manejarMenu(tecla); break;
        case PANTALLA_CLIENTES: manejarClientes(tecla); break;
        case PANTALLA_PRESTAMOS: manejarPrestamos(tecla); break;
        case PANTALLA_REPORTES: manejarReportes(tecla); break;
        case PANTALLA_PAGER: manejarPager(tecla); break;
        default: break;
    }
}

/* ==========================================================================
 * 14. Persistencia JSON
 * ========================================================================== */

static void agregarAdvertencia(const char *formato, ...)
{
    va_list ap;
    if (g.totalAdvertencias >= MAX_ADVERTENCIAS) return;
    va_start(ap, formato);
    vsnprintf(g.advertencias[g.totalAdvertencias], sizeof(g.advertencias[0]), formato, ap);
    va_end(ap);
    g.totalAdvertencias++;
}

static int jsonEscape(const char *origen, char *destino, size_t tam)
{
    size_t i;
    size_t j = 0;
    for (i = 0; origen[i] != '\0'; i++) {
        unsigned char c = (unsigned char)origen[i];
        const char *reemplazo = NULL;
        char unicode[8];
        if (c == '"') reemplazo = "\\\"";
        else if (c == '\\') reemplazo = "\\\\";
        else if (c == '\n') reemplazo = "\\n";
        else if (c == '\r') reemplazo = "\\r";
        else if (c == '\t') reemplazo = "\\t";
        else if (c < 0x20) {
            snprintf(unicode, sizeof(unicode), "\\u%04x", c);
            reemplazo = unicode;
        }
        if (reemplazo != NULL) {
            size_t n = strlen(reemplazo);
            if (j + n >= tam) return 0;
            memcpy(destino + j, reemplazo, n);
            j += n;
        } else {
            if (j + 1 >= tam) return 0;
            destino[j++] = (char)c;
        }
    }
    destino[j] = '\0';
    return 1;
}

static int guardarDatos(void)
{
    FILE *archivo;
    int i;
    char cedula[512];
    char nombre[512];
    char telefono[512];
    char direccion[512];
    char email[512];
    char marca[512];
    char modelo[512];
    char placa[512];

    archivo = fopen(ARCHIVO_TEMPORAL, "wb");
    if (archivo == NULL) return 0;

    fprintf(archivo, "{\n");
    if (g.totalClientes == 0) {
        fprintf(archivo, "  \"clientes\": [],\n");
    } else {
        fprintf(archivo, "  \"clientes\": [\n");
        for (i = 0; i < g.totalClientes; i++) {
            jsonEscape(g.clientes[i].cedula, cedula, sizeof(cedula));
            jsonEscape(g.clientes[i].nombre, nombre, sizeof(nombre));
            jsonEscape(g.clientes[i].telefono, telefono, sizeof(telefono));
            jsonEscape(g.clientes[i].direccion, direccion, sizeof(direccion));
            jsonEscape(g.clientes[i].email, email, sizeof(email));
            fprintf(archivo,
                    "    {\"cedula\":\"%s\",\"nombre\":\"%s\",\"telefono\":\"%s\","
                    "\"direccion\":\"%s\",\"email\":\"%s\"}%s\n",
                    cedula, nombre, telefono, direccion, email,
                    (i + 1 < g.totalClientes) ? "," : "");
        }
        fprintf(archivo, "  ],\n");
    }

    if (g.totalPrestamos == 0) {
        fprintf(archivo, "  \"prestamos\": []\n");
    } else {
        fprintf(archivo, "  \"prestamos\": [\n");
        for (i = 0; i < g.totalPrestamos; i++) {
            Prestamo *p = &g.prestamos[i];
            jsonEscape(p->cedula, cedula, sizeof(cedula));
            jsonEscape(p->marca, marca, sizeof(marca));
            jsonEscape(p->modelo, modelo, sizeof(modelo));
            jsonEscape(p->placa, placa, sizeof(placa));
            fprintf(archivo,
                    "    {\"id\":%d,\"cedula\":\"%s\",\"marca\":\"%s\",\"modelo\":\"%s\","
                    "\"anio\":%d,\"placa\":\"%s\",\"valorVehiculo\":%.2f,\"precio\":%.2f,"
                    "\"avance\":%.2f,\"meses\":%d,\"tasaAnual\":%.2f}%s\n",
                    p->id, cedula, marca, modelo, p->anio, placa,
                    p->valorVehiculo, p->precio, p->avance, p->meses, p->tasaAnual,
                    (i + 1 < g.totalPrestamos) ? "," : "");
        }
        fprintf(archivo, "  ]\n");
    }
    fprintf(archivo, "}\n");

    if (ferror(archivo)) {
        fclose(archivo);
        remove(ARCHIVO_TEMPORAL);
        return 0;
    }
    if (fclose(archivo) != 0) {
        remove(ARCHIVO_TEMPORAL);
        return 0;
    }
    if (!MoveFileExA(ARCHIVO_TEMPORAL, ARCHIVO_DATOS,
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        remove(ARCHIVO_TEMPORAL);
        return 0;
    }
    return 1;
}

static void jsonSaltarEspacios(const char **p)
{
    while (**p == ' ' || **p == '\t' || **p == '\r' || **p == '\n') (*p)++;
}

static int jsonHexValor(int c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static int jsonAgregarByte(char *destino, size_t tam, size_t *j, unsigned char c)
{
    if (*j + 1 >= tam) return 0;
    destino[(*j)++] = (char)c;
    return 1;
}

static int jsonLeerCadena(const char **p, char *destino, size_t tam)
{
    size_t j = 0;
    if (**p != '"') return 0;
    (*p)++;
    while (**p != '\0' && **p != '"') {
        unsigned char c = (unsigned char)**p;
        if (c == '\\') {
            char esc;
            (*p)++;
            esc = **p;
            if (esc == '\0') return 0;
            if (esc == '"' || esc == '\\' || esc == '/') {
                if (!jsonAgregarByte(destino, tam, &j, (unsigned char)esc)) return 0;
                (*p)++;
            } else if (esc == 'b' || esc == 'f' || esc == 'n' || esc == 'r' || esc == 't') {
                char valor = esc == 'b' ? '\b' : esc == 'f' ? '\f' :
                             esc == 'n' ? '\n' : esc == 'r' ? '\r' : '\t';
                if (!jsonAgregarByte(destino, tam, &j, (unsigned char)valor)) return 0;
                (*p)++;
            } else if (esc == 'u') {
                int i;
                unsigned int codigo = 0;
                (*p)++;
                for (i = 0; i < 4; i++) {
                    int h = jsonHexValor((unsigned char)**p);
                    if (h < 0) return 0;
                    codigo = codigo * 16u + (unsigned int)h;
                    (*p)++;
                }
                if (codigo <= 0x7F) {
                    if (!jsonAgregarByte(destino, tam, &j, (unsigned char)codigo)) return 0;
                } else if (codigo <= 0x7FF) {
                    if (!jsonAgregarByte(destino, tam, &j, (unsigned char)(0xC0 | (codigo >> 6)))) return 0;
                    if (!jsonAgregarByte(destino, tam, &j, (unsigned char)(0x80 | (codigo & 0x3F)))) return 0;
                } else {
                    if (!jsonAgregarByte(destino, tam, &j, (unsigned char)(0xE0 | (codigo >> 12)))) return 0;
                    if (!jsonAgregarByte(destino, tam, &j, (unsigned char)(0x80 | ((codigo >> 6) & 0x3F)))) return 0;
                    if (!jsonAgregarByte(destino, tam, &j, (unsigned char)(0x80 | (codigo & 0x3F)))) return 0;
                }
            } else {
                return 0;
            }
        } else {
            if (!jsonAgregarByte(destino, tam, &j, c)) return 0;
            (*p)++;
        }
    }
    if (**p != '"') return 0;
    (*p)++;
    destino[j] = '\0';
    return 1;
}

static int jsonSaltarCadena(const char **p)
{
    if (**p != '"') return 0;
    (*p)++;
    while (**p != '\0' && **p != '"') {
        if (**p == '\\') {
            (*p)++;
            if (**p == '\0') return 0;
        }
        (*p)++;
    }
    if (**p != '"') return 0;
    (*p)++;
    return 1;
}

static int jsonSaltarValor(const char **p)
{
    jsonSaltarEspacios(p);
    if (**p == '"') return jsonSaltarCadena(p);
    if (**p == '{' || **p == '[') {
        int profundidad = 0;
        do {
            if (**p == '"') {
                if (!jsonSaltarCadena(p)) return 0;
                continue;
            }
            if (**p == '{' || **p == '[') profundidad++;
            else if (**p == '}' || **p == ']') profundidad--;
            if (**p != '\0') (*p)++;
            if (profundidad == 0) break;
        } while (**p != '\0');
        return profundidad == 0;
    }
    while (**p != '\0' && **p != ',' && **p != '}' && **p != ']' && **p != '\n') (*p)++;
    return 1;
}

static int jsonBuscarCampo(const char *objeto, const char *clave,
                           const char **valor, int *esCadena)
{
    const char *p = strchr(objeto, '{');
    if (p == NULL) return 0;
    p++;
    for (;;) {
        char nombre[80];
        jsonSaltarEspacios(&p);
        if (*p == '}' || *p == '\0') return 0;
        if (*p != '"') return 0;
        if (!jsonLeerCadena(&p, nombre, sizeof(nombre))) return 0;
        jsonSaltarEspacios(&p);
        if (*p != ':') return 0;
        p++;
        jsonSaltarEspacios(&p);
        if (strcmp(nombre, clave) == 0) {
            *valor = p;
            *esCadena = (*p == '"');
            return 1;
        }
        if (!jsonSaltarValor(&p)) return 0;
        jsonSaltarEspacios(&p);
        if (*p == ',') {
            p++;
            continue;
        }
        return 0;
    }
}

static int jsonObtenerTexto(const char *objeto, const char *clave, char *destino, size_t tam)
{
    const char *valor = NULL;
    int esCadena = 0;
    if (!jsonBuscarCampo(objeto, clave, &valor, &esCadena)) return 0;
    if (!esCadena) return 0;
    return jsonLeerCadena(&valor, destino, tam);
}

static int jsonObtenerNumero(const char *objeto, const char *clave, double *resultado)
{
    const char *valor = NULL;
    int esCadena = 0;
    char token[80];
    int i = 0;
    char *fin = NULL;
    if (!jsonBuscarCampo(objeto, clave, &valor, &esCadena)) return 0;
    if (esCadena) return 0;
    while (*valor != '\0' && *valor != ',' && *valor != '}' && *valor != ']' &&
           !isspace((unsigned char)*valor) && i < (int)sizeof(token) - 1) {
        token[i++] = *valor;
        valor++;
    }
    token[i] = '\0';
    if (i == 0) return 0;
    *resultado = strtod(token, &fin);
    if (fin == token || *fin != '\0') return 0;
    return 1;
}

static int jsonObtenerEntero(const char *objeto, const char *clave, int *resultado)
{
    double numero;
    if (!jsonObtenerNumero(objeto, clave, &numero)) return 0;
    if (numero < -2147483647.0 || numero > 2147483647.0) return 0;
    if ((double)(int)numero != numero) return 0;
    *resultado = (int)numero;
    return 1;
}

static void cargarDatos(void)
{
    FILE *archivo;
    char linea[2048];
    int numeroLinea = 0;
    int maxId = 0;
    int i;

    g.totalClientes = 0;
    g.totalPrestamos = 0;
    g.siguienteId = 1;
    g.totalAdvertencias = 0;
    g.modificado = 0;

    archivo = fopen(ARCHIVO_DATOS, "rb");
    if (archivo == NULL) {
        if (GetFileAttributesA(ARCHIVO_DATOS) != INVALID_FILE_ATTRIBUTES) {
            agregarAdvertencia("No se pudo abrir datos.json. Se inicia con listas vacías.");
        }
        return;
    }

    while (fgets(linea, sizeof(linea), archivo) != NULL) {
        char *inicio = linea;
        numeroLinea++;
        if (numeroLinea == 1 && strncmp(inicio, "\xEF\xBB\xBF", 3) == 0) inicio += 3;
        while (*inicio == ' ' || *inicio == '\t' || *inicio == '\r' || *inicio == '\n') inicio++;
        if (*inicio != '{') continue;

        {
            const char *v = NULL;
            int esCadena = 0;
            int esPrestamo = jsonBuscarCampo(inicio, "id", &v, &esCadena);
            if (esPrestamo) {
                Prestamo p;
                int id;
                int anio;
                int meses;
                double valorVehiculo;
                double precio;
                double avance;
                double tasa;
                int valido = 1;

                memset(&p, 0, sizeof(p));
                if (!jsonObtenerEntero(inicio, "id", &id) || id <= 0) valido = 0;
                if (!jsonObtenerTexto(inicio, "cedula", p.cedula, sizeof(p.cedula))) valido = 0;
                if (!jsonObtenerTexto(inicio, "marca", p.marca, sizeof(p.marca))) valido = 0;
                if (!jsonObtenerTexto(inicio, "modelo", p.modelo, sizeof(p.modelo))) valido = 0;
                if (!jsonObtenerEntero(inicio, "anio", &anio)) valido = 0;
                if (!jsonObtenerTexto(inicio, "placa", p.placa, sizeof(p.placa))) valido = 0;
                if (!jsonObtenerNumero(inicio, "valorVehiculo", &valorVehiculo)) valido = 0;
                if (!jsonObtenerNumero(inicio, "precio", &precio)) valido = 0;
                if (!jsonObtenerNumero(inicio, "avance", &avance)) valido = 0;
                if (!jsonObtenerEntero(inicio, "meses", &meses)) valido = 0;
                if (!jsonObtenerNumero(inicio, "tasaAnual", &tasa)) valido = 0;

                recortarEspacios(p.cedula);
                recortarEspacios(p.marca);
                recortarEspacios(p.modelo);
                recortarEspacios(p.placa);
                if (p.cedula[0] == '\0' || p.marca[0] == '\0' ||
                    p.modelo[0] == '\0' || p.placa[0] == '\0') valido = 0;
                if (valido && (anio < 1900 || anio > 2100)) valido = 0;
                if (valido && (valorVehiculo <= 0.0 || precio <= 0.0)) valido = 0;
                if (valido && (avance < 0.0 || avance >= precio)) valido = 0;
                if (valido && (meses < 1 || meses > MAX_MESES)) valido = 0;
                if (valido && (tasa < 0.0 || tasa > 100.0)) valido = 0;
                if (valido && indicePrestamoPorId(id) >= 0) valido = 0;

                if (!valido) {
                    agregarAdvertencia("Línea %d: préstamo inválido u omitido.", numeroLinea);
                    continue;
                }
                if (g.totalPrestamos >= MAX_PRESTAMOS) {
                    agregarAdvertencia("Línea %d: se superó el límite de préstamos.", numeroLinea);
                    continue;
                }
                p.id = id;
                p.anio = anio;
                p.valorVehiculo = redondear2(valorVehiculo);
                p.precio = redondear2(precio);
                p.avance = redondear2(avance);
                p.meses = meses;
                p.tasaAnual = redondear2(tasa);
                g.prestamos[g.totalPrestamos++] = p;
                if (id > maxId) maxId = id;
            } else if (jsonBuscarCampo(inicio, "cedula", &v, &esCadena)) {
                Cliente c;
                int valido = 1;

                memset(&c, 0, sizeof(c));
                if (!jsonObtenerTexto(inicio, "cedula", c.cedula, sizeof(c.cedula))) valido = 0;
                if (!jsonObtenerTexto(inicio, "nombre", c.nombre, sizeof(c.nombre))) valido = 0;
                if (!jsonObtenerTexto(inicio, "telefono", c.telefono, sizeof(c.telefono))) valido = 0;
                if (!jsonObtenerTexto(inicio, "direccion", c.direccion, sizeof(c.direccion))) valido = 0;
                if (!jsonObtenerTexto(inicio, "email", c.email, sizeof(c.email))) valido = 0;
                recortarEspacios(c.cedula);
                recortarEspacios(c.nombre);
                if (c.cedula[0] == '\0' || c.nombre[0] == '\0') valido = 0;
                if (valido && buscarClientePorCedula(c.cedula) >= 0) valido = 0;

                if (!valido) {
                    agregarAdvertencia("Línea %d: cliente inválido, incompleto o duplicado.", numeroLinea);
                    continue;
                }
                if (g.totalClientes >= MAX_CLIENTES) {
                    agregarAdvertencia("Línea %d: se superó el límite de clientes.", numeroLinea);
                    continue;
                }
                g.clientes[g.totalClientes++] = c;
            }
        }
    }

    if (ferror(archivo)) {
        agregarAdvertencia("Ocurrió un error al leer datos.json.");
    }
    fclose(archivo);

    for (i = 0; i < g.totalPrestamos; ) {
        if (buscarClientePorCedula(g.prestamos[i].cedula) < 0) {
            int j;
            agregarAdvertencia("Préstamo #%d omitido: su cédula no existe en clientes.", g.prestamos[i].id);
            for (j = i; j < g.totalPrestamos - 1; j++) {
                g.prestamos[j] = g.prestamos[j + 1];
            }
            g.totalPrestamos--;
        } else {
            i++;
        }
    }

    g.siguienteId = maxId + 1;
    if (g.siguienteId < 1) g.siguienteId = 1;
    refrescarVistaPrestamos();
}

/* ==========================================================================
 * 15. Programa principal
 * ========================================================================== */

int main(void)
{
    memset(&g, 0, sizeof(g));
    g.pantalla = PANTALLA_MENU;
    g.seleccionMenu = 0;
    g.seleccionReportes = 0;
    g.tipoMensaje = MENSAJE_INFO;
    g.siguienteId = 1;

    cargarDatos();

    if (!iniciarTerminal()) {
        printf("No se pudo iniciar la interfaz de terminal.\n");
        printf("Se requiere Windows 10 o superior con soporte de secuencias ANSI (VT).\n");
        printf("Ejecute el programa desde Windows Terminal, PowerShell o la consola de Windows.\n");
        return 1;
    }

    if (g.totalAdvertencias > 0) abrirAdvertencias();

    while (g.pantalla != PANTALLA_SALIR) {
        g.teclaBytes = 0;
        dibujar();
        if (g.pantalla == PANTALLA_SALIR) break;
        {
            TipoTecla tecla = leerTecla(g.teclaTexto, &g.teclaBytes);
            procesarTecla(tecla);
        }
    }

    if (g.modificado) guardarDatos();
    restaurarTerminal();
    return 0;
}

/* === FIN DEL PROGRAMA === */

