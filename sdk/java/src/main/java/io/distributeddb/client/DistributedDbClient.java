package io.distributeddb.client;

import java.net.URI;
import java.util.Objects;

/**
 * Client entry point for communicating with a DistributedDB cluster.
 *
 * Feature 1 establishes the client configuration boundary.
 * Database operations will be introduced with their corresponding APIs.
 */
public final class DistributedDbClient {
    private final URI endpoint;

    public DistributedDbClient(URI endpoint) {
        this.endpoint = Objects.requireNonNull(endpoint, "endpoint");

        String scheme = endpoint.getScheme();

        if (scheme == null
                || (!scheme.equalsIgnoreCase("http")
                && !scheme.equalsIgnoreCase("https"))) {
            throw new IllegalArgumentException(
                    "endpoint must use http or https"
            );
        }

        if (endpoint.getHost() == null) {
            throw new IllegalArgumentException(
                    "endpoint must contain a host"
            );
        }
    }

    public URI endpoint() {
        return endpoint;
    }
}
