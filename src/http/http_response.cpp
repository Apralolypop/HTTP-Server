#include "http/http_response.h"
#include "http/http_status.h"

std::string build_response(const HTTPStatus& status, const std::string& body, const std::string& content_type) {
    std::string response =
        "HTTP/1.1 " + std::to_string(static_cast<int>(status)) + " " + status_to_string(status) + "\r\n"
        "Content-Type: " + content_type + "\r\n"
        "Content-Length: " + std::to_string(body.size()) + "\r\n"
        "Connection: close\r\n"
        "\r\n" +
        body;

    return response;
}