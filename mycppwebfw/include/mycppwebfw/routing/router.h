#pragma once

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "mycppwebfw/http/request.h"
#include "mycppwebfw/http/response.h"

namespace mycppwebfw
{
namespace routing
{

// Forward declaration
class RouteGroup;

using HttpHandler = std::function<void(http::Request&, http::Response&)>;

enum class NodeType
{
    STATIC,
    PARAMETER,
    WILDCARD
};

/**
 * @brief Route information for named routes
 */
struct RouteInfo
{
    std::string method;
    std::string path;
    std::string name;
    std::vector<std::string> param_names; // Parameter names in the route
};

struct TrieNode
{
    std::string part;
    NodeType type;
    std::unordered_map<std::string, std::shared_ptr<TrieNode>> children;
    HttpHandler handler = nullptr;
    std::vector<HttpHandler> middlewares;
    bool is_wildcard = false;
    bool is_optional = false;
    std::string default_value;
    std::string route_name; // Name for reverse URL generation

    TrieNode(const std::string& part, NodeType type) : part(part), type(type)
    {
    }
};

class Router
{
public:
    Router();
    ~Router();

    /**
     * @brief Add a route with optional name
     * 
     * @param method HTTP method
     * @param path Route path
     * @param handler Route handler
     * @param name Optional route name for reverse URL generation
     * @param middlewares Route-specific middlewares
     */
    void add_route(const std::string& method, const std::string& path,
                   HttpHandler handler, const std::string& name = "",
                   const std::vector<HttpHandler>& middlewares = {});

    /**
     * @brief Create a route group
     * 
     * @param prefix URL prefix for the group
     * @param middlewares Middlewares to apply to all routes in the group
     * @param callback Function to configure the group
     */
    void group(const std::string& prefix,
               const std::vector<HttpHandler>& middlewares,
               std::function<void(RouteGroup&)> callback);

    /**
     * @brief Create a route group with only prefix
     */
    void group(const std::string& prefix,
               std::function<void(RouteGroup&)> callback);

    /**
     * @brief Generate URL for a named route
     * 
     * @param name Route name
     * @param params Parameters to substitute in the route
     * @return std::string Generated URL
     * @throws std::runtime_error if route name not found
     */
    std::string url_for(const std::string& name,
                        const std::unordered_map<std::string, std::string>& params = {}) const;

    /**
     * @brief Check if a named route exists
     * 
     * @param name Route name
     * @return true if route exists, false otherwise
     */
    bool has_route(const std::string& name) const;

    /**
     * @brief Get all named routes
     * 
     * @return const std::unordered_map<std::string, RouteInfo>& Map of route names to route info
     */
    const std::unordered_map<std::string, RouteInfo>& get_named_routes() const
    {
        return named_routes_;
    }

    struct MatchResult
    {
        HttpHandler handler;
        std::vector<HttpHandler> middlewares;
        std::vector<std::string> allowed_methods;
    };

    MatchResult
    match_route(http::Request& request,
                std::unordered_map<std::string, std::string>& params);

private:
    std::unordered_map<std::string, std::shared_ptr<TrieNode>> trees;
    std::unordered_map<std::string, RouteInfo> named_routes_; ///< Map of route names to route info

    /**
     * @brief Extract parameter names from a route path
     * 
     * @param path Route path
     * @return std::vector<std::string> List of parameter names
     */
    std::vector<std::string> extract_param_names(const std::string& path) const;

    friend class RouteGroup; // Allow RouteGroup to access private members
};

}  // namespace routing
}  // namespace mycppwebfw
