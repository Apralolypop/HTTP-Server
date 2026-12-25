#include "http/http_status.h"

#include <cassert>
#include <iostream>

void test_status_codes() {
    assert(static_cast<int>(HTTPStatus::OK) == 200);
    assert(static_cast<int>(HTTPStatus::BAD_REQUEST) == 400);
    assert(static_cast<int>(HTTPStatus::FORBIDDEN) == 403);
    assert(static_cast<int>(HTTPStatus::NOT_FOUND) == 404);
    assert(static_cast<int>(HTTPStatus::METHOD_NOT_ALLOWED) == 405);
    assert(static_cast<int>(HTTPStatus::INTERNAL_SERVER_ERROR) == 500);
}

void test_reason_phrases() {
    assert(status_to_string(HTTPStatus::OK) == "OK");
    assert(status_to_string(HTTPStatus::BAD_REQUEST) == "Bad Request");
    assert(status_to_string(HTTPStatus::FORBIDDEN) == "Forbidden");
    assert(status_to_string(HTTPStatus::NOT_FOUND) == "Not Found");
    assert(status_to_string(HTTPStatus::METHOD_NOT_ALLOWED) == "Method Not Allowed");
    assert(status_to_string(HTTPStatus::INTERNAL_SERVER_ERROR) == "Internal Server Error");
}

int main() {
    test_status_codes();
    test_reason_phrases();

    std::cout << "All HTTP status tests passed!\n";

    return 0;
}