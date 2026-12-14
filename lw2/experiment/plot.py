"""Строит графики T(N), S(N) = T1 / TN и E(N) = SN / N по results.csv.

Для каждой точки (ядра, потоки) берётся медиана замеров. На каждом графике
по линии на число ядер. Использование: plot.py <results.csv> <out_dir>
"""
import csv
import statistics
import sys
from collections import defaultdict

import matplotlib

matplotlib.use("Agg")  # рисуем в файлы, окно не нужно
import matplotlib.pyplot as plt


def read_medians(csv_path):
    samples = defaultdict(list)
    with open(csv_path, newline="") as f:
        for row in csv.DictReader(f):
            samples[(int(row["cores"]), int(row["threads"]))].append(float(row["ms"]))
    return {key: statistics.median(values) for key, values in samples.items()}


def main():
    csv_path, out_dir = sys.argv[1], sys.argv[2]
    medians = read_medians(csv_path)
    cores_list = sorted({cores for cores, _ in medians})
    threads_list = sorted({threads for _, threads in medians})

    # metrics[название][ядра] = значения по N
    metrics = {"time": {}, "speedup": {}, "efficiency": {}}
    for cores in cores_list:
        t1 = medians[(cores, 1)]
        times = [medians[(cores, n)] for n in threads_list]
        speedups = [t1 / t for t in times]
        metrics["time"][cores] = times
        metrics["speedup"][cores] = speedups
        metrics["efficiency"][cores] = [s / n for s, n in zip(speedups, threads_list)]

    # Таблица для отчёта: её же можно вставить в Excel или Google Таблицы
    with open(f"{out_dir}/summary.csv", "w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["cores", "threads", "T_ms", "speedup", "efficiency"])
        for cores in cores_list:
            for i, n in enumerate(threads_list):
                writer.writerow([cores, n,
                                 f"{metrics['time'][cores][i]:.3f}",
                                 f"{metrics['speedup'][cores][i]:.3f}",
                                 f"{metrics['efficiency'][cores][i]:.3f}"])

    charts = [
        ("time", "Время обработки T(N)", "T, мс"),
        ("speedup", "Ускорение S(N) = T1 / TN", "S"),
        ("efficiency", "Эффективность E(N) = SN / N", "E"),
    ]
    for name, title, ylabel in charts:
        fig, ax = plt.subplots(figsize=(8, 5))
        for cores in cores_list:
            ax.plot(threads_list, metrics[name][cores], marker="o", label=f"ядер: {cores}")
        ax.set_title(title)
        ax.set_xlabel("Число потоков N")
        ax.set_ylabel(ylabel)
        ax.set_xticks(threads_list)
        ax.grid(True, alpha=0.3)
        ax.legend()
        fig.tight_layout()
        fig.savefig(f"{out_dir}/{name}.png", dpi=150)
        plt.close(fig)

    print(f"Готово: {out_dir}/summary.csv, time.png, speedup.png, efficiency.png")


if __name__ == "__main__":
    main()
