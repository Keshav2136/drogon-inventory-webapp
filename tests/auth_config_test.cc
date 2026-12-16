// Pure-logic test for src/AuthConfig.h: no Drogon, no secrets (test key only).
#include <cassert>
#include <cstdlib>
#include <iostream>
#include "../src/AuthConfig.h"

int main() {
    unsetenv("APP_API_KEY");
    auto off = authconfig::fromEnv();
    assert(!off.enabled());
    assert(authconfig::authorized(off, "", ""));  // disabled: everything open

    setenv("APP_API_KEY", "test-key-123", 1);
    auto on = authconfig::fromEnv();
    assert(on.enabled());
    assert(authconfig::authorized(on, "test-key-123", ""));
    assert(authconfig::authorized(on, "", "Bearer test-key-123"));
    assert(authconfig::authorized(on, "", "bearer test-key-123"));
    assert(!authconfig::authorized(on, "", ""));
    assert(!authconfig::authorized(on, "wrong", ""));
    assert(!authconfig::authorized(on, "", "Bearer wrong"));
    assert(!authconfig::authorized(on, "test-key-1234", ""));
    unsetenv("APP_API_KEY");
    std::cout << "auth_config_test passed\n";
    return 0;
}
