#pragma once

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "mycppwebfw/http/request.h"
#include "mycppwebfw/http/response.h"
#include "mycppwebfw/routing/handler_types.h"
#include "mycppwebfw/routing/route_group.h"

namespace mycppwebfw
{
namespace routing
{

class RouteGroup;

enum class NodeType
{
    STATIC,
    PARAMETER,
    WILDCARD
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

    TrieNode(const std::string& part, NodeType type) : part(part), type(type)
    {
    }
};

class Router
{
public:
    Router();
    ~Router();

    void add_route(const std::string& method, const std::string& path,
                   HttpHandler handler, const MiddlewareList& middlewares = {},
                   const std::string& name = "");

    void group(const std::string& prefix, const MiddlewareList& middlewares,
               const std::function<void(RouteGroup&)>& callback,
               const std::string& name_prefix = "");

    struct MatchResult
    {
        HttpHandler handler;
        std::vector<HttpHandler> middlewares;
        std::vector<std::string> allowed_methods;
    };

    MatchResult
    match_route(http::Request& request,
                std::unordered_map<std::string, std::string>& params);

    std::string url_for(
        const std::string& name,
        const std::unordered_map<std::string, std::string>& params = {}) const;

private:
    friend class RouteGroup;

    struct RouteSegment
    {
        NodeType type;
        std::string part;
        bool optional = false;
        std::string default_value;
    };

    struct NamedRoute
    {
        std::string method;
        std::string path;
        std::vector<RouteSegment> segments;
    };

    void add_route_internal(const std::string& method, const std::string& path,
                            HttpHandler handler,
                            const MiddlewareList& middlewares,
                            const std::string& name);

    static std::vector<std::string> split_path(const std::string& path);
    static std::string
    build_path_from_segments(const std::vector<std::string>& segments);
    static RouteSegment parse_segment(const std::string& segment);
    std::string combine_paths(const std::string& base,
                              const std::string& relative) const;

    std::unordered_map<std::string, std::shared_ptr<TrieNode>> trees;
    std::unordered_map<std::string, NamedRoute> named_routes;
};

}  // namespace routing
}  // namespace mycppwebfw
