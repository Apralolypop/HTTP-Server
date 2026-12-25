#include "http/http_response.h"
#include "http/http_status.h"

#include <cassert>
#include <iostream>
#include <string>

void test_successful_response() {
    std::string response = build_response(
        HTTPStatus::OK, "Hello World!"
    );

    assert(response.find("HTTP/1.1 200 OK\r\n") == 0);
    assert(response.find("Content-Type: text/plain\r\n") != std::string::npos);
    assert(response.find("Content-Length: 12\r\n") != std::string::npos);
    assert(response.find("Connection: close\r\n") != std::string::npos);
    assert(response.find("\r\n\r\nHello World!") != std::string::npos);
}

void test_not_found_response() {
    std::string response = build_response(
        HTTPStatus::NOT_FOUND, "Page not found."
    );

    assert(response.find("HTTP/1.1 404 Not Found\r\n") == 0);
    assert(response.find("Content-Length: 15\r\n") != std::string::npos);
    assert(response.find("\r\n\r\nPage not found.") != std::string::npos);
}

void test_empty_body() {
    std::string response = build_response(HTTPStatus::OK, "");

    assert(response.find("Content-Length: 0\r\n") != std::string::npos);
    assert(response.find("\r\n\r\n") != std::string::npos);
}

void test_empty_body_has_no_content_after_headers() {
    std::string response = build_response(HTTPStatus::OK, "");

    auto pos = response.find("\r\n\r\n");

    assert(pos != std::string::npos);
    assert(pos + 4 == response.size());
}

void test_bad_request_response() {
    std::string response = build_response(
        HTTPStatus::BAD_REQUEST, "Invalid request."
    );

    assert(response.find("HTTP/1.1 400 Bad Request\r\n") == 0);
}

void test_internal_server_error_response() {
    std::string response = build_response(
        HTTPStatus::INTERNAL_SERVER_ERROR, "Server error."
    );

    assert(response.find("HTTP/1.1 500 Internal Server Error\r\n") == 0);
}

void test_custom_content_type() {
    std::string response = build_response(
        HTTPStatus::OK, "<h1>Hello</h1>", "text/html"
    );

    assert(response.find("Content-Type: text/html\r\n") != std::string::npos);
    assert(response.find("Content-Length: 14\r\n") != std::string::npos);
}

void test_binary_body() {
    std::string body("A\0B", 3);

    std::string response = build_response(
        HTTPStatus::OK, body, "application/octet-stream"
    );

    assert(response.find("Content-Length: 3\r\n") != std::string::npos);

    auto pos = response.find("\r\n\r\n");

    assert(pos != std::string::npos);
    assert(response.substr(pos + 4) == body);
}

int main() {
    test_successful_response();
    test_not_found_response();
    test_empty_body();
    test_empty_body_has_no_content_after_headers();
    test_bad_request_response();
    test_internal_server_error_response();
    test_custom_content_type();
    test_binary_body();

    std::cout << "All HTTP response tests passed!\n";

    return 0;
}