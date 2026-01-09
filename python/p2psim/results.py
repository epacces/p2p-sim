from dataclasses import dataclass
from typing import List
import statistics


@dataclass
class SimulationResults:
    """Results from a P2P presence simulation run."""

    avg_presence_latency: float  # seconds
    messages_per_minute: float
    total_messages_sent: int
    total_messages_dropped: int
    total_state_changes: int
    latencies: List[float]  # raw latency data

    def percentile(self, p: float) -> float:
        """Get the p-th percentile of latencies (p in range 0-100)."""
        if not self.latencies:
            return 0.0
        sorted_latencies = sorted(self.latencies)
        k = (len(sorted_latencies) - 1) * (p / 100.0)
        f = int(k)
        c = f + 1 if f + 1 < len(sorted_latencies) else f
        if f == c:
            return sorted_latencies[f]
        return sorted_latencies[f] * (c - k) + sorted_latencies[c] * (k - f)

    @property
    def p50_latency(self) -> float:
        """Median latency."""
        return self.percentile(50)

    @property
    def p90_latency(self) -> float:
        """90th percentile latency."""
        return self.percentile(90)

    @property
    def p99_latency(self) -> float:
        """99th percentile latency."""
        return self.percentile(99)

    @property
    def drop_rate(self) -> float:
        """Percentage of messages dropped."""
        if self.total_messages_sent == 0:
            return 0.0
        return (self.total_messages_dropped / self.total_messages_sent) * 100.0

    def summary(self) -> str:
        """Return a formatted summary of the results."""
        lines = [
            "=" * 50,
            "P2P Presence Simulator Results",
            "=" * 50,
            "",
            "Required Output:",
            f"  Average presence latency: {self.avg_presence_latency:.2f} seconds",
            f"  Messages per minute:      {self.messages_per_minute:.2f}",
            "",
            "Additional Statistics:",
            f"  Total messages sent:      {self.total_messages_sent:,}",
            f"  Messages dropped:         {self.total_messages_dropped:,} ({self.drop_rate:.1f}%)",
            f"  Total state changes:      {self.total_state_changes:,}",
            "",
            "Latency Distribution:",
            f"  Median (p50):             {self.p50_latency:.2f} seconds",
            f"  90th percentile (p90):    {self.p90_latency:.2f} seconds",
            f"  99th percentile (p99):    {self.p99_latency:.2f} seconds",
            "=" * 50,
        ]
        return "\n".join(lines)
