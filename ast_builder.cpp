#include "ast_builder.h"

#include <cstdlib>
#include <stdexcept>
#include <utility>

namespace {

using NT = NoTerminal;
using TT = TipoToken;
using NodoPtr = std::unique_ptr<Nodo>;
using Lista = std::vector<NodoPtr>;

const NodoParse& hijo(const NodoParse& n, size_t i) { return *n.hijos.at(i); }
const std::string& lexema(const NodoParse& n) { return n.token.lexema; }

// Linea del primer token que aparece dentro del nodo (0 si no hay ninguno).
int primera_linea(const NodoParse& n) {
    if (n.simbolo.es_terminal) return n.token.linea;
    for (const auto& h : n.hijos) {
        int l = primera_linea(*h);
        if (l > 0) return l;
    }
    return 0;
}

// -1 si no es un entero representable (el analisis semantico lo reporta).
int a_entero(const std::string& s) {
    char* fin = nullptr;
    long v = std::strtol(s.c_str(), &fin, 10);
    if (*fin != '\0' || v < 0 || v > 1000000000L) return -1;
    return static_cast<int>(v);
}

NodoPtr nuevo(TipoNodo tipo, const NodoParse& origen) { return std::make_unique<Nodo>(tipo, primera_linea(origen)); }

NodoPtr expresion(const NodoParse& n);

NodoPtr funcion_ml(const NodoParse& n) {
    switch (hijo(n, 0).simbolo.token) {
        case TT::KwCarga: {
            NodoPtr r = nuevo(TipoNodo::Carga, n);
            r->texto = lexema(hijo(n, 2));
            return r;
        }
        case TT::KwCrea: {
            NodoPtr r = nuevo(TipoNodo::CreaModelo, n);
            r->nombre = lexema(hijo(n, 1));
            return r;
        }
        case TT::KwPredice: {
            NodoPtr r = nuevo(TipoNodo::Predice, n);
            r->nombre = lexema(hijo(n, 1));
            return r;
        }
        default: break;
    }
    throw std::logic_error("ml_func con un token inesperado");
}

NodoPtr factor(const NodoParse& n) {
    const NodoParse& p = hijo(n, 0);
    if (!p.simbolo.es_terminal) return funcion_ml(p);
    switch (p.simbolo.token) {
        case TT::NumEntero:
        case TT::NumReal:
        case TT::NumNotacionCientifica: {
            NodoPtr r = nuevo(TipoNodo::Numero, n);
            r->texto = lexema(p);
            return r;
        }
        case TT::Id: {
            NodoPtr r = nuevo(TipoNodo::Identificador, n);
            r->nombre = lexema(p);
            return r;
        }
        case TT::Signo: {
            NodoPtr r = nuevo(TipoNodo::Unario, n);
            r->nombre = lexema(p);
            r->izq = factor(hijo(n, 1));
            return r;
        }
        case TT::ParentesisAbre:
            return expresion(hijo(n, 1));   // los parentesis solo agrupan: no generan nodo
        default: break;
    }
    throw std::logic_error("factor con un token inesperado");
}

NodoPtr binario(const Token& op, NodoPtr izq, NodoPtr der) {
    NodoPtr r = std::make_unique<Nodo>(TipoNodo::Binario, op.linea);
    r->nombre = op.lexema;
    r->izq = std::move(izq);
    r->der = std::move(der);
    return r;
}

// term -> factor term' ; term' -> operador factor term' | e   (asociativo a la izquierda)
NodoPtr termino(const NodoParse& n) {
    NodoPtr acc = factor(hijo(n, 0));
    const NodoParse* resto = &hijo(n, 1);
    while (!resto->hijos.empty()) {
        acc = binario(hijo(*resto, 0).token, std::move(acc), factor(hijo(*resto, 1)));
        resto = &hijo(*resto, 2);
    }
    return acc;
}

// arith -> term arith' ; arith' -> signo term arith' | e
NodoPtr aritmetica(const NodoParse& n) {
    NodoPtr acc = termino(hijo(n, 0));
    const NodoParse* resto = &hijo(n, 1);
    while (!resto->hijos.empty()) {
        acc = binario(hijo(*resto, 0).token, std::move(acc), termino(hijo(*resto, 1)));
        resto = &hijo(*resto, 2);
    }
    return acc;
}

// expression -> arith expr' ; expr' -> '>' arith | e
NodoPtr expresion(const NodoParse& n) {
    NodoPtr izq = aritmetica(hijo(n, 0));
    const NodoParse& resto = hijo(n, 1);
    if (resto.hijos.empty()) return izq;
    return binario(hijo(resto, 0).token, std::move(izq), aritmetica(hijo(resto, 1)));
}

NodoPtr sentencia(const NodoParse& n);

// statements -> statement statements | e   (se recorre en bucle, no recursivamente)
void sentencias(const NodoParse& n, Lista& salida) {
    const NodoParse* actual = &n;
    while (!actual->hijos.empty()) {
        salida.push_back(sentencia(hijo(*actual, 0)));
        actual = &hijo(*actual, 1);
    }
}

NodoPtr sentencia_ml(const NodoParse& n) {
    switch (hijo(n, 0).simbolo.token) {
        case TT::KwLimpia: {
            NodoPtr r = nuevo(TipoNodo::Limpia, n);
            r->nombre = lexema(hijo(n, 1));
            return r;
        }
        case TT::KwDivide: {
            NodoPtr r = nuevo(TipoNodo::Divide, n);
            r->nombre = lexema(hijo(n, 1));
            r->cantidad = a_entero(lexema(hijo(n, 3)));
            return r;
        }
        case TT::KwEntrena: {
            NodoPtr r = nuevo(TipoNodo::Entrena, n);
            r->nombre = lexema(hijo(n, 1));
            r->aux = lexema(hijo(n, 3));
            return r;
        }
        case TT::KwGuarda: {
            NodoPtr r = nuevo(TipoNodo::Guarda, n);
            r->nombre = lexema(hijo(n, 1));
            r->texto = lexema(hijo(n, 3));
            return r;
        }
        default: break;
    }
    throw std::logic_error("ml_statement con un token inesperado");
}

NodoPtr sentencia_control(const NodoParse& n) {
    if (hijo(n, 0).simbolo.token == TT::KwRepetir) {
        NodoPtr r = nuevo(TipoNodo::Repite, n);
        r->cantidad = a_entero(lexema(hijo(n, 1)));
        sentencias(hijo(n, 3), r->cuerpo);
        r->izq = expresion(hijo(n, 6));
        return r;
    }
    NodoPtr r = nuevo(TipoNodo::Si, n);
    r->izq = expresion(hijo(n, 1));
    sentencias(hijo(n, 2), r->cuerpo);
    const NodoParse& sino = hijo(n, 3);
    if (!sino.hijos.empty()) {
        r->tiene_sino = true;
        sentencias(hijo(sino, 1), r->cuerpo_sino);
    }
    return r;
}

NodoPtr sentencia(const NodoParse& n) {
    const NodoParse& p = hijo(n, 0);
    if (p.simbolo.es_terminal) throw std::logic_error("statement vacio");
    switch (p.simbolo.no_terminal) {
        case NT::BlockStatement: {
            NodoPtr r = nuevo(TipoNodo::Bloque, p);
            sentencias(hijo(p, 1), r->cuerpo);
            return r;
        }
        case NT::IoStatement: {
            NodoPtr r = nuevo(TipoNodo::Muestra, p);
            r->texto = lexema(hijo(p, 1));
            return r;
        }
        case NT::MlStatement: return sentencia_ml(p);
        case NT::ControlStatement: return sentencia_control(p);
        case NT::AssignmentStatement: {
            NodoPtr r = nuevo(TipoNodo::Asignacion, p);
            r->nombre = lexema(hijo(p, 0));
            r->izq = expresion(hijo(p, 2));
            return r;
        }
        case NT::Expression: {
            NodoPtr r = nuevo(TipoNodo::SentenciaExpresion, p);
            r->izq = expresion(p);
            return r;
        }
        default: break;
    }
    throw std::logic_error("statement con un no terminal inesperado");
}

}  // namespace

std::unique_ptr<Nodo> construir_ast(const NodoParse& raiz) {
    NodoPtr programa = std::make_unique<Nodo>(TipoNodo::Programa, 1);
    sentencias(raiz, programa->cuerpo);
    return programa;
}
