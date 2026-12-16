# SistOpe - Módulo "Administrador de Usuarios y Perfiles"
**INFO198 - Sistemas Operativos** · Universidad Austral de Chile
Docente: Dr. Luis Veas-Castillo · **Entrega 4**
**Grupo:** Parasigma
**Integrantes:**
- Marco Peralta
- Aaron Mancilla
- Vicente Paredes
- Agustin Cortes
---
## Index
## Index
- [1. Proposito de la aplicación](#1-propósito-de-la-aplicación)
- [2. Requisitos](#2-requisitos)
- [3. Cómo Compilar y ejecutar](#3-cómo-compilar-y-ejecutar)
- [4. Descripción de variables de entorno](#4-descripción-de-las-variables-de-entorno)
- [5. Formato de los archivos de datos](#5-formato-de-los-archivos-de-datos)
- [6. Funcionamiento de subprogramas](#6-funcionamiento-de-subprogramas)
- [7. Estructuras de datos](#7-estructuras-de-datos-modelsh)
- [8. Análisis de rendimiento del índice invertido](#8-análisis-de-rendimiento-del-índice-invertido-entrega-4-parte-a)
- [9. Estadísticas del juego multiplayer](#9-estadísticas-del-juego-multiplayer-entrega-4-parte-b)
- [10. Arquitectura general, instalación y evidencias](#10-arquitectura-general-instalación-y-evidencias)
- [11. Estructura del repositorio](#11-estructura-del-repositorio)
  
## 1. Propósito de la aplicación
Este repositorio contiene el primer módulo del sistema **SistOpe**: el **Administrador de Usuarios y Perfiles**.
Es una aplicación de consola escrita en C++ que permite gestionar las dos entidades base sobre las que se construirán los módulos siguientes del curso:
- **Usuarios** - personas que podrán operar el sistema. Cada usuario queda asociado a un perfil.
- **Perfiles** - conjuntos de permisos identificados por nombre (por ejemplo `ADMIN` o `GENERAL`). Cada perfil guarda una lista de números que representan las opciones de menú que ese perfil podrá manipular en futuras entregas.
Sobre ambas entidades la aplicación permite **ingresar, listar y eliminar** registros.

**Características principales:**
- Los datos se mantienen **en memoria** dentro de arreglos dinámicos de `struct` (`User` y `Perfil`), que duplican su capacidad automáticamente cuando se llenan.
- La persistencia es en **archivos de texto plano** (`USUARIOS.TXT` y `PERFILES.TXT`), cuyas rutas se resuelven mediante **variables de entorno**.
- Eliminar archivos de persistencia (`USUARIOS.txt` y `PERFILES.txt`) durante ejecución no afecta el comportamiento del programa. Se vuelven a crear cuando se ingrese un nuevo valor, **pero los valores antiguos no persisten**.
- Se usan dos tablas auxiliares (`std::map`) para búsqueda y eliminación en tiempo constante: una por ID de usuario y otra por nombre de perfil.
- Toda la entrada del usuario es **validada y saneada**: se rechazan opciones no numéricas, IDs duplicados o negativos, nombres con símbolos, perfiles inexistentes y campos vacíos. Las líneas corruptas de los archivos de datos se ignoran al cargar en lugar de detener el programa.
- Los identificadores de las opciones de menú se tratan internamente como **números enteros**, y la opción **`0`** siempre corresponde a *Salir* / *Regresar*.
- Arreglos dinamicos ajustan automaticamente su espacio reservado si se llega al limite.
---
## 2. Requisitos
| Requisito         | Detalle                                                                                           |
| ----------------- | ------------------------------------------------------------------------------------------------- |
| Compilador        | `g++` 13 o superior (el Makefile usa `-std=c++23`; con g++ 11/12 cambiar a `-std=c++2b`) y `make` |
| Sistema operativo | Linux                                                                                             |
| Python            | Python 3 con `matplotlib`, para el análisis de la caché del buscador (Entrega 4)                    |

Verificar la versión disponible:
```bash
g++ --version
```
---
## 3. Cómo compilar y ejecutar
### 3.1 Clonar el repositorio
```bash
git clone <URL-DEL-REPOSITORIO>
cd <CARPETA-DEL-REPOSITORIO>
```
### 3.2 Compilar
```bash
make
```
### 3.3 Ejecutar
El sistema recibe **argumentos de ejecución**:

| Argumento | Descripción                                       |
| --------- | ------------------------------------------------- |
| `-u`      | Nombre de usuario                                 |
| `-p`      | Password                                          |
| `-f`      | Ruta del archivo de texto que analiza la opción 6 |

Ejemplo con datos reales:
```bash
./bin/main -u Mesmerize -p 2893983 -f "data/1984.txt"
./bin/main -u Mesmer -p 21032190 -f "data/1984.txt"
./bin/main -u DE -p lke -f "data/1984.txt"

```
Los tres argumentos son obligatorios. Si falta alguno, si un argumento está repetido, vacío o es desconocido, el programa muestra un mensaje de error con el uso correcto y termina sin abrir el menú. Si el usuario o el password no son válidos, muestra un error de autenticación y termina.

> **Importante:** la aplicación busca `.env` en el **directorio desde el cual se ejecuta**, lo mismo va para cualquier `path` que se ingrese, es decir, siempre ingresar asumiendo que estamos en la carpeta raiz. Ejecutar siempre desde la carpeta del proyecto (`make` deja los ejecutables en `bin/`).

### 3.4 Menú principal
La interfaz muestra un título, el **usuario** y su **perfil**, y luego las opciones:
```
1) Administrar usuarios y perfiles  (según permisos del perfil; llama a ./bin/user_admin)

2) Multiplicar matrices NxM         (según permisos del perfil; llama a ./bin/matrix_multiplier)

3) Juego                            (llama a ./bin/game)

4) Es palindromo?                   (llama a ./bin/palindromo)

5) Calcular f(x) = x*x + 2x + 8     (llama a ./bin/funcion_fx)

6) Conteo sobre texto (archivo -f)  (llama a ./bin/conteo con el archivo de -f)

7) Conteo sobre archivo             (llama a ./bin/conteo, que pide la ruta)

8) Crear indice invertido           (según permisos del perfil; llama a ./bin/indice_invertido, ver sección 8)

9) Buscador SistOpe                 (según permisos del perfil; llama a ./bin/buscador, ver sección 6, apartado 3)

10) Estadísticas del juego multiplayer (según permisos del perfil; ejecuta python/estadisticas_juego.py desde el menú)

11) Análisis de rendimiento del índice invertido (según permisos del perfil; llama a ./bin/coordinador_rendimiento)

0) Salir
```

#### Opciones 6 y 7: conteo sobre texto / archivo
Las dos opciones ejecutan el programa `bin/conteo` con `system()`. Muestran un resumen con **vocales, consonantes, caracteres especiales y palabras**, y luego esperan Enter para **VOLVER** al menú.
- **Opción 6** analiza el archivo indicado con `-f`.
- **Opción 7** pide una ruta de archivo (vacío para volver). Acepta rutas con comillas y rutas de Windows (`C:\Users\...` se convierte a `/mnt/c/Users/...` en WSL).

Criterios de conteo:
- Vocales: `a e i o u` con o sin tilde/diéresis, en mayúscula o minúscula. Consonantes: el resto de las letras (incluye `ñ`).
- Caracteres especiales: todo lo que no es letra, dígito ni espacio (puntuación, símbolos, `¿ ¡`, etc.).
- Palabras: secuencias separadas por espacios que contienen al menos una letra o dígito.
- Lee archivos UTF-8 y, si encuentra bytes que no son UTF-8 válido, los interpreta como Latin-1.

Errores controlados (se muestra el mensaje y se vuelve al menú, sin cerrar el programa): ruta vacía, archivo inexistente, ruta que es una carpeta o no es un archivo regular, sin permisos de lectura, archivo binario (contiene bytes nulos) y errores de lectura. Un archivo vacío se informa con un aviso y conteos en cero.

Cualquier opción inválida en el menú (letras, negativos, fuera de rango) muestra un error y vuelve a pedir la opción. Si se cierra la entrada (Ctrl+D) el programa termina limpiamente.

---
## 4. Descripción de las variables de entorno
La configuración se define en el archivo **`.env`**, ubicado en la raíz del proyecto. El formato es una variable por línea, con la sintaxis `CLAVE=VALOR` (sin comillas ni espacios alrededor del signo `=`).

| Variable             | Tipo               | Descripción                                                                                                                                                                                                                    | Valor por defecto                                                       |
| -------------------- | ------------------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | ----------------------------------------------------------------------- |
| `USER_FILE`          | Ruta de archivo    | Ruta **absoluta o relativa** al archivo de texto donde se persisten los usuarios del sistema. Cada usuario ocupa una línea. Si el archivo no existe, tira error, y se debe crear manualmente, especificando la ruta en `.env`  | `USUARIOS.txt` en `data/`                                               |
| `PERFIL_FILE`        | Ruta de archivo    | Ruta **absoluta o relativa** al archivo de texto donde se persisten los perfiles y sus permisos. Cada perfil ocupa una línea. Si el archivo no existe, tira error, y se debe crear manualmente especificando la ruta en `.env` | `PERFILES.txt` en `data/`                                               |
| `USER_ADMIN_PROGRAM` | Ruta de ejecutable | Programa que abre la opción 1 del menú principal (administrador de usuarios y perfiles). El menú lo ejecuta con `system()`. Si falta, el menú muestra un error.                                                                | Sin valor por defecto; en el `.env` del repositorio: `./bin/user_admin` |
| `MULTI_PROGRAM`      | Ruta de ejecutable | Programa que abre la opción 2 del menú principal (multiplicador de matrices). El menú lo ejecuta con `system()`. Si falta, el menú muestra un error.                                                                           | Sin valor por defecto; en el `.env` del repositorio: `./bin/matrix_multiplier` |
| `PALINDROMO_PROGRAM` | Ruta de ejecutable | Programa que abre la opción 4 del menú principal (¿es palíndromo?). El menú lo ejecuta con `system()`. Si falta, el menú muestra un error.                                                                                     | Sin valor por defecto; en el `.env` del repositorio: `./bin/palindromo` |
| `FX_PROGRAM`         | Ruta de ejecutable | Programa que abre la opción 5 del menú principal (cálculo de f(x)). El menú lo ejecuta con `system()`. Si falta, el menú muestra un error.                                                                                     | Sin valor por defecto; en el `.env` del repositorio: `./bin/funcion_fx` |
| `GAME_PROGRAM` | Ruta de ejecutable |  Programa que abre la opcion 3 del menú principal (Juego). El menú lo ejecuta con `system()`. Si falta, el menú muestra un error. | Sin valor por defecto; en el `.env` del repositorio: `./bin/game` |
| `CONTEO_PROGRAM`     | Ruta de ejecutable | Programa que abren las opciones 6 y 7 del menú principal (conteo sobre texto y sobre archivo). El menú lo ejecuta con `system()`. Si falta, el menú muestra un error.                                                          | Sin valor por defecto; en el `.env` del repositorio: `./bin/conteo`     |
| `INDICE_PROGRAM`     | Ruta de ejecutable | Programa que abre la opción 8 del menú principal (crear índice invertido). El menú lo ejecuta con `system()`. Si falta, el menú muestra un error. | Sin valor por defecto; en el `.env` del repositorio: `./bin/indice_invertido` |
| `LIBROS_DIR`         | Ruta de carpeta    | Carpeta con los libros (`.txt`) con los que se construye el índice invertido. Se recorre también por subcarpetas. Debe existir y poder leerse. | Sin valor por defecto; en el `.env` del repositorio: `data/LIBROS` |
| `MAPA_LIBROS_FILE`   | Ruta de archivo    | Archivo donde se guarda la asociación **ID ↔ libro** (`1;nombre.txt`). Su carpeta debe existir. | Sin valor por defecto; en el `.env` del repositorio: `data/mapa_libros.txt` |
| `INDICE_FILE`        | Ruta de archivo    | Archivo donde se guarda el **índice invertido** (`palabra;(id,cantidad);...`). Su carpeta debe existir. | Sin valor por defecto; en el `.env` del repositorio: `data/indice_invertido.idx` |
| `N_THREADS`          | Número entero      | Cantidad de threads trabajadores que procesan los libros. Debe ser un entero entre 1 y 256. | Sin valor por defecto; en el `.env` del repositorio: `4` |
| `PATH_BUSCADOR`      | Ruta de ejecutable | Programa BUSCADOR (proceso 1) que abre la opción 9 del menú principal. El menú lo ejecuta con `system()`. | Sin valor por defecto; en el `.env` del repositorio: `./bin/buscador` |
| `PATH_CACHE`         | Ruta de ejecutable | Programa CACHE (proceso 2). Lo crea el BUSCADOR con `fork()` + `execv()`. | Sin valor por defecto; en el `.env` del repositorio: `./bin/cache` |
| `PATH_MOTOR_BUSQUEDA`| Ruta de ejecutable | Programa MOTOR DE BÚSQUEDA (proceso 3). Lo crea la CACHE con `fork()` + `execv()`. | Sin valor por defecto; en el `.env` del repositorio: `./bin/motor_busqueda` |
| `CACHE_SIZE`         | Número entero      | Cantidad máxima de consultas distintas (con su respuesta) guardadas al mismo tiempo en la caché. Debe ser un entero positivo. | Sin valor por defecto; en el `.env` del repositorio: `3` |
| `TOPK`               | Número entero      | Cantidad máxima de libros en cada respuesta del motor. Debe ser un entero positivo. | Sin valor por defecto; en el `.env` del repositorio: `3` |
| `PATH_LOG_BUSCADOR`  | Ruta de archivo    | Log de consultas del buscador, en formato JSONL. Se agregan registros al final; su carpeta debe existir. | Sin valor por defecto; en el `.env` del repositorio: `data/log_buscador.jsonl` |
| `PATH_ANALISIS_BUSCADOR` | Ruta de archivo | Programa Python que genera el gráfico de rendimiento de la caché a partir del log. El menú lo ejecuta al cerrar el buscador. | Sin valor por defecto; en el `.env` del repositorio: `python/analisis_buscador.py` |
| `PATH_GRAFICOS_BUSCADOR` | Ruta de carpeta | Carpeta donde se guarda el gráfico (PNG) del análisis de la caché. | Sin valor por defecto; en el `.env` del repositorio: `resultados/graficos_buscador` |
| `ESTADISTICAS_JUEGO_SCRIPT` | Ruta de archivo | Script Python que procesa el log del juego multiplayer y genera los gráficos estadísticos desde la opción 10 del menú | Sin valor por defecto; en .env del repositorio: python/estadisticas_juego.py |
| `COORDINADOR_RENDIMIENTO_PROGRAM` | Ruta de ejecutable | Programa coordinador en C++ que ejecuta el índice invertido variando N_THREADS, mide tiempos y llama al análisis en Python desde la opción 11 del menú | Sin valor por defecto; en el .env del repositorio: ./bin/coordinador_rendimiento |
| `PATH_LOG_RENDIMIENTO` | Ruta de archivo | Archivo CSV donde el coordinador registra cada ejecución del índice invertido (ID, inicio, término, threads, libros y tiempo) | Sin valor por defecto; en el .env del repositorio: data/log_rendimiento_indice.csv |
| `PATH_ANALISIS_RENDIMIENTO` | Ruta de archivo | Script Python invocado automáticamente por el coordinador para calcular métricas y generar los gráficos de rendimiento del índice | Sin valor por defecto; en el .env del repositorio: python/analisis_rendimiento_indice.py |
| `PATH_GRAFICOS_RENDIMIENTO` | Ruta de carpeta | Carpeta donde se guardan las imágenes PNG generadas por el análisis de rendimiento del índice invertido | Sin valor por defecto; en .env del repositorio: resultados/graficos_rendimiento |

El buscador también usa `INDICE_FILE` y `MAPA_LIBROS_FILE` de la Entrega 3: cumplen la función de las variables `PATH_INDICE_INVERTIDO` y `PATH_MAPA_LIBROS` sugeridas en la Entrega 4, por eso se conservaron. Las variables se leen del archivo `.env` (no de `export`): para probar otro `CACHE_SIZE` o `TOPK`, se cambia el valor en el `.env`.


**Ejemplo de `.env` con rutas relativas:**
```
USER_FILE=data/USUARIOS.txt
PROFILE_FILE=data/PERFILES.txt
USER_ADMIN_PROGRAM=./bin/user_admin
MULTI_PROGRAM=./bin/matrix_multiplier
PALINDROMO_PROGRAM=./bin/palindromo
FX_PROGRAM=./bin/funcion_fx
GAME_PROGRAM=./bin/game
CONTEO_PROGRAM=./bin/conteo
INDICE_PROGRAM=./bin/indice_invertido
LIBROS_DIR=data/LIBROS
MAPA_LIBROS_FILE=data/mapa_libros.txt
INDICE_FILE=data/indice_invertido.idx
N_THREADS=4
PATH_BUSCADOR=./bin/buscador
PATH_CACHE=./bin/cache
PATH_MOTOR_BUSQUEDA=./bin/motor_busqueda
CACHE_SIZE=3
TOPK=3
PATH_LOG_BUSCADOR=data/log_buscador.jsonl
PATH_ANALISIS_BUSCADOR=python/analisis_buscador.py
PATH_GRAFICOS_BUSCADOR=resultados/graficos_buscador
ESTADISTICAS_JUEGO_SCRIPT=python/estadisticas_juego.py
COORDINADOR_RENDIMIENTO_PROGRAM=./bin/coordinador_rendimiento
PATH_LOG_RENDIMIENTO=data/log_rendimiento_indice.csv
PATH_ANALISIS_RENDIMIENTO=python/analisis_rendimiento_indice.py
PATH_GRAFICOS_RENDIMIENTO=resultados/graficos_rendimiento
```

**Ejemplo con rutas absolutas:**
```
USER_FILE=/home/usuario/sistope/datos/USUARIOS.TXT
PERFIL_FILE=/home/usuario/sistope/datos/PERFILES.TXT
USER_ADMIN_PROGRAM=./home/usuario/sistope/bin/user_admin
MULTI_PROGRAM=./home/usuario/sistope/bin/user_admin/multi
PALINDROMO_PROGRAM=./home/usuario/sistope/bin/user_admin/palindromo
FX_PROGRAM=./home/usuario/sistope/bin/user_admin/funcion_fx
CONTEO_PROGRAM=./home/usuario/sistope/bin/user_admin/conteo
```

  
Consideraciones:
- Si la ruta indicada incluye directorios que no existen, la aplicación no funcionara y dara los errores correspondientes.
- Las líneas del `.env` se leen buscando **el primer** `=`, por lo que los valores pueden contener `:` y `\` sin problema.
- El programa no fue probado en Windows, ya que no compila en Windows por sintaxis de Filesystem y conversiones de `filesystem::path` a `string` que solo funcionan en Linux.
- **`.env` no debería versionarse** si contiene rutas absolutas de una máquina en particular. Se recomienda mantener en el repositorio un archivo de ejemplo (`.env.example`) y agregar `.env` al `.gitignore`. De lo contrario, mantener rutas relativas.

---

## 5. Formato de los archivos de datos
### `USUARIOS.TXT`
Un usuario por línea, campos separados por coma, en el orden del `struct`:
```

id,nombre,username,password,perfil

```

Ejemplo:
```

1,Luis Veas,lvc,1234,ADMIN

2,Maria Alvarez,malvarez,abcd,GENERAL

```

Reglas de validación aplicadas al cargar (las líneas que no las cumplan se ignoran):
- `id` debe contener solo dígitos y ser mayor que 0.
- `nombre` debe contener solo letras y espacios.
- `username` y `password` no pueden estar vacíos.
- `perfil` debe contener solo letras y **existir previamente** en `PERFILES.TXT`.
### `PERFILES.TXT`
Un perfil por línea, con la estructura `[ string, arreglo de enteros ]`:
```

NOMBRE;permiso1,permiso2,permiso3

```

Ejemplo:
```

ADMIN;0,1,2,3,4

GENERAL;0,1,3

```
Los números representan las opciones de menú que ese perfil podrá manipular en futuras entregas del sistema. El nombre del perfil se almacena siempre en mayúsculas y debe contener solo letras; los permisos deben ser enteros no negativos.

## 6. Funcionamiento de subprogramas

### 1. Juego (Sockets)

### 1.1 Arquitectura (Juego)
El juego utiliza una arquitectura de red-cliente servidor concurrente basada en TCP, empaquetada en dos modulos; Cliente y servidor, en donde el modulo servidor se encuentra en segundo plano a traves de hilos para el host.

Cada instancia de cliente se encuentra conectada mediante un sock et TCP al servidor. Los clientes envian comandos y entradas de texto, como el nombre de usuario y pulsaciones de tecla `ENTER` para lanzar el dado. Este flujo de mensajes se procesa dinámicamente mediante un búfer de lineas delimitadas por `\n`

Los sockets manejan la comunicación bidireccional asíncrona mediante llamadas de bajo nivel POSIX, como `socket`, `bind`, `listen`, `accept`, `connect`, `send` y `recv`. Las conexiones de lobby utilizan descriptores no bloqueantes como `O_NONBLOCK`.

El servidor gestiona el registro de jugadores, valida nombres de usuario para rechazar multiples instancias de un mismo usuario, agrupa participantes en equipos de forma equitativa, ejecuta el bucle principal de rondas y turnos, controla condiciones de victoria y registra cada evento critico en un log (`game_log.txt`), el cual se encuentra en la carpeta raíz.

El servidor mantiene todos los estados del juego (como puntajes, jugadores y equipos) en estructuras locales. El servidor aisla los turnos privados, enviando las señales `YOUR_TURN` / `WAIT_TURN` unicamente a los miembros correspondientes. Ademas, difunde resúmenes de puntajes globales a todos los participantes.

Los logs tienen la siguiente estructura: `timestamp;jugador;equipo;accion;información`

### 1.2 Reglas del juego
El numero de jugadores se define al iniciar el servidor, configurable por el host. Este numero de jugadores es el minimo y el maximo para poder empezar la partida, y esta empieza apenas se cumpla este numero de jugadores. Si los jugadores se van durante la partida, este numero no afecta el desarrollo de este mismo y la partida seguira como si nada.

Los jugadores conectados son distribuidos automáticamente en equipos según la cantidad de integrantes por equipo configurada anteriormente.

La partida recorre los turnos de forma secuencial por equipos. Dentro de cada turno por equipo, todos los integrantes tendran su turno, y al final de este, el puntaje se añadira al total del equipo. El servidor notifica a cada miembro del equipo el turno actual.

La unica acción permitida durante el desarrollo de la partida es presionar la tecla `Enter` para lanzar el dado. El servidor calcula automaticamente el valor aleatorio basado en el numero de caras configurado. Las acciones de lanzar dado y avanzar se registran en el log.

Un equipo resulta ganador de la ronda actual al alcanzar el tamaño configurable del `tablero_meta`. El juego finaliza de forma definitiva cuando se completa el numero total de rondas establecidas, anunciando al equipo campeón y cerrando todas las conexiones de red.


### 2. Índice invertido paralelo
### 2.1 Qué hace y cómo se ejecuta
La opción del menú correspondiente ejecuta mediante system() el programa bin/indice_invertido (o directamente desde la raíz ejecutando make y ./bin/indice_invertido). El programa valida el .env, procesa los .txt en LIBROS_DIR, asigna IDs guardando el mapeo en MAPA_LIBROS_FILE, llena la cola de trabajo, crea N_THREADS threads para procesar los textos en paralelo, espera su término (join) con semáforos POSIX (sem_t), y finalmente guarda el resultado en INDICE_FILE.

### 2.2 Flujo
 ```
thread principal                          N_THREADS threads trabajadores
 ────────────────                          ──────────────────────────────
 1. valida el .env
 2. busca los libros (.txt) en LIBROS_DIR
 3. asigna IDs y guarda MAPA_LIBROS_FILE
 4. pone todos los libros en la COLA
 5. crea los N threads ──────────────────────► mientras queden libros en la cola:
                                               sacarLibro()       semáforo semCola
                                               procesarLibro()    semáforo del índice
                                               muestra el avance  semáforo semPantalla
 6. join() de los N threads ◄───────────────── la cola quedó vacía: el thread termina
 7. escribe el índice en INDICE_FILE
 8. muestra el resumen
```
Cola: std::queue<Libro> con todos los libros. Se llena antes de crear los threads. Cada libro se saca dentro de una sección crítica de modo que un libro llega a un solo thread.

Threads: se crean N_THREADS hilos con std::thread ejecutando hiloTrabajador() hasta vaciar la cola.

Semáforos: creados con valor 1 (sem_wait entra, sem_post sale) para proteger los recursos compartidos:

semCola: Cola de libros (sacarLibro).

semPantalla: Contador de libros procesados y mensajes de avance.

indice.semaforo: Fusión segura del mapa local de cada thread (std::map<std::string, int>) al índice global compartido (indice.palabras[palabra][id_libro] = cantidad).

Escritura final: Al finalizar con join(), el thread principal ejecuta escribirIndice() sin requerir semáforo ya que no hay otros hilos activos.

### 2.3 Término y archivos generados
Al vaciar la cola, los threads terminan su ejecución, el thread principal hace join() y muestra el resumen (libros pendientes, procesados, threads terminados y ruta del índice).

MAPA_LIBROS_FILE: Asociación ID ↔ libro (1;don_quijote.txt).

INDICE_FILE: Índice invertido donde cada palabra aparece una sola vez junto a sus libros por ID y frecuencia (computador;(1,15);(3,8)).

Definición de palabra: Secuencias de caracteres alfanuméricos en minúsculas con soporte para UTF-8 en español (tildes, diéresis y ñ). Todo lo demás actúa como delimitador.

### 3. Buscador SistOpe con memoria caché (Entrega 4, problema 1)

| Parte | Responsable | Contenido |
|---|---|---|
| PARTE 1 | Marco Peralta | Opción 9 del menú, validaciones, programa BUSCADOR, comunicación entre procesos (pipes), log de consultas y término controlado (puntos 1.1 a 1.4, 1.16 y 1.18) |
| PARTE 2 | _(completar)_ | Programa CACHE: HIT/MISS, `CACHE_SIZE`, política de reemplazo y análisis de rendimiento en Python (puntos 1.5 a 1.7, 1.14 y 1.17). Guía: `programs/cache/PARTE2.md` |
| PARTE 3 | _(completar)_ | Programa MOTOR DE BÚSQUEDA: carga del índice, score, TOPK, nombres reales y JSON de respuesta (puntos 1.8 a 1.11, 1.13 y 1.15). Guía: `programs/motor_busqueda/PARTE3.md` |

### 3.1 Qué hace y cómo se ejecuta
La opción **9) Buscador SistOpe** permite buscar libros por palabras usando el índice invertido de la Entrega 3. Antes de ejecutar el buscador, el menú valida:

- que los programas `PATH_BUSCADOR`, `PATH_CACHE` y `PATH_MOTOR_BUSQUEDA` existan y tengan permiso de ejecución;
- que el índice invertido (`INDICE_FILE`) y el mapa de libros (`MAPA_LIBROS_FILE`) existan, sean archivos, se puedan leer, no estén vacíos y que su primera línea tenga el formato esperado (`palabra;(id,cantidad);...` e `id;nombre`).

Si algo falla, informa el error y vuelve al menú sin ejecutar el buscador. Si todo está bien, ejecuta `./bin/buscador` con `system()` y espera a que termine. Al cerrar el buscador, el menú ejecuta automáticamente el análisis de la caché en Python (sección 3.8).

El buscador también se puede ejecutar directamente desde la raíz del proyecto: `./bin/buscador`.

### 3.2 Arquitectura y comunicación entre procesos (IPC)
El buscador está formado por **tres programas independientes**, cada uno en su propio proceso:

```
 Menú principal (bin/main) ──(al cerrar el buscador)──► python3 python/analisis_buscador.py
        │ system()                                       lee el log JSONL y guarda el gráfico PNG
        ▼                                                en PATH_GRAFICOS_BUSCADOR
 BUSCADOR (bin/buscador)
   proceso 1: interfaz y tiempo total ──escribe──► log de consultas (PATH_LOG_BUSCADOR, JSONL)
        │   pipe() + fork() + dup2() + execv()
        │   consulta JSON ──►   ◄── respuesta JSON
        ▼
 CACHE (bin/cache)
   proceso 2: CACHE_SIZE, HIT/MISS, política de reemplazo
        │   pipe() + fork() + dup2() + execv()
        │   consulta JSON ──►   ◄── respuesta JSON      (solo en CACHE MISS)
        ▼
 MOTOR DE BÚSQUEDA (bin/motor_busqueda)
   proceso 3: TOPK y score ──lee una vez al iniciar──► INDICE_FILE (.idx) + MAPA_LIBROS_FILE
```

**Mecanismo: pipes (tuberías anónimas).** Cada proceso crea a su hijo con `iniciarProceso()` (`src/ipc.cpp`):

1. `pipe()` dos veces: un pipe solo transmite en una dirección, así que se usa uno para las consultas (padre → hijo) y otro para las respuestas (hijo → padre).
2. `fork()` crea el proceso hijo.
3. En el hijo, `dup2()` conecta su entrada estándar al pipe de consultas y su salida estándar al pipe de respuestas. Así, la CACHE y el MOTOR se comunican solo con `std::cin` y `std::cout`, y cada uno se puede probar por separado (por ejemplo `echo '{"query":"hola"}' | ./bin/motor_busqueda`).
4. `execv()` reemplaza el programa del hijo por el programa de la ruta del `.env` (el PID no cambia).
5. El padre cierra los extremos que usa el hijo; si no lo hiciera, el hijo nunca recibiría fin de archivo (EOF) y el término controlado no funcionaría.

Se eligieron pipes porque la comunicación es siempre entre un proceso padre y su hijo, en forma de pregunta y respuesta: el padre escribe una consulta y queda bloqueado en `read()` hasta que llega la respuesta. Cada mensaje es **una línea con un objeto JSON**; el salto de línea marca dónde termina cada mensaje. Los mensajes para el usuario (errores, avisos) se escriben en `std::cerr`, porque en la CACHE y el MOTOR `std::cout` es el pipe.

**Inicio:** el MOTOR carga el índice y envía `{"estado":"LISTO","pid":...}`; recién entonces la CACHE avisa al BUSCADOR con `{"estado":"LISTO","pid_cache":...,"pid_motor":...}`. Si el MOTOR o la CACHE fallan al iniciar (por ejemplo, `TOPK` o `CACHE_SIZE` inválidos), terminan con un mensaje de error, el proceso padre lee EOF en vez de `LISTO` y el BUSCADOR informa que no pudieron iniciar.

**Mensajes:**

| De → a | Mensaje (una línea) |
|---|---|
| BUSCADOR → CACHE | `{"query":"anillo rojo"}` |
| CACHE → MOTOR (solo en MISS) | `{"query":"anillo rojo"}` |
| MOTOR → CACHE | `{"query":"anillo rojo","tiempo_motor_ms":24.5,"topk":3,"respuesta":[...]}` |
| CACHE → BUSCADOR | `{"query":"anillo rojo","origen_respuesta":"MOTOR_BUSQUEDA","tiempo_cache_ms":0.35,"tiempo_motor_ms":24.5,"topk":3,"respuesta":[...]}` |

El BUSCADOR agrega `tiempo_total_ms` (medido por él) y muestra el mensaje completo. Las funciones para crear y leer los mensajes están en `src/json_simple.cpp`.

**Protección del protocolo:** si un proceso hijo escribe por error en su salida algo que no es JSON (por ejemplo, un mensaje de depuración), el proceso padre lo muestra como `AVISO` y lo ignora; así cada respuesta sigue correspondiendo a su consulta. Además, el BUSCADOR avisa si una respuesta trae un `query` distinto al consultado.

### 3.3 Interfaz del buscador
El buscador muestra su PID y el de los otros dos procesos, permite hacer varias consultas de una o más palabras y muestra el mensaje JSON completo de cada respuesta:

```
========================================
            BUSCADOR SistOpe
========================================
PID: 15234
Iniciando CACHE y MOTOR DE BÚSQUEDA (carga del índice)...
Procesos: BUSCADOR (PID 15234) -> CACHE (PID 15235) -> MOTOR DE BÚSQUEDA (PID 15236)
Escriba una o más palabras. Para terminar escriba 'salir' (o presione Ctrl+D o Ctrl+C).
----------------------------------------

Ingrese consulta: anillo rojo
{ ...mensaje JSON de respuesta (sección 3.6)... }

Ingrese nueva consulta:
```

Antes de enviarla, la consulta se **normaliza con las mismas reglas del índice invertido**: minúsculas (también `Á→á`, `Ñ→ñ`), solo letras y números, palabras separadas por un espacio y sin repetir. Por ejemplo, `Anillo, ROJO... anillo!` se envía como `anillo rojo`. Así la misma búsqueda escrita de distintas formas usa la misma entrada de la caché. Si después de normalizar no queda ninguna palabra, se avisa y se pide otra consulta.

El tiempo total (`tiempo_total_ms`) se mide en el BUSCADOR con un reloj monotónico (`std::chrono::steady_clock`), desde que envía la consulta hasta que recibe la respuesta completa.

### 3.4 Memoria caché y política de reemplazo
**(PARTE 2: completar)** Explicar el funcionamiento de CACHE HIT y CACHE MISS, la validación de `CACHE_SIZE`, qué se guarda de cada consulta, cómo se mide `tiempo_cache_ms` y la política de reemplazo elegida (FIFO, LRU o LFU), con un ejemplo como el de la tabla del punto 1.7 del enunciado.

### 3.5 Motor de búsqueda: score, TOPK y nombres
**(PARTE 3: completar)** Explicar cómo se carga el índice en memoria, cómo se calcula el score (suma de apariciones de las palabras de la consulta en cada libro), cómo se ordena y se desempata, cómo se aplica `TOPK` y cómo se obtiene el nombre real de cada libro desde el mapa.

### 3.6 Mensaje JSON de respuesta
Los tiempos están en milisegundos y admiten decimales.

| Campo | Tipo | Quién lo calcula | Descripción |
|---|---|---|---|
| `query` | texto | BUSCADOR | Consulta normalizada |
| `origen_respuesta` | texto | CACHE | `CACHE` (HIT) o `MOTOR_BUSQUEDA` (MISS) |
| `tiempo_cache_ms` | número | CACHE | Búsqueda local en la caché, sin la espera del motor |
| `tiempo_motor_ms` | número | MOTOR | Procesamiento en el motor (0 si respondió la caché) |
| `tiempo_total_ms` | número | BUSCADOR | Tiempo total percibido por el buscador |
| `topk` | entero | MOTOR | Máximo de resultados (`TOPK`) |
| `respuesta` | arreglo | MOTOR | Libros ordenados por score (`[]` si no hay resultados) |
| `respuesta[].libro` | texto | MOTOR | Nombre real del libro |
| `respuesta[].score` | número | MOTOR | Puntaje |

**(PARTE 3: completar)** Reemplazar este ejemplo por una respuesta real del sistema:

```json
{
  "query": "anillo rojo",
  "origen_respuesta": "MOTOR_BUSQUEDA",
  "tiempo_cache_ms": 0.35,
  "tiempo_motor_ms": 24.5,
  "tiempo_total_ms": 25.1,
  "topk": 3,
  "respuesta": [
    { "libro": "El señor de los anillos", "score": 20 },
    { "libro": "El hobbit", "score": 12 },
    { "libro": "El libro rojo", "score": 9 }
  ]
}
```

### 3.7 Log de consultas
Cada consulta respondida se agrega al archivo `PATH_LOG_BUSCADOR` en formato **JSONL** (un objeto JSON por línea). El archivo se abre en modo "agregar al final", así se conservan las consultas de ejecuciones anteriores, y cada registro se escribe de inmediato (`flush`) para que no se pierda si el programa se interrumpe.

```json
{"fecha_hora":"2026-12-14 16:30:05.123","pid":15234,"query":"anillo rojo","origen_respuesta":"MOTOR_BUSQUEDA","tiempo_cache_ms":0.35,"tiempo_motor_ms":24.5,"tiempo_total_ms":25.1,"cantidad_resultados":3}
{"fecha_hora":"2026-12-14 16:30:09.871","pid":15234,"query":"anillo rojo","origen_respuesta":"CACHE","tiempo_cache_ms":0.28,"tiempo_motor_ms":0,"tiempo_total_ms":0.45,"cantidad_resultados":3}
```

Campos: fecha y hora local con milisegundos, PID del BUSCADOR, consulta, origen de la respuesta, tiempos de caché, motor y total (ms) y cantidad de resultados. *(Ejemplo con los valores del enunciado: para las evidencias finales, punto 4.9, reemplazarlo por líneas reales del log.)*

### 3.8 Análisis de rendimiento de la caché
Al cerrar el buscador, el menú ejecuta automáticamente:

```bash
python3 python/analisis_buscador.py data/log_buscador.jsonl resultados/graficos_buscador
```

**(PARTE 2: completar)** Explicar el gráfico generado a partir del log (qué compara, cómo se generaron las consultas nuevas y repetidas), incluir la imagen y su interpretación.

### 3.9 Finalización controlada
El buscador termina al escribir `salir`, al presionar Ctrl+D (fin de la entrada) o Ctrl+C:

1. El BUSCADOR cierra el log y luego sus dos pipes con la CACHE (`terminarProceso()` en `src/ipc.cpp`).
2. La CACHE lee EOF en su entrada estándar, sale de su ciclo de consultas y cierra sus dos pipes con el MOTOR.
3. El MOTOR lee EOF, sale de su ciclo y termina (la memoria del índice se libera al salir).
4. La CACHE espera al MOTOR con `waitpid()` y termina; el BUSCADOR espera a la CACHE con `waitpid()`, así no quedan procesos zombie. Cada proceso informa su término por pantalla.
5. Si un proceso no termina en unos segundos, se le envía `SIGTERM` (y si tampoco, `SIGKILL`).

**Ctrl+C:** la terminal envía `SIGINT` a los tres procesos. El BUSCADOR lo maneja con `sigaction()`: solo marca una bandera y termina en el orden anterior. La CACHE y el MOTOR ignoran `SIGINT` (se configura en el hijo antes de `execv()`), para que sea el BUSCADOR quien coordine el cierre.

**Errores durante la ejecución:** si la CACHE o el MOTOR terminan de forma inesperada, el proceso que se comunicaba con él lo detecta (EOF o pipe roto; `SIGPIPE` se ignora para poder informarlo), muestra el error y cierra lo que queda en orden.

---
## 7. Estructuras de datos (`models.h`)
```cpp
struct User {
    int id;
    std::string name;
    std::string username;
    std::string password;
    std::string profile;
};

struct Perfil {
    std::string name;              // Nombre del perfil (siempre en mayúsculas)
    std::vector<int> perm;         // Opciones de menú habilitadas
    std::vector<int> users_id;     // IDs de los usuarios que tienen este perfil

};

```

Ambos conjuntos se mantienen en memoria como **arreglos dinámicos de structs** (`User*` y `Perfil*`) con crecimiento por duplicación de capacidad, acompañados de:
- `std::map<int,int> id_table` - mapea *ID de usuario* → *posición en el arreglo*.
- `std::map<std::string,int> name_table` - mapea *nombre de perfil* → *posición en el arreglo*.
---
## 8. Análisis de rendimiento del índice invertido (Entrega 4, Parte A)

### 8.1 Ejecución automática y configuración
Al seleccionar la opción **11) Analisis de rendimiento del indice invertido**, el menú invoca el coordinador externo definido en `COORDINADOR_RENDIMIENTO_PROGRAM` (`./bin/coordinador_rendimiento`)[cite: 7, 13].

El coordinador recorre el arreglo `CANT_THREADS[] = {1, 2, 4, 8, 16}`, actualiza temporalmente `N_THREADS` en `.env` (restaurando el valor original al finalizar), ejecuta `./bin/indice_invertido` sobre el mismo conjunto de libros (`LIBROS_DIR`) y espera a que cada proceso termine antes de iniciar el siguiente[cite: 7, 13].

### 8.2 Medición de tiempos y log CSV
Cada ejecución se mide con un reloj monotónico (`std::chrono::steady_clock`) desde antes de lanzar el proceso hasta su término, registrando el tiempo total en segundos (`T = término - inicio`)[cite: 7, 13].

Los resultados se guardan en el archivo definido por `PATH_LOG_RENDIMIENTO` (`data/log_rendimiento_indice.csv`) con las columnas:
`ID,Inicio,Termino,Threads,Libros,Tiempo_s`[cite: 7, 13].

### 8.3 Indicadores y gráficos PNG en Python
Al terminar las corridas, el coordinador invoca automáticamente `PATH_ANALISIS_RENDIMIENTO` (`python/analisis_rendimiento_indice.py`), pasando la ruta del log y la carpeta de salida `PATH_GRAFICOS_RENDIMIENTO` (`resultados/graficos_rendimiento`)[cite: 7, 13, 14, 15]. El script genera archivos PNG sin abrir ventanas emergentes:
- **Tiempo de procesamiento vs. Threads:** muestra el tiempo total medido para cada cantidad de threads[cite: 7, 14].
- **Productividad (`libros / tiempo`):** cantidad de libros procesados por segundo según `N_THREADS`[cite: 7, 14].
- **Speedup (`T1 / Tp`):** factor de aceleración relativo respecto a la ejecución con `1` thread, comparado con la referencia ideal[cite: 7, 14, 15].

Al finalizar, el coordinador informa en consola el número de ejecuciones completadas, la cantidad de libros, las configuraciones probadas y las rutas del log y los gráficos[cite: 7, 15].

---

## 9. Estadísticas del juego multiplayer (Entrega 4, Parte B)

Al seleccionar la opción **10) Estadisticas del juego multiplayer**, el sistema invoca automáticamente el script definido en `ESTADISTICAS_JUEGO_SCRIPT` (`python/estadisticas_juego.py`) sobre el log de partidas del juego[cite: 7].

El script valida los registros, identifica partidas, participantes, equipos, acciones, resultados y marcas de tiempo (informando si faltan datos), calcula al menos cinco estadísticas representativas en una sola ejecución y guarda las imágenes PNG en la carpeta configurada en el `.env` sin mostrarlas por pantalla[cite: 7]. Al terminar, informa el archivo procesado, los resúmenes de partidas/jugadores/equipos/eventos y la ubicación de los gráficos generados[cite: 7].

---

## 10. Arquitectura general, instalación y evidencias

### 10.1 Arquitectura del sistema
El sistema integra ejecutables en C++ (menú principal, módulos de administración, cálculo, conteo, índice invertido, coordinador de rendimiento y buscador con caché/motor) con scripts en Python para observabilidad y generación de gráficos, apoyados en archivos de configuración (`.env`), persistencia en texto plano/CSV/JSONL y carpetas de gráficos PNG[cite: 7, 13].

### 10.2 Instalación y ejecución
- **Compilación:** `make` (genera los binarios en `bin/` y objetos en `out/`; `make clean` limpia ambos directorios).
- **Dependencias Python:** Python 3 con `matplotlib` (y bibliotecas auxiliares de análisis si se emplean).
- **Ejecución:** configurar `.env` desde la raíz del proyecto y lanzar `./bin/main -u <usuario> -p <password> -f <archivo>`.

### 10.3 Evidencias y puntos pendientes antes de la entrega
- Completar en la sección 6.3 los apartados marcados como `(PARTE 2: completar)` y `(PARTE 3: completar)` una vez cerrados esos módulos del buscador.
- Reemplazar los ejemplos ilustrativos de JSON y logs por salidas reales de ejecución y adjuntar/referenciar las capturas o gráficos PNG generados a partir de datos reales.

---

## 11. Estructura del repositorio
```
parasigma/
├── src
├── include
├── programs/
│   ├── conteo/
│   │   ├── src
│   │   ├── include
│   │   └── rules.mk
|   ├── game/
│   │   └── ...
|   ├── indice_invertido/
│   │   └── ...
|   ├── buscador/          (Entrega 4: proceso 1, PARTE 1)
│   │   └── ...
|   ├── cache/             (Entrega 4: proceso 2, PARTE 2, ver PARTE2.md)
│   │   └── ...
|   ├── motor_busqueda/    (Entrega 4: proceso 3, PARTE 3, ver PARTE3.md)
│   │   └── ...
│   ├── function/
│   │   └── ...
│   ├── matrix_multiplier/
│   │   └── ...
│   ├── palindromo/
│   │   └── ...
│   └── user_manager/
│       └── ...
├── out/
│   ├── conteo
│   ├── function
│   ├── matrix_multiplier
│   ├── palindromo
│   └── user_manager
├── python/                (programas Python de análisis)
├── data/
│   ├── ejemplo_buscador/  (índice y mapa del ejemplo del enunciado, para pruebas)
│   ├── PERFILES.txt
│   ├── USUARIOS.txt
│   └── ...
├── .env
├── Makefile
└── README.md
```
