#include <drogon/drogon.h>
#include "InventoryStore.h"
#include "WebUi.h"
#include <iostream>
#include <memory>
#include "AuthConfig.h"
#include "DbConfig.h"
#ifdef WITH_POSTGRES
#include "PostgresStore.h"
#endif

using namespace drogon;

static InventoryStore store;


static const authconfig::Config authConfig = authconfig::fromEnv();
#ifdef WITH_POSTGRES
static std::unique_ptr<InventoryPostgresStore> pg;
#endif

static bool authorized(const HttpRequestPtr& req) {
    return authconfig::authorized(authConfig, req->getHeader("x-api-key"),
                                  req->getHeader("authorization"));
}
static void persistUpsert(const Product& item) {
#ifdef WITH_POSTGRES
    if (pg && !pg->upsert(item))
        std::cerr << "postgres upsert failed: " << pg->lastError() << "\n";
#else
    (void)item;
#endif
}
static void persistErase(long long id) {
#ifdef WITH_POSTGRES
    if (pg && !pg->erase(id))
        std::cerr << "postgres delete failed: " << pg->lastError() << "\n";
#else
    (void)id;
#endif
}
// Reads DATABASE_URL/PG* + APP_API_KEY state, hydrates the in-memory store
// from Postgres when enabled and reachable, and logs the active mode.
static void initStorage() {
    if (authConfig.enabled())
        std::cerr << "auth: APP_API_KEY set; mutating endpoints require X-Api-Key\n";
    const dbconfig::Config cfg = dbconfig::fromEnv();
    if (!cfg.enabled) {
        std::cerr << "storage: in-memory (default; build with -DWITH_POSTGRES=ON and "
                     "set DATABASE_URL or PG* for Postgres)\n";
        return;
    }
#ifdef WITH_POSTGRES
    pg = std::make_unique<InventoryPostgresStore>(cfg.connectionString);
    if (!pg->ok() || !pg->ensureSchema()) {
        std::cerr << "storage: Postgres unavailable (" << pg->lastError()
                  << "); continuing in-memory\n";
        pg.reset();
        return;
    }
    std::size_t loaded = 0;
    for (const auto& item : pg->loadAll())
        if (store.load(item)) ++loaded;
    std::cerr << "storage: Postgres via " << cfg.source << " (" << loaded
              << " products loaded)\n";
#else
    std::cerr << "storage: " << cfg.source
              << " set but built without -DWITH_POSTGRES=ON; using in-memory\n";
#endif
}

static Json::Value toJson(const Product& p) {
    Json::Value j;
    j["id"] = static_cast<Json::Int64>(p.id);
    j["sku"] = p.sku;
    j["name"] = p.name;
    j["price_cents"] = static_cast<Json::Int64>(p.priceCents);
    j["stock"] = static_cast<Json::Int64>(p.stock);
    return j;
}
static HttpResponsePtr jsonResp(const Json::Value& j, HttpStatusCode code = k200OK) {
    auto resp = HttpResponse::newHttpJsonResponse(j);
    resp->setStatusCode(code);
    return resp;
}
static HttpResponsePtr errorResp(const std::string& msg, HttpStatusCode code) {
    Json::Value j;
    j["error"] = msg;
    return jsonResp(j, code);
}

static HttpResponsePtr htmlResp() {
    auto resp = HttpResponse::newHttpResponse();
    resp->setContentTypeCode(CT_TEXT_HTML);
    resp->setBody(webui::indexHtml());
    return resp;
}
int main(int argc, char* argv[]) {
    int port = argc > 1 ? std::stoi(argv[1]) : 8085;
    initStorage();

    app().registerHandler("/",
        [](const HttpRequestPtr&, std::function<void(const HttpResponsePtr&)>&& cb) {
            cb(htmlResp());
        }, {Get});

    app().registerHandler("/healthz",
        [](const HttpRequestPtr&, std::function<void(const HttpResponsePtr&)>&& cb) {
            Json::Value j; j["status"] = "ok"; cb(jsonResp(j));
        }, {Get});

    app().registerHandler("/products",
        [](const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& cb) {
            if (req->method() == Post) {
                if (!authorized(req)) return cb(errorResp("unauthorized: valid X-Api-Key required", k401Unauthorized));
                auto json = req->getJsonObject();
                if (!json || !(*json)["sku"].isString() || !(*json)["name"].isString() ||
                    !(*json)["price_cents"].isIntegral())
                    return cb(errorResp("sku, name, price_cents required", k400BadRequest));
                long long stock = (*json)["stock"].isIntegral() ? (*json)["stock"].asInt64() : 0;
                auto p = store.create((*json)["sku"].asString(), (*json)["name"].asString(),
                                      (*json)["price_cents"].asInt64(), stock);
                if (!p) return cb(errorResp("invalid product or duplicate sku", k409Conflict));
                persistUpsert(*p);
                return cb(jsonResp(toJson(*p), k201Created));
            }
            std::optional<long long> below;
            std::string belowParam = req->getParameter("below");
            if (!belowParam.empty()) below = std::stoll(belowParam);
            Json::Value arr(Json::arrayValue);
            for (const auto& p : store.list(below)) arr.append(toJson(p));
            cb(jsonResp(arr));
        }, {Get, Post});

    app().registerHandler("/products/{id}",
        [](const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& cb, long long id) {
            if (req->method() == Get) {
                auto p = store.get(id);
                return cb(p ? jsonResp(toJson(*p)) : errorResp("product not found", k404NotFound));
            }
            if (!authorized(req)) return cb(errorResp("unauthorized: valid X-Api-Key required", k401Unauthorized));
            const bool erased = store.erase(id);
            if (erased) persistErase(id);
            return cb(erased ? jsonResp(Json::Value("deleted"))
                             : errorResp("product not found", k404NotFound));
        }, {Get, Delete});

    app().registerHandler("/products/{id}/adjust",
        [](const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& cb, long long id) {
            if (!authorized(req)) return cb(errorResp("unauthorized: valid X-Api-Key required", k401Unauthorized));
            auto json = req->getJsonObject();
            if (!json || !(*json)["delta"].isIntegral())
                return cb(errorResp("integer delta required", k400BadRequest));
            Product out{};
            switch (store.adjust(id, (*json)["delta"].asInt64(), out)) {
                case AdjustResult::Ok: persistUpsert(out); return cb(jsonResp(toJson(out)));
                case AdjustResult::NotFound: return cb(errorResp("product not found", k404NotFound));
                case AdjustResult::WouldGoNegative:
                    return cb(errorResp("stock would go negative", k409Conflict));
            }
        }, {Post});

    app().registerHandler("/inventory/value",
        [](const HttpRequestPtr&, std::function<void(const HttpResponsePtr&)>&& cb) {
            Json::Value j;
            j["total_value_cents"] = static_cast<Json::Int64>(store.totalValueCents());
            cb(jsonResp(j));
        }, {Get});

    app().addListener("127.0.0.1", port).setThreadNum(2).run();
    return 0;
}
