import ctypes
from ctypes import c_int, c_double, c_uint32, c_void_p, POINTER
from pathlib import Path
import platform
from typing import Optional

from .config import SimulatorConfig
from .results import SimulationResults


class Simulator:
    """Python wrapper for the C++ P2P presence simulator."""

    _lib: Optional[ctypes.CDLL] = None

    @classmethod
    def _get_lib(cls) -> ctypes.CDLL:
        """Load the shared library (lazy loading)."""
        if cls._lib is None:
            # Determine library name based on platform
            system = platform.system()
            if system == "Darwin":
                lib_name = "libp2psim.dylib"
            elif system == "Linux":
                lib_name = "libp2psim.so"
            elif system == "Windows":
                lib_name = "p2psim.dll"
            else:
                raise RuntimeError(f"Unsupported platform: {system}")

            # Look for library in project root
            lib_path = Path(__file__).parent.parent.parent / lib_name

            if not lib_path.exists():
                raise RuntimeError(
                    f"Library not found at {lib_path}. "
                    "Please build it first with 'make'"
                )

            cls._lib = ctypes.CDLL(str(lib_path))
            cls._setup_functions()

        return cls._lib

    @classmethod
    def _setup_functions(cls):
        """Set up function signatures for the C API."""
        lib = cls._lib

        # sim_create
        lib.sim_create.argtypes = [c_int, c_int, c_double, c_uint32]
        lib.sim_create.restype = c_void_p

        # sim_destroy
        lib.sim_destroy.argtypes = [c_void_p]
        lib.sim_destroy.restype = None

        # sim_run
        lib.sim_run.argtypes = [c_void_p, c_double]
        lib.sim_run.restype = None

        # sim_get_avg_latency
        lib.sim_get_avg_latency.argtypes = [c_void_p]
        lib.sim_get_avg_latency.restype = c_double

        # sim_get_messages_per_minute
        lib.sim_get_messages_per_minute.argtypes = [c_void_p]
        lib.sim_get_messages_per_minute.restype = c_double

        # sim_get_total_messages
        lib.sim_get_total_messages.argtypes = [c_void_p]
        lib.sim_get_total_messages.restype = c_int

        # sim_get_dropped_messages
        lib.sim_get_dropped_messages.argtypes = [c_void_p]
        lib.sim_get_dropped_messages.restype = c_int

        # sim_get_total_state_changes
        lib.sim_get_total_state_changes.argtypes = [c_void_p]
        lib.sim_get_total_state_changes.restype = c_int

        # sim_get_latency_count
        lib.sim_get_latency_count.argtypes = [c_void_p]
        lib.sim_get_latency_count.restype = c_int

        # sim_get_latencies
        lib.sim_get_latencies.argtypes = [c_void_p, POINTER(c_double)]
        lib.sim_get_latencies.restype = None

    def __init__(self, config: Optional[SimulatorConfig] = None):
        """Initialize the simulator with the given configuration."""
        if config is None:
            config = SimulatorConfig()

        self._config = config
        self._lib = self._get_lib()
        self._handle = None
        self._results: Optional[SimulationResults] = None

    def run(self) -> SimulationResults:
        """Run the simulation and return results."""
        # Create simulator
        self._handle = self._lib.sim_create(
            self._config.num_nodes,
            self._config.buddies_per_node,
            self._config.packet_loss_percent,
            self._config.seed
        )

        if not self._handle:
            raise RuntimeError("Failed to create simulator")

        try:
            # Run simulation
            self._lib.sim_run(self._handle, self._config.simulation_duration_seconds)

            # Collect results
            avg_latency = self._lib.sim_get_avg_latency(self._handle)
            messages_per_min = self._lib.sim_get_messages_per_minute(self._handle)
            total_messages = self._lib.sim_get_total_messages(self._handle)
            dropped_messages = self._lib.sim_get_dropped_messages(self._handle)
            state_changes = self._lib.sim_get_total_state_changes(self._handle)

            # Get latency distribution
            latency_count = self._lib.sim_get_latency_count(self._handle)
            latencies = []
            if latency_count > 0:
                latency_array = (c_double * latency_count)()
                self._lib.sim_get_latencies(self._handle, latency_array)
                latencies = list(latency_array)

            self._results = SimulationResults(
                avg_presence_latency=avg_latency,
                messages_per_minute=messages_per_min,
                total_messages_sent=total_messages,
                total_messages_dropped=dropped_messages,
                total_state_changes=state_changes,
                latencies=latencies
            )

            return self._results

        finally:
            # Clean up
            if self._handle:
                self._lib.sim_destroy(self._handle)
                self._handle = None

    @property
    def results(self) -> Optional[SimulationResults]:
        """Get the results from the last run."""
        return self._results
