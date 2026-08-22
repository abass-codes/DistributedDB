from distributeddb_tools.config import load_config


def test_default_endpoint(monkeypatch):
    monkeypatch.delenv("DISTRIBUTEDDB_ENDPOINT", raising=False)

    config = load_config()

    assert config.endpoint == "http://localhost:8080"


def test_custom_endpoint(monkeypatch):
    monkeypatch.setenv(
        "DISTRIBUTEDDB_ENDPOINT",
        "http://node.example:9000",
    )

    config = load_config()

    assert config.endpoint == "http://node.example:9000"
