#include "mycppwebfw/routing/route_group.h"
#include "gtest/gtest.h"
#include "mycppwebfw/http/request.h"
#include "mycppwebfw/http/response.h"
#include "mycppwebfw/routing/router.h"

void group_dummy_handler(mycppwebfw::http::Request&,
                         mycppwebfw::http::Response&)
{
}

TEST(RouteGroupTest, BasicGrouping)
{
    mycppwebfw::routing::Router router;
    auto api_group = router.group("/api");
    api_group.get("/users", group_dummy_handler, {}, "users.index");

    std::unordered_map<std::string, std::string> params;
    mycppwebfw::http::Request req = {"GET", "/api/users"};
    auto result = router.match_route(req, params);

    ASSERT_NE(result.handler, nullptr);
}

TEST(RouteGroupTest, NestedGrouping)
{
    mycppwebfw::routing::Router router;
    auto api_group = router.group("/api");
    auto v1_group = api_group.group("/v1");
    v1_group.get("/users", group_dummy_handler, {}, "users.index.v1");

    std::unordered_map<std::string, std::string> params;
    mycppwebfw::http::Request req = {"GET", "/api/v1/users"};
    auto result = router.match_route(req, params);

    ASSERT_NE(result.handler, nullptr);
}

TEST(RouteGroupTest, GroupMiddleware)
{
    mycppwebfw::routing::Router router;
    std::vector<int> middleware_call_order;

    mycppwebfw::routing::HttpHandler group_middleware =
        [&](mycppwebfw::http::Request&, mycppwebfw::http::Response&)
    { middleware_call_order.push_back(1); };
    mycppwebfw::routing::HttpHandler route_middleware =
        [&](mycppwebfw::http::Request&, mycppwebfw::http::Response&)
    { middleware_call_order.push_back(2); };

    auto api_group = router.group("/api", {group_middleware});
    api_group.get("/users", group_dummy_handler, {route_middleware});

    std::unordered_map<std::string, std::string> params;
    mycppwebfw::http::Request req = {"GET", "/api/users"};
    auto result = router.match_route(req, params);

    ASSERT_NE(result.handler, nullptr);
    ASSERT_EQ(result.middlewares.size(), 2);

    mycppwebfw::http::Response res;
    for (const auto& mw : result.middlewares)
    {
        mw(req, res);
    }

    ASSERT_EQ(middleware_call_order.size(), 2);
    EXPECT_EQ(middleware_call_order[0], 1);
    EXPECT_EQ(middleware_call_order[1], 2);
}

TEST(RouteGroupTest, NestedGroupMiddleware)
{
    mycppwebfw::routing::Router router;
    std::vector<int> middleware_call_order;

    mycppwebfw::routing::HttpHandler group1_middleware =
        [&](mycppwebfw::http::Request&, mycppwebfw::http::Response&)
    { middleware_call_order.push_back(1); };
    mycppwebfw::routing::HttpHandler group2_middleware =
        [&](mycppwebfw::http::Request&, mycppwebfw::http::Response&)
    { middleware_call_order.push_back(2); };
    mycppwebfw::routing::HttpHandler route_middleware =
        [&](mycppwebfw::http::Request&, mycppwebfw::http::Response&)
    { middleware_call_order.push_back(3); };

    auto api_group = router.group("/api", {group1_middleware});
    auto v1_group = api_group.group("/v1", {group2_middleware});
    v1_group.get("/users", group_dummy_handler, {route_middleware});

    std::unordered_map<std::string, std::string> params;
    mycppwebfw::http::Request req = {"GET", "/api/v1/users"};
    auto result = router.match_route(req, params);

    ASSERT_NE(result.handler, nullptr);
    ASSERT_EQ(result.middlewares.size(), 3);

    mycppwebfw::http::Response res;
    for (const auto& mw : result.middlewares)
    {
        mw(req, res);
    }

    ASSERT_EQ(middleware_call_order.size(), 3);
    EXPECT_EQ(middleware_call_order[0], 1);
    EXPECT_EQ(middleware_call_order[1], 2);
    EXPECT_EQ(middleware_call_order[2], 3);
}

TEST(RouteGroupTest, UrlForGeneration)
{
    mycppwebfw::routing::Router router;
    router.add_route("GET", "/users/:id", group_dummy_handler, {}, "user.show");
    router.add_route("GET", "/posts", group_dummy_handler, {}, "posts.index");

    std::string url1 = router.url_for("user.show", {{"id", "42"}});
    EXPECT_EQ(url1, "/users/42");

    std::string url2 = router.url_for("posts.index");
    EXPECT_EQ(url2, "/posts");

    std::string url3 = router.url_for("nonexistent.route");
    EXPECT_EQ(url3, "");
}

TEST(RouteGroupTest, UrlForInGroup)
{
    mycppwebfw::routing::Router router;
    auto api_group = router.group("/api/v1");
    api_group.get("/users/:id", group_dummy_handler, {}, "user.show.v1");

    std::string url = router.url_for("user.show.v1", {{"id", "123"}});
    EXPECT_EQ(url, "/api/v1/users/123");
}