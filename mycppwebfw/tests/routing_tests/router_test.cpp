#include "mycppwebfw/routing/router.h"
#include "mycppwebfw/routing/route_group.h"
#include "gtest/gtest.h"
#include "mycppwebfw/http/request.h"
#include "mycppwebfw/http/response.h"
#include "mycppwebfw/routing/parameter_parser.h"

void dummy_handler(mycppwebfw::http::Request&, mycppwebfw::http::Response&)
{
}

TEST(RouterTest, StaticRoute)
{
    mycppwebfw::routing::Router router;
    router.add_route("GET", "/hello", dummy_handler);
    std::unordered_map<std::string, std::string> params;
    mycppwebfw::http::Request req = {"GET", "/hello"};
    auto result = router.match_route(req, params);
    ASSERT_NE(result.handler, nullptr);
}

TEST(RouterTest, ParameterizedRoute)
{
    mycppwebfw::routing::Router router;
    router.add_route("GET", "/users/:id", dummy_handler);
    std::unordered_map<std::string, std::string> params;
    mycppwebfw::http::Request req = {"GET", "/users/123"};
    auto result = router.match_route(req, params);
    ASSERT_NE(result.handler, nullptr);
    ASSERT_EQ(params["id"], "123");
}

TEST(RouterTest, WildcardRoute)
{
    mycppwebfw::routing::Router router;
    router.add_route("GET", "/static/*path", dummy_handler);
    std::unordered_map<std::string, std::string> params;
    mycppwebfw::http::Request req = {"GET", "/static/css/style.css"};
    auto result = router.match_route(req, params);
    ASSERT_NE(result.handler, nullptr);
    ASSERT_EQ(params["path"], "css/style.css");
}

TEST(RouterTest, RouteNotFound)
{
    mycppwebfw::routing::Router router;
    router.add_route("GET", "/hello", dummy_handler);
    std::unordered_map<std::string, std::string> params;
    mycppwebfw::http::Request req = {"GET", "/world"};
    auto result = router.match_route(req, params);
    ASSERT_EQ(result.handler, nullptr);
}

TEST(RouterTest, MethodNotFound)
{
    mycppwebfw::routing::Router router;
    router.add_route("GET", "/hello", dummy_handler);
    std::unordered_map<std::string, std::string> params;
    mycppwebfw::http::Request req = {"POST", "/hello"};
    auto result = router.match_route(req, params);
    ASSERT_NE(result.handler, nullptr);
    ASSERT_EQ(result.allowed_methods.size(), 1);
    ASSERT_EQ(result.allowed_methods[0], "GET");
}

TEST(RouterTest, OverlappingRoutes)
{
    mycppwebfw::routing::Router router;
    router.add_route("GET", "/users/new", dummy_handler);
    router.add_route("GET", "/users/:id", dummy_handler);
    std::unordered_map<std::string, std::string> params;
    mycppwebfw::http::Request req1 = {"GET", "/users/new"};
    auto result1 = router.match_route(req1, params);
    ASSERT_NE(result1.handler, nullptr);
    mycppwebfw::http::Request req2 = {"GET", "/users/123"};
    auto result2 = router.match_route(req2, params);
    ASSERT_NE(result2.handler, nullptr);
    ASSERT_EQ(params["id"], "123");
}

TEST(RouterTest, OptionalParameter)
{
    mycppwebfw::routing::Router router;
    router.add_route("GET", "/users/:id?", dummy_handler);
    std::unordered_map<std::string, std::string> params;
    mycppwebfw::http::Request req1 = {"GET", "/users/123"};
    auto result1 = router.match_route(req1, params);
    ASSERT_NE(result1.handler, nullptr);
    ASSERT_EQ(params["id"], "123");
    params.clear();
    mycppwebfw::http::Request req2 = {"GET", "/users"};
    auto result2 = router.match_route(req2, params);
    ASSERT_NE(result2.handler, nullptr);
    ASSERT_EQ(params.find("id"), params.end());
}

TEST(RouterTest, DefaultParameter)
{
    mycppwebfw::routing::Router router;
    router.add_route("GET", "/lang/:locale=en", dummy_handler);
    std::unordered_map<std::string, std::string> params;
    mycppwebfw::http::Request req1 = {"GET", "/lang/fr"};
    auto result1 = router.match_route(req1, params);
    ASSERT_NE(result1.handler, nullptr);
    ASSERT_EQ(params["locale"], "fr");
    params.clear();
    mycppwebfw::http::Request req2 = {"GET", "/lang"};
    auto result2 = router.match_route(req2, params);
    ASSERT_NE(result2.handler, nullptr);
    ASSERT_EQ(params["locale"], "en");
}

TEST(RouterTest, WildcardPrecedence)
{
    mycppwebfw::routing::Router router;
    router.add_route("GET", "/user/specific", dummy_handler);
    router.add_route("GET", "/user/*path", dummy_handler);
    std::unordered_map<std::string, std::string> params;
    mycppwebfw::http::Request req = {"GET", "/user/specific"};
    auto result = router.match_route(req, params);
    ASSERT_NE(result.handler, nullptr);
    ASSERT_EQ(params.size(), 0);
}

TEST(RouterTest, ParameterTypeConversion)
{
    std::string id_str = "123";
    int id_int = mycppwebfw::routing::ParameterParser::parse<int>(id_str);
    ASSERT_EQ(id_int, 123);

    std::string pi_str = "3.14";
    float pi_float = mycppwebfw::routing::ParameterParser::parse<float>(pi_str);
    ASSERT_FLOAT_EQ(pi_float, 3.14f);
}

TEST(RouterTest, ParameterValidation)
{
    std::string valid_email = "test@example.com";
    std::string invalid_email = "not-an-email";
    std::string email_pattern =
        R"(^[a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,}$)";
    ASSERT_TRUE(mycppwebfw::routing::ParameterParser::validate(valid_email,
                                                               email_pattern));
    ASSERT_FALSE(mycppwebfw::routing::ParameterParser::validate(invalid_email,
                                                                email_pattern));
}

TEST(RouterTest, MethodOverrideHeader)
{
    mycppwebfw::routing::Router router;
    router.add_route("PUT", "/users/123", dummy_handler);
    std::unordered_map<std::string, std::string> params;
    mycppwebfw::http::Request req = {
        "POST", "/users/123", 1, 1, {{"X-HTTP-Method-Override", "PUT"}}, ""};
    auto result = router.match_route(req, params);
    ASSERT_NE(result.handler, nullptr);
}

TEST(RouterTest, MethodOverrideQuery)
{
    mycppwebfw::routing::Router router;
    router.add_route("PUT", "/users/123", dummy_handler);
    std::unordered_map<std::string, std::string> params;
    mycppwebfw::http::Request req = {"POST", "/users/123?_method=PUT"};
    auto result = router.match_route(req, params);
    ASSERT_NE(result.handler, nullptr);
}

TEST(RouterTest, Middleware)
{
    mycppwebfw::routing::Router router;
    bool middleware_called = false;
    mycppwebfw::routing::HttpHandler middleware =
        [&](mycppwebfw::http::Request&, mycppwebfw::http::Response&)
    { middleware_called = true; };
    router.add_route("GET", "/hello", dummy_handler, "", {middleware});
    std::unordered_map<std::string, std::string> params;
    mycppwebfw::http::Request req = {"GET", "/hello"};
    auto result = router.match_route(req, params);
    ASSERT_NE(result.handler, nullptr);
    ASSERT_EQ(result.middlewares.size(), 1);
    mycppwebfw::http::Response res;
    result.middlewares[0](req, res);
    ASSERT_TRUE(middleware_called);
}

// ============== Route Group Tests ==============

TEST(RouterTest, RouteGroupBasic)
{
    mycppwebfw::routing::Router router;
    
    router.group("/api/v1", [](mycppwebfw::routing::RouteGroup& group) {
        group.GET("/users", dummy_handler);
        group.POST("/users", dummy_handler);
        group.GET("/posts", dummy_handler);
    });
    
    std::unordered_map<std::string, std::string> params;
    
    // Test GET /api/v1/users
    mycppwebfw::http::Request req1 = {"GET", "/api/v1/users"};
    auto result1 = router.match_route(req1, params);
    ASSERT_NE(result1.handler, nullptr);
    
    // Test POST /api/v1/users
    mycppwebfw::http::Request req2 = {"POST", "/api/v1/users"};
    auto result2 = router.match_route(req2, params);
    ASSERT_NE(result2.handler, nullptr);
    
    // Test GET /api/v1/posts
    mycppwebfw::http::Request req3 = {"GET", "/api/v1/posts"};
    auto result3 = router.match_route(req3, params);
    ASSERT_NE(result3.handler, nullptr);
}

TEST(RouterTest, RouteGroupWithMiddleware)
{
    mycppwebfw::routing::Router router;
    bool group_middleware_called = false;
    bool route_middleware_called = false;
    
    mycppwebfw::routing::HttpHandler group_middleware =
        [&](mycppwebfw::http::Request&, mycppwebfw::http::Response&)
    { group_middleware_called = true; };
    
    mycppwebfw::routing::HttpHandler route_middleware =
        [&](mycppwebfw::http::Request&, mycppwebfw::http::Response&)
    { route_middleware_called = true; };
    
    router.group("/admin", {group_middleware}, 
        [&](mycppwebfw::routing::RouteGroup& group) {
            group.GET("/dashboard", dummy_handler);
            group.GET("/users", dummy_handler, "", {route_middleware});
        });
    
    std::unordered_map<std::string, std::string> params;
    
    // Test /admin/dashboard - should have group middleware only
    mycppwebfw::http::Request req1 = {"GET", "/admin/dashboard"};
    auto result1 = router.match_route(req1, params);
    ASSERT_NE(result1.handler, nullptr);
    ASSERT_EQ(result1.middlewares.size(), 1);
    
    // Test /admin/users - should have both middlewares
    mycppwebfw::http::Request req2 = {"GET", "/admin/users"};
    auto result2 = router.match_route(req2, params);
    ASSERT_NE(result2.handler, nullptr);
    ASSERT_EQ(result2.middlewares.size(), 2);
    
    // Verify middleware order (group middleware first)
    mycppwebfw::http::Response res;
    result2.middlewares[0](req2, res);
    ASSERT_TRUE(group_middleware_called);
    result2.middlewares[1](req2, res);
    ASSERT_TRUE(route_middleware_called);
}

TEST(RouterTest, NestedRouteGroups)
{
    mycppwebfw::routing::Router router;
    
    router.group("/api", [](mycppwebfw::routing::RouteGroup& api) {
        api.group("/v1", [](mycppwebfw::routing::RouteGroup& v1) {
            v1.GET("/users", dummy_handler);
            v1.group("/admin", [](mycppwebfw::routing::RouteGroup& admin) {
                admin.GET("/stats", dummy_handler);
                admin.POST("/users", dummy_handler);
            });
        });
        
        api.group("/v2", [](mycppwebfw::routing::RouteGroup& v2) {
            v2.GET("/users", dummy_handler);
            v2.GET("/posts", dummy_handler);
        });
    });
    
    std::unordered_map<std::string, std::string> params;
    
    // Test nested paths
    mycppwebfw::http::Request req1 = {"GET", "/api/v1/users"};
    ASSERT_NE(router.match_route(req1, params).handler, nullptr);
    
    mycppwebfw::http::Request req2 = {"GET", "/api/v1/admin/stats"};
    ASSERT_NE(router.match_route(req2, params).handler, nullptr);
    
    mycppwebfw::http::Request req3 = {"POST", "/api/v1/admin/users"};
    ASSERT_NE(router.match_route(req3, params).handler, nullptr);
    
    mycppwebfw::http::Request req4 = {"GET", "/api/v2/users"};
    ASSERT_NE(router.match_route(req4, params).handler, nullptr);
    
    mycppwebfw::http::Request req5 = {"GET", "/api/v2/posts"};
    ASSERT_NE(router.match_route(req5, params).handler, nullptr);
}

TEST(RouterTest, NestedGroupMiddlewareInheritance)
{
    mycppwebfw::routing::Router router;
    int middleware_call_count = 0;
    
    auto create_middleware = [&](int id) {
        return [&, id](mycppwebfw::http::Request&, mycppwebfw::http::Response&) {
            middleware_call_count += id;
        };
    };
    
    router.group("/api", {create_middleware(1)}, 
        [&](mycppwebfw::routing::RouteGroup& api) {
            api.group("/v1", {create_middleware(10)}, 
                [&](mycppwebfw::routing::RouteGroup& v1) {
                    v1.GET("/users", dummy_handler, "", {create_middleware(100)});
                });
        });
    
    std::unordered_map<std::string, std::string> params;
    mycppwebfw::http::Request req = {"GET", "/api/v1/users"};
    auto result = router.match_route(req, params);
    
    ASSERT_NE(result.handler, nullptr);
    ASSERT_EQ(result.middlewares.size(), 3);
    
    // Execute middlewares and verify order
    mycppwebfw::http::Response res;
    middleware_call_count = 0;
    for (const auto& mw : result.middlewares) {
        mw(req, res);
    }
    // Should be 1 + 10 + 100 = 111 (parent to child order)
    ASSERT_EQ(middleware_call_count, 111);
}

// ============== Named Routes and URL Generation Tests ==============

TEST(RouterTest, NamedRoutes)
{
    mycppwebfw::routing::Router router;
    
    router.add_route("GET", "/users/:id", dummy_handler, "user.show");
    router.add_route("POST", "/users", dummy_handler, "user.create");
    router.add_route("PUT", "/users/:id", dummy_handler, "user.update");
    
    ASSERT_TRUE(router.has_route("user.show"));
    ASSERT_TRUE(router.has_route("user.create"));
    ASSERT_TRUE(router.has_route("user.update"));
    ASSERT_FALSE(router.has_route("user.delete"));
}

TEST(RouterTest, UrlGeneration)
{
    mycppwebfw::routing::Router router;
    
    router.add_route("GET", "/users/:id", dummy_handler, "user.show");
    router.add_route("GET", "/posts/:year/:month/:slug", dummy_handler, "post.show");
    router.add_route("GET", "/files/*path", dummy_handler, "file.download");
    
    // Test simple parameter substitution
    std::string url1 = router.url_for("user.show", {{"id", "42"}});
    ASSERT_EQ(url1, "/users/42");
    
    // Test multiple parameters
    std::string url2 = router.url_for("post.show", {
        {"year", "2024"},
        {"month", "03"},
        {"slug", "hello-world"}
    });
    ASSERT_EQ(url2, "/posts/2024/03/hello-world");
    
    // Test wildcard parameter
    std::string url3 = router.url_for("file.download", {{"path", "docs/readme.txt"}});
    ASSERT_EQ(url3, "/files/docs/readme.txt");
}

TEST(RouterTest, UrlGenerationWithOptionalParams)
{
    mycppwebfw::routing::Router router;
    
    router.add_route("GET", "/search/:query/:page?", dummy_handler, "search");
    router.add_route("GET", "/lang/:locale=en", dummy_handler, "lang");
    
    // Test with optional parameter provided
    std::string url1 = router.url_for("search", {{"query", "test"}, {"page", "2"}});
    ASSERT_EQ(url1, "/search/test/2");
    
    // Test with optional parameter omitted
    std::string url2 = router.url_for("search", {{"query", "test"}});
    ASSERT_EQ(url2, "/search/test");
    
    // Test with default parameter provided
    std::string url3 = router.url_for("lang", {{"locale", "fr"}});
    ASSERT_EQ(url3, "/lang/fr");
    
    // Test with default parameter omitted (should use default)
    std::string url4 = router.url_for("lang", {});
    ASSERT_EQ(url4, "/lang/en");
}

TEST(RouterTest, UrlGenerationErrors)
{
    mycppwebfw::routing::Router router;
    
    router.add_route("GET", "/users/:id", dummy_handler, "user.show");
    
    // Test non-existent route
    ASSERT_THROW(router.url_for("user.delete"), std::runtime_error);
    
    // Test missing required parameter
    ASSERT_THROW(router.url_for("user.show", {}), std::runtime_error);
}

TEST(RouterTest, GroupsWithNamedRoutes)
{
    mycppwebfw::routing::Router router;
    
    router.group("/api/v1", [](mycppwebfw::routing::RouteGroup& group) {
        group.GET("/users/:id", dummy_handler, "api.user.show");
        group.POST("/users", dummy_handler, "api.user.create");
        group.group("/admin", [](mycppwebfw::routing::RouteGroup& admin) {
            admin.GET("/stats", dummy_handler, "api.admin.stats");
            admin.DELETE("/users/:id", dummy_handler, "api.admin.user.delete");
        });
    });
    
    // Test URL generation for grouped routes
    std::string url1 = router.url_for("api.user.show", {{"id", "123"}});
    ASSERT_EQ(url1, "/api/v1/users/123");
    
    std::string url2 = router.url_for("api.user.create");
    ASSERT_EQ(url2, "/api/v1/users");
    
    std::string url3 = router.url_for("api.admin.stats");
    ASSERT_EQ(url3, "/api/v1/admin/stats");
    
    std::string url4 = router.url_for("api.admin.user.delete", {{"id", "456"}});
    ASSERT_EQ(url4, "/api/v1/admin/users/456");
}

TEST(RouterTest, RouteGroupParameterizedPaths)
{
    mycppwebfw::routing::Router router;
    
    router.group("/users/:user_id", [](mycppwebfw::routing::RouteGroup& group) {
        group.GET("/posts", dummy_handler, "user.posts");
        group.GET("/posts/:post_id", dummy_handler, "user.post.show");
    });
    
    std::unordered_map<std::string, std::string> params;
    
    // Test matching parameterized group prefix
    mycppwebfw::http::Request req1 = {"GET", "/users/42/posts"};
    auto result1 = router.match_route(req1, params);
    ASSERT_NE(result1.handler, nullptr);
    ASSERT_EQ(params["user_id"], "42");
    
    params.clear();
    mycppwebfw::http::Request req2 = {"GET", "/users/42/posts/100"};
    auto result2 = router.match_route(req2, params);
    ASSERT_NE(result2.handler, nullptr);
    ASSERT_EQ(params["user_id"], "42");
    ASSERT_EQ(params["post_id"], "100");
    
    // Test URL generation
    std::string url1 = router.url_for("user.posts", {{"user_id", "42"}});
    ASSERT_EQ(url1, "/users/42/posts");
    
    std::string url2 = router.url_for("user.post.show", {{"user_id", "42"}, {"post_id", "100"}});
    ASSERT_EQ(url2, "/users/42/posts/100");
}

TEST(RouterTest, DuplicateRouteNames)
{
    mycppwebfw::routing::Router router;
    
    // First route with name "test"
    router.add_route("GET", "/test1", dummy_handler, "test");
    
    // Should overwrite with warning (logged)
    router.add_route("GET", "/test2", dummy_handler, "test");
    
    // URL generation should use the latest route
    std::string url = router.url_for("test");
    ASSERT_EQ(url, "/test2");
}
