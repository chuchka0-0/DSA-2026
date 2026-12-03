import csv
from pathlib import Path

import matplotlib

matplotlib.use("Agg")

from matplotlib import pyplot as plt


def read_results(path):
    results = {}
    with path.open(newline="", encoding="utf-8") as file:
        for row in csv.DictReader(file):
            key = row["algorithm"], row["input_order"]
            point = int(row["size"]), float(row["comparisons"]), float(row["copies"])
            results.setdefault(key, []).append(point)
    return results


def plot_results(results, output):
    algorithms = [
        ("selection", "Selection sort"),
        ("shell", "Shell sort"),
        ("heap", "Heap sort"),
    ]
    input_orders = [
        ("random", "Random (mean of 100)", "o", "-"),
        ("ascending", "Ascending", "s", "--"),
        ("descending", "Descending", "^", ":"),
    ]
    figure, axes = plt.subplots(2, 3, figsize=(12, 6.5), layout="constrained")
    for column, (algorithm, title) in enumerate(algorithms):
        axes[0, column].set_title(title)
        for row, metric in enumerate(("Comparisons", "Copies")):
            axis = axes[row, column]
            for order, label, marker, line_style in input_orders:
                points = sorted(results[algorithm, order])
                sizes = [point[0] for point in points]
                values = [point[row + 1] for point in points]
                axis.plot(
                    sizes, values, label=label, marker=marker, linestyle=line_style
                )
            axis.set_xscale("log")
            axis.set_yscale("log")
            axis.set_xticks(
                [1000, 5000, 10000, 25000, 50000], ["1k", "5k", "10k", "25k", "50k"]
            )
            axis.tick_params(axis="x", which="minor", labelbottom=False)
            axis.grid(alpha=0.25)
            if column == 0:
                axis.set_ylabel(metric)
            if row == 1:
                axis.set_xlabel("Input size")

    handles, labels = axes[0, 0].get_legend_handles_labels()
    figure.legend(handles, labels, loc="outside lower center", ncols=3, frameon=False)
    figure.savefig(output, dpi=160)
    plt.close(figure)


if __name__ == "__main__":
    report_dir = Path(__file__).resolve().parent / "report"
    plot_results(
        read_results(report_dir / "results.csv"), report_dir / "operations.png"
    )
