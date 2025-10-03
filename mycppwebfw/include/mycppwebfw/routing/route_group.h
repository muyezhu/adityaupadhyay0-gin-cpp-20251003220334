#pragma once

#include <functional>
#include <string>
#include <vector>

#include "mycppwebfw/routing/handler_types.h"

namespace mycppwebfw
{
namespace routing
{

class Router;

class RouteGroup
{
public:
    RouteGroup(Router& router, std::string prefix, MiddlewareList middlewares,
               std::string name_prefix = "");

    void add_route(const std::string& method, const std::string& path,
                   HttpHandler handler, const MiddlewareList& middlewares = {},
                   const std::string& name = "");

    void group(const std::string& prefix, const MiddlewareList& middlewares,
               const std::function<void(RouteGroup&)>& callback,
               const std::string& name_prefix = "");

    const std::string& prefix() const
    {
        return prefix_;
    }
    const MiddlewareList& middlewares() const
    {
        return middlewares_;
    }
    const std::string& name_prefix() const
    {
        return name_prefix_;
    }

private:
    Router& router_;
    std::string prefix_;
    MiddlewareList middlewares_;
    std::string name_prefix_;
};

}  // namespace routing
}  // namespace mycppwebfw
