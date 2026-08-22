import os
from dataclasses import dataclass


@dataclass(frozen=True)
class ToolConfig:
    endpoint: str


def load_config() -> ToolConfig:
    endpoint = os.getenv(
        "DISTRIBUTEDDB_ENDPOINT",
        "http://localhost:8080",
    )

    return ToolConfig(endpoint=endpoint)
