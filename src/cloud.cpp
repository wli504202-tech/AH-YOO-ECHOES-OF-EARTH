#include "cloud.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <winhttp.h>
#include <shellapi.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

// ---------------- SHA-256 (for PKCE S256) ----------------
namespace {
struct Sha256 {
    unsigned h[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,
                     0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    static unsigned rotr(unsigned x, int n) { return (x >> n) | (x << (32 - n)); }
    void block(const unsigned char* p) {
        static const unsigned K[64] = {
            0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
            0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
            0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
            0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
            0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
            0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
            0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
            0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
        unsigned w[64];
        for (int i = 0; i < 16; i++)
            w[i] = (p[i*4] << 24) | (p[i*4+1] << 16) | (p[i*4+2] << 8) | p[i*4+3];
        for (int i = 16; i < 64; i++) {
            unsigned s0 = rotr(w[i-15],7) ^ rotr(w[i-15],18) ^ (w[i-15] >> 3);
            unsigned s1 = rotr(w[i-2],17) ^ rotr(w[i-2],19) ^ (w[i-2] >> 10);
            w[i] = w[i-16] + s0 + w[i-7] + s1;
        }
        unsigned a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],hh=h[7];
        for (int i = 0; i < 64; i++) {
            unsigned S1 = rotr(e,6) ^ rotr(e,11) ^ rotr(e,25);
            unsigned ch = (e & f) ^ (~e & g);
            unsigned t1 = hh + S1 + ch + K[i] + w[i];
            unsigned S0 = rotr(a,2) ^ rotr(a,13) ^ rotr(a,22);
            unsigned mj = (a & b) ^ (a & c) ^ (b & c);
            unsigned t2 = S0 + mj;
            hh=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
        }
        h[0]+=a;h[1]+=b;h[2]+=c;h[3]+=d;h[4]+=e;h[5]+=f;h[6]+=g;h[7]+=hh;
    }
    void digest(const std::string& in, unsigned char out[32]) {
        std::string msg = in;
        unsigned long long bits = (unsigned long long)in.size() * 8;
        msg += (char)0x80;
        while (msg.size() % 64 != 56) msg += (char)0;
        for (int i = 7; i >= 0; i--) msg += (char)((bits >> (i * 8)) & 255);
        for (size_t i = 0; i < msg.size(); i += 64)
            block((const unsigned char*)msg.data() + i);
        for (int i = 0; i < 8; i++)
            for (int j = 0; j < 4; j++) out[i*4+j] = (h[i] >> (24 - j*8)) & 255;
    }
};
std::string B64Url(const unsigned char* d, size_t n) {
    static const char* t = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    std::string o;
    for (size_t i = 0; i < n; i += 3) {
        unsigned v = d[i] << 16;
        if (i + 1 < n) v |= d[i+1] << 8;
        if (i + 2 < n) v |= d[i+2];
        o += t[(v >> 18) & 63]; o += t[(v >> 12) & 63];
        if (i + 1 < n) o += t[(v >> 6) & 63];
        if (i + 2 < n) o += t[v & 63];
    }
    return o;
}
}  // namespace
std::string Sha256Base64Url(const std::string& input) {
    unsigned char out[32]; Sha256 s; s.digest(input, out);
    return B64Url(out, 32);
}
std::string RandomToken(int bytes) {
    std::random_device rd;
    std::string raw;
    for (int i = 0; i < bytes; i++) raw += (char)(rd() & 255);
    return B64Url((const unsigned char*)raw.data(), raw.size());
}
std::string UrlEncode(const std::string& s) {
    std::string o; char buf[4];
    for (unsigned char c : s) {
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~')
            o += (char)c;
        else { snprintf(buf, sizeof buf, "%%%02X", c); o += buf; }
    }
    return o;
}
bool OpenBrowserUrl(const std::string& url) {
#ifdef _WIN32
    return (INT_PTR)ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr,
                                  SW_SHOWNORMAL) > 32;
#else
    std::string cmd = "xdg-open '" + url + "' >/dev/null 2>&1 &";
    return system(cmd.c_str()) == 0;
#endif
}

// ---------------- HTTP ----------------
#ifdef _WIN32
HttpResult HttpRequest(const std::string& method, const std::string& url,
                       const std::string& jsonBody, const std::string& bearer) {
    HttpResult r;
    // parse https://host/path
    std::string rest = url;
    bool https = true;
    if (rest.rfind("https://", 0) == 0) rest = rest.substr(8);
    else if (rest.rfind("http://", 0) == 0) { rest = rest.substr(7); https = false; }
    size_t slash = rest.find('/');
    std::string host = rest.substr(0, slash);
    std::string path = slash == std::string::npos ? "/" : rest.substr(slash);
    auto widen = [](const std::string& s) {
        return std::wstring(s.begin(), s.end());
    };
    HINTERNET ses = WinHttpOpen(L"EchoesOfEarth/0.3.1", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!ses) { r.error = "WinHTTP 初始化失敗"; return r; }
    WinHttpSetTimeouts(ses, 8000, 8000, 10000, 15000);
    HINTERNET con = WinHttpConnect(ses, widen(host).c_str(),
                                   https ? INTERNET_DEFAULT_HTTPS_PORT
                                         : INTERNET_DEFAULT_HTTP_PORT, 0);
    if (!con) { r.error = "連不上伺服器"; WinHttpCloseHandle(ses); return r; }
    HINTERNET req = WinHttpOpenRequest(con, widen(method).c_str(), widen(path).c_str(),
                                       nullptr, WINHTTP_NO_REFERER,
                                       WINHTTP_DEFAULT_ACCEPT_TYPES,
                                       https ? WINHTTP_FLAG_SECURE : 0);
    if (!req) { r.error = "建立請求失敗"; WinHttpCloseHandle(con); WinHttpCloseHandle(ses); return r; }
    std::wstring headers = L"Content-Type: application/json\r\n";
    if (!bearer.empty()) headers += L"Authorization: Bearer " + widen(bearer) + L"\r\n";
    BOOL ok = WinHttpSendRequest(req, headers.c_str(), (DWORD)headers.size(),
                                 jsonBody.empty() ? WINHTTP_NO_REQUEST_DATA
                                                  : (LPVOID)jsonBody.data(),
                                 (DWORD)jsonBody.size(), (DWORD)jsonBody.size(), 0);
    if (!ok || !WinHttpReceiveResponse(req, nullptr)) {
        r.error = "網路請求失敗，請檢查網路後再試";
    } else {
        DWORD status = 0, sz = sizeof(status);
        WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                            WINHTTP_HEADER_NAME_BY_INDEX, &status, &sz,
                            WINHTTP_NO_HEADER_INDEX);
        r.status = (int)status;
        char buf[8192]; DWORD read = 0;
        while (WinHttpReadData(req, buf, sizeof buf, &read) && read > 0) {
            r.body.append(buf, read); read = 0;
        }
    }
    WinHttpCloseHandle(req); WinHttpCloseHandle(con); WinHttpCloseHandle(ses);
    return r;
}
#else
HttpResult HttpRequest(const std::string& method, const std::string& url,
                       const std::string& jsonBody, const std::string& bearer) {
    HttpResult r;
    // Linux QA path uses curl (present on the VM); Windows uses WinHTTP above.
    std::string bodyFile = "/tmp/ahyoo-http-body.json";
    if (!jsonBody.empty()) {
        FILE* f = fopen(bodyFile.c_str(), "wb");
        if (f) { fwrite(jsonBody.data(), 1, jsonBody.size(), f); fclose(f); }
    }
    std::string safeBearer;
    for (char c : bearer)
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-')
            safeBearer += c;
    std::string cmd = "curl -sS -m 15 -X " + method +
        " -H 'Content-Type: application/json'";
    if (!safeBearer.empty()) cmd += " -H 'Authorization: Bearer " + safeBearer + "'";
    if (!jsonBody.empty()) cmd += " --data-binary @" + bodyFile;
    cmd += " -w '\\n%{http_code}' '" + url + "' 2>/dev/null";
    FILE* p = popen(cmd.c_str(), "r");
    if (!p) { r.error = "無法啟動網路請求"; return r; }
    std::string out; char buf[8192]; size_t n;
    while ((n = fread(buf, 1, sizeof buf, p)) > 0) out.append(buf, n);
    int rc = pclose(p);
    size_t nl = out.rfind('\n');
    if (nl != std::string::npos) {
        r.status = atoi(out.c_str() + nl + 1);
        r.body = out.substr(0, nl);
    }
    if (rc != 0 && r.status == 0) r.error = "網路請求失敗，請檢查網路後再試";
    return r;
}
#endif

// ---------------- loopback OAuth redirect server ----------------
static std::string QueryParam(const std::string& q, const std::string& key) {
    std::string pat = key + "=";
    size_t pos = q.find(pat);
    if (pos == std::string::npos) return "";
    pos += pat.size();
    size_t end = q.find('&', pos);
    std::string v = q.substr(pos, end == std::string::npos ? std::string::npos : end - pos);
    std::string o;
    for (size_t i = 0; i < v.size(); i++) {
        if (v[i] == '%' && i + 2 < v.size()) {
            o += (char)strtol(v.substr(i + 1, 2).c_str(), nullptr, 16); i += 2;
        } else if (v[i] == '+') o += ' ';
        else o += v[i];
    }
    return o;
}
bool LoopbackServer::Start(std::string& err) {
#ifdef _WIN32
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
#endif
    long long s = (long long)socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) { err = "無法建立本機登入伺服器"; return false; }
    sockaddr_in addr{}; addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK); addr.sin_port = 0;
    if (bind((int)s, (sockaddr*)&addr, sizeof addr) != 0 || listen((int)s, 4) != 0) {
        err = "本機登入伺服器啟動失敗";
#ifdef _WIN32
        closesocket((SOCKET)s);
#else
        close((int)s);
#endif
        return false;
    }
    sockaddr_in bound{}; 
#ifdef _WIN32
    int blen = sizeof bound;
#else
    socklen_t blen = sizeof bound;
#endif
    getsockname((int)s, (sockaddr*)&bound, &blen);
    port_ = ntohs(bound.sin_port);
    listenSock_ = s; stop_ = false; done_ = false;
    worker_ = std::thread([this]() {
        auto deadline = std::chrono::steady_clock::now() + std::chrono::minutes(5);
        while (!stop_ && std::chrono::steady_clock::now() < deadline) {
            fd_set rf; FD_ZERO(&rf); FD_SET((int)listenSock_, &rf);
            timeval tv{0, 200000};
            if (select((int)listenSock_ + 1, &rf, nullptr, nullptr, &tv) <= 0) continue;
            long long c = (long long)accept((int)listenSock_, nullptr, nullptr);
            if (c < 0) continue;
            char buf[8192] = {0};
            recv((int)c, buf, sizeof buf - 1, 0);
            std::string req = buf;
            size_t q = req.find("/oauth2callback?");
            if (q != std::string::npos) {
                size_t e = req.find(' ', q);
                std::string query = req.substr(q + 16, e - q - 16);
                code_ = QueryParam(query, "code");
                state_ = QueryParam(query, "state");
                error_ = QueryParam(query, "error");
                const char* html =
                    "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\n"
                    "Connection: close\r\n\r\n<!DOCTYPE html><html lang=\"zh-Hant\">"
                    "<head><meta charset=\"utf-8\"><title>帳號綁定成功</title></head>"
                    "<body style=\"background:#0b0820;color:#f3e9c8;font-family:sans-serif;"
                    "text-align:center;padding-top:18vh\">"
                    "<h1>帳號綁定成功，請返回遊戲</h1>"
                    "<p>AH YOO~ : ECHOES OF EARTH</p></body></html>";
                send((int)c, html, (int)strlen(html), 0);
                done_ = true;
            } else {
                const char* nf = "HTTP/1.1 404 Not Found\r\nConnection: close\r\n\r\n";
                send((int)c, nf, (int)strlen(nf), 0);
            }
#ifdef _WIN32
            closesocket((SOCKET)c);
#else
            close((int)c);
#endif
            if (done_) break;
        }
        if (!done_ && !stop_) { error_ = "timeout"; done_ = true; }
    });
    return true;
}
bool LoopbackServer::Poll(std::string& code, std::string& state, std::string& error) {
    if (!done_) return false;
    code = code_; state = state_; error = error_;
    return true;
}
void LoopbackServer::Stop() {
    stop_ = true;
    if (worker_.joinable()) worker_.join();
    if (listenSock_ >= 0) {
#ifdef _WIN32
        closesocket((SOCKET)listenSock_);
#else
        close((int)listenSock_);
#endif
        listenSock_ = -1;
    }
}
