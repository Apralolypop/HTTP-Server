#include "http/http_status.h"

#include <string>
#include <stdio>

std::string status_to_string(HTTPStatus status) {
    switch (status) {
        case HTTPStatus::OK:
            return "OK";
        case HTTPStatus::BAD_REQUEST:
            return "Bad Request";
        case HTTPStatus::FORBIDDEN:
            return "Forbidden"; 
        case HTTPStatus::NOT_FOUND:
            return "Not Found";
        case HTTPStatus::METHOD_NOT_ALLOWED:
            return "Method Not Allowed";
        case HTTPStatus::REQUEST_TIMEOUT:
            return "Request Timeout";
        case HTTPStatus::CONTENT_TOO_LARGE:
            return "Content Too Large";
        case HTTPStatus::URI_TOO_LONG:
            return "URI Too Long";
        case HTTPStatus::UNSUPPORTED_MEDIA_TYPE:
            return "Unsupported Media Type";
        case HTTPStatus::REQUEST_HEADER_FIELDS_TOO_LARGE:
            return "Request Header Fields Too Large";
        case HTTPStatus::INTERNAL_SERVER_ERROR:
            return "Internal Server Error";
        case HTTPStatus::NOT_IMPLEMENTED:
            return "Not Implemented";
        case HTTPStatus::SERVICE_UNAVAILABLE:
            return "Service Unavailable";
        case HTTPStatus::HTTP_VERSION_NOT_SUPPORTED:
            return "HTTP Version Not Supported";
        default:
            return "Unknown Status";
    }
}