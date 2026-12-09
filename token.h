#pragma once

#include <string>

// Cada palabra reservada tiene su propio tipo. El resto del compilador compara
// enums; nunca strings como "KW_SI".
enum class TipoToken {
    NumEntero, NumReal, NumNotacionCientifica, Id, Signo, Asignacion,
    CadenaCaracteres, Igualdad, ParentesisAbre, ParentesisCierra,
    ComparadorMayor, PuntoYComa, Operador,
    KwArranca, KwCierra, KwSi, KwSino, KwMuestra, KwCarga, KwLimpia, KwDivide,
    KwEn, KwCrea, KwRepetir, KwVeces, KwEntrena, KwCon, KwHasta, KwAlcanzado,
    KwPredice, KwGuarda,
    FinDeArchivo
};

struct Token {
    TipoToken tipo = TipoToken::FinDeArchivo;
    std::string lexema;
    int linea = 0;
};

// Nombre legible del tipo (solo para mostrar en tablas y mensajes).
const char* nombre_token(TipoToken tipo);
