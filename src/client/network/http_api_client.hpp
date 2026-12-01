#pragma once

#include "api_client.hpp"
#include <string>
#include <chrono>

namespace client {

class HttpApiClient : public IApiClient {
public:
    HttpApiClient(std::string host, uint16_t port, 
                  std::chrono::seconds timeout = std::chrono::seconds(5));

    ApiResult<common::AuthResponse> request_token(std::string_view username) override;

private:
    std::string host_;
    uint16_t port_;
    std::chrono::seconds timeout_;
};

}