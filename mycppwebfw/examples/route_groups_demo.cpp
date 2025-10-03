#include <iostream>
#include "mycppwebfw/routing/router.h"
#include "mycppwebfw/routing/route_group.h"
#include "mycppwebfw/http/request.h"
#include "mycppwebfw/http/response.h"

using namespace mycppwebfw;

// Sample handlers
void listUsers(http::Request& req, http::Response& res) {
    res.body = "List of users";
}

void getUser(http::Request& req, http::Response& res) {
    res.body = "User details";
}

void adminDashboard(http::Request& req, http::Response& res) {
    res.body = "Admin dashboard";
}

// Sample middleware
void authMiddleware(http::Request& req, http::Response& res) {
    std::cout << "Authentication middleware executed\n";
}

void adminMiddleware(http::Request& req, http::Response& res) {
    std::cout << "Admin middleware executed\n";
}

int main() {
    routing::Router router;
    
    // Example 1: Basic route group
    router.group("/api/v1", [](routing::RouteGroup& api) {
        api.GET("/users", listUsers, "api.users.list");
        api.GET("/users/:id", getUser, "api.users.show");
        api.POST("/users", listUsers, "api.users.create");
    });
    
    // Example 2: Route group with middleware
    router.group("/admin", {authMiddleware, adminMiddleware}, 
        [](routing::RouteGroup& admin) {
            admin.GET("/dashboard", adminDashboard, "admin.dashboard");
            admin.GET("/users", listUsers, "admin.users");
        });
    
    // Example 3: Nested route groups
    router.group("/api", [](routing::RouteGroup& api) {
        api.group("/v2", [](routing::RouteGroup& v2) {
            v2.GET("/users", listUsers, "api.v2.users");
            
            v2.group("/admin", {adminMiddleware}, 
                [](routing::RouteGroup& admin) {
                    admin.GET("/stats", adminDashboard, "api.v2.admin.stats");
                });
        });
    });
    
    // Example 4: URL generation
    try {
        std::cout << "\n=== URL Generation Examples ===\n";
        std::cout << "api.users.list: " << router.url_for("api.users.list") << "\n";
        std::cout << "api.users.show: " << router.url_for("api.users.show", {{"id", "123"}}) << "\n";
        std::cout << "admin.dashboard: " << router.url_for("admin.dashboard") << "\n";
        std::cout << "api.v2.admin.stats: " << router.url_for("api.v2.admin.stats") << "\n";
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
    }
    
    // Example 5: Route matching
    std::cout << "\n=== Route Matching Examples ===\n";
    std::unordered_map<std::string, std::string> params;
    
    http::Request req1 = {"GET", "/api/v1/users"};
    auto result1 = router.match_route(req1, params);
    std::cout << "/api/v1/users - Found: " << (result1.handler != nullptr) << "\n";
    
    params.clear();
    http::Request req2 = {"GET", "/api/v1/users/42"};
    auto result2 = router.match_route(req2, params);
    std::cout << "/api/v1/users/42 - Found: " << (result2.handler != nullptr) 
              << ", id=" << params["id"] << "\n";
    
    params.clear();
    http::Request req3 = {"GET", "/admin/dashboard"};
    auto result3 = router.match_route(req3, params);
    std::cout << "/admin/dashboard - Found: " << (result3.handler != nullptr) 
              << ", Middlewares: " << result3.middlewares.size() << "\n";
    
    return 0;
}