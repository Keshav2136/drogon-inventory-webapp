#pragma once
#include <algorithm>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

struct Product {
    long long id;
    std::string sku;
    std::string name;
    long long priceCents;
    long long stock;
};

enum class AdjustResult { Ok, NotFound, WouldGoNegative };

/** Thread-safe in-memory inventory. SKU is unique; stock never goes negative. */
class InventoryStore {
  public:
    // Returns nullopt on invalid input or duplicate SKU.
    std::optional<Product> create(std::string sku, std::string name,
                                  long long priceCents, long long stock) {
        if (!valid(sku, name, priceCents, stock)) return std::nullopt;
        std::lock_guard<std::mutex> lock(mu_);
        for (const auto& p : products_)
            if (p.sku == sku) return std::nullopt;
        Product p{nextId_++, std::move(sku), std::move(name), priceCents, stock};
        products_.push_back(p);
        return p;
    }
    std::vector<Product> list(std::optional<long long> belowStock) const {
        std::lock_guard<std::mutex> lock(mu_);
        std::vector<Product> out;
        for (const auto& p : products_)
            if (!belowStock || p.stock < *belowStock) out.push_back(p);
        return out;
    }
    std::optional<Product> get(long long id) const {
        std::lock_guard<std::mutex> lock(mu_);
        for (const auto& p : products_)
            if (p.id == id) return p;
        return std::nullopt;
    }
    /** Apply a signed stock delta atomically; reject if it would go below zero. */
    AdjustResult adjust(long long id, long long delta, Product& out) {
        std::lock_guard<std::mutex> lock(mu_);
        for (auto& p : products_)
            if (p.id == id) {
                if (p.stock + delta < 0) return AdjustResult::WouldGoNegative;
                p.stock += delta;
                out = p;
                return AdjustResult::Ok;
            }
        return AdjustResult::NotFound;
    }
    bool erase(long long id) {
        std::lock_guard<std::mutex> lock(mu_);
        auto it = std::remove_if(products_.begin(), products_.end(),
                                 [id](const Product& p) { return p.id == id; });
        if (it == products_.end()) return false;
        products_.erase(it, products_.end());
        return true;
    }
    long long totalValueCents() const {
        std::lock_guard<std::mutex> lock(mu_);
        long long total = 0;
        for (const auto& p : products_) total += p.priceCents * p.stock;
        return total;
    }
    // Hydrate one persisted product at startup (Postgres load); keeps its id.
    bool load(const Product& product) {
        if (product.id <= 0 ||
            !valid(product.sku, product.name, product.priceCents, product.stock))
            return false;
        std::lock_guard<std::mutex> lock(mu_);
        for (const auto& p : products_)
            if (p.id == product.id || p.sku == product.sku) return false;
        products_.push_back(product);
        if (product.id >= nextId_) nextId_ = product.id + 1;
        return true;
    }
    static bool valid(const std::string& sku, const std::string& name,
                      long long priceCents, long long stock) {
        return !sku.empty() && sku.size() <= 64 && !name.empty() &&
               name.size() <= 200 && priceCents >= 0 && stock >= 0;
    }

  private:
    mutable std::mutex mu_;
    std::vector<Product> products_;
    long long nextId_ = 1;
};
