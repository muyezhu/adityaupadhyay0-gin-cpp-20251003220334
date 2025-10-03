#include "benchmark/benchmark.h"
#include "mycppwebfw/http/request.h"
#include "mycppwebfw/http/response.h"
#include "mycppwebfw/routing/router.h"
#include "mycppwebfw/routing/route_group.h"

void dummy_handler(mycppwebfw::http::Request&, mycppwebfw::http::Response&)
{
}

static void BM_Router_Static(benchmark::State& state)
{
    mycppwebfw::routing::Router router;
    router.add_route("GET", "/hello", dummy_handler);
    mycppwebfw::http::Request req = {"GET", "/hello"};
    for (auto _ : state)
    {
        std::unordered_map<std::string, std::string> params;
        router.match_route(req, params);
    }
}
BENCHMARK(BM_Router_Static);

static void BM_Router_Parameterized(benchmark::State& state)
{
    mycppwebfw::routing::Router router;
    router.add_route("GET", "/users/:id", dummy_handler);
    mycppwebfw::http::Request req = {"GET", "/users/123"};
    for (auto _ : state)
    {
        std::unordered_map<std::string, std::string> params;
        router.match_route(req, params);
    }
}
BENCHMARK(BM_Router_Parameterized);

static void BM_Router_Wildcard(benchmark::State& state)
{
    mycppwebfw::routing::Router router;
    router.add_route("GET", "/static/*path", dummy_handler);
    mycppwebfw::http::Request req = {"GET", "/static/css/style.css"};
    for (auto _ : state)
    {
        std::unordered_map<std::string, std::string> params;
        router.match_route(req, params);
    }
}
BENCHMARK(BM_Router_Wildcard);

static void BM_OptionalParameterRoute(benchmark::State& state)
{
    mycppwebfw::routing::Router router;
    router.add_route("GET", "/users/:id?", dummy_handler);
    mycppwebfw::http::Request req = {"GET", "/users/123"};
    std::unordered_map<std::string, std::string> params;
    for (auto _ : state)
    {
        router.match_route(req, params);
    }
}
BENCHMARK(BM_OptionalParameterRoute);

static void BM_DefaultParameterRoute(benchmark::State& state)
{
    mycppwebfw::routing::Router router;
    router.add_route("GET", "/lang/:locale=en", dummy_handler);
    mycppwebfw::http::Request req = {"GET", "/lang"};
    std::unordered_map<std::string, std::string> params;
    for (auto _ : state)
    {
        router.match_route(req, params);
    }
}
BENCHMARK(BM_DefaultParameterRoute);

static void BM_Router_MultiMethod(benchmark::State& state)
{
    mycppwebfw::routing::Router router;
    router.add_route("GET", "/hello", dummy_handler);
    router.add_route("POST", "/hello", dummy_handler);
    router.add_route("PUT", "/hello", dummy_handler);
    router.add_route("DELETE", "/hello", dummy_handler);
    mycppwebfw::http::Request req = {"DELETE", "/hello"};
    for (auto _ : state)
    {
        std::unordered_map<std::string, std::string> params;
        router.match_route(req, params);
    }
}
BENCHMARK(BM_Router_MultiMethod);

// ============== Route Group Benchmarks ==============

static void BM_RouteGroup_Nested(benchmark::State& state)
{
    mycppwebfw::routing::Router router;
    
    // Create deeply nested route groups
    router.group("/api", [](mycppwebfw::routing::RouteGroup& api) {
        api.group("/v1", [](mycppwebfw::routing::RouteGroup& v1) {
            v1.group("/admin", [](mycppwebfw::routing::RouteGroup& admin) {
                admin.group("/users", [](mycppwebfw::routing::RouteGroup& users) {
                    users.GET("/:id/profile", dummy_handler);
                });
            });
        });
    });
    
    mycppwebfw::http::Request req = {"GET", "/api/v1/admin/users/123/profile"};
    for (auto _ : state)
    {
        std::unordered_map<std::string, std::string> params;
        router.match_route(req, params);
    }
}
BENCHMARK(BM_RouteGroup_Nested);

static void BM_RouteGroup_WithMiddleware(benchmark::State& state)
{
    mycppwebfw::routing::Router router;
    
    auto middleware1 = [](mycppwebfw::http::Request&, mycppwebfw::http::Response&) {};
    auto middleware2 = [](mycppwebfw::http::Request&, mycppwebfw::http::Response&) {};
    auto middleware3 = [](mycppwebfw::http::Request&, mycppwebfw::http::Response&) {};
    
    router.group("/api", {middleware1}, [&](mycppwebfw::routing::RouteGroup& api) {
        api.group("/v1", {middleware2}, [&](mycppwebfw::routing::RouteGroup& v1) {
            v1.GET("/users", dummy_handler, "", {middleware3});
        });
    });
    
    mycppwebfw::http::Request req = {"GET", "/api/v1/users"};
    for (auto _ : state)
    {
        std::unordered_map<std::string, std::string> params;
        auto result = router.match_route(req, params);
        benchmark::DoNotOptimize(result.middlewares.size());
    }
}
BENCHMARK(BM_RouteGroup_WithMiddleware);

static void BM_RouteGroup_LargeScale(benchmark::State& state)
{
    mycppwebfw::routing::Router router;
    
    // Simulate a large-scale API with many grouped routes
    router.group("/api/v1", [](mycppwebfw::routing::RouteGroup& v1) {
        v1.group("/users", [](mycppwebfw::routing::RouteGroup& users) {
            users.GET("", dummy_handler);
            users.POST("", dummy_handler);
            users.GET("/:id", dummy_handler);
            users.PUT("/:id", dummy_handler);
            users.DELETE("/:id", dummy_handler);
        });
        
        v1.group("/posts", [](mycppwebfw::routing::RouteGroup& posts) {
            posts.GET("", dummy_handler);
            posts.POST("", dummy_handler);
            posts.GET("/:id", dummy_handler);
            posts.PUT("/:id", dummy_handler);
            posts.DELETE("/:id", dummy_handler);
        });
        
        v1.group("/comments", [](mycppwebfw::routing::RouteGroup& comments) {
            comments.GET("", dummy_handler);
            comments.POST("", dummy_handler);
            comments.GET("/:id", dummy_handler);
            comments.PUT("/:id", dummy_handler);
            comments.DELETE("/:id", dummy_handler);
        });
    });
    
    mycppwebfw::http::Request req = {"GET", "/api/v1/posts/42"};
    for (auto _ : state)
    {
        std::unordered_map<std::string, std::string> params;
        router.match_route(req, params);
    }
}
BENCHMARK(BM_RouteGroup_LargeScale);

// ============== Reverse URL Generation Benchmarks ==============

static void BM_UrlGeneration_Simple(benchmark::State& state)
{
    mycppwebfw::routing::Router router;
    router.add_route("GET", "/users/:id", dummy_handler, "user.show");
    
    for (auto _ : state)
    {
        std::string url = router.url_for("user.show", {{"id", "123"}});
        benchmark::DoNotOptimize(url);
    }
}
BENCHMARK(BM_UrlGeneration_Simple);

static void BM_UrlGeneration_Multiple(benchmark::State& state)
{
    mycppwebfw::routing::Router router;
    router.add_route("GET", "/posts/:year/:month/:day/:slug", dummy_handler, "post.show");
    
    for (auto _ : state)
    {
        std::string url = router.url_for("post.show", {
            {"year", "2024"},
            {"month", "03"},
            {"day", "15"},
            {"slug", "hello-world"}
        });
        benchmark::DoNotOptimize(url);
    }
}
BENCHMARK(BM_UrlGeneration_Multiple);

static void BM_UrlGeneration_WithOptional(benchmark::State& state)
{
    mycppwebfw::routing::Router router;
    router.add_route("GET", "/search/:query/:page?/:sort?", dummy_handler, "search");
    
    for (auto _ : state)
    {
        std::string url = router.url_for("search", {
            {"query", "test"},
            {"page", "2"}
        });
        benchmark::DoNotOptimize(url);
    }
}
BENCHMARK(BM_UrlGeneration_WithOptional);

static void BM_UrlGeneration_Grouped(benchmark::State& state)
{
    mycppwebfw::routing::Router router;
    
    router.group("/api/v1", [](mycppwebfw::routing::RouteGroup& api) {
        api.group("/admin", [](mycppwebfw::routing::RouteGroup& admin) {
            admin.GET("/users/:id", dummy_handler, "api.admin.user.show");
        });
    });
    
    for (auto _ : state)
    {
        std::string url = router.url_for("api.admin.user.show", {{"id", "456"}});
        benchmark::DoNotOptimize(url);
    }
}
BENCHMARK(BM_UrlGeneration_Grouped);

static void BM_NamedRoute_Lookup(benchmark::State& state)
{
    mycppwebfw::routing::Router router;
    
    // Add many named routes
    for (int i = 0; i < 100; ++i)
    {
        std::string name = "route." + std::to_string(i);
        std::string path = "/route" + std::to_string(i) + "/:id";
        router.add_route("GET", path, dummy_handler, name);
    }
    
    for (auto _ : state)
    {
        bool exists = router.has_route("route.50");
        benchmark::DoNotOptimize(exists);
    }
}
BENCHMARK(BM_NamedRoute_Lookup);

BENCHMARK_MAIN();
