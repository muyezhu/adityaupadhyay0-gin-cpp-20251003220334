#include "mycppwebfw/routing/router.h"
#include <sstream>
#include <stdexcept>
#include <regex>
#include "mycppwebfw/routing/route_matcher.h"
#include "mycppwebfw/routing/route_group.h"
#include "utils/logger.h"

namespace mycppwebfw
{
namespace routing
{

Router::Router()
{
}

Router::~Router()
{
}

void Router::add_route(const std::string& method, const std::string& path,
                       HttpHandler handler, const std::string& name,
                       const std::vector<HttpHandler>& middlewares)
{
    if (trees.find(method) == trees.end())
    {
        trees[method] = std::make_shared<TrieNode>("", NodeType::STATIC);
    }
    std::shared_ptr<TrieNode> root = trees[method];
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

    std::shared_ptr<TrieNode> current = root;
    for (const auto& seg : segments)
    {
        NodeType type = NodeType::STATIC;
        std::string part = seg;
        bool is_optional = false;
        std::string default_value;

        if (seg.front() == ':')
        {
            type = NodeType::PARAMETER;
            part = seg.substr(1);
            if (part.back() == '?')
            {
                is_optional = true;
                part.pop_back();
            }
            size_t equals_pos = part.find('=');
            if (equals_pos != std::string::npos)
            {
                default_value = part.substr(equals_pos + 1);
                part = part.substr(0, equals_pos);
                is_optional = true;
            }
        }
        else if (seg.front() == '*')
        {
            type = NodeType::WILDCARD;
            part = seg.substr(1);
            current->is_wildcard = true;
        }

        if (current->children.find(part) == current->children.end())
        {
            current->children[part] = std::make_shared<TrieNode>(part, type);
        }
        current = current->children[part];
        if (type == NodeType::PARAMETER)
        {
            current->is_optional = is_optional;
            current->default_value = default_value;
        }
    }
    current->handler = handler;
    current->middlewares = middlewares;
    current->route_name = name;
    
    // Store named route for reverse URL generation
    if (!name.empty())
    {
        if (named_routes_.find(name) != named_routes_.end())
        {
            mycppwebfw::utils::Logger::log(
                mycppwebfw::utils::LogLevel::WARNING,
                "Route name '" + name + "' already exists, overwriting");
        }
        
        RouteInfo info;
        info.method = method;
        info.path = path;
        info.name = name;
        info.param_names = extract_param_names(path);
        named_routes_[name] = info;
        
        mycppwebfw::utils::Logger::log(
            mycppwebfw::utils::LogLevel::DEBUG,
            "Registered named route: " + name + " -> " + method + " " + path);
    }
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
            mycppwebfw::utils::Logger::log(mycppwebfw::utils::LogLevel::INFO, "Route matched");
            result.handler = node->handler;
            result.middlewares = node->middlewares;
            return result;
        }
    }

    mycppwebfw::utils::Logger::log(mycppwebfw::utils::LogLevel::WARNING,
                       "Route not found for method: " + effective_method);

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
        mycppwebfw::utils::Logger::log(mycppwebfw::utils::LogLevel::WARNING,
                           "Path found for other methods, returning 405");
        result.handler = [](http::Request&, http::Response& res)
        { res.status = http::Response::StatusCode::bad_request; };
    }
    else
    {
        mycppwebfw::utils::Logger::log(mycppwebfw::utils::LogLevel::WARNING, "No route found for path");
    }

    return result;
}

void Router::group(const std::string& prefix,
                   const std::vector<HttpHandler>& middlewares,
                   std::function<void(RouteGroup&)> callback)
{
    mycppwebfw::utils::Logger::log(
        mycppwebfw::utils::LogLevel::DEBUG,
        "Creating route group with prefix: " + prefix +
            ", middlewares count: " + std::to_string(middlewares.size()));
    
    RouteGroup group(*this, prefix, middlewares);
    callback(group);
}

void Router::group(const std::string& prefix,
                   std::function<void(RouteGroup&)> callback)
{
    group(prefix, {}, callback);
}

std::string Router::url_for(const std::string& name,
                            const std::unordered_map<std::string, std::string>& params) const
{
    auto it = named_routes_.find(name);
    if (it == named_routes_.end())
    {
        throw std::runtime_error("Route with name '" + name + "' not found");
    }
    
    const RouteInfo& info = it->second;
    std::string url = info.path;
    
    // Replace parameters in the URL
    for (const auto& param_name : info.param_names)
    {
        auto param_it = params.find(param_name);
        if (param_it == params.end())
        {
            // Check if it's an optional parameter
            std::string optional_pattern = ":" + param_name + "\\?";
            std::string default_pattern = ":" + param_name + "=[^/]*";
            
            if (std::regex_search(url, std::regex(optional_pattern)))
            {
                // Remove optional parameter from URL
                url = std::regex_replace(url, std::regex("/" + optional_pattern), "");
            }
            else if (std::regex_search(url, std::regex(default_pattern)))
            {
                // Use default value (already in the URL, just remove the pattern)
                url = std::regex_replace(url, std::regex(":" + param_name + "=([^/]*)"),
                                          "$1");
            }
            else
            {
                throw std::runtime_error("Missing required parameter '" + param_name +
                                          "' for route '" + name + "'");
            }
        }
        else
        {
            // Replace parameter placeholder with actual value
            std::string placeholder = ":" + param_name;
            size_t pos = url.find(placeholder);
            if (pos != std::string::npos)
            {
                // Check if it's followed by optional or default markers
                size_t end_pos = pos + placeholder.length();
                if (end_pos < url.length())
                {
                    if (url[end_pos] == '?')
                    {
                        end_pos++; // Include the '?' in replacement
                    }
                    else if (url[end_pos] == '=')
                    {
                        // Find the end of default value
                        size_t slash_pos = url.find('/', end_pos);
                        end_pos = (slash_pos != std::string::npos) ? slash_pos : url.length();
                    }
                }
                url.replace(pos, end_pos - pos, param_it->second);
            }
        }
    }
    
    // Handle wildcard parameters
    for (const auto& [key, value] : params)
    {
        std::string wildcard = "*" + key;
        size_t pos = url.find(wildcard);
        if (pos != std::string::npos)
        {
            url.replace(pos, wildcard.length(), value);
        }
    }
    
    mycppwebfw::utils::Logger::log(
        mycppwebfw::utils::LogLevel::DEBUG,
        "Generated URL for route '" + name + "': " + url);
    
    return url;
}

bool Router::has_route(const std::string& name) const
{
    return named_routes_.find(name) != named_routes_.end();
}

std::vector<std::string> Router::extract_param_names(const std::string& path) const
{
    std::vector<std::string> param_names;
    std::regex param_regex(":([a-zA-Z_][a-zA-Z0-9_]*)(\\?|=[^/]*)?");
    std::regex wildcard_regex("\\*([a-zA-Z_][a-zA-Z0-9_]*)");
    
    // Extract regular parameters
    std::sregex_iterator it(path.begin(), path.end(), param_regex);
    std::sregex_iterator end;
    
    for (; it != end; ++it)
    {
        param_names.push_back((*it)[1].str());
    }
    
    // Extract wildcard parameters
    std::sregex_iterator wild_it(path.begin(), path.end(), wildcard_regex);
    for (; wild_it != end; ++wild_it)
    {
        param_names.push_back((*wild_it)[1].str());
    }
    
    return param_names;
}

}  // namespace routing
}  // namespace mycppwebfw
