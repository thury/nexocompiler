#pragma once

#include "ast.h"

#include <string>
#include <vector>

// Genera Python (Keras) a partir del AST ya validado por el analisis semantico.
class GeneradorCodigo {
public:
    std::string generar(const Nodo& programa) const;

private:
    std::string sentencias(const std::vector<std::unique_ptr<Nodo>>& lista, int nivel) const;
    std::string cuerpo(const std::vector<std::unique_ptr<Nodo>>& lista, int nivel) const;
    std::string sentencia(const Nodo& n, int nivel) const;
    std::string expresion(const Nodo& n, int prec_padre = 0, bool es_derecha = false) const;
};
