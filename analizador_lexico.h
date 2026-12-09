#pragma once

#include "diagnostico.h"
#include "token.h"

#include <iosfwd>
#include <string>
#include <vector>

// Analizador lexico basado en un automata finito con matriz de transicion.
// No tiene estado global: cada instancia analiza su propia fuente y acumula
// sus errores en errores().
class AnalizadorLexico {
public:
    explicit AnalizadorLexico(std::string fuente);

    // Devuelve los tokens reconocidos. Los errores quedan en errores().
    std::vector<Token> tokenizar();
    const std::vector<Diagnostico>& errores() const { return errores_; }

private:
    void error(const std::string& lexema, int codigo, int linea);

    std::string fuente_;
    std::vector<Diagnostico> errores_;
};

void imprimir_tokens(const std::vector<Token>& tokens, std::ostream& os);
