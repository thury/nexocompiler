#pragma once

#include <memory>
#include <string>
#include <vector>

// AST tipado. Reemplaza al arbol de parseo "crudo" como entrada del generador:
// el codigo ya no depende de la forma de la gramatica (hijos[3], hijos[2]...).
//
// Campos que usa cada tipo de nodo:
//   Programa / Bloque     cuerpo
//   Muestra               texto = literal de cadena (con comillas)
//   Asignacion            nombre = variable, izq = expresion
//   Limpia                nombre = dataset
//   Divide                nombre = dataset, cantidad = porcentaje de entrenamiento
//   Entrena               nombre = modelo, aux = dataset
//   Guarda                nombre = modelo, texto = ruta (literal con comillas)
//   Repite                cantidad = veces, cuerpo, izq = condicion de "hasta alcanzado"
//   Si                    izq = condicion, cuerpo, tiene_sino, cuerpo_sino
//   SentenciaExpresion    izq = expresion
//   Numero                texto = lexema
//   Identificador         nombre
//   Unario                nombre = operador, izq
//   Binario               nombre = operador, izq, der
//   Carga                 texto = ruta (literal con comillas)
//   CreaModelo            nombre = palabra que sigue a "crea"
//   Predice               nombre = modelo, aux = dataset de validacion
//                         (lo resuelve el analisis semantico, no el generador)
enum class TipoNodo {
    Programa, Bloque, Muestra, Asignacion, Limpia, Divide, Entrena, Guarda,
    Repite, Si, SentenciaExpresion,
    Numero, Identificador, Unario, Binario, Carga, CreaModelo, Predice
};

struct Nodo {
    TipoNodo tipo;
    int linea = 0;
    std::string nombre;
    std::string texto;
    std::string aux;
    int cantidad = 0;
    bool tiene_sino = false;
    std::unique_ptr<Nodo> izq;
    std::unique_ptr<Nodo> der;
    std::vector<std::unique_ptr<Nodo>> cuerpo;
    std::vector<std::unique_ptr<Nodo>> cuerpo_sino;

    explicit Nodo(TipoNodo t, int l = 0) : tipo(t), linea(l) {}
};
