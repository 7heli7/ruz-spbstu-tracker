#pragma once

#include "api_result.hpp"
#include <common/auth_dto.hpp>
#include <string_view>

namespace client {

class IApiClient {
public:
    virtual ~IApiClient() = default;

    // POST /api/v1/auth/token
    virtual ApiResult<common::AuthResponse> request_token(std::string_view username) = 0;
};

}