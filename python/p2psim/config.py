from dataclasses import dataclass
from typing import Optional
import time


@dataclass
class SimulatorConfig:
    """Configuration for the P2P presence simulator."""

    num_nodes: int = 1000
    buddies_per_node: int = 20
    packet_loss_percent: float = 5.0
    simulation_duration_seconds: float = 10000.0
    seed: Optional[int] = None

    def __post_init__(self):
        if self.seed is None:
            self.seed = int(time.time())

        # Validation
        if self.num_nodes < 1:
            raise ValueError("num_nodes must be at least 1")
        if self.buddies_per_node < 0:
            raise ValueError("buddies_per_node cannot be negative")
        if self.buddies_per_node >= self.num_nodes:
            raise ValueError("buddies_per_node must be less than num_nodes")
        if not 0.0 <= self.packet_loss_percent <= 100.0:
            raise ValueError("packet_loss_percent must be between 0 and 100")
        if self.simulation_duration_seconds <= 0:
            raise ValueError("simulation_duration_seconds must be positive")
