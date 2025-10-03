#include "mycppwebfw/routing/route_group.h"

#include <utility>

#include "mycppwebfw/routing/router.h"
#include "utils/logger.h"

namespace mycppwebfw
{
namespace routing
{

RouteGroup::RouteGroup(Router& router, std::string prefix,
                       MiddlewareList middlewares, std::string name_prefix)
    : router_(router),
      prefix_(router.combine_paths("", prefix)),
      middlewares_(std::move(middlewares)),
      name_prefix_(std::move(name_prefix))
{
    if (prefix_.size() > 1 && prefix_.back() == '/')
    {
        prefix_.pop_back();
    }
}

void RouteGroup::add_route(const std::string& method, const std::string& path,
                           HttpHandler handler,
                           const MiddlewareList& middlewares,
                           const std::string& name)
{
    MiddlewareList aggregated = middlewares_;
    aggregated.insert(aggregated.end(), middlewares.begin(), middlewares.end());

    std::string full_path = router_.combine_paths(prefix_, path);
    std::string effective_name;
    if (!name.empty())
    {
        effective_name = name_prefix_ + name;
    }

    mycppwebfw::utils::Logger::log(
        mycppwebfw::utils::LogLevel::DEBUG,
        "Registering route within group. Prefix: " + prefix_ +
            ", path: " + path + ", full path: " + full_path +
            ", middleware chain length: " + std::to_string(aggregated.size()) +
            (effective_name.empty() ? std::string{}
                                    : ", name: " + effective_name));

    router_.add_route_internal(method, full_path, std::move(handler),
                               aggregated, effective_name);
}

void RouteGroup::group(const std::string& prefix,
                       const MiddlewareList& middlewares,
                       const std::function<void(RouteGroup&)>& callback,
                       const std::string& name_prefix)
{
    MiddlewareList aggregated = middlewares_;
    aggregated.insert(aggregated.end(), middlewares.begin(), middlewares.end());

    std::string combined_prefix = router_.combine_paths(prefix_, prefix);
    std::string combined_name_prefix = name_prefix_ + name_prefix;

    RouteGroup child(router_, combined_prefix, std::move(aggregated),
                     std::move(combined_name_prefix));

    mycppwebfw::utils::Logger::log(
        mycppwebfw::utils::LogLevel::DEBUG,
        "Registering nested route group. Parent prefix: " + prefix_ +
            ", child prefix: " + combined_prefix +
            ", middleware chain length: " +
            std::to_string(child.middlewares().size()) +
            ", name prefix: " + child.name_prefix());

    callback(child);
}

}  // namespace routing
}  // namespace mycppwebfw
