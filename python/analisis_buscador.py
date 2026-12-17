import json
import os

import matplotlib

matplotlib.use("Agg")  # solo guarda los archivos, no abre ventanas
import matplotlib.pyplot as plt


def leer_env(clave):
    if not os.path.exists(".env"):
        return None
    with open(".env") as archivo:
        for linea in archivo:
            if linea.startswith(clave + "="):
                valor = linea.strip().split("=", 1)[1]
                return valor if valor != "" else None
    return None


def grafico_rendimiento(etiquetas, motor, cache, titulo, ylabel, ruta):
    x = list(range(len(etiquetas)))
    ancho = 0.35

    plt.figure(figsize=(8, 3.8))
    plt.bar([i - ancho / 2 for i in x], motor, width=ancho, label="Motor")
    plt.bar([i + ancho / 2 for i in x], cache, width=ancho, label="Caché")

    plt.title(titulo)
    plt.ylabel(ylabel)
    plt.xticks(x, etiquetas)
    tope = max(motor + cache)
    plt.ylim(0, tope * 1.15 if tope > 0 else 1)
    plt.legend()
    plt.tight_layout()
    plt.savefig(ruta)
    plt.close()
    print("Grafico generado:", ruta)


# Rutas desde el .env
log = leer_env("PATH_LOG_BUSCADOR")
carpeta = leer_env("PATH_GRAFICOS_BUSCADOR") or "."

if log is None:
    print("ERROR! Defina PATH_LOG_BUSCADOR en el .env")
    exit(1)

if not os.path.isdir(carpeta):
    print("ERROR! No existe la carpeta de graficos:", carpeta)
    exit(1)

if os.path.isdir(log):
    log = os.path.join(log, "log_buscador.jsonl")

carpeta_log = os.path.dirname(log)
if carpeta_log != "" and not os.path.isdir(carpeta_log):
    print("ERROR! No existe la carpeta del log:", carpeta_log)
    exit(1)

if not os.path.isfile(log):
    print("ERROR! No existe el archivo de log:", log)
    exit(1)

# Leer el log (JSON Lines) y agrupar por query
# Python 3.7+ mantiene el orden de insercion; si una query vuelve a aparecer,
# la movemos al final para conservar el orden de las mas recientes.
datos = {}
try:
    with open(log) as archivo:
        for linea in archivo:
            linea = linea.strip()
            if not linea:
                continue
            fila = json.loads(linea)
            query = fila["query"]
            origen = fila["origen_respuesta"]
            tiempo = float(fila["tiempo_total_ms"])

            if query not in datos:
                datos[query] = {"MOTOR_BUSQUEDA": [], "CACHE": []}
            else:
                # Re-insertamos al final para que refleje el orden de las ultimas consultas
                datos[query] = datos.pop(query)

            if origen in datos[query]:
                datos[query][origen].append(tiempo)
except (OSError, KeyError, ValueError, json.JSONDecodeError) as error:
    print("ERROR! No se pudo leer el log", log, "-", error)
    exit(1)

if len(datos) == 0:
    print("ERROR! El archivo de log existe pero no contiene consultas.")
    exit(1)

# Tomar solo las ultimas 5 consultas (o todas si hay menos de 5)
ultimas = list(datos.items())[-5:]

# Preparar series para el grafico
etiquetas = []
tiempos_motor = []
tiempos_cache = []

for query, valores in ultimas:
    motor_vals = valores["MOTOR_BUSQUEDA"]
    cache_vals = valores["CACHE"]
    avg_motor = sum(motor_vals) / len(motor_vals) if motor_vals else 0.0
    avg_cache = sum(cache_vals) / len(cache_vals) if cache_vals else 0.0

    etiquetas.append(query)
    tiempos_motor.append(avg_motor)
    tiempos_cache.append(avg_cache)

# Generar grafico
ruta_salida = os.path.join(carpeta, "rendimiento_buscador.png")
grafico_rendimiento(
    etiquetas,
    tiempos_motor,
    tiempos_cache,
    "Rendimiento del buscador",
    "Tiempo total (ms)",
    ruta_salida,
)

print("Consultas graficadas:", len(etiquetas), "| Log:", log, "| Grafico en:", ruta_salida)