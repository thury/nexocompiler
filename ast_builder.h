#pragma once

#include "ast.h"
#include "parser.h"

#include <memory>

// Convierte el arbol de parseo en un AST tipado. Es el UNICO lugar que conoce
// la forma exacta de la gramatica; el analisis semantico y el generador solo
// ven el AST. Lanza std::logic_error si el arbol no corresponde a la gramatica
// (eso es un bug del compilador, no un error del usuario).
std::unique_ptr<Nodo> construir_ast(const NodoParse& raiz);
