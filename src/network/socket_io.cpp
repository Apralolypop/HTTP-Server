#include "network/socket_io.h"

#include <sys/socket.h>
#include <cerrno>

#include "http/http_parser.h"
// Function definitions
std::optional<std::string> receive_request(int client_fd);
bool send_response(int client_fd, const std::string& response);


std::optional<std::string> receive_request(int client_fd) {
    char buffer[4096];
    std::string request;

    std::optional<std::size_t> expected_size = std::nullopt;

    while (true) {

        // Receive data from the client
        ssize_t bytes_received = recv(
            client_fd, buffer, sizeof(buffer), 0
        );

        // Client disconnected before completing the headers
        if (bytes_received == 0) {
            return std::nullopt;
        }

        // Handle receive errors
        if (bytes_received < 0) {
            if (errno == EINTR) {
                continue;
            }

            return std::nullopt;
        }

        // Append only the newly received bytes
        request.append(
            buffer,
            static_cast<std::size_t>(bytes_received)
        );
      
        if (!expected_size.has_value() && request.size() >= 4) {

            auto header_end = request.find("\r\n\r\n");

            if (header_end != std::string::npos) {

                // Include the four terminating characters
                if (header_end + 4 > MAX_HEADER_SIZE) {
                    return std::nullopt;
                }

                auto req = parse_request_head(request.substr(0, header_end + 4));

                if (!req.has_value()) {
                    return std::nullopt;
                }

                auto content_length = get_content_length(*req);

                if (content_length.has_value()) {
                    if (*content_length > MAX_BODY_SIZE) {
                        return std::nullopt;
                    }
                }
                else {
                    return std::nullopt;
                }

                expected_size = header_end + 4 + *content_length;
            }
        }   

        // Check whether the HTTP headers are complete
        if (expected_size.has_value() && request.size() >= expected_size.value()) {
            return request.substr(0, expected_size.value());
        }

        // Reject excessively large incomplete headers
        if (request.size() >= MAX_HEADER_SIZE && expected_size == std::nullopt) {
            return std::nullopt;
        }
    }
}

bool send_response(int client_fd, const std::string& response) {
    std::size_t bytes_sent = 0;

    while(bytes_sent < response.size()) {
        
        ssize_t result = send(client_fd, response.c_str() + bytes_sent, response.size() - bytes_sent, MSG_NOSIGNAL);

        if (result < 0) {
            if (errno == EINTR) {
                continue;
            }
            return false;
        }

        if (result == 0) {
            return false;
        }

        bytes_sent += result;
    }

    return true;
}