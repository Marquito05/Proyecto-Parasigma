#!/usr/bin/env python3
"""
Análisis de rendimiento de la caché (Entrega 4, problema 1, punto 1.17) - PARTE 2

El menú principal (C++) lo ejecuta automáticamente al cerrar el Buscador SistOpe:
    python3 python/analisis_buscador.py <log_buscador.jsonl> <carpeta_graficos>

Cada línea del log es un objeto JSON (JSONL) escrito por el BUSCADOR, por ejemplo:
    {"fecha_hora":"2026-12-14 16:30:05.123","pid":15234,"query":"anillo rojo",
     "origen_respuesta":"CACHE","tiempo_cache_ms":0.28,"tiempo_motor_ms":0,
     "tiempo_total_ms":0.45,"cantidad_resultados":3}
"""
import json
import os
import sys

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt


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


def generar_grafico(registros, carpeta):
    """Genera un gráfico comparando tiempos reales entre MOTOR_BUSQUEDA (MISS) y CACHE (HIT)."""
    por_consulta = {}
    orden_consultas = []
    total_hits = 0

    for reg in registros:
        query = str(reg.get("query", "")).strip()
        origen = str(reg.get("origen_respuesta", "")).strip()
        try:
            tiempo_total = float(reg.get("tiempo_total_ms", 0.0))
        except (TypeError, ValueError):
            continue

        if not query:
            continue

        if query not in por_consulta:
            por_consulta[query] = {"MOTOR_BUSQUEDA": [], "CACHE": []}
            orden_consultas.append(query)

        if origen == "CACHE":
            por_consulta[query]["CACHE"].append(tiempo_total)
            total_hits += 1
        elif origen == "MOTOR_BUSQUEDA":
            por_consulta[query]["MOTOR_BUSQUEDA"].append(tiempo_total)

    if not orden_consultas:
        print("Aviso: el log no contiene consultas válidas para graficar.")
        return None

    if total_hits == 0:
        print("Aviso: no se encontraron respuestas desde CACHE (HIT) en el log; se graficarán los tiempos registrados.")

    etiquetas = []
    tiempos_motor = []
    tiempos_cache = []

    for q in orden_consultas:
        etiqueta = q if len(q) <= 18 else q[:15] + "..."
        etiquetas.append(etiqueta)
        vals_motor = por_consulta[q]["MOTOR_BUSQUEDA"]
        vals_cache = por_consulta[q]["CACHE"]
        tiempos_motor.append(sum(vals_motor) / len(vals_motor) if vals_motor else 0.0)
        tiempos_cache.append(sum(vals_cache) / len(vals_cache) if vals_cache else 0.0)

    os.makedirs(carpeta, exist_ok=True)
    ruta_salida = os.path.join(carpeta, "rendimiento_buscador.png")

    x = list(range(len(etiquetas)))
    ancho = 0.36

    fig, ax = plt.subplots(figsize=(max(8, len(etiquetas) * 1.4), 5))
    barras_motor = ax.bar([i - ancho / 2 for i in x], tiempos_motor, width=ancho, label="Motor (MISS)", color="#1f77b4")
    barras_cache = ax.bar([i + ancho / 2 for i in x], tiempos_cache, width=ancho, label="Caché (HIT)", color="#ff7f0e")

    for barra in barras_motor:
        h = barra.get_height()
        if h > 0:
            ax.annotate(f"{h:.2f}", (barra.get_x() + barra.get_width() / 2, h),
                        textcoords="offset points", xytext=(0, 4), ha="center", fontsize=8)

    for barra in barras_cache:
        h = barra.get_height()
        if h > 0:
            ax.annotate(f"{h:.2f}", (barra.get_x() + barra.get_width() / 2, h),
                        textcoords="offset points", xytext=(0, 4), ha="center", fontsize=8)

    ax.set_title("Rendimiento del buscador: Motor vs Caché")
    ax.set_xlabel("Consulta")
    ax.set_ylabel("Tiempo total (ms)")
    ax.set_xticks(x)
    ax.set_xticklabels(etiquetas, rotation=20, ha="right")
    ax.legend()
    ax.grid(True, axis="y", linestyle="--", alpha=0.4)

    plt.tight_layout()
    plt.savefig(ruta_salida, dpi=150)
    plt.close(fig)
    return ruta_salida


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

    if not registros:
        print("Aviso: el log está vacío, no se generó gráfico.")
        return 0

    ruta_png = generar_grafico(registros, carpeta)
    if ruta_png:
        print(f"Gráfico de rendimiento guardado en: {ruta_png}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
