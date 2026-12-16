#include <drogon/drogon.h>
#include "InventoryStore.h"

using namespace drogon;

static InventoryStore store;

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

int main(int argc, char* argv[]) {
    int port = argc > 1 ? std::stoi(argv[1]) : 8085;

    app().registerHandler("/healthz",
        [](const HttpRequestPtr&, std::function<void(const HttpResponsePtr&)>&& cb) {
            Json::Value j; j["status"] = "ok"; cb(jsonResp(j));
        }, {Get});

    app().registerHandler("/products",
        [](const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& cb) {
            if (req->method() == Post) {
                auto json = req->getJsonObject();
                if (!json || !(*json)["sku"].isString() || !(*json)["name"].isString() ||
                    !(*json)["price_cents"].isIntegral())
                    return cb(errorResp("sku, name, price_cents required", k400BadRequest));
                long long stock = (*json)["stock"].isIntegral() ? (*json)["stock"].asInt64() : 0;
                auto p = store.create((*json)["sku"].asString(), (*json)["name"].asString(),
                                      (*json)["price_cents"].asInt64(), stock);
                if (!p) return cb(errorResp("invalid product or duplicate sku", k409Conflict));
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
            return cb(store.erase(id) ? jsonResp(Json::Value("deleted"))
                                       : errorResp("product not found", k404NotFound));
        }, {Get, Delete});

    app().registerHandler("/products/{id}/adjust",
        [](const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& cb, long long id) {
            auto json = req->getJsonObject();
            if (!json || !(*json)["delta"].isIntegral())
                return cb(errorResp("integer delta required", k400BadRequest));
            Product out{};
            switch (store.adjust(id, (*json)["delta"].asInt64(), out)) {
                case AdjustResult::Ok: return cb(jsonResp(toJson(out)));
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
