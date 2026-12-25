#pragma once
// Minimal JSON parser for game.json / song.json (mod files). No external dep.
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <vector>

struct Json {
    enum Type { Null, Bool, Num, Str, Arr, Obj } type = Null;
    bool b = false;
    double num = 0;
    std::string str;
    std::vector<Json> arr;
    std::map<std::string, Json> obj;
    const Json* Find(const std::string& k) const {
        if (type != Obj) return nullptr;
        auto it = obj.find(k);
        return it == obj.end() ? nullptr : &it->second;
    }
    std::string GetStr(const std::string& k, const std::string& dflt = "") const {
        const Json* j = Find(k);
        return (j && j->type == Str) ? j->str : dflt;
    }
    double GetNum(const std::string& k, double dflt = 0) const {
        const Json* j = Find(k);
        if (j && j->type == Num) return j->num;
        if (j && j->type == Str) return atof(j->str.c_str());
        return dflt;
    }
    bool GetBool(const std::string& k, bool dflt = false) const {
        const Json* j = Find(k);
        return (j && j->type == Bool) ? j->b : dflt;
    }
};

struct JsonParser {
    const char* p;
    bool ok = true;
    std::string err;
    explicit JsonParser(const std::string& s) : p(s.c_str()), owned_(s) { p = owned_.c_str(); }
    std::string owned_;
    void Ws() { while (*p && isspace((unsigned char)*p)) p++; }
    Json Parse() { Json j = Value(); Ws(); if (*p) { ok = false; err = "trailing characters"; } return j; }
    Json Value() {
        Ws();
        if (*p == '{') return Object();
        if (*p == '[') return Array();
        if (*p == '"') { Json j; j.type = Json::Str; j.str = String(); return j; }
        if (!strncmp(p, "true", 4)) { p += 4; Json j; j.type = Json::Bool; j.b = true; return j; }
        if (!strncmp(p, "false", 5)) { p += 5; Json j; j.type = Json::Bool; return j; }
        if (!strncmp(p, "null", 4)) { p += 4; return Json{}; }
        char* end = nullptr;
        double v = strtod(p, &end);
        if (end == p) { ok = false; err = std::string("unexpected character: ") + (*p ? std::string(1, *p) : std::string("EOF")); return Json{}; }
        p = end; Json j; j.type = Json::Num; j.num = v; return j;
    }
    Json Object() {
        Json j; j.type = Json::Obj; p++; Ws();
        if (*p == '}') { p++; return j; }
        while (ok) {
            Ws();
            if (*p != '"') { ok = false; err = "object key must be string"; break; }
            std::string k = String(); Ws();
            if (*p != ':') { ok = false; err = "expected ':'"; break; }
            p++;
            j.obj[k] = Value(); Ws();
            if (*p == ',') { p++; continue; }
            if (*p == '}') { p++; break; }
            ok = false; err = "expected ',' or '}'";
        }
        return j;
    }
    Json Array() {
        Json j; j.type = Json::Arr; p++; Ws();
        if (*p == ']') { p++; return j; }
        while (ok) {
            j.arr.push_back(Value()); Ws();
            if (*p == ',') { p++; continue; }
            if (*p == ']') { p++; break; }
            ok = false; err = "expected ',' or ']'";
        }
        return j;
    }
    static void AppendUtf8(std::string& out, unsigned cp) {
        if (cp < 0x80) out += (char)cp;
        else if (cp < 0x800) { out += (char)(0xC0 | (cp >> 6)); out += (char)(0x80 | (cp & 0x3F)); }
        else if (cp < 0x10000) { out += (char)(0xE0 | (cp >> 12)); out += (char)(0x80 | ((cp >> 6) & 0x3F)); out += (char)(0x80 | (cp & 0x3F)); }
        else { out += (char)(0xF0 | (cp >> 18)); out += (char)(0x80 | ((cp >> 12) & 0x3F)); out += (char)(0x80 | ((cp >> 6) & 0x3F)); out += (char)(0x80 | (cp & 0x3F)); }
    }
    unsigned Hex4() {
        unsigned v = 0;
        for (int i = 0; i < 4; i++) {
            char c = *p++; v <<= 4;
            if (c >= '0' && c <= '9') v += c - '0';
            else if (c >= 'a' && c <= 'f') v += c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') v += c - 'A' + 10;
            else { ok = false; err = "bad \\u escape"; }
        }
        return v;
    }
    std::string String() {
        std::string out; p++;  // opening quote
        while (*p && *p != '"') {
            if (*p == '\\') {
                p++;
                switch (*p) {
                    case 'n': out += '\n'; p++; break;
                    case 't': out += '\t'; p++; break;
                    case 'r': out += '\r'; p++; break;
                    case 'b': out += '\b'; p++; break;
                    case 'f': out += '\f'; p++; break;
                    case 'u': {
                        p++; unsigned cp = Hex4();
                        if (cp >= 0xD800 && cp <= 0xDBFF && p[0] == '\\' && p[1] == 'u') {
                            p += 2; unsigned lo = Hex4();
                            cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                        }
                        AppendUtf8(out, cp); break;
                    }
                    default: out += *p; p++; break;
                }
            } else out += *p++;
        }
        if (*p == '"') p++; else { ok = false; err = "unterminated string"; }
        return out;
    }
};
inline bool ParseJson(const std::string& text, Json& out, std::string& err) {
    JsonParser ps(text);
    out = ps.Parse();
    err = ps.err;
    return ps.ok;
}
