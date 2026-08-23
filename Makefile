.PHONY: help format test lint build check clean docker-up docker-down storage-sanitize storage-benchmark

help:
	@echo "DistributedDB development commands"
	@echo "  make format       Format source code"
	@echo "  make test         Run component tests"
	@echo "  make lint         Run static analysis"
	@echo "  make build        Build components"
	@echo "  make check        Run the complete local verification suite"
	@echo "  make docker-up    Start local container environment"
	@echo "  make docker-down  Stop local container environment"
	@echo "  make clean        Remove generated build artifacts"
	@echo "  make storage-sanitize  Run C++ storage tests with sanitizers"
	@echo "  make storage-benchmark Run the local storage benchmark"

format:
	gofmt -w cmd internal
	.venv/bin/ruff format python

test:
	go test ./...
	cmake -S storage -B build/storage -DCMAKE_BUILD_TYPE=Debug
	cmake --build build/storage
	ctest --test-dir build/storage --output-on-failure
	.venv/bin/pytest python/tests
	cd sdk/java && ./gradlew test

lint:
	go vet ./...
	.venv/bin/ruff check python
	cd web && npm run lint

build:
	go build -o bin/distributeddb-node ./cmd/node
	cmake -S storage -B build/storage -DCMAKE_BUILD_TYPE=Release
	cmake --build build/storage
	cd sdk/java && ./gradlew build
	cd web && npm run build

check: test lint build

docker-up:
	docker compose up -d --build

docker-down:
	docker compose down

clean:
	rm -rf bin build
	rm -rf python/.pytest_cache python/src/*.egg-info
	rm -rf sdk/java/build
	rm -rf web/.next

storage-sanitize:
	cmake -S storage -B build/storage-sanitized -DCMAKE_BUILD_TYPE=Debug -DDISTRIBUTEDDB_ENABLE_SANITIZERS=ON
	cmake --build build/storage-sanitized --parallel
	ctest --test-dir build/storage-sanitized --output-on-failure

storage-benchmark:
	cmake -S storage -B build/storage -DCMAKE_BUILD_TYPE=Release
	cmake --build build/storage --parallel
	./build/storage/storage_benchmark
