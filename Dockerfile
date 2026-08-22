FROM golang:1.26-alpine AS builder

WORKDIR /src

COPY go.mod ./
COPY cmd ./cmd
COPY internal ./internal

RUN CGO_ENABLED=0 GOOS=linux go build \
    -trimpath \
    -ldflags="-s -w" \
    -o /out/distributeddb-node \
    ./cmd/node

FROM alpine:3.22

RUN addgroup -S distributeddb && \
    adduser -S -G distributeddb distributeddb

WORKDIR /app

COPY --from=builder /out/distributeddb-node /usr/local/bin/distributeddb-node

USER distributeddb

EXPOSE 8080

ENTRYPOINT ["distributeddb-node"]
