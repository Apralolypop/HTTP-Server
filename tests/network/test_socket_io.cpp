#include "network/socket_io.h"

#include <cassert>
#include <iostream>
#include <string>
#include <cerrno>

#include <sys/socket.h>
#include <unistd.h>

// ==================== Test Helpers ====================

void create_socket_pair(int sockets[2]) {
    int result = socketpair(
        AF_UNIX, SOCK_STREAM, 0, sockets
    );

    assert(result == 0);
}

void close_socket_pair(int sockets[2]) {
    close(sockets[0]);
    close(sockets[1]);
}

void send_test_data(int fd, const std::string& data) {
    std::size_t total_sent = 0;

    while (total_sent < data.size()) {
        ssize_t sent = send(
            fd,
            data.data() + total_sent,
            data.size() - total_sent,
            MSG_NOSIGNAL
        );

        if (sent < 0 && errno == EINTR) {
            continue;
        }

        assert(sent > 0);

        total_sent += static_cast<std::size_t>(sent);
    }
}

// ==================== Valid Requests ====================

void test_complete_request() {
    int sockets[2];
    create_socket_pair(sockets);

    std::string request =
        "GET / HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "\r\n";

    send_test_data(sockets[0], request);

    auto result = receive_request(sockets[1]);

    assert(result.has_value());
    assert(*result == request);

    close_socket_pair(sockets);
}

void test_large_request() {
    int sockets[2];
    create_socket_pair(sockets);

    // Larger than the 4096-byte receive buffer
    std::string request =
        "GET / HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "X-Custom: " + std::string(5000, 'A') +
        "\r\n\r\n";

    send_test_data(sockets[0], request);

    auto result = receive_request(sockets[1]);

    assert(result.has_value());
    assert(*result == request);

    close_socket_pair(sockets);
}

void test_split_header_terminator() {
    int sockets[2];
    create_socket_pair(sockets);

    std::string request =
        "GET / HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "X-Custom: ";

    // Position the terminator across the buffer boundary
    request += std::string(4094 - request.size(), 'A');
    request += "\r\n\r\n";

    send_test_data(sockets[0], request);

    auto result = receive_request(sockets[1]);

    assert(result.has_value());
    assert(*result == request);

    close_socket_pair(sockets);
}

// ==================== Disconnection ====================

void test_client_disconnection() {
    int sockets[2];
    create_socket_pair(sockets);

    shutdown(sockets[0], SHUT_WR);

    auto result = receive_request(sockets[1]);

    assert(!result.has_value());

    close_socket_pair(sockets);
}

void test_incomplete_request() {
    int sockets[2];
    create_socket_pair(sockets);

    std::string request =
        "GET / HTTP/1.1\r\n"
        "Host: localhost\r\n";

    send_test_data(sockets[0], request);

    // Client stops sending before completing the headers
    shutdown(sockets[0], SHUT_WR);

    auto result = receive_request(sockets[1]);

    assert(!result.has_value());

    close_socket_pair(sockets);
}

// ==================== Size Limits ====================

void test_oversized_request() {
    int sockets[2];
    create_socket_pair(sockets);

    std::string request(MAX_HEADER_SIZE + 1, 'A');

    send_test_data(sockets[0], request);

    auto result = receive_request(sockets[1]);

    assert(!result.has_value());

    close_socket_pair(sockets);
}

void test_exact_header_size_limit() {
    int sockets[2];
    create_socket_pair(sockets);

    std::string request =
        "GET / HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "X-Custom: ";

    request += std::string(
        MAX_HEADER_SIZE - request.size() - 4, 'A'
    );

    request += "\r\n\r\n";

    assert(request.size() == MAX_HEADER_SIZE);

    send_test_data(sockets[0], request);

    auto result = receive_request(sockets[1]);

    assert(result.has_value());
    assert(*result == request);

    close_socket_pair(sockets);
}

void test_oversized_complete_headers() {
    int sockets[2];
    create_socket_pair(sockets);

    std::string request =
        "GET / HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "X-Custom: ";

    request += std::string(
        MAX_HEADER_SIZE - request.size() - 3, 'A'
    );

    request += "\r\n\r\n";

    assert(request.size() == MAX_HEADER_SIZE + 1);

    send_test_data(sockets[0], request);

    auto result = receive_request(sockets[1]);

    assert(!result.has_value());

    close_socket_pair(sockets);
}

// ==================== Socket Errors ====================

void test_invalid_socket() {
    auto result = receive_request(-1);

    assert(!result.has_value());
}

// ==================== Main ====================

int main() {
    test_complete_request();
    test_large_request();
    test_split_header_terminator();

    test_client_disconnection();
    test_incomplete_request();

    test_oversized_request();
    test_exact_header_size_limit();
    test_oversized_complete_headers();

    test_invalid_socket();

    std::cout << "All socket I/O tests passed!\n";

    return 0;
}