#pragma once

#include "ast.h"
#include "diagnostico.h"

#include <map>
#include <set>
#include <string>
#include <vector>

enum class TipoVariable { Dataset, Modelo, Numero };

// Fase semantica: tabla de simbolos y comprobacion de tipos. Hace explicitas las
// dependencias que antes eran implicitas (por ejemplo, que "entrena" necesita un
// "divide" previo o a que dataset se refiere "predice").
class AnalizadorSemantico {
public:
    // Puede modificar el AST: resuelve el dataset de validacion de cada "predice".
    std::vector<Diagnostico> analizar(Nodo& programa);

private:
    void sentencias(std::vector<std::unique_ptr<Nodo>>& lista);
    void sentencia(Nodo& n);
    TipoVariable expresion(Nodo& n);
    void exigir(const std::string& nombre, TipoVariable esperado, int linea, const std::string& contexto);
    void error(int linea, const std::string& mensaje);
    void advertencia(int linea, const std::string& mensaje);

    std::map<std::string, TipoVariable> simbolos_;
    std::set<std::string> divididos_;     // datasets que ya pasaron por "divide"
    std::string ultimo_dividido_;         // dataset que usara "predice"
    std::vector<Diagnostico> diagnosticos_;
};
