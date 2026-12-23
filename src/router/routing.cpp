#include "router/routing.h"

static std::unordered_map<std::string, std::string> routes = {
        {"/", "index.html"},
        {"/index", "index.html"},
        {"/about", "about.html"},
        {"/contact", "contact.html"},
        {"/css/style.css", "css/style.css"},
        {"/images/logo.png", "images/logo.png"}
};  

std::string routing_path(const std::string& base_path) {
    std::cout<<"Routing path for base_path: " << base_path << std::endl;
    auto it = routes.find(base_path);
    if (it != routes.end()) {
        return it->second;
    }
    return ""; // Return an empty string if the path is not found
}