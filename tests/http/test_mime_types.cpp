#include "http/mime_types.h"

#include <cassert>
#include <iostream>

void test_known_extensions() {
    assert(get_mime_type("index.html") == "text/html");
    assert(get_mime_type("style.css") == "text/css");
    assert(get_mime_type("script.js") == "text/javascript");
    assert(get_mime_type("logo.png") == "image/png");
    assert(get_mime_type("photo.jpg") == "image/jpeg");
    assert(get_mime_type("data.json") == "application/json");
}

void test_unknown_extensions() {
    assert(get_mime_type("file.xyz") == "application/octet-stream");
    assert(get_mime_type("README") == "application/octet-stream");
    assert(get_mime_type("") == "application/octet-stream");
}

void test_nested_paths() {
    assert(get_mime_type("www/css/style.css") == "text/css");
    assert(get_mime_type("www/images/logo.png") == "image/png");
}

int main() {
    test_known_extensions();
    test_unknown_extensions();
    test_nested_paths();

    std::cout << "All MIME type tests passed!\n";

    return 0;
}