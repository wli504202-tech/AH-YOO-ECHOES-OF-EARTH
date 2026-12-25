#pragma once
#include <atomic>
#include <string>
#include <thread>

// Google account binding + cloud sync primitives.
// Flow (same as the Ah yoo~ Game launcher): game opens a 127.0.0.1 loopback
// server, browser goes to https://ahyoo-gamer-v3.pages.dev/#/outh-account
// (spelling "outh" is intentional), user picks an already-signed-in or other
// Google account, site redirects a one-time code to the loopback, game
// exchanges it at /api/outh-account/exchange with PKCE.
static const char* kGoogleClientId =
    "775151356322-7sjs9eue38mqko0f6j5ocbsnqq7pccb1.apps.googleusercontent.com";
static const char* kOuthPage = "https://ahyoo-gamer-v3.pages.dev/#/outh-account";
static const char* kExchangeUrl =
    "https://ahyoo-gamer-v3.pages.dev/api/outh-account/exchange";
static const char* kCloudBase = "https://ahyoo-cloud.wli504202.workers.dev";

struct HttpResult { int status = 0; std::string body; std::string error; };
HttpResult HttpRequest(const std::string& method, const std::string& url,
                       const std::string& jsonBody, const std::string& bearer);
std::string Sha256Base64Url(const std::string& input);
std::string RandomToken(int bytes = 32);
std::string UrlEncode(const std::string& s);
bool OpenBrowserUrl(const std::string& url);

class LoopbackServer {
public:
    bool Start(std::string& err);          // binds 127.0.0.1, ephemeral port
    int Port() const { return port_; }
    // Non-blocking poll: returns true once the redirect arrived.
    bool Poll(std::string& code, std::string& state, std::string& error);
    void Stop();
    ~LoopbackServer() { Stop(); }
private:
    int port_ = 0;
    std::atomic<bool> done_{false};
    std::string code_, state_, error_;
    std::thread worker_;
    std::atomic<bool> stop_{false};
    long long listenSock_ = -1;
};
