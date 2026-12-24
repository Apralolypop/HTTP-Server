#ifndef HTTP_PARSER_H
#define HTTP_PARSER_H

#include <string>
#include <optional>
#include <sstream>
#include <iostream>
#include <unordered_map>

struct HTTPRequest {
    std::string method;
    std::string path;
    std::string version;
    std::unordered_map<std::string, std::string> headers;
};

std::optional<HTTPRequest> parse_request(const std::string& request);

#endif