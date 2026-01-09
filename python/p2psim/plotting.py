"""Plotting utilities for simulation results."""

from typing import Optional
from .results import SimulationResults


def plot_latency_histogram(results: SimulationResults, bins: int = 50,
                           save_path: Optional[str] = None):
    """Plot a histogram of notification latencies."""
    try:
        import matplotlib.pyplot as plt
    except ImportError:
        print("matplotlib is required for plotting. Install with: pip install matplotlib")
        return

    if not results.latencies:
        print("No latency data to plot")
        return

    fig, ax = plt.subplots(figsize=(10, 6))

    ax.hist(results.latencies, bins=bins, edgecolor='black', alpha=0.7)
    ax.axvline(results.avg_presence_latency, color='red', linestyle='--',
               label=f'Mean: {results.avg_presence_latency:.2f}s')
    ax.axvline(results.p50_latency, color='orange', linestyle='--',
               label=f'Median: {results.p50_latency:.2f}s')
    ax.axvline(results.p99_latency, color='purple', linestyle='--',
               label=f'P99: {results.p99_latency:.2f}s')

    ax.set_xlabel('Latency (seconds)')
    ax.set_ylabel('Frequency')
    ax.set_title('Distribution of Presence Notification Latencies')
    ax.legend()
    ax.grid(True, alpha=0.3)

    plt.tight_layout()

    if save_path:
        plt.savefig(save_path, dpi=150)
        print(f"Saved plot to {save_path}")
    else:
        plt.show()


def plot_latency_cdf(results: SimulationResults, save_path: Optional[str] = None):
    """Plot cumulative distribution function of latencies."""
    try:
        import matplotlib.pyplot as plt
    except ImportError:
        print("matplotlib is required for plotting. Install with: pip install matplotlib")
        return

    if not results.latencies:
        print("No latency data to plot")
        return

    fig, ax = plt.subplots(figsize=(10, 6))

    sorted_latencies = sorted(results.latencies)
    n = len(sorted_latencies)
    percentiles = [(i + 1) / n * 100 for i in range(n)]

    ax.plot(sorted_latencies, percentiles, linewidth=2)

    # Mark key percentiles
    ax.axhline(50, color='orange', linestyle=':', alpha=0.7)
    ax.axhline(90, color='red', linestyle=':', alpha=0.7)
    ax.axhline(99, color='purple', linestyle=':', alpha=0.7)

    ax.axvline(results.p50_latency, color='orange', linestyle='--', alpha=0.5,
               label=f'P50: {results.p50_latency:.2f}s')
    ax.axvline(results.p90_latency, color='red', linestyle='--', alpha=0.5,
               label=f'P90: {results.p90_latency:.2f}s')
    ax.axvline(results.p99_latency, color='purple', linestyle='--', alpha=0.5,
               label=f'P99: {results.p99_latency:.2f}s')

    ax.set_xlabel('Latency (seconds)')
    ax.set_ylabel('Percentile')
    ax.set_title('Cumulative Distribution of Presence Notification Latencies')
    ax.legend()
    ax.grid(True, alpha=0.3)

    plt.tight_layout()

    if save_path:
        plt.savefig(save_path, dpi=150)
        print(f"Saved plot to {save_path}")
    else:
        plt.show()
