# Inventory Web App (C++ / Drogon)

Drogon 1.9 / C++17 inventory web application with a JSON API. Prices are integer cents.
Store logic is a pure header (`src/InventoryStore.h`, thread-safe,
no Drogon dependency) with its own test. SKU is unique and stock
adjustments are atomic: a delta that would take stock below zero
is rejected with 409 and changes nothing.

## Build and run
```sh
cmake -B build -DCMAKE_PREFIX_PATH=/path/to/drogon-install
cmake --build build
./build/store_test && ./build/web_ui_test           # unit test
./build/inventory_api 8085   # http://127.0.0.1:8085
```

## Web UI
Open `http://127.0.0.1:<port>/` in a browser: an HTML page (embedded in
`src/WebUi.h`, inline CSS/JS, no external assets) served by Drogon at
`GET /`. From the page you can add/delete products, adjust stock by delta, low-stock filter, total value. The page calls the JSON endpoints
below with `fetch()`, so the API is unchanged and still usable directly.

## Endpoints
- `GET /` web UI (HTML)
- `GET /healthz`
- `POST /products` `{"sku":"SKU-1","name":"Keyboard","price_cents":499900,"stock":10}` -> 201 (409 on duplicate SKU)
- `GET /products?below=5` list, optionally only low stock
- `GET|DELETE /products/{id}`
- `POST /products/{id}/adjust` `{"delta":-3}` -> updated product, 409 if stock would go negative
- `GET /inventory/value` -> total stock value in cents

## Honest limits
Starter-grade: in-memory by default (lost on restart unless optional
Postgres below is enabled), auth off by default, binds 127.0.0.1
only. Not production.

## Optional Postgres persistence (including Supabase)

Default is unchanged: in-memory store, data lost on restart, no Postgres
or libpq needed. Persistence needs **both** switches:

1. Build with libpq support (Debian/Ubuntu: `sudo apt install libpq-dev`;
   macOS: `brew install libpq`):
   `cmake -B build -DWITH_POSTGRES=ON -DCMAKE_PREFIX_PATH=/path/to/drogon-install`
2. Set `DATABASE_URL`, or any `PG*` variable, at runtime.

If the env is set but the binary was built without `WITH_POSTGRES`, or the
database is unreachable at startup, the app logs a warning and continues
in-memory. The startup log line (`storage: ...`) always says which mode
is active; the connection string itself is never logged.

Local database (Postgres only; the app runs on the host):

```sh
docker compose up -d            # postgres:16 on 127.0.0.1:5434
export DATABASE_URL=postgresql://app:change-me-local-dev@127.0.0.1:5434/inventory
cmake -B build -DWITH_POSTGRES=ON -DCMAKE_PREFIX_PATH=/path/to/drogon-install
cmake --build build
./build/inventory_api 8085
```

Environment (`src/DbConfig.h`, `.env.example`; the app does not load `.env`
by itself, export the variables):

| Variable | Meaning |
|---|---|
| `DATABASE_URL` | Full libpq connection URI/conninfo. Takes precedence over `PG*`. |
| `PGHOST` / `PGPORT` | Default `127.0.0.1` / `5434` (the compose port). |
| `PGUSER` / `PGDATABASE` | Default `app` / `inventory`. |
| `PGPASSWORD` | No default; set it (or use `DATABASE_URL`). |
| `PGSSLMODE` | e.g. `require` for hosted Postgres; unset = libpq default. |

How it works, honestly: this is starter-grade **write-through dual-write**,
not a database-backed store. The in-memory store stays the runtime source
of truth; on startup rows are loaded from `products` into it, and each
successful mutation is then upserted/deleted in Postgres with parameterized
libpq queries (`src/PostgresStore.h`, compiled only under `WITH_POSTGRES`).
The schema is created on startup (`CREATE TABLE IF NOT EXISTS`; same DDL in
`db/schema.sql`). Limits: a failed DB write is logged to stderr but the
request still succeeds, so memory and DB can diverge; ids are assigned by
the app, so run a single instance; one libpq connection, no pooling or
reconnect. Stock adjustments upsert the updated product row; the `sku` column is `UNIQUE` as a backstop to the in-memory check.

### Supabase

Supabase is just hosted Postgres here: set `DATABASE_URL` to the connection
string from the Supabase dashboard (Connect button) and build as above.
Notes: the pooler endpoint (port 6543, transaction mode) suits the app,
the direct endpoint (5432) suits schema/migration work; keep
`?sslmode=require`; URL-encode special characters in the database
password. This code uses no named prepared statements; if a pooler still
rejects queries, switch that `DATABASE_URL` to session mode or the direct
endpoint. The Supabase `anon`/`service_role` keys are for its HTTP APIs
(PostgREST/Auth), are **not** needed for a direct Postgres connection, and
the `service_role` key must never be embedded in client code. A direct
database connection bypasses Row Level Security (it connects as a database
role, not as an end user), so app-level authorization still matters; run
`db/schema.sql` in the SQL editor if you prefer not to let the app create
tables. Placeholders only in `.env.example`: no real project ref or
password belongs in this repo.

## Optional auth (API key; JWT notes)

Off by default. Set `APP_API_KEY` to a long random value and mutating
endpoints (`POST`/`PUT`/`DELETE`) require `X-Api-Key: <key>` or
`Authorization: Bearer <key>` (401 otherwise); reads, `GET /` and
`GET /healthz` stay public. The web UI prompts for the key
on a 401 and keeps it in `localStorage` — starter-grade, trusted local use
only. Check is in `src/AuthConfig.h` (constant-time compare, unit-tested).

```sh
APP_API_KEY=replace-with-a-long-random-value ./build/inventory_api 8085
curl -H "X-Api-Key: replace-with-a-long-random-value" -X POST localhost:8085/products -H 'Content-Type: application/json' -d '{"sku":"SKU-1","name":"Keyboard","price_cents":499900,"stock":10}'
```

JWT is **not implemented**: no token is verified anywhere in this project,
and an unverified JWT must never be trusted. `JWT_ISSUER`, `JWT_AUDIENCE`
and `JWT_JWKS_URL` in `.env.example` are reserved placeholders for a
future filter that verifies signatures against the issuer's JWKS with a
maintained JWT library and checks `iss`/`aud`/`exp` (for Supabase Auth the
issuer is `https://<project-ref>.supabase.co/auth/v1` and the audience is
typically `authenticated`). Until that exists, the API key above is the
only auth actually enforced.

## Tests

Store, web-UI, DB-config and auth-config tests are pure headers and need
neither Drogon nor Postgres/libpq:

```sh
for t in store_test web_ui_test db_config_test auth_config_test; do
  g++ -std=c++17 -Wall -Wextra tests/$t.cc -o /tmp/$t && /tmp/$t
done
```

Without Drogon installed, `cmake -B build && cmake --build build` also
builds just these tests (with a warning) instead of failing.
