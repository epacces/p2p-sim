#!/usr/bin/env python3
"""
P2P Presence Simulator - CLI Entry Point

Simulates presence updates in a peer-to-peer network.
"""

import argparse
import sys
import time
from pathlib import Path

# Add parent directory to path for imports
sys.path.insert(0, str(Path(__file__).parent))

from p2psim import Simulator, SimulatorConfig
from p2psim.plotting import plot_latency_histogram, plot_latency_cdf


def parse_args():
    parser = argparse.ArgumentParser(
        description="P2P Presence Simulator",
        formatter_class=argparse.ArgumentDefaultsHelpFormatter
    )

    parser.add_argument(
        "--nodes", "-n",
        type=int,
        default=1000,
        help="Number of nodes in the network"
    )

    parser.add_argument(
        "--buddies", "-b",
        type=int,
        default=20,
        help="Number of buddies per node"
    )

    parser.add_argument(
        "--loss", "-l",
        type=float,
        default=5.0,
        help="Packet loss percentage (0-100)"
    )

    parser.add_argument(
        "--duration", "-d",
        type=float,
        default=10000.0,
        help="Simulation duration in simulated seconds"
    )

    parser.add_argument(
        "--seed", "-s",
        type=int,
        default=None,
        help="Random seed for reproducibility"
    )

    parser.add_argument(
        "--plot",
        action="store_true",
        help="Generate and display plots"
    )

    parser.add_argument(
        "--save-plots",
        type=str,
        default=None,
        help="Save plots to files with this prefix (e.g., 'results' -> 'results_histogram.png')"
    )

    parser.add_argument(
        "--quiet", "-q",
        action="store_true",
        help="Only output the required metrics"
    )

    return parser.parse_args()


def main():
    args = parse_args()

    # Create configuration
    try:
        config = SimulatorConfig(
            num_nodes=args.nodes,
            buddies_per_node=args.buddies,
            packet_loss_percent=args.loss,
            simulation_duration_seconds=args.duration,
            seed=args.seed
        )
    except ValueError as e:
        print(f"Configuration error: {e}", file=sys.stderr)
        sys.exit(1)

    if not args.quiet:
        print(f"Running P2P Presence Simulation")
        print(f"  Nodes:          {config.num_nodes:,}")
        print(f"  Buddies/node:   {config.buddies_per_node}")
        print(f"  Packet loss:    {config.packet_loss_percent}%")
        print(f"  Duration:       {config.simulation_duration_seconds:,.0f} simulated seconds")
        print(f"  Seed:           {config.seed}")
        print()

    # Run simulation
    sim = Simulator(config)

    start_time = time.time()
    results = sim.run()
    elapsed = time.time() - start_time

    # Output results
    if args.quiet:
        # Only output required metrics
        print(f"Average presence latency: {results.avg_presence_latency:.2f} seconds")
        print(f"Messages per minute: {results.messages_per_minute:.2f}")
    else:
        print(results.summary())
        print(f"\nSimulation completed in {elapsed:.2f} real seconds")
        print(f"Speedup: {config.simulation_duration_seconds / elapsed:.1f}x faster than real-time")

    # Generate plots if requested
    if args.plot or args.save_plots:
        if args.save_plots:
            plot_latency_histogram(results, save_path=f"{args.save_plots}_histogram.png")
            plot_latency_cdf(results, save_path=f"{args.save_plots}_cdf.png")
        else:
            plot_latency_histogram(results)
            plot_latency_cdf(results)


if __name__ == "__main__":
    main()
