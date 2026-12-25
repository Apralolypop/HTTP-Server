#ifndef HTTP_RESPONSE_H
#define HTTP_RESPONSE_H

#include <string>

#include "http/http_status.h"

std::string build_response(const HTTPStatus& status, const std::string& body, const std::string& content_type = "text/plain");

#endif