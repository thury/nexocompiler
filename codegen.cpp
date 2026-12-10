#include "codegen.h"

namespace {

std::string sangria(int nivel) { return std::string(static_cast<size_t>(nivel) * 4, ' '); }

// Precedencia de los operadores de Nexo (misma que en Python para estos operadores).
int precedencia(const Nodo& n) {
    if (n.tipo == TipoNodo::Unario) return 4;
    if (n.tipo != TipoNodo::Binario) return 5;
    if (n.nombre == ">") return 1;
    if (n.nombre == "+" || n.nombre == "-") return 2;
    return 3;   // * / %
}

// Nombres de las variables que genera "divide" para cada dataset.
std::string var_train(const std::string& ds) { return ds + "_train"; }
std::string var_val(const std::string& ds) { return ds + "_val"; }
std::string solo_numericas(const std::string& df) { return df + ".select_dtypes(include=['number'])"; }

}  // namespace

std::string GeneradorCodigo::generar(const Nodo& programa) const {
    // El modelo se define UNA vez aqui; "crea" solo emite una llamada a esta funcion.
    std::string codigo =
        "import pandas as pd\n"
        "import numpy as np\n"
        "import tensorflow as tf\n"
        "from tensorflow.keras.models import Sequential\n"
        "from tensorflow.keras.layers import Dense\n\n"
        "# --- Codigo auto-generado por Nexo Transpiler ---\n\n"
        "def crear_modelo_compilado():\n"
        "    m = Sequential([Dense(64, activation='relu'), Dense(32, activation='relu'), Dense(1)])\n"
        "    m.compile(optimizer='adam', loss='mse')\n"
        "    return m\n\n";
    return codigo + sentencias(programa.cuerpo, 0);
}

std::string GeneradorCodigo::sentencias(const std::vector<std::unique_ptr<Nodo>>& lista, int nivel) const {
    std::string r;
    for (const auto& n : lista) r += sentencia(*n, nivel);
    return r;
}

// Cuerpo de un if/for/else: Python no admite bloques vacios, asi que se rellena con pass.
std::string GeneradorCodigo::cuerpo(const std::vector<std::unique_ptr<Nodo>>& lista, int nivel) const {
    std::string r = sentencias(lista, nivel);
    return r.empty() ? sangria(nivel) + "pass\n" : r;
}

std::string GeneradorCodigo::sentencia(const Nodo& n, int nivel) const {
    const std::string s = sangria(nivel);
    switch (n.tipo) {
        case TipoNodo::Programa:
        case TipoNodo::Bloque:
            return sentencias(n.cuerpo, nivel);
        case TipoNodo::Muestra:
            return s + "print(" + n.texto + ")\n";
        case TipoNodo::Asignacion:
            return s + n.nombre + " = " + expresion(*n.izq) + "\n";
        case TipoNodo::Limpia:
            return s + "# Limpieza del dataset\n" + s + n.nombre + " = " + n.nombre + ".dropna().reset_index(drop=True)\n";
        case TipoNodo::Divide: {
            const std::string largo = n.nombre + "_train_len";
            return s + "# Division de datos\n" +
                   s + largo + " = len(" + n.nombre + ") * " + std::to_string(n.cantidad) + " // 100\n" +
                   s + var_train(n.nombre) + " = " + n.nombre + ".iloc[:" + largo + "]\n" +
                   s + var_val(n.nombre) + " = " + n.nombre + ".iloc[" + largo + ":]\n";
        }
        case TipoNodo::Entrena: {
            const std::string num = solo_numericas(var_train(n.aux));
            return s + "# Entrenando ANN (Keras Model)\n" +
                   s + "# Asumiendo ultima columna como target e ignorando no numericas\n" +
                   s + "X_train = " + num + ".iloc[:, :-1]\n" +
                   s + "y_train = " + num + ".iloc[:, -1]\n" +
                   s + n.nombre + ".fit(X_train, y_train, epochs=1, verbose=0)\n";
        }
        case TipoNodo::Guarda:
            return s + n.nombre + ".save(" + n.texto + ")\n";
        case TipoNodo::Repite:
            return s + "# hasta alcanzado: " + expresion(*n.izq) + " (condicion aun no implementada)\n" +
                   s + "for _ in range(" + std::to_string(n.cantidad) + "):\n" + cuerpo(n.cuerpo, nivel + 1);
        case TipoNodo::Si: {
            std::string r = s + "if " + expresion(*n.izq) + ":\n" + cuerpo(n.cuerpo, nivel + 1);
            if (n.tiene_sino) r += s + "else:\n" + cuerpo(n.cuerpo_sino, nivel + 1);
            return r;
        }
        case TipoNodo::SentenciaExpresion:
            return s + expresion(*n.izq) + "\n";
        default:
            break;
    }
    return "";   // los nodos de expresion nunca llegan aqui (lo garantiza el analisis semantico)
}

std::string GeneradorCodigo::expresion(const Nodo& n, int prec_padre, bool es_derecha) const {
    switch (n.tipo) {
        case TipoNodo::Numero:
            return n.texto;
        case TipoNodo::Identificador:
            return n.nombre;
        case TipoNodo::Unario: {
            std::string r = n.nombre + expresion(*n.izq, precedencia(n));
            return precedencia(n) < prec_padre ? "(" + r + ")" : r;
        }
        case TipoNodo::Binario: {
            const int p = precedencia(n);
            std::string r = expresion(*n.izq, p, false) + " " + n.nombre + " " + expresion(*n.der, p, true);
            // Parentesis solo cuando hacen falta para conservar el orden de evaluacion.
            bool necesita = p < prec_padre || (p == prec_padre && es_derecha);
            return necesita ? "(" + r + ")" : r;
        }
        case TipoNodo::Carga:
            return "pd.read_csv(" + n.texto + ")";
        case TipoNodo::CreaModelo:
            return "crear_modelo_compilado()";
        case TipoNodo::Predice:
            return "float(" + n.nombre + ".predict(" + solo_numericas(var_val(n.aux)) + ".iloc[:, :-1]).mean())";
        default:
            break;
    }
    return "";
}
