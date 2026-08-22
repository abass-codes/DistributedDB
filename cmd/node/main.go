package main

import (
	"errors"
	"log"
	"net/http"

	"github.com/abass-codes/DistributedDB/internal/config"
	"github.com/abass-codes/DistributedDB/internal/server"
)

func main() {
	cfg, err := config.Load()
	if err != nil {
		log.Fatalf("load configuration: %v", err)
	}

	srv := server.New(cfg)

	log.Printf(
		"DistributedDB node %s listening on %s",
		cfg.NodeID,
		srv.Addr,
	)

	if err := srv.ListenAndServe(); err != nil && !errors.Is(err, http.ErrServerClosed) {
		log.Fatalf("server failed: %v", err)
	}
}
