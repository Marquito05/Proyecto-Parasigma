import csv
import os
from collections import defaultdict
from datetime import datetime
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

def get_env_or_default(names, default):
    for name in names:
        val = os.environ.get(name)
        if val and val.strip():
            return val.strip()
    return default


def parse_timestamp(ts_str):
    for fmt in ("%Y-%m-%d %H:%M:%S", "%Y-%m-%dT%H:%M:%S"):
        try:
            return datetime.strptime(ts_str.strip(), fmt)
        except ValueError:
            continue
    return None


def cargar_y_validar_log(log_path):
    eventos = []
    errores_formato = 0
    total_lineas = 0

    if not os.path.exists(log_path):
        print(f"[ERROR] No se encontró el archivo de log: {log_path}")
        return eventos, errores_formato, total_lineas

    with open(log_path, "r", encoding="utf-8", errors="replace") as f:
        for idx, raw_line in enumerate(f, start=1):
            line = raw_line.strip()
            if not line:
                continue
            if idx == 1 and line.lower().startswith("id_partida;fecha_hora;"):
                continue

            total_lineas += 1
            partes = line.split(";")
            if len(partes) < 6:
                errores_formato += 1
                continue

            id_partida = partes[0].strip()
            fecha_hora_str = partes[1].strip()
            jugador = partes[2].strip()
            equipo = partes[3].strip()
            accion = partes[4].strip()
            valor = ";".join(partes[5:]).strip()

            dt = parse_timestamp(fecha_hora_str)
            if not id_partida or dt is None or not jugador or not equipo or not accion:
                errores_formato += 1
                continue

            eventos.append({
                "id_partida": id_partida,
                "fecha_hora": dt,
                "jugador": jugador,
                "equipo": equipo,
                "accion": accion,
                "valor": valor,
            })

    return eventos, errores_formato, total_lineas


def diagnosticar_datos(eventos):
    partidas = sorted({e["id_partida"] for e in eventos})
    jugadores = sorted({
        e["jugador"] for e in eventos
        if e["jugador"].lower() not in ("servidor", "sistema", "")
    })
    equipos = sorted({
        e["equipo"] for e in eventos
        if e["equipo"].lower() not in ("sistema", "sinasignar", "")
    })
    acciones = sorted({e["accion"] for e in eventos})

    faltantes = []
    if not partidas:
        faltantes.append("No se identificaron partidas (id_partida).")
    if not jugadores or not equipos:
        faltantes.append("Faltan jugadores o equipos válidos para 'Jugadores por equipo y partida'.")
    if not any(e["accion"] == "GANA" for e in eventos):
        faltantes.append("No hay eventos 'GANA' para 'Partidas ganadas por equipo'.")

    inicios_p = {e["id_partida"] for e in eventos if e["accion"] == "INICIO_PARTIDA"}
    terminos_p = {e["id_partida"] for e in eventos if e["accion"] == "TERMINO_PARTIDA"}
    if not (inicios_p & terminos_p):
        faltantes.append("Faltan pares INICIO_PARTIDA / TERMINO_PARTIDA para 'Duración de partidas'.")

    if not any(e["accion"] == "LANZA_DADO" for e in eventos):
        faltantes.append("No hay eventos 'LANZA_DADO' para 'Resultados de acciones'.")

    if not any(e["accion"] == "INICIO_TURNO_JUGADOR" for e in eventos):
        faltantes.append("No hay eventos 'INICIO_TURNO_JUGADOR' para 'Tiempo de respuesta de jugadores'.")

    return partidas, jugadores, equipos, acciones, faltantes


def main():
    log_path = get_env_or_default(
        ["GAME_LOG_FILE", "PATH_LOG_JUEGO", "LOG_JUEGO_FILE"],
        "game_log.txt",
    )
    out_dir = get_env_or_default(
        ["PATH_GRAFICOS_JUEGO", "RESULTADOS_JUEGO_DIR", "ESTADISTICAS_JUEGO_DIR"],
        os.path.join("resultados", "estadisticas_juego"),
    )
    os.makedirs(out_dir, exist_ok=True)

    eventos, errores_formato, total_lineas = cargar_y_validar_log(log_path)
    partidas, jugadores, equipos, acciones, faltantes = diagnosticar_datos(eventos)

    print("=== RESUMEN DE ESTADÍSTICAS DEL JUEGO MULTIPLAYER ===")
    print(f"Archivo procesado: {log_path}")
    print(f"Líneas de datos leídas: {total_lineas} | Eventos válidos: {len(eventos)} | Líneas inválidas: {errores_formato}")
    print(f"Partidas ({len(partidas)}): {', '.join(partidas) if partidas else 'Ninguna'}")
    print(f"Jugadores ({len(jugadores)}): {', '.join(jugadores) if jugadores else 'Ninguno'}")
    print(f"Equipos ({len(equipos)}): {', '.join(equipos) if equipos else 'Ninguno'}")
    print(f"Eventos/Acciones ({len(acciones)}): {', '.join(acciones) if acciones else 'Ninguna'}")

    if faltantes:
        print("\n[AVISO] Datos faltantes o incompletos detectados:")
        for item in faltantes:
            print(f"  - {item}")
    else:
        print("\nDatos completos detectados para las 5 estadísticas.")

    print(f"Carpeta de resultados: {os.path.abspath(out_dir)}")

def graficar_jugadores_por_equipo(eventos, out_dir):
    # Cuenta jugadores únicos por partida y equipo
    conteo = defaultdict(lambda: defaultdict(set))
    for e in eventos:
        jug = e["jugador"]
        eq = e["equipo"]
        if jug.lower() in ("servidor", "sistema", "") or eq.lower() in ("sistema", "sinasignar", ""):
            continue
        if e["accion"] in ("INCORPORA_EQUIPO", "INICIO_TURNO_JUGADOR", "LANZA_DADO", "AVANZA", "GANA"):
            conteo[e["id_partida"]][eq].add(jug)

    partidas = sorted(conteo.keys())
    equipos = sorted({eq for p in conteo.values() for eq in p.keys()})
    if not partidas or not equipos:
        return None

    x = list(range(len(partidas)))
    ancho = 0.8 / max(len(equipos), 1)

    fig, ax = plt.subplots(figsize=(9, 5))
    for i, eq in enumerate(equipos):
        valores = [len(conteo[p][eq]) for p in partidas]
        pos = [xi + (i - (len(equipos) - 1) / 2) * ancho for xi in x]
        barras = ax.bar(pos, valores, width=ancho, label=eq)
        for b, v in zip(barras, valores):
            if v > 0:
                ax.text(b.get_x() + b.get_width() / 2, v + 0.08, str(v), ha="center", va="bottom", fontsize=8)

    ax.set_title("Jugadores por equipo y partida")
    ax.set_xlabel("Partida")
    ax.set_ylabel("Cantidad de jugadores")
    ax.set_xticks(x)
    ax.set_xticklabels([f"P{p}" for p in partidas])
    ax.legend(title="Equipo")
    ax.grid(axis="y", linestyle="--", alpha=0.4)
    fig.tight_layout()

    ruta = os.path.join(out_dir, "01_jugadores_por_equipo.png")
    fig.savefig(ruta, dpi=150)
    plt.close(fig)
    return ruta


def graficar_partidas_ganadas(eventos, out_dir):
    ganadores_por_partida = {}
    for e in eventos:
        if e["accion"] == "GANA" and e["equipo"].lower() not in ("sistema", "sinasignar", ""):
            ganadores_por_partida[e["id_partida"]] = e["equipo"]

    if not ganadores_por_partida:
        return None

    victorias = defaultdict(int)
    for eq in ganadores_por_partida.values():
        victorias[eq] += 1

    etiquetas = list(victorias.keys())
    cantidades = [victorias[k] for k in etiquetas]

    fig, ax = plt.subplots(figsize=(7, 6))
    ax.pie(
        cantidades,
        labels=[f"{eq} ({c})" for eq, c in zip(etiquetas, cantidades)],
        autopct="%1.1f%%",
        startangle=90,
    )
    ax.set_title("Partidas ganadas por equipo")
    fig.tight_layout()

    ruta = os.path.join(out_dir, "02_partidas_ganadas.png")
    fig.savefig(ruta, dpi=150)
    plt.close(fig)
    return ruta


def graficar_duracion_partidas(eventos, out_dir):
    por_partida = defaultdict(list)
    for e in eventos:
        por_partida[e["id_partida"]].append(e["fecha_hora"])

    partidas = sorted(por_partida.keys())
    duraciones_seg = []
    for p in partidas:
        tiempos = por_partida[p]
        if len(tiempos) >= 2:
            dur = max(0.0, (max(tiempos) - min(tiempos)).total_seconds())
            duraciones_seg.append(dur)

    if len(duraciones_seg) != len(partidas) or not partidas:
        return None

    promedio = sum(duraciones_seg) / len(duraciones_seg)
    etiquetas = [f"P{p}" for p in partidas]

    fig, ax = plt.subplots(figsize=(9, 5))
    ax.plot(etiquetas, duraciones_seg, marker="o", label="Duración partida (s)")
    ax.axhline(promedio, linestyle="--", label=f"Promedio ({promedio:.1f} s)")
    for x_i, val in enumerate(duraciones_seg):
        ax.text(x_i, val, f"{val:.0f}s", ha="center", va="bottom", fontsize=8)

    ax.set_title("Duración de partidas")
    ax.set_xlabel("Partida")
    ax.set_ylabel("Duración (segundos)")
    ax.legend()
    ax.grid(True, linestyle="--", alpha=0.4)
    fig.tight_layout()

    ruta = os.path.join(out_dir, "03_duracion_partidas.png")
    fig.savefig(ruta, dpi=150)
    plt.close(fig)
    return ruta


def graficar_resultados_dado(eventos, out_dir):
    frecuencias = defaultdict(int)
    for e in eventos:
        if e["accion"] == "LANZA_DADO":
            try:
                cara = int(float(e["valor"]))
                frecuencias[cara] += 1
            except ValueError:
                continue

    if not frecuencias:
        return None

    caras = sorted(frecuencias.keys())
    conteos = [frecuencias[c] for c in caras]

    fig, ax = plt.subplots(figsize=(8, 5))
    barras = ax.bar([str(c) for c in caras], conteos)
    for b, v in zip(barras, conteos):
        ax.text(b.get_x() + b.get_width() / 2, v + 0.1, str(v), ha="center", va="bottom", fontsize=8)

    ax.set_title("Frecuencia de resultados del dado (LANZA_DADO)")
    ax.set_xlabel("Resultado / Cara del dado")
    ax.set_ylabel("Frecuencia")
    ax.grid(axis="y", linestyle="--", alpha=0.4)
    fig.tight_layout()

    ruta = os.path.join(out_dir, "04_resultados_dado.png")
    fig.savefig(ruta, dpi=150)
    plt.close(fig)
    return ruta


def graficar_tiempo_respuesta(eventos, out_dir):
    eventos_ord = sorted(eventos, key=lambda x: (x["id_partida"], x["fecha_hora"]))
    pendiente_inicio = {}
    tiempos_por_jugador = defaultdict(list)

    for e in eventos_ord:
        clave = (e["id_partida"], e["jugador"])
        if e["jugador"].lower() in ("servidor", "sistema", ""):
            continue
        if e["accion"] == "INICIO_TURNO_JUGADOR":
            pendiente_inicio[clave] = e["fecha_hora"]
        elif e["accion"] in ("LANZA_DADO", "AVANZA") and clave in pendiente_inicio:
            delta = (e["fecha_hora"] - pendiente_inicio.pop(clave)).total_seconds()
            if delta >= 0:
                tiempos_por_jugador[e["jugador"]].append(delta)

    jugadores = [j for j in sorted(tiempos_por_jugador.keys()) if tiempos_por_jugador[j]]
    if not jugadores:
        return None

    datos = [tiempos_por_jugador[j] for j in jugadores]

    fig, ax = plt.subplots(figsize=(9, 5))
    ax.boxplot(datos, tick_labels=jugadores, showmeans=True)
    ax.set_title("Tiempo de respuesta por jugador")
    ax.set_xlabel("Jugador")
    ax.set_ylabel("Tiempo de respuesta (segundos)")
    ax.grid(axis="y", linestyle="--", alpha=0.4)
    fig.tight_layout()

    ruta = os.path.join(out_dir, "05_tiempo_respuesta.png")
    fig.savefig(ruta, dpi=150)
    plt.close(fig)
    return ruta


def main():
    log_path = get_env_or_default(
        ["GAME_LOG_FILE", "PATH_LOG_JUEGO", "LOG_JUEGO_FILE"],
        "game_log.txt",
    )
    out_dir = get_env_or_default(
        ["PATH_GRAFICOS_JUEGO", "RESULTADOS_JUEGO_DIR", "ESTADISTICAS_JUEGO_DIR"],
        os.path.join("resultados", "estadisticas_juego"),
    )
    os.makedirs(out_dir, exist_ok=True)

    eventos, errores_formato, total_lineas = cargar_y_validar_log(log_path)
    partidas, jugadores, equipos, acciones, faltantes = diagnosticar_datos(eventos)

    generados = []
    if eventos:
        funciones = [
            graficar_jugadores_por_equipo,
            graficar_partidas_ganadas,
            graficar_duracion_partidas,
            graficar_resultados_dado,
            graficar_tiempo_respuesta,
        ]
        for fn in funciones:
            ruta = fn(eventos, out_dir)
            if ruta:
                generados.append(ruta)

    print("RESUMEN DE ESTADÍSTICAS DEL JUEGO MULTIPLAYER")
    print(f"Archivo procesado: {log_path}")
    print(f"Líneas leídas: {total_lineas} | Eventos válidos: {len(eventos)} | Líneas inválidas: {errores_formato}")
    print(f"Partidas ({len(partidas)}): {', '.join(partidas) if partidas else 'Ninguna'}")
    print(f"Jugadores ({len(jugadores)}): {', '.join(jugadores) if jugadores else 'Ninguno'}")
    print(f"Equipos ({len(equipos)}): {', '.join(equipos) if equipos else 'Ninguno'}")
    print(f"Eventos/Acciones ({len(acciones)}): {', '.join(acciones) if acciones else 'Ninguna'}")
    print(f"Gráficos generados ({len(generados)}/5): {', '.join(os.path.basename(r) for r in generados) if generados else 'Ninguno'}")

    if faltantes:
        print("\n[AVISO] Datos faltantes o incompletos detectados:")
        for item in faltantes:
            print(f"  - {item}")
    print(f"Carpeta de resultados: {os.path.abspath(out_dir)}")
    
if __name__ == "__main__":
    main()