# Lee el log CSV del coordinador (ID,Inicio,Termino,Threads,Libros,Tiempo_s) y genera 3 graficos PNG.
# Variables del .env (ejecutar desde la raiz del proyecto):
#   PATH_LOG_INDICE        carpeta del log (contiene log_ejecuciones.csv) o el .csv mismo
#   PATH_GRAFICOS_INDICE   carpeta donde se guardan los PNG
# Las carpetas deben existir: si no, el programa termina con error.
import csv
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
                return linea.strip().split("=", 1)[1]
    return None


def grafico(x, y, titulo, ylabel, ruta, ideal=False):
    plt.figure()
    plt.plot(x, y, marker="o", label="Medido")
    if ideal:
        plt.plot(x, x, "--", color="gray", label="Ideal (speedup = threads)")
    for i in range(len(x)):
        plt.text(x[i], y[i], str(round(y[i], 2)), ha="center", va="bottom")
    plt.title(titulo)
    plt.xlabel("Cantidad de threads")
    plt.ylabel(ylabel)
    plt.xticks(x)
    tope = max(y)
    if ideal:
        tope = max(tope, max(x))
    plt.ylim(0, tope * 1.15)
    plt.grid(True)
    plt.legend()
    plt.savefig(ruta)
    plt.close()
    print("Grafico generado:", ruta)


# Rutas desde el .env
log = leer_env("PATH_LOG_INDICE")
carpeta = leer_env("PATH_GRAFICOS_INDICE")

if carpeta is None:
    print("ERROR! Defina PATH_GRAFICOS_INDICE en el .env")
    exit(1)

if log is None:
    print("ERROR! Defina PATH_LOG_INDICE en el .env")
    exit(1)
if not log.endswith(".csv"):  # si es una carpeta, el log esta dentro
    log = os.path.join(log, "log_ejecuciones.csv")

# Las carpetas deben existir
if not os.path.isdir(carpeta):
    print("ERROR! No existe la carpeta de graficos:", carpeta)
    exit(1)

carpeta_log = os.path.dirname(log)
if carpeta_log != "" and not os.path.isdir(carpeta_log):
    print("ERROR! No existe la carpeta del log:", carpeta_log)
    exit(1)

# Leer el log
threads = []
libros = []
tiempos = []
try:
    with open(log) as archivo:
        for fila in csv.DictReader(archivo):
            threads.append(int(fila["Threads"]))
            libros.append(int(fila["Libros"]))
            tiempos.append(float(fila["Tiempo_s"]))
except (OSError, KeyError, ValueError) as error:
    print("ERROR! No se pudo leer el log", log, "-", error)
    exit(1)

if len(threads) == 0:
    print("AVISO: el log no tiene ejecuciones.")
    exit(0)

sufijo = " (" + str(libros[0]) + " libros)"  # se agrega a cada titulo

# 1. Tiempo total vs threads
grafico(threads, tiempos, "Tiempo total vs cantidad de threads" + sufijo, "Tiempo total (s)",
        os.path.join(carpeta, "tiempo_vs_threads.png"))

# 2. Productividad = libros / tiempo
productividad = []
for i in range(len(threads)):
    productividad.append(libros[i] / tiempos[i])
grafico(threads, productividad, "Productividad vs cantidad de threads" + sufijo, "Productividad (libros/s)",
        os.path.join(carpeta, "productividad_vs_threads.png"))

# 3. Speedup = T1 / Tp (necesita la ejecucion con 1 thread, que es la primera)
if threads[0] == 1:
    speedup = []
    for t in tiempos:
        speedup.append(tiempos[0] / t)
    grafico(threads, speedup, "Speedup vs cantidad de threads" + sufijo, "Speedup (T1 / Tp)",
            os.path.join(carpeta, "speedup_vs_threads.png"), ideal=True)
else:
    print("AVISO: no hay ejecucion con 1 thread, no se genera el grafico de speedup.")

print("Ejecuciones:", len(threads), "| Libros:", libros[0], "| Log:", log, "| Graficos en:", carpeta)