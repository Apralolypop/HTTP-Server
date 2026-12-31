#include "network/socket_io.h"

#include <cassert>
#include <iostream>
#include <string>
#include <cerrno>
#include <thread>
#include <array>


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

// ==================== Send Test Helper ====================

std::string receive_test_data(int fd) {
    std::string data;
    char buffer[4096];

    while (true) {
        ssize_t result = recv(fd, buffer, sizeof(buffer), 0);

        if (result < 0 && errno == EINTR) {
            continue;
        }

        assert(result >= 0);

        if (result == 0) {
            break;
        }

        data.append(buffer, static_cast<std::size_t>(result));
    }

    return data;
}

// ==================== Send Response Tests ====================

void test_send_response() {
    int sockets[2];
    create_socket_pair(sockets);

    std::string response =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: text/plain\r\n"
        "Content-Length: 5\r\n"
        "\r\n"
        "Hello";

    bool result = send_response(sockets[0], response);

    assert(result);

    shutdown(sockets[0], SHUT_WR);

    std::string received = receive_test_data(sockets[1]);

    assert(received == response);

    close_socket_pair(sockets);
}

void test_send_empty_response() {
    int sockets[2];
    create_socket_pair(sockets);

    std::string response = "";

    bool result = send_response(sockets[0], response);

    assert(result);

    shutdown(sockets[0], SHUT_WR);

    std::string received = receive_test_data(sockets[1]);

    assert(received.empty());

    close_socket_pair(sockets);
}

void test_send_binary_response() {
    int sockets[2];
    create_socket_pair(sockets);

    // Contains embedded null characters
    std::string response("A\0B\0C", 5);

    bool result = send_response(sockets[0], response);

    assert(result);

    shutdown(sockets[0], SHUT_WR);

    std::string received = receive_test_data(sockets[1]);

    assert(received.size() == 5);
    assert(received == response);

    close_socket_pair(sockets);
}

void test_send_large_response() {
    int sockets[2];
    create_socket_pair(sockets);

    // Reduce the socket's sending buffer
    int buffer_size = 4096;

    int result = setsockopt(
        sockets[0],
        SOL_SOCKET,
        SO_SNDBUF,
        &buffer_size,
        sizeof(buffer_size)
    );

    assert(result == 0);

    // Create a 1 MiB response with varying characters
    std::string response;

    for (std::size_t i = 0; i < 1024 * 1024; ++i) {
        response += static_cast<char>('A' + i % 26);
    }

    std::string received;

    // Receive data concurrently to avoid blocking the sender
    std::thread receiver([&]() {
        received = receive_test_data(sockets[1]);
    });

    bool success = send_response(sockets[0], response);

    shutdown(sockets[0], SHUT_WR);

    receiver.join();

    assert(success);
    assert(received.size() == response.size());
    assert(received == response);

    close_socket_pair(sockets);
}

void test_send_invalid_socket() {
    bool result = send_response(-1, "Hello");

    assert(!result);
}

void test_send_disconnected_client() {
    int sockets[2];
    create_socket_pair(sockets);

    // Disconnect the receiving socket
    close(sockets[1]);

    bool result = send_response(sockets[0], "Hello");

    assert(!result);

    close(sockets[0]);
}

// ==================== Main ====================

int main() {
    // Receive tests
    test_complete_request();
    test_large_request();
    test_split_header_terminator();

    test_client_disconnection();
    test_incomplete_request();

    test_oversized_request();
    test_exact_header_size_limit();
    test_oversized_complete_headers();

    test_invalid_socket();

    // Send tests
    test_send_response();
    test_send_empty_response();
    test_send_binary_response();
    test_send_large_response();
    test_send_invalid_socket();
    test_send_disconnected_client();

    std::cout << "All socket I/O tests passed!\n";

    return 0;
}