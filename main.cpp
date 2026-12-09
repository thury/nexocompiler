// Punto de entrada: orquesta lexico -> sintactico -> AST -> semantico -> Python.
// Cada etapa devuelve sus errores como datos; aqui (y solo aqui) se imprimen.
#include "analizador_lexico.h"
#include "ast_builder.h"
#include "codegen.h"
#include "parser.h"
#include "semantico.h"

#include <cerrno>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct Opciones {
    bool detalle = false;                      // imprime tokens, arbol y Python
    std::string salida = "codigo_generado.py";
};

// Codigos de salida: 0 = ok, 1 = errores en el programa Nexo, 2 = error de E/S,
// 64 = uso incorrecto, 70 = bug interno del compilador.
constexpr int SALIDA_OK = 0;
constexpr int SALIDA_ERROR_COMPILACION = 1;
constexpr int SALIDA_ERROR_ES = 2;
constexpr int SALIDA_USO = 64;
constexpr int SALIDA_INTERNO = 70;

bool leer_archivo(const std::string& ruta, std::string& contenido) {
    std::ifstream in(ruta, std::ios::binary);
    if (!in) return false;
    std::ostringstream buffer;
    buffer << in.rdbuf();
    contenido = buffer.str();
    return true;
}

void imprimir_diagnosticos(const std::vector<Diagnostico>& diagnosticos) {
    for (const Diagnostico& d : diagnosticos) std::cerr << formatear(d) << "\n";
}

int compilar_archivo(const std::string& ruta, const Opciones& opciones) {
    std::string fuente;
    if (!leer_archivo(ruta, fuente)) {
        std::cerr << "No se pudo abrir el archivo: " << ruta << " (" << std::strerror(errno) << ")\n";
        return SALIDA_ERROR_ES;
    }

    AnalizadorLexico lexico(fuente);
    std::vector<Token> tokens = lexico.tokenizar();
    if (opciones.detalle) imprimir_tokens(tokens, std::cout);
    if (!lexico.errores().empty()) {
        imprimir_diagnosticos(lexico.errores());
        std::cerr << "Analisis lexico fallido. No se pudo generar codigo.\n";
        return SALIDA_ERROR_COMPILACION;
    }

    AnalizadorSintactico sintactico(tokens);
    std::unique_ptr<NodoParse> arbol = sintactico.parsear();
    if (!arbol) {
        imprimir_diagnosticos(sintactico.errores());
        std::cerr << "Analisis sintactico fallido (" << sintactico.errores().size()
                  << " errores). No se pudo generar codigo.\n";
        return SALIDA_ERROR_COMPILACION;
    }
    if (opciones.detalle) imprimir_arbol(*arbol, std::cout);

    std::unique_ptr<Nodo> ast = construir_ast(*arbol);
    std::vector<Diagnostico> semanticos = AnalizadorSemantico().analizar(*ast);
    imprimir_diagnosticos(semanticos);
    if (hay_errores(semanticos)) {
        std::cerr << "Analisis semantico fallido. No se pudo generar codigo.\n";
        return SALIDA_ERROR_COMPILACION;
    }

    const std::string python = GeneradorCodigo().generar(*ast);
    std::ofstream out(opciones.salida);
    out << python;
    out.close();
    if (!out) {   // ofstream no lanza excepciones por defecto: hay que revisar el estado
        std::cerr << "No se pudo escribir el archivo: " << opciones.salida << "\n";
        return SALIDA_ERROR_ES;
    }

    std::cout << "Compilacion exitosa: " << opciones.salida << "\n";
    if (opciones.detalle) std::cout << "====================================\n" << python;
    return SALIDA_OK;
}

void menu_interactivo(const Opciones& opciones) {
    while (true) {
        std::cout << "\n--- MENU ANALIZADOR ---\n"
                  << "1. Leer, analizar y generar Python (Keras)\n"
                  << "2. Salir\n"
                  << "Seleccione una opcion: ";
        int opcion = 0;
        if (!(std::cin >> opcion)) {
            if (std::cin.eof()) return;
            std::cin.clear();
            std::string basura;
            std::cin >> basura;
            std::cout << "Opcion invalida. Intente de nuevo.\n";
            continue;
        }
        if (opcion == 2) {
            std::cout << "Saliendo del programa...\n";
            return;
        }
        if (opcion != 1) {
            std::cout << "Opcion invalida. Intente de nuevo.\n";
            continue;
        }
        std::string ruta;
        std::cout << "Ingrese el nombre del archivo a compilar: ";
        std::cin >> ruta;
        compilar_archivo(ruta, opciones);
    }
}

void mostrar_uso(std::ostream& os) {
    os << "Uso: nexo [-v] [-o salida.py] archivo.nexo\n"
          "  -v            muestra tokens, arbol sintactico y el Python generado\n"
          "  -o salida.py  archivo de salida (por defecto codigo_generado.py)\n"
          "  sin archivo   abre el menu interactivo\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    Opciones opciones;
    std::string archivo;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-v" || arg == "--verbose") {
            opciones.detalle = true;
        } else if (arg == "-o" && i + 1 < argc) {
            opciones.salida = argv[++i];
        } else if (arg == "-h" || arg == "--help") {
            mostrar_uso(std::cout);
            return SALIDA_OK;
        } else if (!arg.empty() && arg[0] != '-' && archivo.empty()) {
            archivo = arg;
        } else {
            mostrar_uso(std::cerr);
            return SALIDA_USO;
        }
    }

    try {
        if (archivo.empty()) {
            menu_interactivo(opciones);
            return SALIDA_OK;
        }
        return compilar_archivo(archivo, opciones);
    } catch (const std::exception& e) {
        std::cerr << "Error interno del compilador: " << e.what() << "\n";
        return SALIDA_INTERNO;
    }
}
