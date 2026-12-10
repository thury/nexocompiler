# nexocompiler

Compilador (transpilador) específico hecho para IA: traduce programas escritos en el
lenguaje **Nexo** a código Python (pandas + Keras).

## Ejemplo

```
arranca
	datos = carga("animales.csv")
	limpia datos
	divide datos en 80
	modelo = crea modelo
	repetir 5 veces
		entrena modelo con datos
	hasta alcanzado 90/100
	resultado = predice modelo
	si resultado > 0.8
		muestra "Prediccion confiable"
		guarda modelo en "modelo_final.nexo"
	sino
		muestra "Ajuste requerido"
	cierra
cierra
```

## Compilar y usar

```bash
make                 # compila el binario ./nexo
make check           # compila y corre las pruebas de tests/
make distcheck       # lo mismo, pero desde cero
./nexo ejemplo.nexo  # genera codigo_generado.py
./nexo -v ejemplo.nexo           # muestra tokens, árbol sintáctico y el Python generado
./nexo -o salida.py ejemplo.nexo # elige el archivo de salida
./nexo                           # menú interactivo
```

En Windows (sin make): `g++ *.cpp -std=c++17 -o nexo.exe`

Códigos de salida: `0` éxito · `1` errores en el programa Nexo · `2` error de
lectura/escritura · `64` uso incorrecto · `70` bug interno.

## Arquitectura

```
fuente .nexo
  → AnalizadorLexico       (analizador_lexico.*)  autómata con matriz de transición → tokens
  → AnalizadorSintactico   (parser.*)             LL(1) dirigido por tabla → árbol de parseo
  → construir_ast          (ast_builder.*)        árbol de parseo → AST tipado (ast.h)
  → AnalizadorSemantico    (semantico.*)          tabla de símbolos y tipos
  → GeneradorCodigo        (codegen.*)            AST → Python
```

Cada etapa devuelve sus errores como `Diagnostico` (`diagnostico.h`); solo `main.cpp` imprime.

## Antes de contribuir

Lee [`ERRORES_DE_DISENO.md`](ERRORES_DE_DISENO.md): lista los errores de diseño que ya
tuvo el proyecto, la regla que los evita y una lista de verificación para cada commit.
