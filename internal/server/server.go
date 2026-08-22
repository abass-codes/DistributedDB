package server

import (
	"fmt"
	"net/http"

	"github.com/abass-codes/DistributedDB/internal/config"
	"github.com/abass-codes/DistributedDB/internal/health"
)

func New(cfg config.Config) *http.Server {
	mux := http.NewServeMux()
	mux.HandleFunc("/health", health.Handler)

	return &http.Server{
		Addr:    fmt.Sprintf("%s:%d", cfg.Host, cfg.Port),
		Handler: mux,
	}
}
