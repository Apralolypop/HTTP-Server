#include "http/http_parser.h"
#include <cassert>
#include <iostream>

// ==================== Request Line ====================

void test_valid_request() {
    auto result = parse_request(
        "GET /index.html HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "\r\n"
    );

    assert(result.has_value());
    assert(result->method == "GET");
    assert(result->path == "/index.html");
    assert(result->version == "HTTP/1.1");
    assert(result->headers.at("host") == "localhost");
}

void test_invalid_method() {
    auto result = parse_request(
        "DELETE / HTTP/1.1\r\nHost: localhost\r\n\r\n"
    );

    assert(!result.has_value());
}

void test_invalid_version() {
    auto result = parse_request(
        "GET / HTTP/2.0\r\nHost: localhost\r\n\r\n"
    );

    assert(!result.has_value());
}

void test_missing_fields() {
    auto result = parse_request(
        "GET\r\nHost: localhost\r\n\r\n"
    );

    assert(!result.has_value());
}

void test_invalid_path() {
    auto result = parse_request(
        "GET index.html HTTP/1.1\r\nHost: localhost\r\n\r\n"
    );

    assert(!result.has_value());
}

void test_extra_field() {
    auto result = parse_request(
        "GET / HTTP/1.1 EXTRA\r\nHost: localhost\r\n\r\n"
    );

    assert(!result.has_value());
}

// ==================== Header Parsing ====================

void test_multiple_headers() {
    auto result = parse_request(
        "GET / HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "Accept: text/html\r\n"
        "Connection: close\r\n"
        "\r\n"
    );

    assert(result.has_value());
    assert(result->headers.size() == 3);
    assert(result->headers.at("host") == "localhost");
    assert(result->headers.at("accept") == "text/html");
    assert(result->headers.at("connection") == "close");
}

void test_header_case_normalization() {
    auto result = parse_request(
        "GET / HTTP/1.1\r\n"
        "HOST: localhost\r\n"
        "CoNtEnT-TyPe: text/html\r\n"
        "\r\n"
    );

    assert(result.has_value());
    assert(result->headers.at("host") == "localhost");
    assert(result->headers.at("content-type") == "text/html");
    assert(result->headers.count("HOST") == 0);
}

void test_header_whitespace() {
    auto result = parse_request(
        "GET / HTTP/1.1\r\n"
        "Host: \t localhost \t \r\n"
        "X-Custom: \t Hello World \t \r\n"
        "\r\n"
    );

    assert(result.has_value());
    assert(result->headers.at("host") == "localhost");
    assert(result->headers.at("x-custom") == "Hello World");
}

void test_empty_header_value() {
    auto result = parse_request(
        "GET / HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "X-Custom: \t \r\n"
        "\r\n"
    );

    assert(result.has_value());
    assert(result->headers.at("x-custom").empty());
}

void test_colon_in_header_value() {
    auto result = parse_request(
        "GET / HTTP/1.1\r\n"
        "Host: localhost:8080\r\n"
        "\r\n"
    );

    assert(result.has_value());
    assert(result->headers.at("host") == "localhost:8080");
}

// ==================== Invalid Headers ====================

void test_missing_colon() {
    auto result = parse_request(
        "GET / HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "Accept text/html\r\n"
        "\r\n"
    );

    assert(!result.has_value());
}

void test_empty_header_name() {
    auto result = parse_request(
        "GET / HTTP/1.1\r\n"
        "Host: localhost\r\n"
        ": invalid\r\n"
        "\r\n"
    );

    assert(!result.has_value());
}

void test_invalid_header_name() {
    assert(!parse_request(
        "GET / HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "Content Type: text/html\r\n"
        "\r\n"
    ).has_value());

    assert(!parse_request(
        "GET / HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "@Invalid: value\r\n"
        "\r\n"
    ).has_value());

    assert(!parse_request(
        "GET / HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "Accept : text/html\r\n"
        "\r\n"
    ).has_value());
}

void test_invalid_header_value() {
    assert(!parse_request(
        "GET / HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "X-Custom: hello\rworld\r\n"
        "\r\n"
    ).has_value());

    assert(!parse_request(
        "GET / HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "X-Custom: hello\x01world\r\n"
        "\r\n"
    ).has_value());
}

void test_null_character_in_header() {
    std::string request =
        "GET / HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "X-Custom: hello";

    request.push_back('\0');
    request += "world\r\n\r\n";

    assert(!parse_request(request).has_value());
}

// ==================== Duplicate Headers ====================

void test_duplicate_headers() {
    auto result = parse_request(
        "GET / HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "Host: example.com\r\n"
        "\r\n"
    );

    assert(!result.has_value());
}

void test_duplicate_headers_different_case() {
    auto result = parse_request(
        "GET / HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "HOST: example.com\r\n"
        "\r\n"
    );

    assert(!result.has_value());
}

void test_duplicate_optional_headers() {
    auto result = parse_request(
        "GET / HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "Accept: text/html\r\n"
        "Accept: application/json\r\n"
        "\r\n"
    );

    assert(!result.has_value());
}

// ==================== Host Validation ====================

void test_missing_host() {
    auto result = parse_request(
        "GET / HTTP/1.1\r\n"
        "Accept: text/html\r\n"
        "\r\n"
    );

    assert(!result.has_value());
}

void test_empty_host() {
    auto result = parse_request(
        "GET / HTTP/1.1\r\n"
        "Host:\r\n"
        "\r\n"
    );

    assert(!result.has_value());
}

void test_whitespace_only_host() {
    auto result = parse_request(
        "GET / HTTP/1.1\r\n"
        "Host: \t \r\n"
        "\r\n"
    );

    assert(!result.has_value());
}

// ==================== CRLF Validation ====================

void test_missing_header_terminator() {
    auto result = parse_request(
        "GET / HTTP/1.1\r\n"
        "Host: localhost\r\n"
    );

    assert(!result.has_value());
}

void test_invalid_request_line_ending() {
    auto result = parse_request(
        "GET / HTTP/1.1\n"
        "Host: localhost\r\n"
        "\r\n"
    );

    assert(!result.has_value());
}

void test_invalid_header_line_ending() {
    auto result = parse_request(
        "GET / HTTP/1.1\r\n"
        "Host: localhost\n"
        "\r\n"
    );

    assert(!result.has_value());
}

void test_invalid_header_terminator() {
    auto result = parse_request(
        "GET / HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "\n"
    );

    assert(!result.has_value());
}

void test_incomplete_crlf() {
    auto result = parse_request(
        "GET / HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "\r"
    );

    assert(!result.has_value());
}

void test_empty_request() {
    assert(!parse_request("").has_value());
}

// ==================== Main ====================

int main() {
    // Request line
    test_valid_request();
    test_invalid_method();
    test_invalid_version();
    test_missing_fields();
    test_invalid_path();
    test_extra_field();

    // Header parsing
    test_multiple_headers();
    test_header_case_normalization();
    test_header_whitespace();
    test_empty_header_value();
    test_colon_in_header_value();

    // Invalid headers
    test_missing_colon();
    test_empty_header_name();
    test_invalid_header_name();
    test_invalid_header_value();
    test_null_character_in_header();

    // Duplicate headers
    test_duplicate_headers();
    test_duplicate_headers_different_case();
    test_duplicate_optional_headers();

    // Host validation
    test_missing_host();
    test_empty_host();
    test_whitespace_only_host();

    // CRLF validation
    test_missing_header_terminator();
    test_invalid_request_line_ending();
    test_invalid_header_line_ending();
    test_invalid_header_terminator();
    test_incomplete_crlf();
    test_empty_request();

    std::cout << "All HTTP parser tests passed!\n";

    return 0;
}