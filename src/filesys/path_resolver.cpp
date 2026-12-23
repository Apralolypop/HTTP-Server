#include "filesys/path_resolver.h"

#include <string>
#include <iostream>
#include <filesystem>

namespace fs = std::filesystem;

// Resolves the given base path to a corresponding file path in the "www" directory.

std::string resolve_path(const std::string& base_path) {
    fs::path root;
    fs::path resolved;
 
    if(base_path.empty()) {
        std::cerr << "Invalid base path: " << base_path << std::endl;
        return "";
    }

    fs::path relative_path(base_path);

    if(relative_path.is_absolute()) {
        std::cerr << "Absolute paths are not allowed: " << base_path << std::endl;
        return "";
    }
    // An absolute path is a path that starts from the root directory,
    // while a relative path is a path that starts from current directory.

    std::error_code ec;
    root = fs::weakly_canonical("www", ec);

    if (ec) {
        return "";
    }
    // Verify that the "www" directory exists and is a valid directory.

    resolved = fs::weakly_canonical(root / relative_path, ec);
    if (ec) {
        return "";
    }
    // Verify that the resolved path is within the "www" directory to prevent path traversal attacks.


    // Verify that the resolved path stays inside www.
    auto root_it = root.begin();
    auto resolved_it = resolved.begin();

    while (root_it != root.end()) {
        if (resolved_it == resolved.end() || *root_it != *resolved_it) {
            std::cerr << "Path outside document root\n";
            return "";
        }

        root_it++;
        resolved_it++;
    }
     
    return resolved.string();
}