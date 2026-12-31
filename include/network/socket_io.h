#pragma once

#include <string>
#include <optional>
#include <cstddef>

inline constexpr std::size_t MAX_HEADER_SIZE = 16 * 1024;
inline constexpr std::size_t MAX_BODY_SIZE = 16 * 1024 * 1024;

std::optional<std::string> receive_request(int client_fd);

bool send_response(int client_fd, const std::string& response);