#include "mycppwebfw/routing/router.h"

#include <sstream>
#include <stdexcept>
#include <utility>

#include "mycppwebfw/routing/route_matcher.h"
#include "utils/logger.h"

namespace mycppwebfw
{
namespace routing
{

Router::Router() = default;

Router::~Router() = default;

void Router::add_route(const std::string& method, const std::string& path,
                       HttpHandler handler, const MiddlewareList& middlewares,
                       const std::string& name)
{
    add_route_internal(method, path, std::move(handler), middlewares, name);
}

void Router::group(const std::string& prefix, const MiddlewareList& middlewares,
                   const std::function<void(RouteGroup&)>& callback,
                   const std::string& name_prefix)
{
    MiddlewareList aggregated_middlewares = middlewares;
    RouteGroup group(*this, prefix, aggregated_middlewares, name_prefix);
    mycppwebfw::utils::Logger::log(
        mycppwebfw::utils::LogLevel::DEBUG,
        "Registering route group with prefix: " + group.prefix() +
            ", middleware count: " +
            std::to_string(group.middlewares().size()) +
            ", name prefix: " + group.name_prefix());
    callback(group);
}

Router::MatchResult
Router::match_route(http::Request& request,
                    std::unordered_map<std::string, std::string>& params)
{
    std::string original_method = request.get_method();
    std::string effective_method = original_method;
    auto override_header = request.get_header("X-HTTP-Method-Override");
    if (!override_header.empty())
    {
        effective_method = override_header;
        mycppwebfw::utils::Logger::log(
            mycppwebfw::utils::LogLevel::DEBUG,
            "Method overridden by X-HTTP-Method-Override header to: " +
                effective_method);
    }
    else
    {
        auto query_params = request.get_query_params();
        if (query_params.count("_method"))
        {
            effective_method = query_params.at("_method");
            mycppwebfw::utils::Logger::log(
                mycppwebfw::utils::LogLevel::DEBUG,
                "Method overridden by _method query parameter to: " +
                    effective_method);
        }
    }

    mycppwebfw::utils::Logger::log(mycppwebfw::utils::LogLevel::INFO,
                                   "Matching route: " + effective_method + " " +
                                       request.get_path());

    MatchResult result;
    if (trees.find(effective_method) != trees.end())
    {
        auto node = RouteMatcher::match(trees[effective_method],
                                        request.get_path(), params);
        if (node)
        {
            mycppwebfw::utils::Logger::log(mycppwebfw::utils::LogLevel::INFO,
                                           "Route matched");
            result.handler = node->handler;
            result.middlewares = node->middlewares;
            std::ostringstream middleware_order;
            for (size_t index = 0; index < result.middlewares.size(); ++index)
            {
                middleware_order << index;
                if (index + 1 < result.middlewares.size())
                {
                    middleware_order << ",";
                }
            }
            mycppwebfw::utils::Logger::log(
                mycppwebfw::utils::LogLevel::DEBUG,
                "Resolved middleware chain length: " +
                    std::to_string(result.middlewares.size()) +
                    (result.middlewares.empty()
                         ? std::string{}
                         : ", execution order indexes: " +
                               middleware_order.str()));
            return result;
        }
    }

    mycppwebfw::utils::Logger::log(mycppwebfw::utils::LogLevel::WARNING,
                                   "Route not found for method: " +
                                       effective_method);

    for (const auto& [tree_method, tree] : trees)
    {
        if (tree_method != effective_method)
        {
            std::unordered_map<std::string, std::string> temp_params;
            if (RouteMatcher::match(tree, request.get_path(), temp_params))
            {
                result.allowed_methods.push_back(tree_method);
            }
        }
    }

    if (!result.allowed_methods.empty())
    {
        mycppwebfw::utils::Logger::log(
            mycppwebfw::utils::LogLevel::WARNING,
            "Path found for other methods, returning 405");
        result.handler = [](http::Request&, http::Response& res)
        { res.status = http::Response::StatusCode::bad_request; };
    }
    else
    {
        mycppwebfw::utils::Logger::log(mycppwebfw::utils::LogLevel::WARNING,
                                       "No route found for path");
    }

    return result;
}

std::string Router::url_for(
    const std::string& name,
    const std::unordered_map<std::string, std::string>& params) const
{
    auto it = named_routes.find(name);
    if (it == named_routes.end())
    {
        throw std::out_of_range("Route name not found: " + name);
    }

    std::vector<std::string> resolved_segments;
    for (const auto& segment : it->second.segments)
    {
        switch (segment.type)
        {
        case NodeType::STATIC:
            resolved_segments.push_back(segment.part);
            break;
        case NodeType::PARAMETER:
        {
            auto param_it = params.find(segment.part);
            if (param_it != params.end())
            {
                resolved_segments.push_back(param_it->second);
            }
            else if (!segment.default_value.empty())
            {
                resolved_segments.push_back(segment.default_value);
            }
            else if (!segment.optional)
            {
                throw std::invalid_argument("Missing required parameter: " +
                                            segment.part);
            }
            break;
        }
        case NodeType::WILDCARD:
        {
            auto param_it = params.find(segment.part);
            if (param_it == params.end())
            {
                throw std::invalid_argument("Missing wildcard parameter: " +
                                            segment.part);
            }
            resolved_segments.push_back(param_it->second);
            break;
        }
        }
    }

    std::string url = build_path_from_segments(resolved_segments);
    mycppwebfw::utils::Logger::log(mycppwebfw::utils::LogLevel::DEBUG,
                                   "Generated URL for name '" + name +
                                       "': " + url);
    return url;
}

void Router::add_route_internal(const std::string& method,
                                const std::string& path, HttpHandler handler,
                                const MiddlewareList& middlewares,
                                const std::string& name)
{
    if (trees.find(method) == trees.end())
    {
        trees[method] = std::make_shared<TrieNode>("", NodeType::STATIC);
    }

    std::vector<std::string> segments = split_path(path);
    std::shared_ptr<TrieNode> current = trees[method];
    std::vector<RouteSegment> route_segments;

    for (const auto& seg : segments)
    {
        RouteSegment parsed = parse_segment(seg);
        route_segments.push_back(parsed);
        std::string key = parsed.part;
        if (parsed.type == NodeType::STATIC)
        {
            key = seg;
        }

        if (current->children.find(key) == current->children.end())
        {
            current->children[key] =
                std::make_shared<TrieNode>(key, parsed.type);
        }

        if (parsed.type == NodeType::WILDCARD)
        {
            current->is_wildcard = true;
        }

        current = current->children[key];

        if (parsed.type == NodeType::PARAMETER)
        {
            current->is_optional = parsed.optional;
            current->default_value = parsed.default_value;
        }
    }

    current->handler = std::move(handler);
    current->middlewares = middlewares;

    const std::string normalized_path = build_path_from_segments(segments);

    if (!name.empty())
    {
        if (named_routes.find(name) != named_routes.end())
        {
            throw std::invalid_argument("Route name already registered: " +
                                        name);
        }
        NamedRoute named_route{method, normalized_path,
                               std::move(route_segments)};
        named_routes.emplace(name, std::move(named_route));
    }

    mycppwebfw::utils::Logger::log(
        mycppwebfw::utils::LogLevel::DEBUG,
        "Registered route [" + method + "] " + normalized_path +
            ", middleware chain length: " + std::to_string(middlewares.size()) +
            (name.empty() ? std::string{} : ", name: " + name));
}

std::vector<std::string> Router::split_path(const std::string& path)
{
    std::stringstream ss(path);
    std::string segment;
    std::vector<std::string> segments;
    while (std::getline(ss, segment, '/'))
    {
        if (!segment.empty())
        {
            segments.push_back(segment);
        }
    }
    return segments;
}

std::string
Router::build_path_from_segments(const std::vector<std::string>& segments)
{
    if (segments.empty())
    {
        return "/";
    }

    std::string path;
    for (const auto& segment : segments)
    {
        path += "/" + segment;
    }
    return path;
}

Router::RouteSegment Router::parse_segment(const std::string& segment)
{
    RouteSegment parsed{NodeType::STATIC, segment, false, {}};
    if (segment.empty())
    {
        return parsed;
    }

    if (segment.front() == ':')
    {
        parsed.type = NodeType::PARAMETER;
        parsed.part = segment.substr(1);
        auto equals_pos = parsed.part.find('=');
        if (equals_pos != std::string::npos)
        {
            parsed.default_value = parsed.part.substr(equals_pos + 1);
            parsed.part = parsed.part.substr(0, equals_pos);
            parsed.optional = true;
        }
        if (!parsed.part.empty() && parsed.part.back() == '?')
        {
            parsed.optional = true;
            parsed.part.pop_back();
        }
    }
    else if (segment.front() == '*')
    {
        parsed.type = NodeType::WILDCARD;
        parsed.part = segment.substr(1);
    }

    return parsed;
}

std::string Router::combine_paths(const std::string& base,
                                  const std::string& relative) const
{
    std::vector<std::string> base_segments = split_path(base);
    std::vector<std::string> relative_segments = split_path(relative);

    base_segments.insert(base_segments.end(), relative_segments.begin(),
                         relative_segments.end());

    return build_path_from_segments(base_segments);
}

}  // namespace routing
}  // namespace mycppwebfw
