#include "filesys/path_resolver.h"

#include <cassert>
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

int main() {
    // Test regular HTML pages
    assert(resolve_path("index.html") ==
           fs::weakly_canonical("www/index.html").string());

    assert(resolve_path("about.html") ==
           fs::weakly_canonical("www/about.html").string());

    assert(resolve_path("contact.html") ==
           fs::weakly_canonical("www/contact.html").string());

    // Test nested paths
    assert(resolve_path("css/style.css") ==
           fs::weakly_canonical("www/css/style.css").string());

    assert(resolve_path("images/logo.png") ==
           fs::weakly_canonical("www/images/logo.png").string());

    // Test path normalization
    assert(resolve_path("./index.html") ==
           fs::weakly_canonical("www/index.html").string());

    // Test empty paths
    assert(resolve_path("") == "");

    // Test absolute paths
    assert(resolve_path("/") == "");
    assert(resolve_path("/index.html") == "");
    assert(resolve_path("/etc/passwd") == "");

    // Test directory traversal
    assert(resolve_path("../secret.txt") == "");
    assert(resolve_path("../../secret.txt") == "");
    assert(resolve_path("css/../../secret.txt") == "");
    assert(resolve_path("../www_backup/index.html") == "");

    std::cout << "All path resolver tests passed!" << std::endl;

    return 0;
}