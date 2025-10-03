#include "mycppwebfw/routing/route_group.h"
#include "mycppwebfw/routing/router.h"
#include "utils/logger.h"
#include <algorithm>

namespace mycppwebfw
{
namespace routing
{

RouteGroup::RouteGroup(Router& router, const std::string& prefix,
                       const std::vector<HttpHandler>& middlewares)
    : router_(router), prefix_(normalize_path(prefix)), middlewares_(middlewares)
{
    mycppwebfw::utils::Logger::log(
        mycppwebfw::utils::LogLevel::DEBUG,
        "Created route group with prefix: " + prefix_ +
            ", middlewares count: " + std::to_string(middlewares_.size()));
}

void RouteGroup::GET(const std::string& path, HttpHandler handler,
                     const std::string& name,
                     const std::vector<HttpHandler>& middlewares)
{
    add_route("GET", path, handler, name, middlewares);
}

void RouteGroup::POST(const std::string& path, HttpHandler handler,
                      const std::string& name,
                      const std::vector<HttpHandler>& middlewares)
{
    add_route("POST", path, handler, name, middlewares);
}

void RouteGroup::PUT(const std::string& path, HttpHandler handler,
                     const std::string& name,
                     const std::vector<HttpHandler>& middlewares)
{
    add_route("PUT", path, handler, name, middlewares);
}

void RouteGroup::DELETE(const std::string& path, HttpHandler handler,
                        const std::string& name,
                        const std::vector<HttpHandler>& middlewares)
{
    add_route("DELETE", path, handler, name, middlewares);
}

void RouteGroup::PATCH(const std::string& path, HttpHandler handler,
                       const std::string& name,
                       const std::vector<HttpHandler>& middlewares)
{
    add_route("PATCH", path, handler, name, middlewares);
}

void RouteGroup::HEAD(const std::string& path, HttpHandler handler,
                      const std::string& name,
                      const std::vector<HttpHandler>& middlewares)
{
    add_route("HEAD", path, handler, name, middlewares);
}

void RouteGroup::OPTIONS(const std::string& path, HttpHandler handler,
                         const std::string& name,
                         const std::vector<HttpHandler>& middlewares)
{
    add_route("OPTIONS", path, handler, name, middlewares);
}

void RouteGroup::add_route(const std::string& method, const std::string& path,
                           HttpHandler handler, const std::string& name,
                           const std::vector<HttpHandler>& middlewares)
{
    // Combine group prefix with route path
    std::string full_path = prefix_ + normalize_path(path);
    
    // Merge middlewares: group middlewares first, then route-specific middlewares
    std::vector<HttpHandler> merged_middlewares = merge_middlewares(middlewares_, middlewares);
    
    mycppwebfw::utils::Logger::log(
        mycppwebfw::utils::LogLevel::DEBUG,
        "Adding route to group: " + method + " " + full_path +
            (name.empty() ? "" : " (name: " + name + ")") +
            ", total middlewares: " + std::to_string(merged_middlewares.size()));
    
    // Add the route to the router
    router_.add_route(method, full_path, handler, name, merged_middlewares);
}

void RouteGroup::group(const std::string& prefix,
                       const std::vector<HttpHandler>& middlewares,
                       std::function<void(RouteGroup&)> callback)
{
    // Create nested group with combined prefix and middlewares
    std::string nested_prefix = prefix_ + normalize_path(prefix);
    std::vector<HttpHandler> nested_middlewares = merge_middlewares(middlewares_, middlewares);
    
    mycppwebfw::utils::Logger::log(
        mycppwebfw::utils::LogLevel::DEBUG,
        "Creating nested group with prefix: " + nested_prefix +
            ", parent middlewares: " + std::to_string(middlewares_.size()) +
            ", additional middlewares: " + std::to_string(middlewares.size()) +
            ", total middlewares: " + std::to_string(nested_middlewares.size()));
    
    RouteGroup nested_group(router_, nested_prefix, nested_middlewares);
    callback(nested_group);
}

void RouteGroup::group(const std::string& prefix,
                       std::function<void(RouteGroup&)> callback)
{
    group(prefix, {}, callback);
}

void RouteGroup::use(HttpHandler middleware)
{
    middlewares_.push_back(middleware);
    
    mycppwebfw::utils::Logger::log(
        mycppwebfw::utils::LogLevel::DEBUG,
        "Added middleware to group " + prefix_ +
            ", total middlewares: " + std::to_string(middlewares_.size()));
}

std::vector<HttpHandler>
RouteGroup::merge_middlewares(const std::vector<HttpHandler>& parent,
                               const std::vector<HttpHandler>& child) const
{
    std::vector<HttpHandler> merged;
    merged.reserve(parent.size() + child.size());
    
    // Parent middlewares execute first
    merged.insert(merged.end(), parent.begin(), parent.end());
    // Then child middlewares
    merged.insert(merged.end(), child.begin(), child.end());
    
    return merged;
}

std::string RouteGroup::normalize_path(const std::string& path) const
{
    if (path.empty() || path == "/")
    {
        return "";
    }
    
    std::string normalized = path;
    
    // Ensure path starts with /
    if (normalized[0] != '/')
    {
        normalized = "/" + normalized;
    }
    
    // Remove trailing slash (except for root)
    if (normalized.length() > 1 && normalized.back() == '/')
    {
        normalized.pop_back();
    }
    
    return normalized;
}

}  // namespace routing
}  // namespace mycppwebfw