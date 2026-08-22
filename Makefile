.PHONY: help format test lint build check clean docker-up docker-down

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
