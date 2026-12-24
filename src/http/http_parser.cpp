#include "http/http_parser.h"

#include <algorithm>
#include <cctype>
#include <sstream>

static bool parse_headers(std::istringstream& stream, HTTPRequest& req);
static bool is_valid_header_name(const std::string& name);
static bool is_valid_header_value(const std::string& value);


std::optional<HTTPRequest> parse_request(const std::string& request){
    HTTPRequest req;

    std::istringstream stream(request); // Creates a stream from the request string to read it line by line
    std::string request_line; // The first line of the request, which contains the method, path, and version    
    //Only accepts 1 trailing '\r' at the end of the request line, ignores "\n\r\n", it stops reading at the first "\n"

    if (!std::getline(stream, request_line)) { // Checks if the request line is empty or if there was an error reading it
        return std::nullopt;
    }

    if (request_line.empty() || request_line.back() != '\r'
        || stream.eof()) {
        return std::nullopt;
    }

    request_line.pop_back();

    std::istringstream line_stream(request_line); // Creates a new stream containing only the request line

    if(!(line_stream >> req.method >> req.path >> req.version)){ // Checks if the request line contains exactly three fields (method, path, version)
        return std::nullopt;
    }

    std::string extra;

    if (line_stream >> extra) { // Checks for extra fields in the request line
        return std::nullopt;
    }

    if(req.method != "GET") { // Temporarily only supports GET requests, but can be expanded to support other methods in the future
        return std::nullopt;
    }

    if(req.path.empty() || req.path[0] != '/') {
        return std::nullopt;
    }

    if(req.version != "HTTP/1.1") { // Temporarily only supports HTTP/1.1, but can be expanded to support other versions in the future  
        return std::nullopt;
    }

    if (!parse_headers(stream, req)) { // Parses the headers from the request
        return std::nullopt;
    }
    
    auto host = req.headers.find("host");

    if (host == req.headers.end() || host->second.empty()) {
        return std::nullopt;
    }

    return req;

}


static bool parse_headers(std::istringstream& stream, HTTPRequest& req){
    std::string header_line;
    while (std::getline(stream, header_line)) {
        
        if (header_line.empty() || header_line.back() != '\r'
            || stream.eof()) {
            return false;
        }

        header_line.pop_back();

        if (header_line.empty()) {
            return true;
        }

        size_t colon_pos = header_line.find(':'); // Finds the position of the colon in the header line
        if (colon_pos == std::string::npos || colon_pos == 0) { // Checks if the colon is present in the header line
            return false;
        }

        std::string header_name = header_line.substr(0, colon_pos); // Extracts the header name from the header line
        std::string header_value = header_line.substr(colon_pos + 1); // Extracts the header value from the header line

        if (!is_valid_header_name(header_name) || !is_valid_header_value(header_value)) { // Validates the header name and value
            return false;
        }

        // Normalize header name
        std::transform(header_name.begin(), header_name.end(), header_name.begin(),[](unsigned char c) {return std::tolower(c);});

        // Trim leading and trailing whitespace from the header value
        auto first = header_value.find_first_not_of(" \t");

        if (first == std::string::npos) {   
            header_value.clear();
        }
        else {
            auto last = header_value.find_last_not_of(" \t");

            header_value = header_value.substr(first, last - first + 1);
        }

        if(req.headers.find(header_name) != req.headers.end()) { // Checks if the header name is already present in the request object
            return false;
        }

        req.headers[header_name] = header_value; // Stores the header name and value in the request object
    }
    return false; // Returns false if the end of the stream is reached without encountering an empty line
}

static bool is_valid_header_name(const std::string& name) {
    if (name.empty()) {
        return false;
    }

    return std::all_of(name.begin(), name.end(),
        [](unsigned char c) {
            return (c >= 'a' && c <= 'z')
                || (c >= 'A' && c <= 'Z')
                || (c >= '0' && c <= '9')
                || std::string("!#$%&'*+-.^_`|~").find(c)
                    != std::string::npos;
        }
    );
}

static bool is_valid_header_value(const std::string& value) {
    return std::all_of(value.begin(), value.end(),
        [](unsigned char c) {
            return c == '\t' || (c >= 32 && c != 127);
        }
    );
}