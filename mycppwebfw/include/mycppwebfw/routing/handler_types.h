#pragma once

#include <functional>
#include <vector>

#include "mycppwebfw/http/request.h"
#include "mycppwebfw/http/response.h"

namespace mycppwebfw
{
namespace routing
{

using HttpHandler = std::function<void(http::Request&, http::Response&)>;
using MiddlewareList = std::vector<HttpHandler>;

}  // namespace routing
}  // namespace mycppwebfw
