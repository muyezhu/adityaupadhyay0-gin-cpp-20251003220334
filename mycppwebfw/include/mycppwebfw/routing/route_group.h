#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "mycppwebfw/http/request.h"
#include "mycppwebfw/http/response.h"
#include "mycppwebfw/routing/router.h"

namespace mycppwebfw
{
namespace routing
{

class Router;

class RouteGroup
{
public:
    RouteGroup(Router& router, const std::string& prefix,
               const std::vector<HttpHandler>& middlewares);

    void add_route(const std::string& method, const std::string& path,
                   HttpHandler handler,
                   const std::vector<HttpHandler>& middlewares = {},
                   const std::string& name = "");

    void get(const std::string& path, HttpHandler handler,
             const std::vector<HttpHandler>& middlewares = {},
             const std::string& name = "");
    void post(const std::string& path, HttpHandler handler,
              const std::vector<HttpHandler>& middlewares = {},
              const std::string& name = "");
    void put(const std::string& path, HttpHandler handler,
             const std::vector<HttpHandler>& middlewares = {},
             const std::string& name = "");
    void del(const std::string& path, HttpHandler handler,
             const std::vector<HttpHandler>& middlewares = {},
             const std::string& name = "");
    void patch(const std::string& path, HttpHandler handler,
               const std::vector<HttpHandler>& middlewares = {},
               const std::string& name = "");

    RouteGroup group(const std::string& prefix,
                     const std::vector<HttpHandler>& middlewares = {});

private:
    Router& m_router;
    std::string m_prefix;
    std::vector<HttpHandler> m_middlewares;
};

}  // namespace routing
}  // namespace mycppwebfw