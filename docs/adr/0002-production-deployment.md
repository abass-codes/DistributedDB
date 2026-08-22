# ADR 0002: Railway-Only Production Deployment

Status: Accepted

Date: 2026-08-22

## Context

DistributedDB requires one consistent production deployment target.

## Decision

Railway is the only production deployment platform for DistributedDB.

Docker and Docker Compose remain local-development, CI, testing, and packaging
technologies.

## Consequences

Production deployment documentation and automation will target Railway.

The project will not maintain parallel production deployments for other cloud
providers.
