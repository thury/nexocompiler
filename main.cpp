// Codigo principal del programa
#include "codegen.cpp"

#include <fstream>
#include <iostream>

int escribir_archivo(std::string python_code) {
	std::ofstream out_file("codigo_generado.py");
	out_file << python_code;
	out_file.close();

	std::cout << "====================================\n";
	std::cout << "CODIGO PYTHON GENERADO (codigo_generado.py):\n";
	std::cout << "====================================\n";
	std::cout << python_code;
	std::cout << "====================================\n";
	return 0;	
}

int compilar_programa(std::string nombre_archivo) {
	// Leer el archivo de entrada, analizar léxico y sintáctico, y generar código 
	std::string cadena = leer_archivo(nombre_archivo);
	cadena = cadena + " ";
	std::vector<struct LexerToken> tokens = analizar_lexico(cadena);
	imprimir_tokens(tokens);
	parserTokens = tokens;

	ASTNode* raiz = parsear();
	if (raiz == nullptr) {
		std::cout << "\nAnalisis sintactico fallido. No se pudo generar codigo.\n";	
		return 1;
	} 
	std::cout << "\nAnalisis sintactico exitoso. Generando codigo Python...\n";
	
	CodeGenerator cg;
	std::string python_code = cg.generar(raiz);
	try {
		escribir_archivo(python_code);
	} catch (const std::exception &e) {
		std::cout << "No se pudo procesar el archivo.\n" << e.what() << std::endl;
		return 2;
	}
	return 0;
}

int main(int argc, char* argv[]) {
	if (argc == 2) {
		std::string nombre_archivo = argv[1];
		return compilar_programa(nombre_archivo);
	}
	int opcion = 0;
	while (true) {
		std::cout << "\n--- MENU ANALIZADOR ---\n";
		std::cout << "1. Leer, analizar y generar Python (Keras)\n";
		std::cout << "2. Salir\n";
		std::cout << "Seleccione una opcion: ";
		if (!(std::cin >> opcion)) {
			std::cin.clear();
			std::string basura;
			std::cin >> basura;
			std::cout << "Opcion invalida. Intente de nuevo.\n";
			continue;
		}

		if (opcion == 2) {
			std::cout << "Saliendo del programa...\n";
			break;
		} else if (opcion == 1) {
			std::string nombre_archivo;
			std::cout << "Ingrese el nombre del archivo a compilar: ";
			std::cin >> nombre_archivo;
			compilar_programa(nombre_archivo);
		} else {
			std::cout << "Opcion invalida. Intente de nuevo.\n";
		}
	}
	return 0;
}