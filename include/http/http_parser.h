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

    std::string body;
};

std::optional<HTTPRequest> parse_request_head(const std::string& request);

std::optional<HTTPRequest> parse_request(const std::string& request);

std::optional<std::size_t> get_content_length(const HTTPRequest& request);

#endif