# Inventory API (C++ / Drogon)

Drogon 1.9 / C++17 inventory REST API. Prices are integer cents.
Store logic is a pure header (`src/InventoryStore.h`, thread-safe,
no Drogon dependency) with its own test. SKU is unique and stock
adjustments are atomic: a delta that would take stock below zero
is rejected with 409 and changes nothing.

## Build and run
```sh
cmake -B build -DCMAKE_PREFIX_PATH=/path/to/drogon-install
cmake --build build
./build/store_test           # unit test
./build/inventory_api 8085   # http://127.0.0.1:8085
```

## Endpoints
- `GET /healthz`
- `POST /products` `{"sku":"SKU-1","name":"Keyboard","price_cents":499900,"stock":10}` -> 201 (409 on duplicate SKU)
- `GET /products?below=5` list, optionally only low stock
- `GET|DELETE /products/{id}`
- `POST /products/{id}/adjust` `{"delta":-3}` -> updated product, 409 if stock would go negative
- `GET /inventory/value` -> total stock value in cents

## Honest limits
Starter-grade: in-memory (lost on restart), no auth, binds 127.0.0.1
only. Not production.
