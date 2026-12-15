#!/usr/bin/env python3
"""
Análisis de rendimiento de la caché (Entrega 4, problema 1, punto 1.17) - PARTE 2

El menú principal (C++) lo ejecuta automáticamente al cerrar el Buscador SistOpe:
    python3 python/analisis_buscador.py <log_buscador.jsonl> <carpeta_graficos>

Cada línea del log es un objeto JSON (JSONL) escrito por el BUSCADOR, por ejemplo:
    {"fecha_hora":"2026-12-14 16:30:05.123","pid":15234,"query":"anillo rojo",
     "origen_respuesta":"CACHE","tiempo_cache_ms":0.28,"tiempo_motor_ms":0,
     "tiempo_total_ms":0.45,"cantidad_resultados":3}

VERSIÓN PROVISORIA: la lectura del log ya está lista. La PARTE 2 debe generar el gráfico de
comparación de tiempos (CACHE vs MOTOR_BUSQUEDA) y guardarlo como PNG en la carpeta indicada
(ver programs/cache/PARTE2.md).
"""
import json
import os
import sys


def leer_log(ruta_log):
    """Retorna la lista de registros (diccionarios) del log. Omite las líneas que no son JSON."""
    registros = []
    with open(ruta_log, encoding="utf-8") as archivo:
        for numero, linea in enumerate(archivo, start=1):
            linea = linea.strip()
            if not linea:
                continue
            try:
                registros.append(json.loads(linea))
            except json.JSONDecodeError:
                print(f"Aviso: la línea {numero} del log no es JSON válido y se omite")
    return registros


def main():
    if len(sys.argv) != 3:
        print("Uso: python3 analisis_buscador.py <log_buscador.jsonl> <carpeta_graficos>")
        return 1
    ruta_log, carpeta = sys.argv[1], sys.argv[2]

    if not os.path.isfile(ruta_log):
        print(f"ERROR! No existe el log de consultas '{ruta_log}' (PATH_LOG_BUSCADOR)")
        return 1

    registros = leer_log(ruta_log)
    print(f"Registros leídos del log: {len(registros)}")

    # PARTE 2: con 'registros', generar el gráfico de comparación de tiempos reales (CACHE vs
    # MOTOR_BUSQUEDA) usando matplotlib, crear la carpeta con os.makedirs(carpeta, exist_ok=True)
    # y guardar la imagen PNG ahí (sin mostrarla por pantalla).
    print("PARTE 2 pendiente: todavía no se genera el gráfico.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
