# Buscador SistOpe: guía para la Parte 2 (CACHE)

## 0. División del problema 1

| Parte | Qué hace | Puntos del enunciado | Archivos |
|---|---|---|---|
| **1. Integración, BUSCADOR y comunicación** (lista) | Opción 9 del menú, validaciones, programa BUSCADOR, pipes entre los 3 procesos, log, término controlado | 1.1, 1.2, 1.3, 1.4, 1.16, 1.18 | `src/buscador_runner.cpp`, `src/ipc.cpp`, `src/json_simple.cpp`, `programs/buscador/`, `main.cpp` de la caché y del motor |
| **2. CACHE y análisis de rendimiento** (la tuya) | HIT/MISS, `CACHE_SIZE`, política de reemplazo, `tiempo_cache_ms`, gráfico en Python | 1.5, 1.6, 1.7, 1.14, 1.17 | `programs/cache/src/cache.cpp`, `programs/cache/include/cache.hpp`, `python/analisis_buscador.py` |
| **3. MOTOR DE BÚSQUEDA** | Carga del índice, score, TOPK, nombres reales, JSON de respuesta | 1.8 a 1.11, 1.13, 1.15 | `programs/motor_busqueda/src/motor.cpp`, `programs/motor_busqueda/include/motor.hpp` |

El punto 1.12 (estructura del JSON) lo comparten las tres partes: los nombres de los campos ya están
definidos en la sección 3 de esta guía y **no se deben cambiar**.

## 1. Qué está hecho y qué falta

**Parte 1 (lista):**

- El menú (opción 9) valida los programas, el índice y el mapa de libros, y ejecuta `./bin/buscador`.
- El BUSCADOR crea a la CACHE con `pipe()` + `fork()` + `dup2()` + `execv()` y le envía las consultas.
- `programs/cache/src/main.cpp` ya crea al MOTOR (proceso 3), espera a que cargue el índice, avisa al
  BUSCADOR, recibe las consultas una por una y, al final, cierra al MOTOR de forma ordenada.
- Al salir del buscador, el menú ejecuta `python3 python/analisis_buscador.py <log> <carpeta>`.

**Parte 2 (la tuya):**

1. `iniciarCache()` en `src/cache.cpp`: leer y validar `CACHE_SIZE` (1.6).
2. `atenderConsulta()` en `src/cache.cpp`: CACHE HIT y CACHE MISS, política de reemplazo y
   `tiempo_cache_ms` (1.5, 1.7, 1.14).
3. Las estructuras de la caché en `struct MemoriaCache` (`include/cache.hpp`).
4. `python/analisis_buscador.py`: el gráfico de tiempos a partir del log (1.17).
5. Tus secciones del README.

Hoy `cache.cpp` tiene una **versión provisoria**: no guarda nada, así que todas las consultas son
CACHE MISS y se le preguntan al motor. Sirve para que el sistema funcione de punta a punta mientras
trabajas. Tu trabajo es reemplazarla.

## 2. La comunicación (ya está hecha)

```
BUSCADOR ──{"query":...}──► CACHE ──{"query":...} (solo en MISS)──► MOTOR
         ◄───respuesta─────        ◄──────────respuesta──────────
```

- `main.cpp` lee cada consulta con `std::getline(std::cin, consulta)`, llama a tu `atenderConsulta()`
  y envía lo que dejes en `respuesta` con `std::cout`. **No cambies `main.cpp` ni las firmas de las
  funciones.**
- Para preguntarle al motor usa `consultarProceso(motor, consulta, respuestaMotor)` (de
  `include/ipc.hpp`): envía la línea por el pipe y espera la respuesta. Si retorna `false`, el motor
  murió: haz `return false;` y `main` cierra todo en orden.
- **`std::cout` es el pipe hacia el BUSCADOR.** Cualquier cosa que imprimas con `std::cout` se mezcla
  con las respuestas y rompe la comunicación. Para mensajes de error o de depuración usa `std::cerr`
  (sale en la terminal).
  Si igual se escapa un `std::cout`, el BUSCADOR muestra `[CACHE] AVISO: se ignora una línea que no es un
  mensaje JSON` y sigue funcionando: si ves ese aviso, busca ese `std::cout` y cámbialo a `std::cerr`.

## 3. Mensajes (el contrato: no cambiar los nombres de los campos)

**Llega del BUSCADOR** (una línea):

```json
{"query":"anillo rojo"}
```

El BUSCADOR ya normalizó la consulta: minúsculas, sin signos y sin palabras repetidas. `"Anillo, ROJO!"`
llega como `"anillo rojo"`. Por eso el texto de `query` sirve directo como **clave de la caché**.

**Responde el MOTOR** (en un MISS le envías la misma línea `consulta` que recibiste):

```json
{"query":"anillo rojo","tiempo_motor_ms":24.5,"topk":3,"respuesta":[{"libro":"El señor de los anillos","score":20},{"libro":"El hobbit","score":12},{"libro":"El libro rojo","score":9}]}
```

**Tú respondes al BUSCADOR** (una línea, con los campos en este orden):

```json
{"query":"anillo rojo","origen_respuesta":"MOTOR_BUSQUEDA","tiempo_cache_ms":0.35,"tiempo_motor_ms":24.5,"topk":3,"respuesta":[...]}
{"query":"anillo rojo","origen_respuesta":"CACHE","tiempo_cache_ms":0.28,"tiempo_motor_ms":0,"topk":3,"respuesta":[...]}
```

El BUSCADOR agrega `tiempo_total_ms` y muestra el mensaje formateado.

Funciones que ya tienes en `include/json_simple.hpp`:

| Función | Para qué |
|---|---|
| `leerCampoTexto(json, "query", query)` | sacar la consulta |
| `leerCampoNumero(json, "tiempo_motor_ms", t)` | sacar un número |
| `leerCampoEntero(json, "topk", k)` | sacar un entero |
| `leerCampoJSON(json, "respuesta", arreglo)` | sacar el arreglo **tal cual** (como texto), para guardarlo |
| `ObjetoJSON` (`agregarTexto`, `agregarNumero`, `agregarEntero`, `agregarJSON`, `texto`) | armar tu respuesta |

La versión provisoria de `atenderConsulta()` ya muestra cómo usarlas para el caso MISS.

## 4. `iniciarCache()` (punto 1.6)

1. `std::string valor = leerVariableEnv("CACHE_SIZE");` (está en `include/env_config.hpp`).
2. Validar que sea un **entero positivo**: que no esté vacío, que tenga solo dígitos
   (`isdigit_string()` de `include/utils.hpp`), que no sea tan largo que desborde `std::stoi` y que sea
   mayor que 0.
3. Si no es válido: `std::cerr << "[CACHE] ERROR! CACHE_SIZE debe ser un entero positivo (valor actual: '"
   << valor << "')\n";` y `return false;`. El BUSCADOR mostrará que la CACHE no pudo iniciar.
4. Guardar el valor en `cache.capacidad` y `return true;`.

## 5. `atenderConsulta()` (puntos 1.5, 1.7 y 1.14)

1. `auto inicio = std::chrono::steady_clock::now();` (reloj monotónico, `#include <chrono>`).
2. Sacar `query` del mensaje y buscarla en la caché.
3. **CACHE HIT:** armar la respuesta con lo guardado, `"origen_respuesta":"CACHE"` y
   `"tiempo_motor_ms":0`. `tiempo_cache_ms` = ahora − `inicio`. **No** se consulta al motor.
4. **CACHE MISS:**
   - medir el tiempo de búsqueda local (ahora − `inicio`);
   - `consultarProceso(motor, consulta, respuestaMotor)`; si falla, `return false;`;
   - leer `tiempo_motor_ms`, `topk` y `respuesta` de `respuestaMotor`;
   - guardar en la caché `topk` y el arreglo `respuesta` (si está llena, **antes** eliminar una entrada
     según tu política);
   - `tiempo_cache_ms` = búsqueda local + tiempo de guardar. **No** incluye la espera del motor
     ("búsqueda local, sin espera del motor").
   - armar la respuesta con `"origen_respuesta":"MOTOR_BUSQUEDA"`.
5. `return true;`

Para pasar una duración a milisegundos con decimales:
`std::chrono::duration<double, std::milli>(fin - inicio).count()`.

**Qué guardar:** solo `topk` y el arreglo `respuesta`. Los tiempos **no** se guardan, porque el
punto 1.14 exige medirlos de nuevo en cada consulta.

**Política de reemplazo (1.7):** elige una y explícala en el README.

- **FIFO** (la del ejemplo del enunciado, la más simple): sale la consulta que **entró** primero. Un
  HIT no cambia el orden. Ejemplo de estructuras:

  ```cpp
  struct EntradaCache {
      long long topk;
      std::string respuesta; // arreglo JSON tal como lo envió el motor
  };
  std::map<std::string, EntradaCache> entradas; // query -> resultado
  std::queue<std::string> orden;                // orden de llegada
  ```

- **LRU**: sale la consulta **usada** hace más tiempo (un HIT la mueve al final). Suele dar más HIT,
  pero necesita `std::list` + `std::unordered_map` con iteradores.

**Reglas importantes:**

- Nunca superar `CACHE_SIZE`: si la caché está llena, primero eliminar y después insertar.
- Un HIT no vuelve a insertar la consulta.
- Las consultas sin resultados (`"respuesta":[]`) también son respuestas válidas y se pueden guardar.
- Nada de `std::cout` en `cache.cpp`.

## 6. Análisis de rendimiento en Python (punto 1.17)

El menú ejecuta automáticamente al cerrar el buscador:

```bash
python3 python/analisis_buscador.py data/log_buscador.jsonl resultados/graficos_buscador
```

La lectura del log ya está hecha en `leer_log()`. Cada registro trae:

```json
{"fecha_hora":"2026-12-14 16:30:05.123","pid":15234,"query":"anillo rojo","origen_respuesta":"CACHE","tiempo_cache_ms":0.28,"tiempo_motor_ms":0,"tiempo_total_ms":0.45,"cantidad_resultados":3}
```

Lo que falta:

1. Generar con matplotlib un gráfico que **compare los tiempos reales** de las respuestas desde el
   MOTOR (MISS) y desde la CACHE (HIT). Por ejemplo, barras agrupadas por consulta: `tiempo_total_ms`
   la primera vez (MISS) y al repetirla (HIT). Debe tener título, ejes con unidades (ms), leyenda y
   valores.
2. Crear la carpeta (`os.makedirs(carpeta, exist_ok=True)`) y guardar el PNG con `plt.savefig(...)`.
   **No** usar `plt.show()`; conviene `matplotlib.use("Agg")` antes de importar `pyplot`.
3. Mostrar por pantalla la ruta del gráfico generado y retornar 0 (o 1 si hubo un error).
4. Si el log está vacío o no hay HIT, avisarlo y no caerse.
5. Agregar `matplotlib` (y `pandas` si lo usas) al `requirements.txt` de la raíz (coordinar con el
   compañero del problema 2, que también usa Python).

Para generar datos: haz consultas nuevas y **repítelas mientras sigan en la caché** (con
`CACHE_SIZE=3`, repite antes de hacer 3 consultas nuevas).

## 7. Cómo verificar

1. `make` (no debe haber warnings en tus archivos).
2. **Ejemplo del enunciado (1.7)** con `CACHE_SIZE=3` en el `.env`. Ejecuta el buscador e ingresa:
   `computador`, `sistema operativo`, `memoria`, `computador`, `procesos`, `computador`. Con FIFO debe
   dar MISS, MISS, MISS, **HIT**, MISS, MISS (la última es MISS porque `computador` salió al entrar
   `procesos`). Con LRU la última sería HIT, porque el HIT anterior la dejó como la más reciente.
   Funciona aunque el motor todavía sea el provisorio: HIT o MISS no dependen de los resultados.
3. Sin pasar por el menú, desde la raíz del proyecto:
   `printf 'anillo\nanillo\nsalir\n' | ./bin/buscador` → MISS y después HIT.
4. Valores inválidos de `CACHE_SIZE` (`0`, `-1`, `abc`, vacío): el buscador debe avisar que la CACHE
   no pudo iniciar, sin quedarse pegado.
5. Mientras depuras, puedes mostrar el contenido de la caché con `std::cerr` (quítalo antes de entregar).
6. El índice y mapa del ejemplo del enunciado están en `data/ejemplo_buscador/` (sirven cuando la
   Parte 3 tenga el motor listo).

## 8. README

Completa en la sección 6 del README los apartados marcados **(PARTE 2: completar)**:

- **3.4**: caché, HIT/MISS, `CACHE_SIZE` y la política de reemplazo elegida, con su justificación.
- **3.8**: el análisis en Python, el gráfico generado (imagen) y su interpretación.

## 9. Checklist de la pauta

- [ ] 1.5: HIT responde sin consultar al motor; MISS consulta, guarda y responde.
- [ ] 1.6: `CACHE_SIZE` validado como entero positivo y nunca superado.
- [ ] 1.7: política de reemplazo implementada y explicada en el README.
- [ ] 1.14: en un HIT, `origen_respuesta` es `CACHE`, `tiempo_motor_ms` es 0 y los tiempos se miden de nuevo.
- [ ] 1.17: gráfico PNG generado desde el log por Python, sin mostrarlo por pantalla.
- [ ] 4.3: README (caché y reemplazo).
