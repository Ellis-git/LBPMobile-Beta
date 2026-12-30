/* SPDX-License-Identifier: GPL-3.0-or-later */
/* cpp-httplib + OpenSSL for the lbppc.com sign-in (runtime_signin.c). Compiled with
   CPPHTTPLIB_OPENSSL_SUPPORT (+ the two disables bbnet uses, see gpu/CMakeLists.txt): httplib then
   checks the chain and the host name itself, and the CA is the embedded ISRG Root X1 + X2 - the
   roots Let's Encrypt's lbppc.com certificates chain to (scripts/tls_trust.py explains why both are
   needed): a phone's OpenSSL has no system trust store it can read, and iOS has none at all. */
#include "runtime_signin_https.h"

#include <httplib.h>
#include <openssl/evp.h>

#include <cstdio>
#include <cstring>
#include <string>

/* From https://letsencrypt.org/certificates/ , the same two roots scripts/tls_trust.py loads
   (SHA-256 fingerprints there): ISRG Root X1 (valid to 2035) and X2 (to 2040). */
static const char kLetsEncryptRoots[] =
    "-----BEGIN CERTIFICATE-----\n"
    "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\n"
    "-----END CERTIFICATE-----\n"
    "-----BEGIN CERTIFICATE-----\n"
    "MIICGzCCAaGgAwIBAgIQQdKd0XLq7qeAwSxs6S+HUjAKBggqhkjOPQQDAzBPMQsw\n"
    "CQYDVQQGEwJVUzEpMCcGA1UEChMgSW50ZXJuZXQgU2VjdXJpdHkgUmVzZWFyY2gg\n"
    "R3JvdXAxFTATBgNVBAMTDElTUkcgUm9vdCBYMjAeFw0yMDA5MDQwMDAwMDBaFw00\n"
    "MDA5MTcxNjAwMDBaME8xCzAJBgNVBAYTAlVTMSkwJwYDVQQKEyBJbnRlcm5ldCBT\n"
    "ZWN1cml0eSBSZXNlYXJjaCBHcm91cDEVMBMGA1UEAxMMSVNSRyBSb290IFgyMHYw\n"
    "EAYHKoZIzj0CAQYFK4EEACIDYgAEzZvVn4CDCuwJSvMWSj5cz3es3mcFDR0HttwW\n"
    "+1qLFNvicWDEukWVEYmO6gbf9yoWHKS5xcUy4APgHoIYOIvXRdgKam7mAHf7AlF9\n"
    "ItgKbppbd9/w+kHsOdx1ymgHDB/qo0IwQDAOBgNVHQ8BAf8EBAMCAQYwDwYDVR0T\n"
    "AQH/BAUwAwEB/zAdBgNVHQ4EFgQUfEKWrt5LSDv6kviejM9ti6lyN5UwCgYIKoZI\n"
    "zj0EAwMDaAAwZQIwe3lORlCEwkSHRhtFcP9Ymd70/aTSVaYgLXTWNLxBo1BfASdW\n"
    "tL4ndQavEi51mI38AjEAi/V3bNTIZargCyzuFJ0nN6T5U6VR5CmD1/iQMVtCnwr1\n"
    "/q4AaOeMSQ+2b1tbFfLn\n"
    "-----END CERTIFICATE-----\n";

namespace {

void base64url(const unsigned char *in, size_t n, char *out)
{
    static const char table[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    size_t i, j = 0;
    for (i = 0; i + 2 < n; i += 3) {
        unsigned v = ((unsigned)in[i] << 16) | ((unsigned)in[i + 1] << 8) | in[i + 2];
        out[j++] = table[(v >> 18) & 63];
        out[j++] = table[(v >> 12) & 63];
        out[j++] = table[(v >> 6) & 63];
        out[j++] = table[v & 63];
    }
    if (i < n) {
        unsigned v = (unsigned)in[i] << 16;
        if (i + 1 < n) v |= (unsigned)in[i + 1] << 8;
        out[j++] = table[(v >> 18) & 63];
        out[j++] = table[(v >> 12) & 63];
        if (i + 1 < n) out[j++] = table[(v >> 6) & 63];
    }
    out[j] = 0;
}

/* One flat string field of a JSON reply ("error" in Ory's failures). */
std::string jsonField(const std::string &json, const char *key)
{
    std::string pat = "\"" + std::string(key) + "\"";
    size_t p = json.find(pat);
    if (p == std::string::npos) return {};
    p += pat.size();
    while (p < json.size() && (json[p] == ' ' || json[p] == '\t' || json[p] == '\r' || json[p] == '\n'))
        p++;
    if (p >= json.size() || json[p] != ':') return {};
    p++;
    while (p < json.size() && (json[p] == ' ' || json[p] == '\t' || json[p] == '\r' || json[p] == '\n'))
        p++;
    if (p >= json.size() || json[p] != '"') return {};
    p++;
    std::string out;
    while (p < json.size() && json[p] != '"' && out.size() < 256) {
        if (json[p] == '\\' && p + 1 < json.size()) p++;
        out += json[p++];
    }
    return out;
}

/* https://host[:port]/path -> the origin httplib's universal client takes and the request path. */
bool splitUrl(const char *url, std::string &origin, std::string &path)
{
    const char *rest;
    const char *slash;
    std::string hostport;
    if (strncmp(url, "https://", 8) != 0) return false;
    rest = url + 8;
    slash = strchr(rest, '/');
    hostport = slash ? std::string(rest, (size_t)(slash - rest)) : std::string(rest);
    path = slash ? std::string(slash) : std::string("/");
    if (hostport.empty()) return false;
    origin = "https://" + hostport;
    return true;
}

int request(bool post, const char *url, const char *body, const char *bearer, char *out,
            size_t out_cap, char *err, size_t err_cap)
{
    std::string origin, path;
    if (!splitUrl(url, origin, path)) {
        if (err && err_cap) snprintf(err, err_cap, "Bad URL: %s", url);
        return -1;
    }
    httplib::Client client(origin);
    if (!client.is_valid()) {
        if (err && err_cap) snprintf(err, err_cap, "Bad URL: %s", url);
        return -1;
    }
    client.set_connection_timeout(15);
    client.set_read_timeout(15);
    /* the two Let's Encrypt roots, in place of a system store the phone has none of */
    client.load_ca_cert_store(kLetsEncryptRoots, sizeof(kLetsEncryptRoots) - 1);

    httplib::Headers headers = {{"Accept", "application/json"},
                                {"User-Agent", "LBPPC launcher"}};
    if (bearer) headers.emplace("Authorization", std::string("Bearer ") + bearer);
    httplib::Result result =
        post ? client.Post(path, headers, body ? body : "", "application/x-www-form-urlencoded")
             : client.Get(path, headers);
    if (!result) {
        if (err && err_cap)
            snprintf(err, err_cap, "lbppc.com could not be reached: %s",
                     httplib::to_string(result.error()).c_str());
        return -1;
    }
    if (result->status >= 400) {
        /* Ory Hydra answers a bad code or refresh with {"error":"invalid_grant", ...} */
        std::string reason = jsonField(result->body, "error");
        if (err && err_cap) {
            if (!reason.empty())
                snprintf(err, err_cap, "%s", reason.c_str());
            else
                snprintf(err, err_cap, "HTTP %d", result->status);
        }
        return -1;
    }
    if (out && out_cap) snprintf(out, out_cap, "%s", result->body.c_str());
    return 0;
}

} // namespace

extern "C" void lbppc_https_sha256_b64url(const char *text, char *out)
{
    unsigned char digest[32];
    unsigned int digest_len = 0;
    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    if (!ctx) {
        out[0] = 0;
        return;
    }
    EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr);
    EVP_DigestUpdate(ctx, text, strlen(text));
    EVP_DigestFinal_ex(ctx, digest, &digest_len);
    EVP_MD_CTX_free(ctx);
    base64url(digest, digest_len, out);
}

extern "C" int lbppc_https_post(const char *url, const char *form, char *out, size_t out_cap,
                                char *err, size_t err_cap)
{
    return request(true, url, form, nullptr, out, out_cap, err, err_cap);
}

extern "C" int lbppc_https_get(const char *url, const char *bearer, char *out, size_t out_cap,
                               char *err, size_t err_cap)
{
    return request(false, url, nullptr, bearer, out, out_cap, err, err_cap);
}
