#include "parser.h"

#include <map>
#include <ostream>
#include <set>
#include <string>
#include <utility>

namespace {

using NT = NoTerminal;
using TT = TipoToken;
using Produccion = std::vector<Simbolo>;

Simbolo T(TT t) { return Simbolo::T(t); }
Simbolo N(NT n) { return Simbolo::N(n); }

struct Tabla {
    std::map<std::pair<NT, TT>, Produccion> producciones;
    // No terminales que pueden derivar epsilon. Si no hay entrada explicita para
    // el token actual se aplica epsilon; el error, si lo hay, lo detecta el
    // siguiente terminal esperado. Evita copiar a mano los conjuntos FOLLOW.
    std::set<NT> anulables;
};

void agregar(Tabla& t, NT nt, const std::vector<TT>& lookaheads, const Produccion& prod) {
    for (TT la : lookaheads) t.producciones[{nt, la}] = prod;
}

const std::vector<TT>& inicio_sentencia() {
    static const std::vector<TT> v = {
        TT::KwArranca, TT::KwRepetir, TT::KwSi, TT::KwMuestra, TT::KwLimpia, TT::KwDivide,
        TT::KwEntrena, TT::KwGuarda, TT::Id, TT::NumEntero, TT::NumReal,
        TT::NumNotacionCientifica, TT::ParentesisAbre, TT::Signo};
    return v;
}

// Tokens donde puede reanudarse el analisis despues de un error.
bool es_punto_de_sincronizacion(TT t) {
    for (TT s : inicio_sentencia()) if (s == t) return true;
    return t == TT::KwCierra || t == TT::KwSino || t == TT::KwHasta || t == TT::FinDeArchivo;
}

//   expression -> arith expr'          expr'  -> '>' arith | e
//   arith      -> term arith'          arith' -> signo term arith' | e
//   term       -> factor term'         term'  -> operador factor term' | e
// Cada nivel de la gramatica es un nivel de precedencia: * / % > + - > >
Tabla construir_tabla() {
    Tabla t;
    const std::vector<TT> inicio_expr = {TT::NumEntero, TT::NumReal, TT::NumNotacionCientifica, TT::Id,
                                         TT::Signo, TT::ParentesisAbre, TT::KwCarga, TT::KwCrea,
                                         TT::KwPredice};

    agregar(t, NT::Statements, inicio_sentencia(), {N(NT::Statement), N(NT::Statements)});

    agregar(t, NT::Statement, {TT::KwArranca}, {N(NT::BlockStatement)});
    agregar(t, NT::Statement, {TT::KwRepetir, TT::KwSi}, {N(NT::ControlStatement)});
    agregar(t, NT::Statement, {TT::KwMuestra}, {N(NT::IoStatement)});
    agregar(t, NT::Statement, {TT::KwLimpia, TT::KwDivide, TT::KwEntrena, TT::KwGuarda}, {N(NT::MlStatement)});
    agregar(t, NT::Statement, {TT::Id}, {N(NT::AssignmentStatement)});
    agregar(t, NT::Statement,
            {TT::NumEntero, TT::NumReal, TT::NumNotacionCientifica, TT::ParentesisAbre, TT::Signo},
            {N(NT::Expression), N(NT::OptSemic)});

    agregar(t, NT::BlockStatement, {TT::KwArranca}, {T(TT::KwArranca), N(NT::Statements), T(TT::KwCierra)});
    agregar(t, NT::IoStatement, {TT::KwMuestra}, {T(TT::KwMuestra), T(TT::CadenaCaracteres)});

    agregar(t, NT::MlStatement, {TT::KwLimpia}, {T(TT::KwLimpia), T(TT::Id)});
    agregar(t, NT::MlStatement, {TT::KwDivide}, {T(TT::KwDivide), T(TT::Id), T(TT::KwEn), T(TT::NumEntero)});
    agregar(t, NT::MlStatement, {TT::KwEntrena}, {T(TT::KwEntrena), T(TT::Id), T(TT::KwCon), T(TT::Id)});
    agregar(t, NT::MlStatement, {TT::KwGuarda}, {T(TT::KwGuarda), T(TT::Id), T(TT::KwEn), T(TT::CadenaCaracteres)});

    agregar(t, NT::ControlStatement, {TT::KwRepetir},
            {T(TT::KwRepetir), T(TT::NumEntero), T(TT::KwVeces), N(NT::Statements), T(TT::KwHasta),
             T(TT::KwAlcanzado), N(NT::Expression)});
    agregar(t, NT::ControlStatement, {TT::KwSi},
            {T(TT::KwSi), N(NT::Expression), N(NT::Statements), N(NT::OptSino), T(TT::KwCierra)});

    agregar(t, NT::OptSino, {TT::KwSino}, {T(TT::KwSino), N(NT::Statements)});
    agregar(t, NT::AssignmentStatement, {TT::Id},
            {T(TT::Id), T(TT::Asignacion), N(NT::Expression), N(NT::OptSemic)});
    agregar(t, NT::OptSemic, {TT::PuntoYComa}, {T(TT::PuntoYComa)});

    agregar(t, NT::Expression, inicio_expr, {N(NT::Arith), N(NT::ExprPrime)});
    agregar(t, NT::ExprPrime, {TT::ComparadorMayor}, {T(TT::ComparadorMayor), N(NT::Arith)});
    agregar(t, NT::Arith, inicio_expr, {N(NT::Term), N(NT::ArithPrime)});
    agregar(t, NT::ArithPrime, {TT::Signo}, {T(TT::Signo), N(NT::Term), N(NT::ArithPrime)});
    agregar(t, NT::Term, inicio_expr, {N(NT::Factor), N(NT::TermPrime)});
    agregar(t, NT::TermPrime, {TT::Operador}, {T(TT::Operador), N(NT::Factor), N(NT::TermPrime)});

    agregar(t, NT::Factor, {TT::NumEntero}, {T(TT::NumEntero)});
    agregar(t, NT::Factor, {TT::NumReal}, {T(TT::NumReal)});
    agregar(t, NT::Factor, {TT::NumNotacionCientifica}, {T(TT::NumNotacionCientifica)});
    agregar(t, NT::Factor, {TT::Id}, {T(TT::Id)});
    agregar(t, NT::Factor, {TT::Signo}, {T(TT::Signo), N(NT::Factor)});
    agregar(t, NT::Factor, {TT::ParentesisAbre}, {T(TT::ParentesisAbre), N(NT::Expression), T(TT::ParentesisCierra)});
    agregar(t, NT::Factor, {TT::KwCarga, TT::KwCrea, TT::KwPredice}, {N(NT::MlFunc)});

    agregar(t, NT::MlFunc, {TT::KwCarga},
            {T(TT::KwCarga), T(TT::ParentesisAbre), T(TT::CadenaCaracteres), T(TT::ParentesisCierra)});
    agregar(t, NT::MlFunc, {TT::KwCrea}, {T(TT::KwCrea), T(TT::Id)});
    agregar(t, NT::MlFunc, {TT::KwPredice}, {T(TT::KwPredice), T(TT::Id)});

    t.anulables = {NT::Statements, NT::OptSino, NT::OptSemic, NT::ExprPrime, NT::ArithPrime, NT::TermPrime};
    return t;
}

const Tabla& tabla() {
    static const Tabla instancia = construir_tabla();   // se construye una sola vez
    return instancia;
}

// Una sola pila con (simbolo, nodo del arbol): ya no hay dos pilas que puedan
// desincronizarse.
struct Entrada {
    Simbolo simbolo;
    NodoParse* nodo;   // nullptr para el EOF del fondo de la pila
};

std::string describir(const Token& t) {
    return t.tipo == TT::FinDeArchivo ? "fin de archivo" : "'" + t.lexema + "'";
}

void imprimir_nodo(const NodoParse& n, std::ostream& os, const std::string& prefijo, bool ultimo) {
    std::string etiqueta;
    if (n.simbolo.es_terminal) etiqueta = std::string(nombre_token(n.simbolo.token)) + " (" + n.token.lexema + ")";
    else etiqueta = nombre_no_terminal(n.simbolo.no_terminal) + std::string(n.hijos.empty() ? " (epsilon)" : "");
    os << prefijo << (ultimo ? "└── " : "├── ") << etiqueta << "\n";
    std::string nuevo = prefijo + (ultimo ? "    " : "│   ");
    for (size_t i = 0; i < n.hijos.size(); ++i) imprimir_nodo(*n.hijos[i], os, nuevo, i + 1 == n.hijos.size());
}

}  // namespace

const char* nombre_no_terminal(NoTerminal nt) {
    switch (nt) {
        case NT::Statements: return "statements";
        case NT::Statement: return "statement";
        case NT::BlockStatement: return "block_statement";
        case NT::IoStatement: return "io_statement";
        case NT::MlStatement: return "ml_statement";
        case NT::ControlStatement: return "control_statement";
        case NT::AssignmentStatement: return "assignment_statement";
        case NT::OptSemic: return "opt_semic";
        case NT::OptSino: return "opt_sino";
        case NT::Expression: return "expression";
        case NT::ExprPrime: return "expr_prime";
        case NT::Arith: return "arith";
        case NT::ArithPrime: return "arith_prime";
        case NT::Term: return "term";
        case NT::TermPrime: return "term_prime";
        case NT::Factor: return "factor";
        case NT::MlFunc: return "ml_func";
    }
    return "?";
}

void imprimir_arbol(const NodoParse& raiz, std::ostream& os) {
    os << "=== ARBOL SINTACTICO (LL1 TABLA) ===\n";
    imprimir_nodo(raiz, os, "", true);
    os << "====================================\n";
}

AnalizadorSintactico::AnalizadorSintactico(const std::vector<Token>& tokens) : tokens_(tokens) {}

const Token& AnalizadorSintactico::actual() const {
    static const Token fin;   // FinDeArchivo, linea 0
    if (pos_ < tokens_.size()) return tokens_[pos_];
    return fin;
}

void AnalizadorSintactico::registrar_error(const std::string& mensaje) {
    int linea = actual().linea;
    if (linea == 0 && !tokens_.empty()) linea = tokens_.back().linea;
    errores_.push_back({Etapa::Sintactico, Severidad::Error, linea, mensaje});
}

std::unique_ptr<NodoParse> AnalizadorSintactico::parsear() {
    errores_.clear();
    pos_ = 0;
    const Tabla& tb = tabla();

    auto raiz = std::make_unique<NodoParse>();
    raiz->simbolo = N(NT::Statements);

    std::vector<Entrada> pila;
    pila.push_back({T(TT::FinDeArchivo), nullptr});
    pila.push_back({raiz->simbolo, raiz.get()});

    while (!pila.empty()) {
        Entrada cima = pila.back();
        const Token& tok = actual();

        if (cima.simbolo.es_terminal) {
            if (cima.simbolo.token == tok.tipo) {
                if (cima.nodo) cima.nodo->token = tok;
                pila.pop_back();
                if (tok.tipo != TT::FinDeArchivo) ++pos_;
            } else if (cima.simbolo.token == TT::FinDeArchivo) {
                registrar_error("Se esperaba fin de archivo pero se encontro " + describir(tok));
                break;
            } else {
                registrar_error(std::string("Se esperaba '") + nombre_token(cima.simbolo.token) +
                                "' pero se encontro " + describir(tok));
                pila.pop_back();   // asume que el terminal faltaba y sigue
            }
            continue;
        }

        auto it = tb.producciones.find({cima.simbolo.no_terminal, tok.tipo});
        if (it != tb.producciones.end()) {
            pila.pop_back();
            std::vector<NodoParse*> nuevos;
            for (const Simbolo& s : it->second) {
                auto hijo = std::make_unique<NodoParse>();
                hijo->simbolo = s;
                nuevos.push_back(hijo.get());
                cima.nodo->hijos.push_back(std::move(hijo));
            }
            for (size_t i = nuevos.size(); i-- > 0;) pila.push_back({it->second[i], nuevos[i]});
        } else if (tb.anulables.count(cima.simbolo.no_terminal)) {
            pila.pop_back();   // epsilon: el nodo se queda sin hijos
        } else {
            registrar_error(std::string("Aqui no se esperaba ") + describir(tok) + " (se analizaba '" +
                            nombre_no_terminal(cima.simbolo.no_terminal) + "')");
            // Recuperacion: descarta lo que quedaba de la sentencia actual...
            while (pila.size() > 1 && !(pila.back().simbolo.es_terminal == false &&
                                        pila.back().simbolo.no_terminal == NT::Statements)) {
                pila.pop_back();
            }
            // ...y salta tokens hasta uno donde pueda empezar o cerrarse una sentencia.
            while (actual().tipo != TT::FinDeArchivo && !es_punto_de_sincronizacion(actual().tipo)) ++pos_;
        }
    }

    if (!errores_.empty()) return nullptr;
    return raiz;
}
