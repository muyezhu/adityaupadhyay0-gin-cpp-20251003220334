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

// Prefix normalization across group joins
TEST(RouteGroupTest, PrefixNormalization_JoinAndMatch) {
    using P = std::pair<std::string, std::string>;
    std::vector<P> cases = {
        {"/api",  "/v1"},
        {"/api/", "/v1"},
        {"/api",  "v1"},
        {"/api/", "v1"},
    };

    for (auto [p1, p2] : cases) {
        mycppwebfw::routing::Router r;

        auto g1 = r.group(p1);
        auto g2 = g1.group(p2);
        g2.get("/users/:id", group_dummy_handler, {}, "user.show");

        // Reverse - must be canonical (no double slashes)
        EXPECT_EQ(r.url_for("user.show", {{"id","42"}}), "/api/v1/users/42");

        // Forward - normalized path must match and extract params
        std::unordered_map<std::string, std::string> params;
        mycppwebfw::http::Request req = {"GET", "/api/v1/users/42"};
        auto m = r.match_route(req, params);
        ASSERT_NE(m.handler, nullptr);
        EXPECT_EQ(params.at("id"), "42");
    }
}

// Overlapping sibling groups
TEST(RouteGroupTest, OverlappingPrefixes_MostSpecificAndMiddlewareOrder) {
    using mycppwebfw::routing::Router;
    using Handler = mycppwebfw::routing::HttpHandler;

    Router r; std::vector<int> seq;
    auto mw = [&](int k) -> Handler { return Handler{[&, k](auto&, auto&){ seq.push_back(k); }}; };

    // Parent group A, then child group B under /users
    auto A = r.group("/api/v1", {mw(1)});
    A.get("/users", group_dummy_handler);                // list at /api/v1/users

    auto B = A.group("/users", {mw(2)});           // CHILD group, inherits A
    B.get("/:id", group_dummy_handler);                  // show at /api/v1/users/:id

    std::unordered_map<std::string, std::string> params;
    mycppwebfw::http::Response res;
    mycppwebfw::http::Request req;

    // /api/v1/users -> list: only A's middleware
    seq.clear(); params.clear();
    req = {"GET", "/api/v1/users"};
    auto m1 = r.match_route(req, params);
    ASSERT_NE(m1.handler, nullptr);
    for (auto& f : m1.middlewares) f(req, res);
    EXPECT_EQ(seq, (std::vector<int>{1}));

    // /api/v1/users/42 -> show: A then B, in order
    seq.clear(); params.clear();
    req = {"GET", "/api/v1/users/42"};
    auto m2 = r.match_route(req, params);
    ASSERT_NE(m2.handler, nullptr);
    for (auto& f : m2.middlewares) f(req, res);
    EXPECT_EQ(seq, (std::vector<int>{1, 2}));
    EXPECT_EQ(params.at("id"), "42");
}


// url_for parameter edge cases - missing, extra
TEST(RouterTest, UrlFor_ParamPolicies_MissingLeavesPlaceholder_ExtraIgnored) {
    mycppwebfw::routing::Router r;
    r.add_route("GET", "/u/:id/:slug", group_dummy_handler, {}, "user.detail");

    // Missing required param - current policy leaves placeholder intact (assertion needs to be updated with policy changes)
    EXPECT_EQ(r.url_for("user.detail", {{"id","42"}}), "/u/42/:slug");

    // Extra paramaters should be ignored (doesn't affect result)
    EXPECT_EQ(r.url_for("user.detail",
                        {{"id","42"}, {"slug","alpha"}, {"extra","zzz"}}),
              "/u/42/alpha");
}
