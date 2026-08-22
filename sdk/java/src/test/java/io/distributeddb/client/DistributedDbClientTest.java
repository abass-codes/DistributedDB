package io.distributeddb.client;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;

import java.net.URI;
import org.junit.jupiter.api.Test;

class DistributedDbClientTest {

    @Test
    void storesEndpoint() {
        URI endpoint = URI.create("http://localhost:8080");

        DistributedDbClient client =
                new DistributedDbClient(endpoint);

        assertEquals(endpoint, client.endpoint());
    }

    @Test
    void acceptsHttpsEndpoint() {
        URI endpoint =
                URI.create("https://distributeddb.example.com");

        DistributedDbClient client =
                new DistributedDbClient(endpoint);

        assertEquals(endpoint, client.endpoint());
    }

    @Test
    void rejectsUnsupportedScheme() {
        assertThrows(
                IllegalArgumentException.class,
                () -> new DistributedDbClient(
                        URI.create("ftp://localhost:8080")
                )
        );
    }

    @Test
    void rejectsEndpointWithoutHost() {
        assertThrows(
                IllegalArgumentException.class,
                () -> new DistributedDbClient(
                        URI.create("http:///missing-host")
                )
        );
    }

    @Test
    void rejectsNullEndpoint() {
        assertThrows(
                NullPointerException.class,
                () -> new DistributedDbClient(null)
        );
    }
}
