package config

import (
	"fmt"
	"os"
	"strconv"
)

const (
	defaultNodeID   = "node-1"
	defaultHost     = "0.0.0.0"
	defaultPort     = 8080
	defaultLogLevel = "info"
	defaultDataDir  = "./data/node-1"
)

type Config struct {
	NodeID   string
	Host     string
	Port     int
	LogLevel string
	DataDir  string
}

func Load() (Config, error) {
	port := defaultPort

	if value := os.Getenv("DISTRIBUTEDDB_PORT"); value != "" {
		parsed, err := strconv.Atoi(value)
		if err != nil {
			return Config{}, fmt.Errorf("invalid DISTRIBUTEDDB_PORT: %w", err)
		}
		port = parsed
	}

	if port < 1 || port > 65535 {
		return Config{}, fmt.Errorf("DISTRIBUTEDDB_PORT must be between 1 and 65535")
	}

	return Config{
		NodeID:   envOrDefault("DISTRIBUTEDDB_NODE_ID", defaultNodeID),
		Host:     envOrDefault("DISTRIBUTEDDB_HOST", defaultHost),
		Port:     port,
		LogLevel: envOrDefault("DISTRIBUTEDDB_LOG_LEVEL", defaultLogLevel),
		DataDir:  envOrDefault("DISTRIBUTEDDB_DATA_DIR", defaultDataDir),
	}, nil
}

func envOrDefault(key, fallback string) string {
	if value := os.Getenv(key); value != "" {
		return value
	}
	return fallback
}
