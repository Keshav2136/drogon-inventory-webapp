#pragma once
#include <cstdlib>
#include <string>

// Database configuration from the environment. Pure header: no libpq, no
// Drogon, so it is unit-testable in the default (in-memory) build.
//
// Postgres is used only when BOTH are true:
//   1. the app was built with -DWITH_POSTGRES=ON (links libpq), and
//   2. DATABASE_URL is set, or at least one PG* variable is set.
// Otherwise the app runs on the in-memory store, exactly as before.
//
// DATABASE_URL (takes precedence) is passed verbatim to libpq, so both
// postgresql://user:password@host:port/dbname?sslmode=require (e.g. the
// Supabase pooler/direct connection string) and keyword conninfo work.
// PG* fallback: PGHOST (default 127.0.0.1), PGPORT (default 5434,
// the docker-compose port), PGUSER (default app), PGPASSWORD (no default),
// PGDATABASE (default inventory), PGSSLMODE (e.g. require; unset = libpq
// default). Never log connectionString: it may contain a password.
namespace dbconfig {

struct Config {
    bool enabled = false;
    std::string connectionString;
    std::string source;  // "DATABASE_URL" or "PG* environment"; safe to log
};

inline std::string envValue(const char* name) {
    const char* v = std::getenv(name);
    return v ? std::string(v) : std::string();
}

// Quote one value for a libpq keyword/value conninfo string.
inline std::string quoteValue(const std::string& value) {
    std::string out = "'";
    for (char c : value) {
        if (c == '\\' || c == '\'') out += '\\';
        out += c;
    }
    out += '\'';
    return out;
}

inline Config fromEnv() {
    const std::string url = envValue("DATABASE_URL");
    if (!url.empty()) return Config{true, url, "DATABASE_URL"};

    static const char* kPgVars[] = {"PGHOST", "PGPORT", "PGUSER",
                                    "PGPASSWORD", "PGDATABASE", "PGSSLMODE"};
    bool anySet = false;
    for (const char* name : kPgVars)
        if (!envValue(name).empty()) anySet = true;
    if (!anySet) return Config{};  // default: in-memory

    auto part = [](const char* key, const char* name, const std::string& fallback) {
        const std::string v = envValue(name);
        return std::string(key) + "=" + quoteValue(v.empty() ? fallback : v) + " ";
    };
    std::string conn;
    conn += part("host", "PGHOST", "127.0.0.1");
    conn += part("port", "PGPORT", "5434");
    conn += part("dbname", "PGDATABASE", "inventory");
    conn += part("user", "PGUSER", "app");
    if (!envValue("PGPASSWORD").empty())
        conn += part("password", "PGPASSWORD", "");
    if (!envValue("PGSSLMODE").empty())
        conn += part("sslmode", "PGSSLMODE", "");
    return Config{true, conn, "PG* environment"};
}

}  // namespace dbconfig
