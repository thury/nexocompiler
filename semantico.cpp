#include "semantico.h"

#include <set>

namespace {

const char* nombre_tipo(TipoVariable t) {
    switch (t) {
        case TipoVariable::Dataset: return "dataset";
        case TipoVariable::Modelo: return "modelo";
        case TipoVariable::Numero: return "numero";
    }
    return "?";
}

// Nombres que romperian el Python generado si el usuario los usara como variable.
bool es_nombre_reservado(const std::string& n) {
    static const std::set<std::string> reservados = {
        "False", "None", "True", "and", "as", "assert", "async", "await", "break", "class",
        "continue", "def", "del", "elif", "else", "except", "finally", "for", "from", "global",
        "if", "import", "in", "is", "lambda", "nonlocal", "not", "or", "pass", "raise", "return",
        "try", "while", "with", "yield",
        "pd", "np", "tf", "Sequential", "Dense", "crear_modelo_compilado",
        "print", "float", "int", "len", "range"};
    return reservados.count(n) > 0;
}

}  // namespace

std::vector<Diagnostico> AnalizadorSemantico::analizar(Nodo& programa) {
    simbolos_.clear();
    divididos_.clear();
    ultimo_dividido_.clear();
    diagnosticos_.clear();
    sentencias(programa.cuerpo);
    return diagnosticos_;
}

void AnalizadorSemantico::error(int linea, const std::string& mensaje) {
    diagnosticos_.push_back({Etapa::Semantico, Severidad::Error, linea, mensaje});
}

void AnalizadorSemantico::advertencia(int linea, const std::string& mensaje) {
    diagnosticos_.push_back({Etapa::Semantico, Severidad::Advertencia, linea, mensaje});
}

void AnalizadorSemantico::exigir(const std::string& nombre, TipoVariable esperado, int linea,
                                 const std::string& contexto) {
    auto it = simbolos_.find(nombre);
    if (it == simbolos_.end()) {
        error(linea, "La variable '" + nombre + "' no esta declarada (" + contexto + ")");
    } else if (it->second != esperado) {
        error(linea, "'" + nombre + "' es un " + nombre_tipo(it->second) + " pero " + contexto +
                         " necesita un " + nombre_tipo(esperado));
    }
}

void AnalizadorSemantico::sentencias(std::vector<std::unique_ptr<Nodo>>& lista) {
    for (auto& n : lista) sentencia(*n);
}

void AnalizadorSemantico::sentencia(Nodo& n) {
    switch (n.tipo) {
        case TipoNodo::Programa:
        case TipoNodo::Bloque:
            sentencias(n.cuerpo);
            break;
        case TipoNodo::Muestra:
            break;
        case TipoNodo::Asignacion: {
            TipoVariable t = expresion(*n.izq);
            if (es_nombre_reservado(n.nombre)) {
                error(n.linea, "'" + n.nombre + "' no se puede usar como variable (es reservado en el Python generado)");
                break;
            }
            auto it = simbolos_.find(n.nombre);
            if (it != simbolos_.end() && it->second != t) {
                error(n.linea, "'" + n.nombre + "' ya era un " + nombre_tipo(it->second) +
                                   " y no puede pasar a ser un " + nombre_tipo(t));
                break;
            }
            simbolos_[n.nombre] = t;
            if (t == TipoVariable::Dataset) {
                // Un dataset recargado invalida su division anterior.
                divididos_.erase(n.nombre);
                if (ultimo_dividido_ == n.nombre) ultimo_dividido_.clear();
            }
            break;
        }
        case TipoNodo::Limpia:
            exigir(n.nombre, TipoVariable::Dataset, n.linea, "'limpia'");
            break;
        case TipoNodo::Divide:
            exigir(n.nombre, TipoVariable::Dataset, n.linea, "'divide'");
            if (n.cantidad < 1 || n.cantidad > 99) {
                error(n.linea, "'divide' necesita un porcentaje entre 1 y 99");
            }
            divididos_.insert(n.nombre);
            ultimo_dividido_ = n.nombre;
            break;
        case TipoNodo::Entrena:
            exigir(n.nombre, TipoVariable::Modelo, n.linea, "'entrena'");
            exigir(n.aux, TipoVariable::Dataset, n.linea, "'entrena ... con'");
            if (simbolos_.count(n.aux) && simbolos_[n.aux] == TipoVariable::Dataset && !divididos_.count(n.aux)) {
                error(n.linea, "'entrena' necesita 'divide " + n.aux + " en N' antes");
            }
            break;
        case TipoNodo::Guarda:
            exigir(n.nombre, TipoVariable::Modelo, n.linea, "'guarda'");
            break;
        case TipoNodo::Repite:
            if (n.cantidad < 1) error(n.linea, "'repetir' necesita un entero positivo");
            sentencias(n.cuerpo);
            if (expresion(*n.izq) != TipoVariable::Numero) {
                error(n.linea, "la condicion de 'hasta alcanzado' debe ser numerica");
            }
            advertencia(n.linea, "'hasta alcanzado' se analiza pero todavia no genera codigo: "
                                 "el ciclo siempre ejecuta todas sus repeticiones");
            break;
        case TipoNodo::Si:
            if (expresion(*n.izq) != TipoVariable::Numero) {
                error(n.linea, "la condicion de 'si' debe ser numerica");
            }
            sentencias(n.cuerpo);
            sentencias(n.cuerpo_sino);
            break;
        case TipoNodo::SentenciaExpresion:
            expresion(*n.izq);
            break;
        default:
            error(n.linea, "nodo de expresion donde se esperaba una sentencia (bug del compilador)");
            break;
    }
}

TipoVariable AnalizadorSemantico::expresion(Nodo& n) {
    switch (n.tipo) {
        case TipoNodo::Numero:
            return TipoVariable::Numero;
        case TipoNodo::Identificador: {
            auto it = simbolos_.find(n.nombre);
            if (it == simbolos_.end()) {
                error(n.linea, "La variable '" + n.nombre + "' no esta declarada");
                return TipoVariable::Numero;   // evita errores en cascada
            }
            return it->second;
        }
        case TipoNodo::Unario:
            if (expresion(*n.izq) != TipoVariable::Numero) {
                error(n.linea, "el operador '" + n.nombre + "' solo se aplica a numeros");
            }
            return TipoVariable::Numero;
        case TipoNodo::Binario: {
            TipoVariable a = expresion(*n.izq);
            TipoVariable b = expresion(*n.der);
            if (a != TipoVariable::Numero || b != TipoVariable::Numero) {
                error(n.linea, "el operador '" + n.nombre + "' solo se aplica a numeros");
            }
            return TipoVariable::Numero;
        }
        case TipoNodo::Carga:
            return TipoVariable::Dataset;
        case TipoNodo::CreaModelo:
            return TipoVariable::Modelo;
        case TipoNodo::Predice:
            exigir(n.nombre, TipoVariable::Modelo, n.linea, "'predice'");
            if (ultimo_dividido_.empty()) {
                error(n.linea, "'predice' necesita un 'divide' previo para tener datos de validacion");
            } else {
                n.aux = ultimo_dividido_;   // dependencia explicita, ya no implicita
            }
            return TipoVariable::Numero;
        default:
            error(n.linea, "sentencia donde se esperaba una expresion (bug del compilador)");
            return TipoVariable::Numero;
    }
}
