#!/usr/bin/env python3
import csv
import math
import statistics
import sys
from collections import defaultdict
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

NAMES = {"insert": "Вставка", "search": "Поиск", "remove": "Удаление"}
Y_LABELS = {"insert": "Время вставки n элементов, мс",
            "search": "Суммарное время запросов, мс",
            "remove": "Время удаления n элементов, мс"}
ORDERS = (("random", "Случайная вставка", "#216b80"),
          ("ordered", "Возрастающая вставка", "#c26a3a"))


def draw_operation(axis, operation, title, values):
    elapsed_values = []
    for order, label, color in ORDERS:
        counts = sorted(count for op, mode, count in values if op == operation and mode == order)
        if not counts:
            continue
        samples = [values[operation, order, count] for count in counts]
        medians = [statistics.median(sample) for sample in samples]
        minimums = [min(sample) for sample in samples]
        maximums = [max(sample) for sample in samples]
        elapsed_values.extend(value for sample in samples for value in sample)
        axis.plot(counts, medians, "o-", label=label, color=color, markersize=5, linewidth=2)
        axis.fill_between(counts, minimums, maximums, color=color, alpha=0.13)
    axis.set_xscale("log")
    if min(elapsed_values) > 0:
        axis.set_yscale("log")
    else:
        # Нулевые замеры сохраняю на линейном участке около нуля.
        positive = [value for value in elapsed_values if value > 0]
        axis.set_yscale("symlog", linthresh=min(positive) / 10 if positive else 0.001)
    axis.set_title(title, loc="left", fontweight="bold", fontsize=16, pad=16)
    axis.set_xlabel("Количество элементов, n", labelpad=10)
    axis.set_ylabel(Y_LABELS[operation], labelpad=10)
    axis.grid(True, which="major", alpha=0.22)
    axis.grid(True, which="minor", alpha=0.07)
    axis.set_axisbelow(True)
    axis.spines[["top", "right"]].set_visible(False)
    axis.legend(frameon=False, loc="upper left", fontsize=9)


def save_figure(figure, target, stem):
    for suffix in ("png", "svg"):
        path = target / f"{stem}.{suffix}"
        figure.savefig(path, dpi=180, facecolor=figure.get_facecolor())
        if suffix == "svg":
            path.write_text("\n".join(line.rstrip() for line in path.read_text(encoding="utf-8").splitlines()) + "\n", encoding="utf-8")
        print(path)
    plt.close(figure)


def main():
    if len(sys.argv) not in (2, 3):
        raise SystemExit("Использование: python3 Tools/PlotPerformance.py CSV [папка_графиков]")
    source = Path(sys.argv[1])
    target = Path(sys.argv[2]) if len(sys.argv) == 3 else source.parent / "graphs"
    values = defaultdict(list)
    with source.open(newline="", encoding="utf-8") as stream:
        reader = csv.DictReader(stream)
        required = {"count", "order", "operation", "milliseconds"}
        if not required.issubset(reader.fieldnames or []):
            raise SystemExit("В CSV отсутствуют необходимые столбцы")
        for line, row in enumerate(reader, start=2):
            try:
                count = int(row["count"])
                elapsed = float(row["milliseconds"])
            except (ValueError, TypeError):
                raise SystemExit(f"Некорректное число в строке {line}") from None
            if count <= 0 or not math.isfinite(elapsed) or elapsed < 0:
                raise SystemExit(f"Некорректное измерение в строке {line}")
            if row["order"] not in {order for order, _, _ in ORDERS}:
                raise SystemExit(f"Неизвестный порядок вставки в строке {line}")
            values[row["operation"], row["order"], count].append(elapsed)
    if not values:
        raise SystemExit("CSV не содержит измерений")
    for operation in NAMES:
        if not any(op == operation for op, _, _ in values):
            raise SystemExit(f"CSV не содержит измерений операции {operation}")
    target.mkdir(parents=True, exist_ok=True)
    plt.rcParams.update({"font.family": "DejaVu Sans", "font.size": 10,
                         "figure.facecolor": "#faf9f6", "axes.facecolor": "#faf9f6",
                         "text.color": "#23343b", "axes.labelcolor": "#23343b",
                         "axes.edgecolor": "#b8c2c4", "xtick.color": "#52646b",
                         "ytick.color": "#52646b", "svg.fonttype": "none"})
    figure, axes = plt.subplots(1, 3, figsize=(17, 5.5), constrained_layout=True)
    for axis, (operation, title) in zip(axes.flat, NAMES.items()):
        draw_operation(axis, operation, title, values)
    figure.suptitle("AVL-дерево · измерения производительности\nЛиния — медиана повторов; полоса — минимум и максимум", fontsize=15)
    save_figure(figure, target, source.stem)
    for operation, title in NAMES.items():
        figure, axis = plt.subplots(figsize=(9, 5.5), constrained_layout=True)
        draw_operation(axis, operation, title, values)
        figure.suptitle("AVL-дерево · медиана и диапазон повторов", fontsize=11, color="#52646b")
        save_figure(figure, target, f"{source.stem}-{operation}")


if __name__ == "__main__":
    main()
