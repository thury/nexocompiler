#include "analizador_lexico.h"

#include <cctype>
#include <iomanip>
#include <ostream>
#include <unordered_map>
#include <utility>

namespace {

enum Columna {
    DELIMITADOR = 0, DIGITO, PUNTO, SIGNO, NOTACION_CIENTIFICA, LETRA,
    GUION_BAJO, OPERADOR, OP_IGUAL, COMILLAS, PARENTESIS_ABRIR,
    PARENTESIS_CERRAR, COMPARADOR_MAYOR, SEMI, NUM_COLUMNAS
};

// Codigos negativos de la matriz = error.
enum CodigoError {
    ERROR_FORMATO_NUM_REAL = -1,
    ERROR_FORMATO_NUM_NOTACION_CIENTIFICA = -2,
    ERROR_EXPONENTE_NO_ENTERO = -3,
    ERROR_PUNTO_DESPUES_IDENTIFICADOR = -4,
    ERROR_SIGNO_DESPUES_IDENTIFICADOR = -5,
    ERROR_IDENTIFICADOR_NO_VALIDO = -6,
    ERROR_DEFINICION = -7,
    ERROR_CARACTER_INVALIDO = -100,
    ERROR_CADENA_SIN_CERRAR = -101
};

// Estados de aceptacion: multiplos de 100. Estado 9 = dentro de una cadena.
constexpr int ESTADO_CADENA = 9;
constexpr int ACEPTA_ENTERO = 100;
constexpr int ACEPTA_REAL = 200;
constexpr int ACEPTA_NOTACION_CIENTIFICA = 300;
constexpr int ACEPTA_ID = 400;
constexpr int ACEPTA_SIGNO = 500;
constexpr int ACEPTA_ASIGNACION = 600;
constexpr int ACEPTA_CADENA = 700;
constexpr int ACEPTA_IGUALDAD = 800;
constexpr int ACEPTA_PARENTESIS_ABRE = 900;
constexpr int ACEPTA_PARENTESIS_CIERRA = 1000;
constexpr int ACEPTA_COMPARADOR_MAYOR = 1100;
constexpr int ACEPTA_PUNTO_Y_COMA = 1200;
constexpr int ACEPTA_OPERADOR = 1300;

// 0(esp) 1(dig) 2(.) 3(+-) 4(Ee) 5(let) 6(_) 7(op) 8(=) 9(") 10( ( ) 11( ) ) 12( > ) 13( ; )
constexpr int MATRIZ[10][NUM_COLUMNAS] = {
        // 0(esp) 1(dig) 2(.)  3(+-) 4(Ee) 5(let) 6(_)  7(op) 8(=)  9(")  10( ( ) 11( ) ) 12( > ) 13( ; )
        {  0,     1,    -5,   500,  7,    7,    -5,   1300,  8,    9,    900,   1000,    1100,1200},
        {100,     1,     2,    -3,  4,    -1,   -1,   -1,   -1,   -1,    -1,     -1,     -6 ,  -1},
        { -2,     3,    -2,    -2, -2,    -2,   -2,   -2,   -2,   -1,    -2,     -2,     -2 ,  -1},
        {200,     3,    -2,    -1,  4,    -2,   -2,   -1,   -2,   -1,    -1,     -1,     -1 ,  -1},
        { -3,     6,    -3,     5, -3,    -3,   -3,   -1,   -2,   -2,    -3,     -3,     -3 ,  -2},
        { -3,     6,    -3,    -3, -3,    -3,   -3,   -1,   -1,   -2,    -3,     -3,     -3 ,  -2},
        {300,     6,    -3,    -4, -4,    -4,   -4,   -4,   -4,   -4,    -4,     -4,     -4 ,  -2},
        {400,     7,    -4,    -6,  7,     7,    7,   -6,   -6,   -6,    -6,     -6,     -6 ,  -6},
        {600,    -1,    -1,    -1, -1,    -1,   -1,   -1,  800,   -1,    -1,     -6,     -6 ,  -7},
        {  9,     9,     9,     9,  9,     9,    9,    9,    9,  700,     9,      9,      9 ,   9}
};

int obtener_columna(char c) {
    switch (c) {
        case ' ': case '\t': return DELIMITADOR;
        case '.': return PUNTO;
        case '+': case '-': return SIGNO;
        case 'E': case 'e': return NOTACION_CIENTIFICA;
        case '_': return GUION_BAJO;
        case '*': case '/': case '%': return OPERADOR;
        case '=': return OP_IGUAL;
        case '"': return COMILLAS;
        case '(': return PARENTESIS_ABRIR;
        case ')': return PARENTESIS_CERRAR;
        case '>': return COMPARADOR_MAYOR;
        case ';': return SEMI;
        default: break;
    }
    unsigned char u = static_cast<unsigned char>(c);
    if (std::isdigit(u)) return DIGITO;
    if (std::isalpha(u)) return LETRA;
    return -1;
}

// Solo estas palabras son reservadas: son las que el parser realmente usa.
const std::unordered_map<std::string, TipoToken>& palabras_reservadas() {
    static const std::unordered_map<std::string, TipoToken> tabla = {
        {"arranca", TipoToken::KwArranca},   {"cierra", TipoToken::KwCierra},
        {"si", TipoToken::KwSi},             {"sino", TipoToken::KwSino},
        {"muestra", TipoToken::KwMuestra},   {"carga", TipoToken::KwCarga},
        {"limpia", TipoToken::KwLimpia},     {"divide", TipoToken::KwDivide},
        {"en", TipoToken::KwEn},             {"crea", TipoToken::KwCrea},
        {"repetir", TipoToken::KwRepetir},   {"veces", TipoToken::KwVeces},
        {"entrena", TipoToken::KwEntrena},   {"con", TipoToken::KwCon},
        {"hasta", TipoToken::KwHasta},       {"alcanzado", TipoToken::KwAlcanzado},
        {"predice", TipoToken::KwPredice},   {"guarda", TipoToken::KwGuarda},
    };
    return tabla;
}

TipoToken tipo_de_estado(int estado, const std::string& lexema) {
    switch (estado) {
        case ACEPTA_ENTERO: return TipoToken::NumEntero;
        case ACEPTA_REAL: return TipoToken::NumReal;
        case ACEPTA_NOTACION_CIENTIFICA: return TipoToken::NumNotacionCientifica;
        case ACEPTA_ID: {
            auto it = palabras_reservadas().find(lexema);
            return it == palabras_reservadas().end() ? TipoToken::Id : it->second;
        }
        case ACEPTA_SIGNO: return TipoToken::Signo;
        case ACEPTA_ASIGNACION: return TipoToken::Asignacion;
        case ACEPTA_CADENA: return TipoToken::CadenaCaracteres;
        case ACEPTA_IGUALDAD: return TipoToken::Igualdad;
        case ACEPTA_PARENTESIS_ABRE: return TipoToken::ParentesisAbre;
        case ACEPTA_PARENTESIS_CIERRA: return TipoToken::ParentesisCierra;
        case ACEPTA_COMPARADOR_MAYOR: return TipoToken::ComparadorMayor;
        case ACEPTA_PUNTO_Y_COMA: return TipoToken::PuntoYComa;
        case ACEPTA_OPERADOR: return TipoToken::Operador;
        default: break;
    }
    return TipoToken::Id;
}

const char* descripcion_error(int codigo) {
    switch (codigo) {
        case ERROR_FORMATO_NUM_REAL: return "Error de formato en el numero real";
        case ERROR_FORMATO_NUM_NOTACION_CIENTIFICA: return "Error de formato en la notacion cientifica";
        case ERROR_EXPONENTE_NO_ENTERO: return "El exponente debe ser un numero entero";
        case ERROR_PUNTO_DESPUES_IDENTIFICADOR: return "No se permiten puntos despues de un identificador";
        case ERROR_SIGNO_DESPUES_IDENTIFICADOR: return "No se permiten signos despues de un identificador";
        case ERROR_IDENTIFICADOR_NO_VALIDO: return "Identificador no valido";
        case ERROR_DEFINICION: return "Error de definicion";
        case ERROR_CADENA_SIN_CERRAR: return "Cadena sin cerrar (falta la comilla de cierre)";
        default: return "Caracter no reconocido o invalido";
    }
}

// Estado de aceptacion que produce un delimitador en el estado q (0 si no acepta).
int aceptacion_por_delimitador(int q) {
    int e = MATRIZ[q][DELIMITADOR];
    return (e != 0 && e % 100 == 0) ? e : 0;
}

}  // namespace

AnalizadorLexico::AnalizadorLexico(std::string fuente) : fuente_(std::move(fuente)) {}

void AnalizadorLexico::error(const std::string& lexema, int codigo, int linea) {
    errores_.push_back({Etapa::Lexico, Severidad::Error, linea,
                        "Token \"" + lexema + "\": " + descripcion_error(codigo)});
}

std::vector<Token> AnalizadorLexico::tokenizar() {
    std::vector<Token> tokens;
    int q = 0;
    std::string lexema;
    int linea = 1;

    auto emitir = [&](int estado) {
        tokens.push_back(Token{tipo_de_estado(estado, lexema), lexema, linea});
        q = 0;
        lexema.clear();
    };

    // Cierra el lexema en curso como si llegara un delimitador (fin de linea o
    // de archivo). Si no es un token valido se reporta, nunca se pierde en silencio.
    auto cerrar_pendiente = [&]() {
        int estado = aceptacion_por_delimitador(q);
        if (estado != 0) {
            emitir(estado);
            return;
        }
        int codigo = (q == ESTADO_CADENA) ? ERROR_CADENA_SIN_CERRAR : MATRIZ[q][DELIMITADOR];
        error(lexema, codigo, linea);
        q = 0;
        lexema.clear();
    };

    size_t i = 0;
    while (i < fuente_.size()) {
        char c = fuente_[i];

        if (c == '\n' || c == '\r') {
            if (!lexema.empty()) cerrar_pendiente();
            if (c == '\n') ++linea;   // la linea se incrementa DESPUES de cerrar el token
            ++i;
            continue;
        }

        // Dentro de una cadena cualquier caracter es valido salvo la comilla de cierre.
        if (q == ESTADO_CADENA && c != '"') {
            lexema.push_back(c);
            ++i;
            continue;
        }

        int col = obtener_columna(c);
        if (col == -1) {
            int estado = aceptacion_por_delimitador(q);
            if (estado != 0) {
                emitir(estado);
                continue;
            }
            error(std::string(1, c), ERROR_CARACTER_INVALIDO, linea);
            ++i;
            continue;
        }

        int nuevo_estado = MATRIZ[q][col];
        if (nuevo_estado < 0) {
            int estado = aceptacion_por_delimitador(q);
            if (estado != 0) {
                emitir(estado);   // no consume c: se vuelve a leer desde q = 0
                continue;
            }
            error(lexema + c, nuevo_estado, linea);
            q = 0;
            lexema.clear();
            ++i;
            continue;
        }

        q = nuevo_estado;
        if (col != DELIMITADOR || q == ESTADO_CADENA) lexema.push_back(c);
        if (q % 100 == 0 && q != 0) emitir(q);
        ++i;
    }

    if (!lexema.empty()) cerrar_pendiente();   // ultimo token sin delimitador final
    return tokens;
}

void imprimir_tokens(const std::vector<Token>& tokens, std::ostream& os) {
    const char* linea = "=============================================================================\n";
    os << "\n" << linea << std::left << std::setw(8) << "#" << std::setw(25) << "TOKEN"
       << std::setw(30) << "TIPO DE TOKEN" << std::setw(10) << "LINEA" << "\n" << linea;
    for (size_t idx = 0; idx < tokens.size(); ++idx) {
        os << std::left << std::setw(8) << idx << std::setw(25) << tokens[idx].lexema
           << std::setw(30) << nombre_token(tokens[idx].tipo) << std::setw(10) << tokens[idx].linea << "\n";
    }
    os << linea;
}
