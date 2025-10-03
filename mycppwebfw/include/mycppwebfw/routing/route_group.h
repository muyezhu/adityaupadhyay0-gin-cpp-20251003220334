#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "mycppwebfw/http/request.h"
#include "mycppwebfw/http/response.h"

namespace mycppwebfw
{
namespace routing
{

// Forward declarations
class Router;
using HttpHandler = std::function<void(http::Request&, http::Response&)>;

/**
 * @brief RouteGroup represents a collection of routes with common prefix and middlewares
 * 
 * This class enables modular organization of routes with:
 * - Common prefix for all routes in the group
 * - Shared middleware that applies to all routes
 * - Support for nested groups
 * - Route naming for reverse URL generation
 */
class RouteGroup
{
public:
    /**
     * @brief Construct a new Route Group
     * 
     * @param router Reference to the parent router
     * @param prefix URL prefix for this group (e.g., "/api/v1")
     * @param middlewares Middleware functions to apply to all routes in this group
     */
    RouteGroup(Router& router, const std::string& prefix,
               const std::vector<HttpHandler>& middlewares = {});

    /**
     * @brief Add a GET route to this group
     * 
     * @param path Relative path within the group
     * @param handler Route handler function
     * @param name Optional route name for reverse URL generation
     * @param middlewares Additional route-specific middlewares
     */
    void GET(const std::string& path, HttpHandler handler,
             const std::string& name = "",
             const std::vector<HttpHandler>& middlewares = {});

    /**
     * @brief Add a POST route to this group
     */
    void POST(const std::string& path, HttpHandler handler,
              const std::string& name = "",
              const std::vector<HttpHandler>& middlewares = {});

    /**
     * @brief Add a PUT route to this group
     */
    void PUT(const std::string& path, HttpHandler handler,
             const std::string& name = "",
             const std::vector<HttpHandler>& middlewares = {});

    /**
     * @brief Add a DELETE route to this group
     */
    void DELETE(const std::string& path, HttpHandler handler,
                const std::string& name = "",
                const std::vector<HttpHandler>& middlewares = {});

    /**
     * @brief Add a PATCH route to this group
     */
    void PATCH(const std::string& path, HttpHandler handler,
               const std::string& name = "",
               const std::vector<HttpHandler>& middlewares = {});

    /**
     * @brief Add a HEAD route to this group
     */
    void HEAD(const std::string& path, HttpHandler handler,
              const std::string& name = "",
              const std::vector<HttpHandler>& middlewares = {});

    /**
     * @brief Add a OPTIONS route to this group
     */
    void OPTIONS(const std::string& path, HttpHandler handler,
                 const std::string& name = "",
                 const std::vector<HttpHandler>& middlewares = {});

    /**
     * @brief Add a route with custom HTTP method
     * 
     * @param method HTTP method (GET, POST, PUT, etc.)
     * @param path Relative path within the group
     * @param handler Route handler function
     * @param name Optional route name for reverse URL generation
     * @param middlewares Additional route-specific middlewares
     */
    void add_route(const std::string& method, const std::string& path,
                   HttpHandler handler, const std::string& name = "",
                   const std::vector<HttpHandler>& middlewares = {});

    /**
     * @brief Create a nested group within this group
     * 
     * @param prefix Additional prefix for the nested group
     * @param middlewares Additional middlewares for the nested group
     * @param callback Function to configure the nested group
     */
    void group(const std::string& prefix,
               const std::vector<HttpHandler>& middlewares,
               std::function<void(RouteGroup&)> callback);

    /**
     * @brief Create a nested group with only prefix
     */
    void group(const std::string& prefix,
               std::function<void(RouteGroup&)> callback);

    /**
     * @brief Add middleware to this group (applies to all subsequent routes)
     * 
     * @param middleware Middleware function to add
     */
    void use(HttpHandler middleware);

    /**
     * @brief Get the full prefix path for this group
     * 
     * @return std::string The complete prefix including parent groups
     */
    std::string get_prefix() const { return prefix_; }

    /**
     * @brief Get all middlewares for this group
     * 
     * @return const std::vector<HttpHandler>& Middleware chain
     */
    const std::vector<HttpHandler>& get_middlewares() const
    {
        return middlewares_;
    }

private:
    Router& router_;                       ///< Reference to the parent router
    std::string prefix_;                   ///< URL prefix for this group
    std::vector<HttpHandler> middlewares_; ///< Middleware chain for this group

    /**
     * @brief Merge parent and child middlewares
     * 
     * @param parent Parent middleware chain
     * @param child Child middleware chain
     * @return std::vector<HttpHandler> Merged middleware chain
     */
    std::vector<HttpHandler>
    merge_middlewares(const std::vector<HttpHandler>& parent,
                      const std::vector<HttpHandler>& child) const;

    /**
     * @brief Normalize path by ensuring proper slash handling
     * 
     * @param path Path to normalize
     * @return std::string Normalized path
     */
    std::string normalize_path(const std::string& path) const;
};

}  // namespace routing
}  // namespace mycppwebfw