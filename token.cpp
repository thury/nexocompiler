#include "token.h"

const char* nombre_token(TipoToken tipo) {
    switch (tipo) {
        case TipoToken::NumEntero: return "NumEntero";
        case TipoToken::NumReal: return "NumReal";
        case TipoToken::NumNotacionCientifica: return "NumNotacionCientifica";
        case TipoToken::Id: return "Id";
        case TipoToken::Signo: return "Signo";
        case TipoToken::Asignacion: return "Asignacion";
        case TipoToken::CadenaCaracteres: return "CadenaCaracteres";
        case TipoToken::Igualdad: return "Igualdad";
        case TipoToken::ParentesisAbre: return "ParentesisAbre";
        case TipoToken::ParentesisCierra: return "ParentesisCierra";
        case TipoToken::ComparadorMayor: return "ComparadorMayor";
        case TipoToken::PuntoYComa: return "SEMIC";
        case TipoToken::Operador: return "Operador";
        case TipoToken::KwArranca: return "KW_ARRANCA";
        case TipoToken::KwCierra: return "KW_CIERRA";
        case TipoToken::KwSi: return "KW_SI";
        case TipoToken::KwSino: return "KW_SINO";
        case TipoToken::KwMuestra: return "KW_MUESTRA";
        case TipoToken::KwCarga: return "KW_CARGA";
        case TipoToken::KwLimpia: return "KW_LIMPIA";
        case TipoToken::KwDivide: return "KW_DIVIDE";
        case TipoToken::KwEn: return "KW_EN";
        case TipoToken::KwCrea: return "KW_CREA";
        case TipoToken::KwRepetir: return "KW_REPETIR";
        case TipoToken::KwVeces: return "KW_VECES";
        case TipoToken::KwEntrena: return "KW_ENTRENA";
        case TipoToken::KwCon: return "KW_CON";
        case TipoToken::KwHasta: return "KW_HASTA";
        case TipoToken::KwAlcanzado: return "KW_ALCANZADO";
        case TipoToken::KwPredice: return "KW_PREDICE";
        case TipoToken::KwGuarda: return "KW_GUARDA";
        case TipoToken::FinDeArchivo: return "EOF";
    }
    return "Desconocido";
}
