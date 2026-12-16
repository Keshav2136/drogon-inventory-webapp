#pragma once
#include <cstdlib>
#include <string>

// Optional API-key auth, env-configured and OFF by default. Pure header:
// no Drogon/libpq dependency, unit-testable in the default build.
//
//   APP_API_KEY unset/empty -> auth disabled; every endpoint is open,
//                              exactly as before.
//   APP_API_KEY set         -> mutating endpoints (POST/PUT/DELETE) require
//                              header "X-Api-Key: <key>" or
//                              "Authorization: Bearer <key>", else 401.
//                              Reads, GET / and GET /healthz stay public
//                              (the URL shortener's GET /r/{code} redirect
//                              also stays public, by design).
//
// JWT is NOT implemented here: there is no token-verification code in this
// project, and unverified JWTs must never be trusted. See the README "Auth"
// section for the JWT/Supabase-Auth notes and the env vars reserved for a
// future JWKS-verifying filter. The API key above is the only auth enforced.
namespace authconfig {

struct Config {
    std::string apiKey;
    bool enabled() const { return !apiKey.empty(); }
};

inline Config fromEnv() {
    const char* key = std::getenv("APP_API_KEY");
    return Config{key ? std::string(key) : std::string()};
}

// Lengths may leak via timing; the key bytes do not short-circuit.
inline bool constantTimeEqual(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    unsigned char diff = 0;
    for (std::size_t i = 0; i < a.size(); ++i)
        diff |= static_cast<unsigned char>(a[i]) ^ static_cast<unsigned char>(b[i]);
    return diff == 0;
}

inline bool authorized(const Config& cfg, const std::string& apiKeyHeader,
                       const std::string& authorizationHeader) {
    if (!cfg.enabled()) return true;
    if (constantTimeEqual(apiKeyHeader, cfg.apiKey)) return true;
    const std::string prefix = "Bearer ";  // auth scheme is case-insensitive
    if (authorizationHeader.size() > prefix.size()) {
        bool schemeMatches = true;
        for (std::size_t i = 0; i < prefix.size(); ++i) {
            char c = authorizationHeader[i];
            if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
            char want = prefix[i];
            if (want >= 'A' && want <= 'Z') want = static_cast<char>(want - 'A' + 'a');
            if (c != want) schemeMatches = false;
        }
        if (schemeMatches)
            return constantTimeEqual(authorizationHeader.substr(prefix.size()), cfg.apiKey);
    }
    return false;
}

}  // namespace authconfig
