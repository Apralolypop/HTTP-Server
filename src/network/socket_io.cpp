#include "network/socket_io.h"

#include <sys/socket.h>
#include <cerrno>

// Function definitions
std::optional<std::string> receive_request(int client_fd);
bool send_response(int client_fd, const std::string& response);


std::optional<std::string> receive_request(int client_fd) {
    char buffer[4096];
    std::string request;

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

        // Check whether the HTTP headers are complete
        auto header_end = request.find("\r\n\r\n");

        if (header_end != std::string::npos) {

            // Include the four terminating characters
            if (header_end + 4 > MAX_HEADER_SIZE) {
                return std::nullopt;
            }

            return request;
        }

        // Reject excessively large incomplete headers
        if (request.size() >= MAX_HEADER_SIZE) {
            return std::nullopt;
        }
    }
}

bool send_response(int client_fd, const std::string& response) {
    ssize_t bytes_sent = 0;

    while(bytes_sent < static_cast<ssize_t>(response.size())) {
        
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