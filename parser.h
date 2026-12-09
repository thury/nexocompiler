#pragma once

#include "diagnostico.h"
#include "token.h"

#include <iosfwd>
#include <memory>
#include <vector>

enum class NoTerminal {
    Statements, Statement, BlockStatement, IoStatement, MlStatement,
    ControlStatement, AssignmentStatement, OptSemic, OptSino,
    Expression, ExprPrime, Arith, ArithPrime, Term, TermPrime, Factor, MlFunc
};

// Simbolo de la gramatica: terminal (un TipoToken) o no terminal. Es un tipo
// real, no un string, para que un typo sea error de compilacion.
struct Simbolo {
    bool es_terminal = true;
    TipoToken token = TipoToken::FinDeArchivo;
    NoTerminal no_terminal = NoTerminal::Statements;

    static Simbolo T(TipoToken t) { Simbolo s; s.es_terminal = true; s.token = t; return s; }
    static Simbolo N(NoTerminal n) { Simbolo s; s.es_terminal = false; s.no_terminal = n; return s; }
};

// Arbol de parseo (concreto). Cada nodo conserva su simbolo; los terminales
// guardan ademas el token emparejado. Un no terminal sin hijos = epsilon.
struct NodoParse {
    Simbolo simbolo;
    Token token;
    std::vector<std::unique_ptr<NodoParse>> hijos;
};

// Parser LL(1) dirigido por tabla. Sin estado global: cada instancia recibe sus
// tokens y acumula sus errores en errores().
class AnalizadorSintactico {
public:
    explicit AnalizadorSintactico(const std::vector<Token>& tokens);

    // nullptr si hubo errores sintacticos (ver errores()).
    std::unique_ptr<NodoParse> parsear();
    const std::vector<Diagnostico>& errores() const { return errores_; }

private:
    const Token& actual() const;
    void registrar_error(const std::string& mensaje);

    const std::vector<Token>& tokens_;
    size_t pos_ = 0;
    std::vector<Diagnostico> errores_;
};

const char* nombre_no_terminal(NoTerminal nt);
void imprimir_arbol(const NodoParse& raiz, std::ostream& os);
