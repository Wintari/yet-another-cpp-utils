#!/usr/bin/env python3
"""Plot mean and tail latency for the per-message Arena vs new/delete benchmark."""

from __future__ import annotations

import argparse
import csv
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np
from matplotlib.patches import Patch

HERE = Path(__file__).resolve().parent
STRATEGIES = ("arena", "newDelete")
QUANTILES = (("p50", 50.0), ("p90", 90.0), ("p99", 99.0), ("p99.9", 99.9))
COLORS = {"arena": "#0f766e", "newDelete": "#c2410c"}
LABELS = {"arena": "BlockAllocator → Arena", "newDelete": "new / delete"}


def readSamples(path: Path) -> tuple[dict[str, str], np.ndarray, float]:
    metadata: dict[str, str] = {}
    headerLine = 0
    with path.open(encoding="utf-8") as stream:
        for lineNumber, line in enumerate(stream, start=1):
            if line.startswith("#"):
                key, separator, value = line[2:].strip().partition("=")
                if separator:
                    metadata[key] = value
            elif line.startswith("strategy,round,cycles"):
                headerLine = lineNumber
                break
            elif line.strip():
                raise ValueError(f"unexpected line {lineNumber} in {path}")
    if headerLine == 0:
        raise ValueError(f"missing CSV header in {path}")
    dtype = np.dtype([("strategy", "U16"), ("round", "i4"), ("cycles", "u8")])
    rows = np.loadtxt(path, delimiter=",", skiprows=headerLine, dtype=dtype, encoding="utf-8")
    if rows.ndim == 0:
        rows = rows.reshape(1)
    return metadata, rows, float(metadata["tsc_hz"])


def summarize(values: np.ndarray) -> dict[str, float]:
    return {
        "samples": int(values.size),
        "meanNs": float(np.mean(values)),
        "medianNs": float(np.percentile(values, 50.0)),
        "p50Ns": float(np.percentile(values, 50.0)),
        "p90Ns": float(np.percentile(values, 90.0)),
        "p99Ns": float(np.percentile(values, 99.0)),
        "p99.9Ns": float(np.percentile(values, 99.9)),
        "maxNs": float(np.max(values)),
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("inputs", nargs="+", type=Path, help="Benchmark sample CSV files")
    parser.add_argument("--output", type=Path, default=HERE.parent / "build" / "benchmarkResults" / "messageAllocationBenchmark.png")
    parser.add_argument("--summary", type=Path, default=HERE.parent / "build" / "benchmarkResults" / "messageAllocationBenchmarkSummary.csv")
    args = parser.parse_args()

    samples: dict[str, list[np.ndarray]] = {name: [] for name in STRATEGIES}
    roundMeans: dict[str, list[float]] = {name: [] for name in STRATEGIES}
    sampleGroupSize: int | None = None
    timerOverhead: list[np.ndarray] = []
    tscFrequencies: list[float] = []
    affinityCpus: list[str] = []
    allocateCalls: list[str] = []
    releaseCalls: list[str] = []

    for path in args.inputs:
        metadata, rows, tscHz = readSamples(path)
        tscFrequencies.append(tscHz)
        affinityCpus.append(metadata.get("thread_affinity_cpu", "unknown"))
        allocateCalls.append(str(int(metadata["arena_source_allocate_calls_after"]) - int(metadata["arena_source_allocate_calls_before"])))
        releaseCalls.append(str(int(metadata["arena_source_release_calls_after"]) - int(metadata["arena_source_release_calls_before"])))
        groupSize = int(metadata.get("sample_group_size", "1"))
        if sampleGroupSize is None:
            sampleGroupSize = groupSize
        elif sampleGroupSize != groupSize:
            raise ValueError("Input files use different sample_group_size values")
        nanosecondScale = 1e9 / tscHz
        for name in STRATEGIES:
            cycles = rows["cycles"][rows["strategy"] == name].astype(np.float64)
            nanoseconds = cycles * nanosecondScale / sampleGroupSize
            samples[name].append(nanoseconds)
            for roundNumber in np.unique(rows["round"]):
                inRound = (rows["strategy"] == name) & (rows["round"] == roundNumber)
                roundMeans[name].append(
                    float(np.mean(rows["cycles"][inRound] * nanosecondScale / sampleGroupSize))
                )
        timerOverhead.append(rows["cycles"][rows["strategy"] == "timerOverhead"].astype(np.float64) * nanosecondScale)

    if sampleGroupSize is None:
        raise ValueError("No input samples")

    rawCombined = {name: np.concatenate(samples[name]) for name in STRATEGIES}
    overhead = np.concatenate(timerOverhead)
    overheadMean = float(np.mean(overhead))
    overheadMedian = float(np.median(overhead))
    overheadPerMessage = overheadMean / sampleGroupSize

    combined = {name: rawCombined[name] - overheadPerMessage for name in STRATEGIES}
    summaries = {name: summarize(combined[name]) for name in STRATEGIES}
    rawMeans = {name: float(np.mean(rawCombined[name])) for name in STRATEGIES}
    for name in STRATEGIES:
        summaries[name]["samples"] = int(combined[name].size)
        summaries[name]["messages"] = int(combined[name].size * sampleGroupSize)
        summaries[name]["meanRawNs"] = rawMeans[name]
        summaries[name]["overheadCorrectionNs"] = overheadPerMessage
    roundArrays = {
        name: np.asarray(roundMeans[name], dtype=np.float64) - overheadPerMessage for name in STRATEGIES
    }
    for name in STRATEGIES:
        roundSd = float(np.std(roundArrays[name], ddof=1))
        ci95 = 2.069 * roundSd / np.sqrt(roundArrays[name].size)
        summaries[name]["roundMeanSdNs"] = roundSd
        summaries[name]["ci95Ns"] = float(ci95)

    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.summary.parent.mkdir(parents=True, exist_ok=True)
    fields = [
        "strategy",
        "samples",
        "messages",
        "meanRawNs",
        "meanNs",
        "medianNs",
        "p90Ns",
        "p99Ns",
        "p99.9Ns",
        "maxNs",
        "roundMeanSdNs",
        "ci95Ns",
        "overheadCorrectionNs",
    ]
    with args.summary.open("w", encoding="utf-8", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=fields)
        writer.writeheader()
        for name in STRATEGIES:
            writer.writerow({"strategy": name, **{field: summaries[name][field] for field in fields[1:]}})

    arena = summaries["arena"]
    newDelete = summaries["newDelete"]
    ratio = newDelete["meanNs"] / arena["meanNs"]
    roundCount = int(roundArrays["arena"].size)
    messageCount = int(combined["arena"].size * sampleGroupSize)

    plt.rcParams.update(
        {
            "font.family": "DejaVu Sans",
            "axes.edgecolor": "#94a3b8",
            "axes.labelcolor": "#334155",
            "text.color": "#0f172a",
            "xtick.color": "#334155",
            "ytick.color": "#334155",
        }
    )
    figure, (meanAxes, tailAxes) = plt.subplots(
        1, 2, figsize=(15.2, 6.8), gridspec_kw={"width_ratios": [1.0, 1.32]}
    )
    figure.patch.set_facecolor("#f8fafc")
    for axes in (meanAxes, tailAxes):
        axes.set_facecolor("white")
        axes.grid(axis="y", color="#cbd5e1", linewidth=0.7, alpha=0.7)
        axes.set_axisbelow(True)
        axes.spines[["top", "right"]].set_visible(False)

    meanValues = [arena["meanNs"], newDelete["meanNs"]]
    meanErrors = [arena["ci95Ns"], newDelete["ci95Ns"]]
    barPositions = np.arange(2)
    meanAxes.bar(
        barPositions,
        meanValues,
        yerr=meanErrors,
        width=0.58,
        color=[COLORS["arena"], COLORS["newDelete"]],
        edgecolor="white",
        linewidth=1.2,
        capsize=8,
        error_kw={"ecolor": "#334155", "elinewidth": 1.5, "capthick": 1.5},
    )
    for position, value, error in zip(barPositions, meanValues, meanErrors, strict=True):
        meanAxes.text(position, value + error + max(meanValues) * 0.035, f"{value:.1f} нс", ha="center", va="bottom", fontsize=12, fontweight="bold")
    meanAxes.set_xticks(barPositions, ["BlockAllocator → Arena\n+ reset() на сообщение", "new / delete"])
    meanAxes.set_ylim(0, max(meanValues) * 1.48)
    meanAxes.set_ylabel("Время одного цикла, нс")
    meanAxes.set_title("Средний цикл сообщения", loc="left", fontsize=15, fontweight="bold", pad=15)
    meanAxes.text(0.5, 0.91, f"{ratio:.2f}×", transform=meanAxes.transAxes, ha="center", va="center", fontsize=24, fontweight="bold", color="#0f172a")
    meanAxes.text(0.5, 0.84, "во столько раз дольше new/delete", transform=meanAxes.transAxes, ha="center", va="center", fontsize=9, color="#64748b")
    meanAxes.text(0.5, -0.21, f"Усы — 95% ДИ по {roundCount} средним раундов", transform=meanAxes.transAxes, ha="center", fontsize=9, color="#64748b")

    quantileLabels = [label for label, _ in QUANTILES]
    tailValues = {name: [summaries[name][label + "Ns"] for label in quantileLabels] for name in STRATEGIES}
    positions = np.arange(len(quantileLabels))
    width = 0.36
    tailAxes.bar(positions - width / 2, tailValues["arena"], width, color=COLORS["arena"], label=LABELS["arena"])
    tailAxes.bar(positions + width / 2, tailValues["newDelete"], width, color=COLORS["newDelete"], label=LABELS["newDelete"])
    tailAxes.set_yscale("log")
    tailAxes.set_ylim(1, 1000)
    tailAxes.set_yticks([1, 2, 5, 10, 20, 50, 100, 200, 500, 1000])
    tailAxes.set_yticklabels(["1", "2", "5", "10", "20", "50", "100", "200", "500", "1000"])
    tailAxes.set_xticks(positions, quantileLabels)
    tailAxes.set_ylabel("Средняя задержка на сообщение, нс (лог. шкала)")
    tailAxes.set_title("Хвосты распределения", loc="left", fontsize=15, fontweight="bold", pad=15)
    for offset, name in ((-width / 2, "arena"), (width / 2, "newDelete")):
        for position, value in zip(positions, tailValues[name], strict=True):
            tailAxes.text(position + offset, value * 1.16, f"{value:.1f}", ha="center", va="bottom", fontsize=8.5, color="#334155")
    tailAxes.legend(handles=[Patch(color=COLORS[name], label=LABELS[name]) for name in STRATEGIES], loc="upper left", frameon=False)
    tailAxes.text(0.5, -0.21, f"Квантили объединённой выборки: {messageCount:,} циклов на стратегию", transform=tailAxes.transAxes, ha="center", fontsize=9, color="#64748b")

    figure.suptitle("Одно сообщение: BlockAllocator → Arena против new/delete", fontsize=19, fontweight="bold", y=0.98)
    figure.text(
        0.5,
        0.925,
        f"Один поток • 256-байтное сообщение • пакет из {sampleGroupSize} циклов • Clang 23.1.8 • -O3 -DNDEBUG • 3 независимых прогона",
        ha="center",
        fontsize=10.5,
        color="#475569",
    )
    affinityText = ", ".join(affinityCpus)
    allocationText = ", ".join(allocateCalls)
    releaseText = ", ".join(releaseCalls)
    footnoteLines = [
        f"{roundCount} раунда на стратегию • TSC {np.mean(tscFrequencies) / 1e9:.3f} ГГц • CPU {affinityText}",
        "Arena: BlockAllocator<4096,64,64> + reset() на каждое сообщение; new/delete: обычные глобальные операторы",
        f"Каждая точка — среднее за {sampleGroupSize} последовательных циклов; вычтен средний оверхед пустого пакета: {overheadMean:.1f} нс ({overheadPerMessage:.2f} нс/цикл)",
        f"BlockSource во время замера: {allocationText} alloc / {releaseText} release • среднее и квантили — по объединённой выборке",
    ]
    figure.text(0.5, 0.025, "\n".join(footnoteLines), ha="center", va="bottom", fontsize=8.6, color="#64748b", linespacing=1.5)
    figure.subplots_adjust(left=0.085, right=0.985, top=0.82, bottom=0.27, wspace=0.28)
    figure.savefig(args.output, dpi=200, facecolor=figure.get_facecolor())
    plt.close(figure)

    print(f"wrote {args.output}")
    print(f"wrote {args.summary}")
    for name in STRATEGIES:
        values = summaries[name]
        meanNs = values["meanNs"]
        medianNs = values["medianNs"]
        p99Ns = values["p99Ns"]
        p999Ns = values["p99.9Ns"]
        maxNs = values["maxNs"]
        print(f"{name}: mean={meanNs:.2f} ns, p50={medianNs:.2f}, p99={p99Ns:.2f}, p99.9={p999Ns:.2f}, max={maxNs:.2f} ns")
    print(f"mean ratio newDelete/arena: {ratio:.2f}x; empty-batch overhead mean: {overheadMean:.2f} ns ({overheadPerMessage:.3f} ns/cycle), median: {overheadMedian:.2f} ns")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
