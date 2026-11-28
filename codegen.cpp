#pragma once

#include "parser.cpp"

#include <vector>
#include <string>

class CodeGenerator {
private:
    std::string indent(int level) {
        return std::string(level * 4, ' ');
    }

    std::string clean_value(const std::string& val) {
        size_t start = val.find('(');
        if (start == std::string::npos) return val;
        size_t end = val.rfind(')');
        if (end == std::string::npos || end <= start) return val;
        return val.substr(start + 1, end - start - 1);
    }

    std::string clean_type(const std::string& val) {
        size_t start = val.find('(');
        if (start == std::string::npos) return val;
        return val.substr(0, start - 1);
    }

    std::string traverse(ASTNode* node, int depth = 0) {
        if (!node) return "";
        std::string res = "";

        if (node->valor == "statements") {
            for (auto* hijo : node->hijos) {
                res += traverse(hijo, depth);
            }
        } else if (node->valor == "statement") {
            for (auto* hijo : node->hijos) {
                res += traverse(hijo, depth);
            }
        } else if (node->valor == "block_statement") {
            if (node->hijos.size() > 1) {
                res += traverse(node->hijos[1], depth);
            }
        } else if (node->valor == "io_statement") {
            if (node->hijos.size() >= 2) {
                std::string msg = clean_value(node->hijos[1]->valor);
                res += indent(depth) + "print(" + msg + ")\n";
            }
        } else if (node->valor == "assignment_statement") {
            if (node->hijos.size() >= 3) {
                std::string var_name = clean_value(node->hijos[0]->valor);
                std::string expr = get_expression_code(node->hijos[2]);
                res += indent(depth) + var_name + " = " + expr + "\n";
            }
        } else if (node->valor == "ml_statement") {
            std::string op = node->hijos[0]->valor;
            if (op.find("KW_LIMPIA") != std::string::npos) {
                std::string id = clean_value(node->hijos[1]->valor);
                res += indent(depth) + "# Limpieza del dataset\n";
                res += indent(depth) + id + " = " + id + ".dropna().reset_index(drop=True)\n";
            } else if (op.find("KW_DIVIDE") != std::string::npos) {
                std::string id = clean_value(node->hijos[1]->valor);
                std::string num = clean_value(node->hijos[3]->valor);
                double train_size = std::stod(num) / 100.0;
                res += indent(depth) + "# Division de datos\n";
                res += indent(depth) + "train_len = int(len(" + id + ") * " + std::to_string(train_size) + ")\n";
                res += indent(depth) + "train_data = " + id + ".iloc[:train_len]\n";
                res += indent(depth) + "val_data = " + id + ".iloc[train_len:]\n";
            } else if (op.find("KW_ENTRENA") != std::string::npos) {
                std::string id = clean_value(node->hijos[1]->valor);
                std::string datos = clean_value(node->hijos[3]->valor);
                res += indent(depth) + "# Entrenando ANN (Keras Model)\n";
                res += indent(depth) + "# Asumiendo ultima columna como target e ignorando no numericas para el demo\n";
                res += indent(depth) + "X_train = train_data.select_dtypes(include=['number']).iloc[:, :-1]\n";
                res += indent(depth) + "y_train = train_data.select_dtypes(include=['number']).iloc[:, -1]\n";
                res += indent(depth) + id + ".fit(X_train, y_train, epochs=1, verbose=0)\n";
            } else if (op.find("KW_GUARDA") != std::string::npos) {
                std::string id = clean_value(node->hijos[1]->valor);
                std::string ruta = clean_value(node->hijos[3]->valor);
                res += indent(depth) + id + ".save(" + ruta + ")\n";
            }
        } else if (node->valor == "control_statement") {
            std::string op = node->hijos[0]->valor;
            if (op.find("KW_REPETIR") != std::string::npos) {
                std::string num = clean_value(node->hijos[1]->valor);
                res += indent(depth) + "for i in range(" + num + "):\n";
                res += traverse(node->hijos[3], depth + 1);
            } else if (op.find("KW_SI") != std::string::npos) {
                std::string cond = get_expression_code(node->hijos[1]);
                res += indent(depth) + "if " + cond + ":\n";
                res += traverse(node->hijos[2], depth + 1);
                if (node->hijos.size() >= 4) {
                    res += traverse(node->hijos[3], depth);
                }
            }
        } else if (node->valor == "opt_sino") {
            if (node->hijos[0]->valor.find("KW_SINO") != std::string::npos) {
                res += indent(depth) + "else:\n";
                res += traverse(node->hijos[1], depth + 1);
            }
        }
        return res;
    }

    std::string get_expression_code(ASTNode* node) {
        if (!node) return "";
        if (node->valor == "expression" || node->valor == "term" || node->valor == "factor") {
            std::string temp = "";
            for (auto* hijo : node->hijos) {
                temp += get_expression_code(hijo);
            }
            return temp;
        }
        if (node->valor == "expr_prime" || node->valor == "term_prime") {
            std::string temp = "";
            for (auto* hijo : node->hijos) {
                if (hijo->valor != "epsilon") {
                    temp += " " + get_expression_code(hijo);
                }
            }
            return temp;
        }
        if (node->valor == "ml_func") {
            std::string func_name = clean_type(node->hijos[0]->valor);
            if (func_name == "KW_CARGA") {
                std::string arg = clean_value(node->hijos[2]->valor);
                return "pd.read_csv(" + arg + ")";
            } else if (func_name == "KW_CREA") {
                return "Sequential([Dense(64, activation='relu'), Dense(32, activation='relu'), Dense(1)])";
            } else if (func_name == "KW_PREDICE") {
                std::string arg = clean_value(node->hijos[1]->valor);
                return "float(" + arg + ".predict(val_data.select_dtypes(include=['number']).iloc[:, :-1]).mean())";
            }
        }
        if (node->valor == "epsilon") return "";
        return clean_value(node->valor);
    }

public:
    std::string generar(ASTNode* raiz) {
        std::string codigo_final =
            "import pandas as pd\n"
            "import numpy as np\n"
            "import tensorflow as tf\n"
            "from tensorflow.keras.models import Sequential\n"
            "from tensorflow.keras.layers import Dense\n\n"
            "# --- Codigo auto-generado por Nexo Transpiler ---\n\n";

        std::string compilador_inline =
            "def crear_modelo_compilado():\n"
            "    m = Sequential([Dense(64, activation='relu'), Dense(32, activation='relu'), Dense(1)])\n"
            "    m.compile(optimizer='adam', loss='mse')\n"
            "    return m\n\n";

        codigo_final += compilador_inline;

        std::string cuerpo = traverse(raiz, 0);
        std::string patron_buscar = "Sequential([Dense(64, activation='relu'), Dense(32, activation='relu'), Dense(1)])";
        size_t pos = 0;
        while ((pos = cuerpo.find(patron_buscar)) != std::string::npos) {
            cuerpo.replace(pos, patron_buscar.length(), "crear_modelo_compilado()");
        }

        codigo_final += cuerpo;
        return codigo_final;
    }
};