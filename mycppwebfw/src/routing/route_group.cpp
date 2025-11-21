#include "mycppwebfw/routing/route_group.h"
#include "mycppwebfw/routing/router.h"
#include "utils/logger.h"
#include "routing/path_util.h" 

namespace mycppwebfw
{
namespace routing
{
  
using mycppwebfw::routing::detail::normalize_join;
  
RouteGroup::RouteGroup(Router& router, const std::string& prefix,
                       const std::vector<HttpHandler>& middlewares)
    : m_router(router), m_prefix(prefix), m_middlewares(middlewares)
{
    utils::Logger::log(utils::LogLevel::DEBUG,
                       "RouteGroup created with prefix: " + prefix);
}

void RouteGroup::add_route(const std::string& method, const std::string& path,
                           HttpHandler handler,
                           const std::vector<HttpHandler>& middlewares,
                           const std::string& name)
{
    std::string full_path = normalize_join(m_prefix, path);
    std::vector<HttpHandler> all_middlewares = m_middlewares;
    all_middlewares.insert(all_middlewares.end(), middlewares.begin(),
                           middlewares.end());

    utils::Logger::log(
        utils::LogLevel::DEBUG,
        "Registering route '" + full_path +
            "'. Group middlewares: " + std::to_string(m_middlewares.size()) +
            ", Route-specific middlewares: " +
            std::to_string(middlewares.size()) +
            ". Total: " + std::to_string(all_middlewares.size()));

    m_router.add_route(method, full_path, handler, all_middlewares, name);
}

void RouteGroup::get(const std::string& path, HttpHandler handler,
                     const std::vector<HttpHandler>& middlewares,
                     const std::string& name)
{
    add_route("GET", path, handler, middlewares, name);
}

void RouteGroup::post(const std::string& path, HttpHandler handler,
                      const std::vector<HttpHandler>& middlewares,
                      const std::string& name)
{
    add_route("POST", path, handler, middlewares, name);
}

void RouteGroup::put(const std::string& path, HttpHandler handler,
                     const std::vector<HttpHandler>& middlewares,
                     const std::string& name)
{
    add_route("PUT", path, handler, middlewares, name);
}

void RouteGroup::del(const std::string& path, HttpHandler handler,
                     const std::vector<HttpHandler>& middlewares,
                     const std::string& name)
{
    add_route("DELETE", path, handler, middlewares, name);
}

void RouteGroup::patch(const std::string& path, HttpHandler handler,
                       const std::vector<HttpHandler>& middlewares,
                       const std::string& name)
{
    add_route("PATCH", path, handler, middlewares, name);
}

RouteGroup RouteGroup::group(const std::string& prefix,
                             const std::vector<HttpHandler>& middlewares)
{
    std::string new_prefix = normalize_join(m_prefix, prefix);
    std::vector<HttpHandler> all_middlewares = m_middlewares;
    all_middlewares.insert(all_middlewares.end(), middlewares.begin(),
                           middlewares.end());
    return RouteGroup(m_router, new_prefix, all_middlewares);
}

}  // namespace routing
}  // namespace mycppwebfw