// Pure-logic test for src/DbConfig.h: no libpq, no Drogon, no database.
// POSIX setenv/unsetenv (Linux/macOS). Run: see README "Tests".
#include <cassert>
#include <cstdlib>
#include <iostream>
#include "../src/DbConfig.h"

static void clearEnv() {
    for (const char* n : {"DATABASE_URL", "PGHOST", "PGPORT", "PGUSER",
                          "PGPASSWORD", "PGDATABASE", "PGSSLMODE"})
        unsetenv(n);
}

int main() {
    clearEnv();
    // Default: nothing set -> in-memory.
    assert(!dbconfig::fromEnv().enabled);

    // DATABASE_URL wins verbatim (Supabase-style URI included).
    setenv("DATABASE_URL",
           "postgresql://app:pw@127.0.0.1:5434/inventory?sslmode=require", 1);
    setenv("PGHOST", "ignored.example", 1);
    auto cfg = dbconfig::fromEnv();
    assert(cfg.enabled && cfg.source == "DATABASE_URL");
    assert(cfg.connectionString ==
           "postgresql://app:pw@127.0.0.1:5434/inventory?sslmode=require");

    // PG* fallback: defaults fill host/port/dbname/user, values are quoted.
    clearEnv();
    setenv("PGPASSWORD", "p'a\\ss", 1);
    setenv("PGSSLMODE", "require", 1);
    cfg = dbconfig::fromEnv();
    assert(cfg.enabled && cfg.source == "PG* environment");
    assert(cfg.connectionString.find("host='127.0.0.1'") != std::string::npos);
    assert(cfg.connectionString.find("port='5434'") != std::string::npos);
    assert(cfg.connectionString.find("dbname='inventory'") != std::string::npos);
    assert(cfg.connectionString.find("user='app'") != std::string::npos);
    assert(cfg.connectionString.find("password='p\\'a\\\\ss'") != std::string::npos);
    assert(cfg.connectionString.find("sslmode='require'") != std::string::npos);

    clearEnv();
    assert(!dbconfig::fromEnv().enabled);
    std::cout << "db_config_test passed\n";
    return 0;
}
