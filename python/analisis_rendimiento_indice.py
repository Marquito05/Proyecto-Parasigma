import csv
import os
import sys
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt


def main():
    log_path = sys.argv[1] if len(sys.argv) > 1 else os.environ.get("PATH_LOG_RENDIMIENTO", "data/log_rendimiento_indice.csv")
    out_dir = sys.argv[2] if len(sys.argv) > 2 else os.environ.get("PATH_GRAFICOS_RENDIMIENTO", "resultados/graficos_rendimiento")

    os.makedirs(out_dir, exist_ok=True)

    registros = []
    with open(log_path, mode="r", encoding="utf-8", newline="") as f:
        reader = csv.DictReader(f)
        for row in reader:
            threads = int(row["Threads"])
            libros = int(row["Libros"])
            tiempo = float(row["Tiempo_s"])
            registros.append({
                "id": int(row["ID"]),
                "threads": threads,
                "libros": libros,
                "tiempo": tiempo,
            })

    if not registros:
        print("[Análisis] Sin registros en el log para graficar.")
        return

    registros.sort(key=lambda r: r["threads"])

    threads_vals = [r["threads"] for r in registros]
    tiempos_vals = [r["tiempo"] for r in registros]
    productividad_vals = [(r["libros"] / r["tiempo"]) if r["tiempo"] > 0 else 0.0 for r in registros]

    t1 = tiempos_vals[0] if tiempos_vals[0] > 0 else None
    speedup_vals = [(t1 / t) if (t1 is not None and t > 0) else 0.0 for t in tiempos_vals]

    # 2.A.8 - Grafico obligatorio: Tiempo total vs. cantidad de threads
    plt.figure(figsize=(8, 5))
    plt.plot(threads_vals, tiempos_vals, marker="o")
    for x, y in zip(threads_vals, tiempos_vals):
        plt.annotate(f"{y:.3f}s", (x, y), textcoords="offset points", xytext=(0, 8), ha="center")
    plt.title("Tiempo de procesamiento vs. Cantidad de threads")
    plt.xlabel("Threads")
    plt.ylabel("Tiempo total (s)")
    plt.xticks(threads_vals)
    plt.grid(True, linestyle="--", alpha=0.4)
    plt.tight_layout()
    plt.savefig(os.path.join(out_dir, "tiempo_vs_threads.png"), dpi=150)
    plt.close()

    # 2.A.9 - Indicadores complementarios: Productividad y Speedup
    plt.figure(figsize=(8, 5))
    plt.bar([str(t) for t in threads_vals], productividad_vals)
    for idx, y in enumerate(productividad_vals):
        plt.annotate(f"{y:.2f}", (idx, y), textcoords="offset points", xytext=(0, 6), ha="center")
    plt.title("Productividad por cantidad de threads")
    plt.xlabel("Threads")
    plt.ylabel("Productividad (libros/s)")
    plt.grid(True, axis="y", linestyle="--", alpha=0.4)
    plt.tight_layout()
    plt.savefig(os.path.join(out_dir, "productividad_vs_threads.png"), dpi=150)
    plt.close()

    plt.figure(figsize=(8, 5))
    plt.plot(threads_vals, threads_vals, linestyle="--", label="Ideal")
    plt.plot(threads_vals, speedup_vals, marker="o", label="Obtenido")
    for x, y in zip(threads_vals, speedup_vals):
        plt.annotate(f"{y:.2f}x", (x, y), textcoords="offset points", xytext=(0, 8), ha="center")
    plt.title("Factor de aceleración (Speedup)")
    plt.xlabel("Threads")
    plt.ylabel("Speedup (T1 / Tp)")
    plt.xticks(threads_vals)
    plt.legend()
    plt.grid(True, linestyle="--", alpha=0.4)
    plt.tight_layout()
    plt.savefig(os.path.join(out_dir, "speedup_vs_threads.png"), dpi=150)
    plt.close()

    print(f"[Análisis] Gráficos guardados en '{out_dir}'.")


if __name__ == "__main__":
    main()