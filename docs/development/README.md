# Development Guide

## Requirements

- Go
- C++20 compiler
- CMake
- Python 3.11+
- Java 21
- Node.js 24+
- Docker
- Docker Compose

## Repository Verification

Run:

    make check

## Local Node

Run:

    go run ./cmd/node

Then verify:

    curl http://localhost:8080/health

## Containers

Run:

    make docker-up

Stop with:

    make docker-down
