package config

import "testing"

func TestLoadDefaults(t *testing.T) {
	t.Setenv("DISTRIBUTEDDB_NODE_ID", "")
	t.Setenv("DISTRIBUTEDDB_HOST", "")
	t.Setenv("DISTRIBUTEDDB_PORT", "")
	t.Setenv("DISTRIBUTEDDB_LOG_LEVEL", "")
	t.Setenv("DISTRIBUTEDDB_DATA_DIR", "")

	cfg, err := Load()
	if err != nil {
		t.Fatalf("Load() error = %v", err)
	}

	if cfg.NodeID != "node-1" {
		t.Fatalf("NodeID = %q, want node-1", cfg.NodeID)
	}

	if cfg.Port != 8080 {
		t.Fatalf("Port = %d, want 8080", cfg.Port)
	}
}

func TestLoadRejectsInvalidPort(t *testing.T) {
	t.Setenv("DISTRIBUTEDDB_PORT", "invalid")

	if _, err := Load(); err == nil {
		t.Fatal("Load() expected error for invalid port")
	}
}

func TestLoadRejectsOutOfRangePort(t *testing.T) {
	t.Setenv("DISTRIBUTEDDB_PORT", "70000")

	if _, err := Load(); err == nil {
		t.Fatal("Load() expected error for out-of-range port")
	}
}
