#pragma once

#include <string>
#include <vector>

// Las etapas del compilador NO imprimen errores: los devuelven como datos.
// Quien las llama (main) decide como mostrarlos.
enum class Etapa { Lexico, Sintactico, Semantico };
enum class Severidad { Error, Advertencia };

struct Diagnostico {
    Etapa etapa;
    Severidad severidad;
    int linea;
    std::string mensaje;
};

std::string formatear(const Diagnostico& d);
bool hay_errores(const std::vector<Diagnostico>& diagnosticos);
