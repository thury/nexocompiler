# Errores de diseño que NO se deben repetir

Este archivo documenta los patrones malos que tuvo este proyecto, por qué eran un
problema y la regla que los evita. **Léelo antes de agregar código** (personas y
asistentes de IA por igual) y revisa la lista de verificación del final antes de
cada commit.

Estado: ✅ corregido · ⚠️ corregido en parte / pendiente

---

## 1. `#include "archivo.cpp"` en lugar de cabeceras  ✅

**Qué pasaba:** `main.cpp` incluía `codegen.cpp`, que incluía `parser.cpp`, que
incluía `analizador_lexico.cpp`. Todo era una sola unidad de traducción: no había
interfaces, no se podía compilar por separado, solo `codegen.cpp` tenía
`#pragma once`, y el Makefile solo podía compilar `main.cpp`. Los `extern` de
`parser.cpp` eran inútiles porque la definición venía justo después.

**Regla:** nunca se hace `#include` de un `.cpp`. Cada módulo es un par `.h` (interfaz,
con `#pragma once`) + `.cpp` (implementación), y el Makefile compila cada `.cpp` por separado.

## 2. Estado global mutable  ✅

**Qué pasaba:** `parserTokens`, `token_actual`, `error_sintactico`, `matriz` y
`tabla_parsing` eran variables globales. `main` escribía `parserTokens = tokens;`
para "pasarle" datos al parser; `parsear()` no recibía nada; el código no era
reentrante y las tablas se reconstruían en cada llamada.

**Regla:** nada de variables globales mutables. Cada etapa es una clase con su
estado privado (`AnalizadorLexico`, `AnalizadorSintactico`, ...) y recibe su entrada
por el constructor. Las tablas constantes se construyen una sola vez (`static const`
dentro de una función) o son `constexpr`.

## 3. Todo representado con strings ("stringly-typed")  ✅

**Qué pasaba:** los tipos de token eran strings (`"KW_ARRANCA"`) y `ASTNode::valor`
servía a la vez de nombre de regla y de texto `"Tipo (lexema)"`. El generador tenía que
"re-parsear" ese texto con `find('(')`/`rfind(')')` (`clean_value`, `clean_type`).
Resultado: código frágil que dependía de que ningún lexema rompiera esa convención
de texto. (Ojo: probé `x = (1 + 2) * 3` con el binario original y generaba Python
correcto; el problema era la fragilidad del diseño, no ese caso concreto.)

**Regla:** los datos con estructura se guardan en campos tipados (`enum class`, `struct`),
no en strings. Si el código necesita extraer información de un string que él mismo
construyó, el diseño está mal. Un typo en un nombre debe ser un error de compilación.

## 4. El generador recorría el árbol de parseo crudo con índices mágicos  ✅

**Qué pasaba:** `codegen` usaba `hijos[1]`, `hijos[3]`, `hijos[2]`... sobre el árbol
concreto, sin revisar límites, y decidía el tipo de nodo con `node->valor == "..."` y
`op.find("KW_LIMPIA") != npos`. Cualquier cambio en la gramática rompía el generador
en silencio.

**Regla:** entre el parser y el generador hay un **AST tipado** (`ast.h`). Solo
`ast_builder.cpp` conoce la forma de la gramática. El generador hace `switch` sobre
`TipoNodo`, nunca compara strings, y los campos de cada nodo están documentados en `ast.h`.

## 5. Hack de `string.replace` sobre el código generado  ✅

**Qué pasaba:** `crea` emitía el literal `Sequential([...])` y luego `generar()` lo
buscaba y lo reemplazaba por `crear_modelo_compilado()`. El mismo literal estaba
duplicado en tres lugares.

**Regla:** nunca se arregla la salida de una etapa buscando texto en ella. Se emite lo
correcto desde el principio. Un literal que aparece en más de un lugar es una función
o una constante.

## 6. Dependencias implícitas y sin fase semántica  ✅

**Qué pasaba:** `divide` creaba siempre las variables `train_data`/`val_data`;
`entrena` y `predice` suponían que existían. Dos `divide` se pisaban entre sí, y
nada verificaba que una variable estuviera declarada, que fuera de un tipo válido
(`limpia modelo`) o que `entrena` viniera después de `divide`.

**Regla:** si una sentencia depende de otra, esa dependencia se **comprueba** en
`semantico.cpp` y se hace explícita en el AST (`predice` guarda el dataset que usa).
Los nombres generados incluyen el dataset (`datos_train`, `datos_val`). Los nombres de
usuario que romperían el Python generado (`class`, `print`, `pd`...) se rechazan.

## 7. Funcionalidad parseada pero ignorada en silencio  ✅ (advertencia)

**Qué pasaba:** `hasta alcanzado <expr>` se analizaba sintácticamente y se descartaba
sin avisar: el usuario creía que el ciclo se detenía.

**Regla:** nunca se descarta algo que el usuario escribió sin decirlo. Si una
característica aún no está implementada, el compilador emite una **advertencia** y deja
un comentario en el código generado. *(Pendiente real: definir qué significa
"alcanzado" y generar el corte del ciclo.)*

## 8. Gramática sin precedencia y tabla copiada a mano  ✅

**Qué pasaba:** `term_prime` solo tenía entradas `epsilon`; `*`, `/`, `%` se trataban
al mismo nivel que `+`, `-` y `>`. Además cada producción `epsilon` estaba copiada a
mano ~20 veces por no terminal (conjuntos FOLLOW), y una entrada olvidada produciría un
error falso sin que nadie lo notara.

**Regla:** un nivel de precedencia = un nivel de la gramática (`expression` → `arith` →
`term` → `factor`). Los no terminales anulables se declaran **una vez** (`anulables`) y
la tabla solo lista las producciones no vacías. Las pruebas cubren precedencia y
asociatividad.

## 9. Errores que se imprimen en lugar de devolverse  ✅

**Qué pasaba:** el léxico y el parser escribían en `std::cout` y activaban una bandera
global; `main` seguía analizando con tokens perdidos. `leer_archivo` lanzaba una
excepción que nadie capturaba (el `try/catch` solo envolvía `escribir_archivo`, que no
lanza nada porque `ofstream` no lanza por defecto): un archivo inexistente tumbaba el
programa. Un archivo de salida que no se podía escribir pasaba como éxito.

**Regla:** las etapas devuelven `Diagnostico` (etapa, severidad, línea, mensaje) y solo
`main` imprime. Los errores del usuario usan códigos de retorno; las excepciones son
para bugs internos y se capturan en `main`. Después de escribir un archivo se revisa el
estado del stream. Un error en una etapa detiene las siguientes.

## 10. Errores léxicos tragados o con la línea equivocada  ✅

**Qué pasaba:**
- Un lexema pendiente que no era válido al terminar la línea (`1.`, o una cadena sin
  cerrar) se descartaba **sin ningún error** (verificado: con `muestra "sin cerrar` el
  léxico no decía nada y el parser reportaba `linea -1`).
- Dentro de una cadena, cualquier carácter que no estuviera en la tabla (`,`, `:`, `!`,
  acentos) daba un error y se perdía (verificado: `muestra "a, b"` daba error y la
  cadena quedaba como `"a b"`).
- Con saltos de línea `\r\n` el último token de cada línea quedaba con el número de
  línea equivocado (`linea_actual - 1` también para `\r`; verificado: en `x = 1\r\n`
  el número `1` salía con línea 0).
- Para que el último token se cerrara, `main` hacía `cadena + " "`.

**Regla:** nunca se pierde un lexema en silencio; todo lo que no se acepta se reporta.
El fin de archivo se maneja en el propio lexer (no se le agrega un espacio desde fuera).
La línea de un token se toma **antes** de incrementar el contador.

## 11. Recuperación de errores que se come el archivo  ✅

**Qué pasaba:** la recuperación saltaba tokens hasta el siguiente `;`, pero el `;` es
opcional en la gramática, así que un error podía descartar todo el resto del programa.
Además había dos pilas (símbolos y árbol) que se sacaban por separado y podían
desincronizarse.

**Regla:** la recuperación sincroniza en tokens que de verdad delimitan sentencias
(palabras que inician una sentencia, `cierra`, `sino`, `hasta`, fin de archivo). Una
sola pila guarda pares (símbolo, nodo). Cada error debe sacar algo de la pila o
consumir un token: así siempre termina.

## 12. Memoria con `new` sin `delete`  ✅

**Qué pasaba:** `new ASTNode(...)` por todos lados y ningún `delete`, ni siquiera al
devolver `nullptr` por un error.

**Regla:** nada de `new`/`delete` a mano. Propiedad con `std::unique_ptr` y
`std::make_unique`. Las pruebas se corren también con `-fsanitize=address,undefined`.

## 13. Palabras reservadas sobrantes  ✅

**Qué pasaba:** el lexer reservaba `mientras`, `hacer`, `leer`, `entero`, `real`,
`capturar`... que el lenguaje no usa (restos de otra tarea), así que no se podían usar
como nombres de variable.

**Regla:** solo se reserva lo que la gramática usa. Cada palabra reservada tiene su
`TipoToken`.

## 14. Higiene del repositorio  ✅

**Qué pasaba:**
- El `README.md` tenía marcas de conflicto de merge (`<<<<<<< HEAD`, `=======`,
  `>>>>>>> idconv`) y describía un `analizador_lexico.py` que no existe.
- `.gitignore` ignoraba `ejemplo.nexo`, que está versionado, y no ignoraba el binario ni
  el archivo generado `codigo_generado.py` (que estaba commiteado).
- El Makefile solo hacía `echo` en `default`, no tenía `clean` ni dependencias entre
  archivos, y no había ninguna prueba: `make check` solo compilaba.

**Regla:** nunca se hace commit con marcas de conflicto (`git grep -n '<<<<<<<'`).
La documentación describe lo que existe. Lo que genera el compilador no se versiona.
`make check` corre pruebas de verdad (`tests/`): programas válidos con su salida
esperada y programas con errores con sus mensajes esperados.

---

## Lista de verificación antes de cada commit

- [ ] ¿Algún `#include` termina en `.cpp`? (debe ser no)
- [ ] ¿Agregué una variable global no constante? (debe ser no)
- [ ] ¿Comparo o construyo strings para representar tipos, operadores o tokens que ya
      tienen un `enum`?
- [ ] ¿Accedo a hijos del árbol por índice fuera de `ast_builder.cpp`?
- [ ] ¿Descarto algo que el usuario escribió sin error ni advertencia?
- [ ] ¿Una etapa imprime en vez de devolver `Diagnostico`?
- [ ] ¿Hay `new`/`delete` a mano o un `catch` que no trata el error?
- [ ] ¿Corrí `make distcheck` y también las pruebas con `-fsanitize=address,undefined`?
- [ ] ¿Agregué un caso en `tests/cases/` para el comportamiento nuevo o el bug corregido?
- [ ] ¿`git grep -n '<<<<<<<'` está vacío y el README sigue siendo cierto?

## Pendientes conocidos

- `hasta alcanzado`: falta definir la semántica y generar el corte del ciclo.
- La matriz del autómata sigue usando códigos numéricos (`100`, `200`, ...); están
  nombrados con constantes, pero la matriz misma conserva los números. Además, para
  `1.` el estado 2 devuelve el código de "notación científica" en vez del de "número
  real", por lo que el mensaje de error es engañoso.
- `Igualdad` (`==`): el lexer lo reconoce pero
  la gramática todavía no lo usa.
- La tabla LL(1) se escribe a mano; calcular FIRST/FOLLOW automáticamente la haría
  verificable.
