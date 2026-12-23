#include "http/mime_types.h"

#include <filesystem>
#include <string>
#include <unordered_map>

// Returns the MIME type based on the file extension of the given path.

std::string get_mime_type(const std::string& path) {
    static const std::unordered_map<std::string, std::string> mime_types = {
        {".html", "text/html"},
        {".htm", "text/html"},
        {".css", "text/css"},
        {".js", "text/javascript"},
        {".json", "application/json"},
        {".png", "image/png"},
        {".jpg", "image/jpeg"},
        {".jpeg", "image/jpeg"},
        {".gif", "image/gif"},
        {".svg", "image/svg+xml"},
        {".ico", "image/vnd.microsoft.icon"},
        {".txt", "text/plain"},
        {".pdf", "application/pdf"},
        {".zip", "application/zip"}
    };

    std::string extension = std::filesystem::path(path).extension().string();
    auto it = mime_types.find(extension);
    if (it != mime_types.end()) {
        return it->second;
    }

    return "application/octet-stream"; // Default MIME type for unknown extensions
}