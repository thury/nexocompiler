#include "diagnostico.h"

std::string formatear(const Diagnostico& d) {
    const char* etapa = "SEMANTICO";
    if (d.etapa == Etapa::Lexico) etapa = "LEXICO";
    else if (d.etapa == Etapa::Sintactico) etapa = "SINTACTICO";
    std::string prefijo = d.severidad == Severidad::Error ? "[ERROR " : "[ADVERTENCIA ";
    return prefijo + etapa + "] linea " + std::to_string(d.linea) + ": " + d.mensaje;
}

bool hay_errores(const std::vector<Diagnostico>& diagnosticos) {
    for (const Diagnostico& d : diagnosticos) {
        if (d.severidad == Severidad::Error) return true;
    }
    return false;
}
