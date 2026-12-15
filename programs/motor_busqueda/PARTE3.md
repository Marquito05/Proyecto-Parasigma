# Buscador SistOpe: guía para la Parte 3 (MOTOR DE BÚSQUEDA)

## 0. División del problema 1

| Parte | Qué hace | Puntos del enunciado | Archivos |
|---|---|---|---|
| **1. Integración, BUSCADOR y comunicación** (lista) | Opción 9 del menú, validaciones, programa BUSCADOR, pipes entre los 3 procesos, log, término controlado | 1.1, 1.2, 1.3, 1.4, 1.16, 1.18 | `src/buscador_runner.cpp`, `src/ipc.cpp`, `src/json_simple.cpp`, `programs/buscador/`, `main.cpp` de la caché y del motor |
| **2. CACHE y análisis de rendimiento** | HIT/MISS, `CACHE_SIZE`, política de reemplazo, `tiempo_cache_ms`, gráfico en Python | 1.5, 1.6, 1.7, 1.14, 1.17 | `programs/cache/src/cache.cpp`, `programs/cache/include/cache.hpp`, `python/analisis_buscador.py` |
| **3. MOTOR DE BÚSQUEDA** (la tuya) | Carga del índice, score, TOPK, nombres reales, JSON de respuesta | 1.8 a 1.11, 1.13, 1.15 | `programs/motor_busqueda/src/motor.cpp`, `programs/motor_busqueda/include/motor.hpp` |

El punto 1.12 (estructura del JSON) lo comparten las tres partes: los nombres de los campos ya están
definidos en la sección 3 de esta guía y **no se deben cambiar**.

## 1. Qué está hecho y qué falta

**Parte 1 (lista):** `programs/motor_busqueda/src/main.cpp` ya:

1. llama a tu `cargarMotor()` una sola vez al iniciar;
2. avisa a la CACHE que el motor está listo (`{"estado":"LISTO","pid":...}`);
3. recibe cada consulta por su entrada estándar, llama a tu `responderConsulta()` y envía la respuesta;
4. termina cuando la CACHE cierra el pipe.

**Parte 3 (la tuya):** implementar en `src/motor.cpp`:

- `cargarMotor()`: validar `TOPK` y cargar en memoria el índice invertido y el mapa de libros (1.8, 3.2).
- `responderConsulta()`: score, orden, TOPK, nombres reales y el JSON de respuesta (1.8 a 1.11, 1.13, 1.15).
- Tus secciones del README.

Hoy `motor.cpp` tiene una **versión provisoria**: no carga nada y responde siempre sin resultados
(`"respuesta":[]`). Sirve para que el sistema funcione de punta a punta mientras trabajas. Tu trabajo
es reemplazarla. Las estructuras de `struct Motor` (`include/motor.hpp`) son una sugerencia: puedes
cambiarlas.

## 2. La comunicación (ya está hecha)

- El motor lee las consultas con `std::cin` y responde con `std::cout` (eso lo hace `main.cpp`).
- **`std::cout` es el pipe hacia la CACHE.** Cualquier cosa que imprimas con `std::cout` se mezcla con
  las respuestas y rompe la comunicación. Para errores o avisos usa `std::cerr` (sale en la terminal).
  Si igual se escapa un `std::cout`, la CACHE muestra `[MOTOR DE BÚSQUEDA] AVISO: se ignora una línea que no
  es un mensaje JSON` y sigue funcionando: si ves ese aviso, busca ese `std::cout` y cámbialo a `std::cerr`.
- Si `cargarMotor()` retorna `false`, el motor termina sin enviar `LISTO` y el BUSCADOR muestra que no
  pudo iniciar. Por eso los errores de configuración (TOPK, índice, mapa) se informan ahí.
- **Puedes probar el motor solo**, sin la caché ni el buscador (desde la raíz del proyecto):

  ```bash
  printf '{"query":"anillo rojo"}\n{"query":"xyz123"}\n' | ./bin/motor_busqueda
  ```

  La primera línea de la salida es el `LISTO` y después viene una respuesta por consulta.

## 3. Mensajes (el contrato: no cambiar los nombres de los campos)

**Llega de la CACHE** (una línea):

```json
{"query":"anillo rojo"}
```

La consulta ya viene **normalizada por el BUSCADOR con las mismas reglas del índice invertido**:
minúsculas (también `Á→á`, `Ñ→ñ`), sin signos, sin palabras repetidas y separadas por un espacio.
Basta con separarla por espacios (`std::istringstream`).

**Respondes** (una línea):

```json
{"query":"anillo rojo","tiempo_motor_ms":24.5,"topk":3,"respuesta":[{"libro":"El señor de los anillos","score":20},{"libro":"El hobbit","score":12},{"libro":"El libro rojo","score":9}]}
```

| Campo | Tipo | Contenido |
|---|---|---|
| `query` | texto | la consulta recibida |
| `tiempo_motor_ms` | número | tiempo de procesamiento en el motor, en ms con decimales |
| `topk` | entero | el valor de `TOPK` |
| `respuesta` | arreglo | libros ordenados de mayor a menor score; `[]` si no hay resultados |
| `respuesta[].libro` | texto | nombre real del libro |
| `respuesta[].score` | número | puntaje |

Funciones que ya tienes en `include/json_simple.hpp`: `leerCampoTexto(consulta, "query", query)` para
leer la consulta; `ObjetoJSON` y `ArregloJSON` para armar la respuesta (escapan solos las comillas y
dejan bien las tildes y la ñ). La versión provisoria de `responderConsulta()` muestra cómo usarlas.

## 4. `cargarMotor()`

1. **TOPK:** `leerVariableEnv("TOPK")`, validar que sea un entero positivo (solo dígitos con
   `isdigit_string()`, no demasiado largo, mayor que 0) y guardarlo en `motor.topk`. Si no es válido:
   mensaje por `std::cerr` y `return false;`.
2. **Índice** (`INDICE_FILE`): cada línea es `palabra;(id,cantidad);(id,cantidad);...`
   (formato de la Entrega 3). Para cada línea, separar la palabra (antes del primer `;`) y cada par
   `(id,cantidad)`, y guardarlo: `motor.indice[palabra].push_back({id, cantidad});`.
   Las líneas mal formadas se saltan (no deben botar el programa: cuidado con `std::stoi` sin `try`).
3. **Mapa de libros** (`MAPA_LIBROS_FILE`): cada línea es `id;nombre`. Guardar `motor.nombres[id] = nombre;`.
4. Si un archivo no se puede abrir o el índice queda vacío: mensaje por `std::cerr` y `return false;`.
5. Opcional, pero se ve bien en la demo: mostrar por `std::cerr` un resumen, por ejemplo
   `[MOTOR] Índice cargado: 12187 palabras, 5 libros (TOPK=3)`.

El menú ya revisa, antes de ejecutar el buscador, que los dos archivos existan, se puedan leer y
tengan el formato correcto en su primera línea (punto 1.2). Igual valida en el motor: también se
puede ejecutar solo.

**Nombre real (1.11):** el mapa de la Entrega 3 guarda el **nombre del archivo**
(`2;el_señor_de_los_anillos.txt`), pero la respuesta debe mostrar el **nombre real**
(`El señor de los anillos`). Decidan cómo convertirlo y explíquenlo en el README. Lo más simple:
quitar la extensión `.txt` y cambiar `_` por espacios.

## 5. `responderConsulta()` (puntos 1.8 a 1.11, 1.13 y 1.15)

1. `auto inicio = std::chrono::steady_clock::now();` (reloj monotónico, `#include <chrono>`).
2. Leer `query` y separarla en palabras.
3. **Score (1.9):** para cada palabra que esté en el índice, sumar sus apariciones a cada libro:
   `score[id] += cantidad;` (por ejemplo con `std::map<int, long long> score`). Las palabras que no
   están en el índice no suman.
4. Pasar los scores a un `std::vector<std::pair<int, long long>>` y **ordenar de mayor a menor score**.
   Para empates, desempatar por ID (así el resultado es siempre el mismo).
5. **TOPK (1.10):** quedarse con los primeros `motor.topk`. Si hay menos, se devuelven los que haya.
6. **Nombres (1.11):** buscar el nombre real de cada ID en `motor.nombres`. Si un ID no está en el
   mapa, usar algo como `"Libro 7"` (no debe caerse).
7. Armar el arreglo `respuesta` con un `ObjetoJSON` por libro (`libro` y `score`).
8. `tiempo_motor_ms` = ahora − `inicio`, en milisegundos con decimales:
   `std::chrono::duration<double, std::milli>(fin - inicio).count()`.
9. Retornar el `ObjetoJSON` con `query`, `tiempo_motor_ms`, `topk` y `respuesta`, en ese orden.

**Consultas sin resultados (1.15):** se responde con `"respuesta":[]`. Nunca deben botar el programa.

## 6. Cómo verificar

1. `make` (no debe haber warnings en tus archivos).
2. **Ejemplo del enunciado:** en el `.env`, pon temporalmente
   `INDICE_FILE=data/ejemplo_buscador/indice_ejemplo.idx`,
   `MAPA_LIBROS_FILE=data/ejemplo_buscador/mapa_ejemplo.txt` y `TOPK=3`. Entonces:
   - `anillo rojo` → El señor de los anillos (20), El hobbit (12), El libro rojo (9);
   - con `TOPK=10` aparece además Don Quijote de la Mancha (2);
   - `xyz123` → `"respuesta":[]`;
   - `computador` → solo El señor de los anillos (3).
3. Con el índice real (`data/indice_invertido.idx`), probar palabras frecuentes (`de`, `la`) y
   palabras con tilde o ñ.
4. Valores inválidos de `TOPK` (`0`, `-3`, `abc`, vacío) o un índice inexistente: el motor debe
   terminar con un mensaje claro y el buscador avisar que no pudo iniciar.
5. Al final, volver el `.env` a los archivos reales.

**Ojo con los datos:** hoy `data/LIBROS` tiene 5 copias del mismo libro (`libro_a.txt` ... `libro_e.txt`),
así que todos los libros empatan en score. Para la demo conviene usar libros distintos con nombres de
archivo descriptivos y volver a crear el índice (opción 8 del menú).

## 7. README

Completa en la sección 6 del README los apartados marcados **(PARTE 3: completar)**:

- **3.5**: carga del índice, cálculo del score, TOPK, desempate y cómo se obtiene el nombre real.
- **3.6**: reemplazar el ejemplo de respuesta por uno real del sistema.

## 8. Checklist de la pauta

- [ ] 1.8: el índice se carga una vez y queda en memoria; se identifican los libros, se calcula la relevancia y se ordena.
- [ ] 1.9: score = suma de apariciones de las palabras de la consulta.
- [ ] 1.10: `TOPK` validado; se devuelven como máximo K resultados en orden descendente.
- [ ] 1.11: la respuesta trae el nombre real del libro.
- [ ] 1.13 y 1.15: JSON con los campos acordados; sin resultados → `[]` sin caerse.
- [ ] 4.3: README (score, TOPK y JSON).
