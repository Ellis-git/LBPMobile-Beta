/* SPDX-License-Identifier: GPL-3.0-or-later */
/* shadNet's friends protocol for the launcher (runtime_friends.h): the Create-command framing and
   the Login / AddFriend / RemoveFriend messages of scripts/online_accounts.py, over one connection
   per operation. Every read and write runs against a deadline, and every length the server sends is
   checked before it is used: a broken server fails the operation instead of hanging the UI. */
#include "runtime_friends.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET lbppc_socket;
#define LBPPC_SOCK_BAD INVALID_SOCKET
#else
#include <cerrno>
#include <fcntl.h>
#include <netdb.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
typedef int lbppc_socket;
#define LBPPC_SOCK_BAD (-1)
#endif

#ifdef LBPPC_HAVE_OPENSSL
#include <openssl/bio.h>
#include <openssl/err.h>
#include <openssl/pem.h>
#include <openssl/ssl.h>
#include <openssl/x509v3.h>
/* From https://letsencrypt.org/certificates/ , the same two roots scripts/tls_trust.py loads: a
   phone's OpenSSL has no system trust store it can read, and iOS has none at all. */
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
#endif

namespace {

/* ---- the shared list ---- */

struct Entry {
    std::string name;
    int online = 0;
    int section = LBPPC_FRIENDS_LIST;
};

struct Config {
    std::string server, name, password;
};

enum Op { OP_REFRESH, OP_ADD, OP_REMOVE };

constexpr int64_t kDeadlineMs = 30000;   /* one operation, connect to close */
constexpr size_t kMaxPacket = 1u << 20;  /* a packet the server may not make us allocate past */
constexpr size_t kMaxName = 64;
constexpr int kMaxNotifications = 256;   /* packets skipped while waiting for our own reply */

std::mutex g_mu;
Config g_cfg;
std::vector<Entry> g_list;
std::string g_status, g_action;
int g_state = LBPPC_FRIENDS_IDLE;
unsigned g_version = 0;
uint64_t g_generation = 0;
bool g_running = false;
std::thread g_thread;
std::atomic<bool> g_abort{false};

void set_status_locked(const std::string &text)
{
    g_status = text;
}

bool valid_name(const std::string &name)
{
    if (name.size() < 3 || name.size() > 16) return false;
    for (unsigned char ch : name)
        if (!(std::isalnum(ch) || ch == '_' || ch == '-')) return false;
    return true;
}

bool same_name(const std::string &a, const std::string &b)
{
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i)
        if (std::tolower((unsigned char)a[i]) != std::tolower((unsigned char)b[i])) return false;
    return true;
}

/* ---- sockets ---- */

int64_t now_ms()
{
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

void sockets_ready()
{
#ifdef _WIN32
    static std::once_flag once;
    std::call_once(once, [] {
        WSADATA data;
        WSAStartup(MAKEWORD(2, 2), &data);
    });
#endif
}

/* Waits until fd is readable (want_read) or writable, until the deadline. Wakes every 500 ms to
   notice lbppc_friends_shutdown(). */
bool wait_fd(lbppc_socket fd, bool want_read, int64_t deadline, std::string &err)
{
    for (;;) {
        if (g_abort.load()) {
            err = "cancelled";
            return false;
        }
        int64_t left = deadline - now_ms();
        if (left <= 0) {
            err = "timed out";
            return false;
        }
        if (left > 500) left = 500;
        fd_set read_set, write_set;
        FD_ZERO(&read_set);
        FD_ZERO(&write_set);
        if (want_read)
            FD_SET(fd, &read_set);
        else
            FD_SET(fd, &write_set);
        struct timeval tv;
        tv.tv_sec = (long)(left / 1000);
        tv.tv_usec = (long)((left % 1000) * 1000);
#ifdef _WIN32
        int nfds = 0;
#else
        int nfds = (int)fd + 1;
#endif
        int ready = select(nfds, want_read ? &read_set : nullptr, want_read ? nullptr : &write_set,
                           nullptr, &tv);
        if (ready < 0) {
#ifdef _WIN32
            err = "the connection failed";
#else
            if (errno == EINTR) continue;
            err = strerror(errno);
#endif
            return false;
        }
        if (ready > 0) return true;
    }
}

struct Conn {
    lbppc_socket fd = LBPPC_SOCK_BAD;
    void *ssl = nullptr; /* an SSL* when the build has OpenSSL and the address was tls:// */
};

void conn_close(Conn &c)
{
    if (c.ssl) {
#ifdef LBPPC_HAVE_OPENSSL
        SSL_shutdown((SSL *)c.ssl);
        SSL_free((SSL *)c.ssl);
#endif
        c.ssl = nullptr;
    }
    if (c.fd != LBPPC_SOCK_BAD) {
#ifdef _WIN32
        closesocket(c.fd);
#else
        close(c.fd);
#endif
        c.fd = LBPPC_SOCK_BAD;
    }
}

bool io_read(Conn &c, void *buf, size_t n, int64_t deadline, std::string &err)
{
    char *p = (char *)buf;
    size_t got = 0;
    while (got < n) {
        if (c.ssl) {
#ifdef LBPPC_HAVE_OPENSSL
            SSL *ssl = (SSL *)c.ssl;
            int r = SSL_read(ssl, p + got, (int)(n - got));
            if (r > 0) {
                got += (size_t)r;
                continue;
            }
            int why = SSL_get_error(ssl, r);
            if (why == SSL_ERROR_ZERO_RETURN) {
                err = "the shadNet server closed the connection";
                return false;
            }
            if (why == SSL_ERROR_WANT_READ) {
                if (!wait_fd(c.fd, true, deadline, err)) return false;
                continue;
            }
            if (why == SSL_ERROR_WANT_WRITE) {
                if (!wait_fd(c.fd, false, deadline, err)) return false;
                continue;
            }
            err = "the TLS connection failed";
            return false;
#else
            err = "this build has no TLS for the shadNet address";
            return false;
#endif
        }
        if (!wait_fd(c.fd, true, deadline, err)) return false;
        int r = recv(c.fd, p + got, (int)(n - got), 0);
        if (r == 0) {
            err = "the shadNet server closed the connection";
            return false;
        }
        if (r < 0) {
#ifdef _WIN32
            int why = WSAGetLastError();
            if (why == WSAEWOULDBLOCK) continue;
#else
            if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) continue;
#endif
            err = "the connection to the shadNet server was lost";
            return false;
        }
        got += (size_t)r;
    }
    return true;
}

bool io_write(Conn &c, const void *buf, size_t n, int64_t deadline, std::string &err)
{
    const char *p = (const char *)buf;
    size_t sent = 0;
    while (sent < n) {
        if (c.ssl) {
#ifdef LBPPC_HAVE_OPENSSL
            SSL *ssl = (SSL *)c.ssl;
            int r = SSL_write(ssl, p + sent, (int)(n - sent));
            if (r > 0) {
                sent += (size_t)r;
                continue;
            }
            int why = SSL_get_error(ssl, r);
            if (why == SSL_ERROR_WANT_READ) {
                if (!wait_fd(c.fd, true, deadline, err)) return false;
                continue;
            }
            if (why == SSL_ERROR_WANT_WRITE) {
                if (!wait_fd(c.fd, false, deadline, err)) return false;
                continue;
            }
            err = "the TLS connection failed";
            return false;
#else
            err = "this build has no TLS for the shadNet address";
            return false;
#endif
        }
        if (!wait_fd(c.fd, false, deadline, err)) return false;
        int r = send(c.fd, p + sent, (int)(n - sent), 0);
        if (r < 0) {
#ifdef _WIN32
            int why = WSAGetLastError();
            if (why == WSAEWOULDBLOCK) continue;
#else
            if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) continue;
#endif
            err = "the connection to the shadNet server was lost";
            return false;
        }
        sent += (size_t)r;
    }
    return true;
}

bool tls_handshake(Conn &c, const std::string &host, int64_t deadline, std::string &err)
{
#ifdef LBPPC_HAVE_OPENSSL
    static std::once_flag once;
    static SSL_CTX *ctx = nullptr;
    std::call_once(once, [] {
        ctx = SSL_CTX_new(TLS_client_method());
        if (!ctx) return;
        SSL_CTX_set_min_proto_version(ctx, TLS1_2_VERSION);
        /* OpenSSL 4 dropped SSL_CTX_load_verify_memory: the roots go in through the store, the
           way cpp-httplib's load_ca_pem does it - one BIO, one X509_STORE_add_cert per cert */
        X509_STORE *store = SSL_CTX_get_cert_store(ctx);
        BIO *bio = BIO_new_mem_buf(kLetsEncryptRoots, (int)(sizeof(kLetsEncryptRoots) - 1));
        if (store && bio) {
            for (X509 *cert = PEM_read_bio_X509(bio, nullptr, nullptr, nullptr); cert;
                 cert = PEM_read_bio_X509(bio, nullptr, nullptr, nullptr)) {
                X509_STORE_add_cert(store, cert); /* a duplicate lands as an error, harmless */
                X509_free(cert);
            }
        }
        if (bio) BIO_free(bio);
        ERR_clear_error(); /* the read loop ends on EOF, which leaves that on the queue */
        SSL_CTX_set_verify(ctx, SSL_VERIFY_PEER, nullptr);
    });
    if (!ctx) {
        err = "TLS could not be set up";
        return false;
    }
    if ((lbppc_socket)(int)c.fd != c.fd) {
        err = "the socket cannot be handed to TLS";
        return false;
    }
    SSL *ssl = SSL_new(ctx);
    if (!ssl) {
        err = "TLS could not be set up";
        return false;
    }
    SSL_set_fd(ssl, (int)c.fd);
    SSL_set_tlsext_host_name(ssl, host.c_str());
    X509_VERIFY_PARAM *param = SSL_get0_param(ssl);
    X509_VERIFY_PARAM_set1_host(param, host.c_str(), 0);
    for (;;) {
        int r = SSL_connect(ssl);
        if (r == 1) break;
        int why = SSL_get_error(ssl, r);
        if (why == SSL_ERROR_WANT_READ) {
            if (!wait_fd(c.fd, true, deadline, err)) {
                SSL_free(ssl);
                return false;
            }
            continue;
        }
        if (why == SSL_ERROR_WANT_WRITE) {
            if (!wait_fd(c.fd, false, deadline, err)) {
                SSL_free(ssl);
                return false;
            }
            continue;
        }
        err = "the TLS handshake with the shadNet server failed";
        SSL_free(ssl);
        return false;
    }
    c.ssl = ssl;
    return true;
#else
    (void)host;
    (void)deadline;
    err = "this build has no TLS for the shadNet address";
    return false;
#endif
}

bool conn_open(const std::string &server, Conn &c, int64_t deadline, std::string &err)
{
    c.fd = LBPPC_SOCK_BAD;
    c.ssl = nullptr;
    sockets_ready();

    std::string text = server;
    bool tls = false;
    if (text.size() > 6 && text.compare(0, 6, "tls://") == 0) {
        tls = true;
        text.erase(0, 6);
    }
    std::string host = text;
    int port = 31313;
    size_t colon = text.find(':');
    if (colon != std::string::npos) {
        host = text.substr(0, colon);
        const std::string port_text = text.substr(colon + 1);
        char *end = nullptr;
        long value = strtol(port_text.c_str(), &end, 10);
        if (end == port_text.c_str() || *end != '\0' || value <= 0 || value > 65535) {
            err = "the server address has a bad port";
            return false;
        }
        port = (int)value;
    }
    if (host.empty()) {
        err = "the server address has no host";
        return false;
    }
#ifndef LBPPC_HAVE_OPENSSL
    if (tls) {
        err = "this build has no TLS for the shadNet address";
        return false;
    }
#endif

    char port_text[16];
    snprintf(port_text, sizeof(port_text), "%d", port);
    struct addrinfo hints;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    struct addrinfo *addresses = nullptr;
    int lookup = getaddrinfo(host.c_str(), port_text, &hints, &addresses);
    if (lookup != 0 || !addresses) {
        err = "the server address could not be resolved";
        return false;
    }
    for (struct addrinfo *ai = addresses; ai; ai = ai->ai_next) {
        lbppc_socket fd = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
        if (fd == LBPPC_SOCK_BAD) continue;
#ifdef _WIN32
        u_long non_blocking = 1;
        ioctlsocket(fd, FIONBIO, &non_blocking);
#else
        int flags = fcntl(fd, F_GETFL, 0);
        if (flags >= 0) fcntl(fd, F_SETFL, flags | O_NONBLOCK);
#endif
        int r = connect(fd, ai->ai_addr, (int)ai->ai_addrlen);
        if (r != 0) {
#ifdef _WIN32
            bool in_progress = WSAGetLastError() == WSAEWOULDBLOCK;
#else
            bool in_progress = errno == EINPROGRESS;
#endif
            if (!in_progress || !wait_fd(fd, false, deadline, err)) {
#ifdef _WIN32
                closesocket(fd);
#else
                close(fd);
#endif
                continue;
            }
            int socket_error = 0;
            socklen_t error_size = sizeof(socket_error);
            if (getsockopt(fd, SOL_SOCKET, SO_ERROR, (char *)&socket_error, &error_size) != 0 ||
                socket_error != 0) {
#ifdef _WIN32
                closesocket(fd);
#else
                close(fd);
#endif
                continue;
            }
        }
        c.fd = fd;
        break;
    }
    freeaddrinfo(addresses);
    if (c.fd == LBPPC_SOCK_BAD) {
        if (err.empty()) err = "the shadNet server could not be reached";
        return false;
    }
    if (tls && !tls_handshake(c, host, deadline, err)) {
        conn_close(c);
        return false;
    }
    return true;
}

/* ---- the protocol (scripts/online_accounts.py) ---- */

constexpr size_t kHeader = 15; /* type u8, command u16, total size u32, packet id u64, little-endian */
constexpr uint8_t kRequest = 0, kReply = 1, kServerInfo = 3;
constexpr uint16_t kLogin = 0, kAddFriend = 8, kRemoveFriend = 9, kSetClientVersion = 13;

struct Packet {
    uint8_t kind = 0;
    uint16_t command = 0;
    uint64_t id = 0;
    std::string body;
};

void put_u32(std::string &out, uint32_t v)
{
    out.push_back((char)(v & 0xff));
    out.push_back((char)((v >> 8) & 0xff));
    out.push_back((char)((v >> 16) & 0xff));
    out.push_back((char)((v >> 24) & 0xff));
}

void put_u64(std::string &out, uint64_t v)
{
    for (int i = 0; i < 8; ++i) out.push_back((char)((v >> (8 * i)) & 0xff));
}

void put_varint(std::string &out, uint64_t v)
{
    do {
        uint8_t byte = (uint8_t)(v & 0x7f);
        v >>= 7;
        out.push_back((char)(byte | (v ? 0x80 : 0)));
    } while (v);
}

void put_string(std::string &out, int field, const std::string &text)
{
    out.push_back((char)((field << 3) | 2));
    put_varint(out, text.size());
    out += text;
}

bool get_varint(const std::string &data, size_t &pos, size_t end, uint64_t &value)
{
    value = 0;
    int shift = 0;
    while (pos < end) {
        uint8_t byte = (uint8_t)data[pos++];
        value |= (uint64_t)(byte & 0x7f) << shift;
        if (!(byte & 0x80)) return true;
        shift += 7;
        if (shift > 63) return false;
    }
    return false;
}

bool read_packet(Conn &c, Packet &packet, int64_t deadline, std::string &err)
{
    unsigned char header[kHeader];
    if (!io_read(c, header, kHeader, deadline, err)) return false;
    packet.kind = header[0];
    packet.command = (uint16_t)(header[1] | (header[2] << 8));
    uint32_t total = (uint32_t)header[3] | ((uint32_t)header[4] << 8) | ((uint32_t)header[5] << 16) |
                     ((uint32_t)header[6] << 24);
    packet.id = 0;
    for (int i = 0; i < 8; ++i) packet.id |= (uint64_t)header[7 + i] << (8 * i);
    if (total < kHeader || total > kMaxPacket) {
        err = "the shadNet server sent a packet this launcher cannot read";
        return false;
    }
    packet.body.assign(total - kHeader, '\0');
    if (total > kHeader && !io_read(c, &packet.body[0], total - kHeader, deadline, err)) return false;
    return true;
}

bool send_request(Conn &c, uint16_t command, uint64_t id, const std::string &message, int64_t deadline,
                  std::string &err)
{
    std::string payload;
    put_u32(payload, (uint32_t)message.size());
    payload += message;
    if (kHeader + payload.size() > kMaxPacket) {
        err = "that name is too long";
        return false;
    }
    std::string packet;
    packet.push_back((char)kRequest);
    packet.push_back((char)(command & 0xff));
    packet.push_back((char)((command >> 8) & 0xff));
    put_u32(packet, (uint32_t)(kHeader + payload.size()));
    put_u64(packet, id);
    packet += payload;
    return io_write(c, packet.data(), packet.size(), deadline, err);
}

/* Reads until the reply to our request arrives; notifications (a friend coming online) come first. */
bool await_reply(Conn &c, uint16_t command, uint64_t id, std::string &body, int64_t deadline,
                 std::string &err)
{
    Packet packet;
    for (int seen = 0; seen < kMaxNotifications; ++seen) {
        if (!read_packet(c, packet, deadline, err)) return false;
        if (packet.kind == kReply && packet.command == command && packet.id == id) {
            body = packet.body;
            return true;
        }
    }
    err = "the shadNet server kept sending notices instead of an answer";
    return false;
}

std::string shadnet_error(int code)
{
    switch (code) {
        case 4: return "Too many wrong passwords: sign-in is locked for up to 15 minutes.";
        case 5: return "Sign-in failed.";
        case 6: return "This account is signed in already (close the game first).";
        case 7: return "No account with that name.";
        case 8: return "Wrong password.";
        case 23: return "Not signed in.";
        case 26: return "No player with that name.";
        case 27: return "That player is blocked.";
        case 28: return "Already friends.";
        default: {
            char text[48];
            snprintf(text, sizeof(text), "shadNet error %d.", code);
            return text;
        }
    }
}

/* A reply's first byte is the error code: 0 means the request went through. */
bool reply_ok(const std::string &body, std::string &err)
{
    int code = body.empty() ? 1 : (unsigned char)body[0];
    if (code) {
        err = shadnet_error(code);
        return false;
    }
    return true;
}

void parse_entries(const std::string &data, size_t end, std::vector<Entry> &friends,
                   std::vector<std::string> &sent, std::vector<std::string> &received,
                   std::string &err)
{
    size_t pos = 0;
    while (pos < end) {
        uint64_t key;
        if (!get_varint(data, pos, end, key)) {
            err = "the shadNet server sent something this launcher does not understand";
            return;
        }
        int number = (int)(key >> 3);
        int kind = (int)(key & 7);
        if (kind == 0) {
            uint64_t value;
            if (!get_varint(data, pos, end, value)) {
                err = "the shadNet server sent something this launcher does not understand";
                return;
            }
        } else if (kind == 2) {
            uint64_t length;
            if (!get_varint(data, pos, end, length) || length > end - pos) {
                err = "the shadNet server sent something this launcher does not understand";
                return;
            }
            const size_t field_end = pos + (size_t)length;
            if (number == 3) {
                Entry entry;
                size_t inner = pos;
                while (inner < field_end) {
                    uint64_t inner_key;
                    if (!get_varint(data, inner, field_end, inner_key)) break;
                    int inner_number = (int)(inner_key >> 3);
                    int inner_kind = (int)(inner_key & 7);
                    if (inner_kind == 2) {
                        uint64_t inner_length;
                        if (!get_varint(data, inner, field_end, inner_length) ||
                            inner_length > field_end - inner)
                            break;
                        if (inner_number == 1)
                            entry.name.assign(data, inner, (size_t)inner_length);
                        inner += (size_t)inner_length;
                    } else if (inner_kind == 0) {
                        uint64_t value;
                        if (!get_varint(data, inner, field_end, value)) break;
                        if (inner_number == 2) entry.online = value ? 1 : 0;
                    } else if (inner_kind == 5) {
                        inner += 4;
                    } else if (inner_kind == 1) {
                        inner += 8;
                    } else {
                        break;
                    }
                }
                if (!entry.name.empty() && entry.name.size() <= kMaxName)
                    friends.push_back(entry);
            } else if (number == 4 || number == 5) {
                std::string name(data, pos, (size_t)length);
                if (!name.empty() && name.size() <= kMaxName) {
                    if (number == 4)
                        sent.push_back(name);
                    else
                        received.push_back(name);
                }
            }
            pos = field_end;
        } else if (kind == 5) {
            if (end - pos < 4) {
                err = "the shadNet server sent something this launcher does not understand";
                return;
            }
            pos += 4;
        } else if (kind == 1) {
            if (end - pos < 8) {
                err = "the shadNet server sent something this launcher does not understand";
                return;
            }
            pos += 8;
        } else {
            err = "the shadNet server sent something this launcher does not understand";
            return;
        }
    }
}

/* The Login reply: a code byte, a u32 length, then the entries (online_accounts._parse_login). */
bool parse_login(const std::string &body, std::vector<Entry> &list, std::string &err)
{
    list.clear();
    if (body.size() < 5) return true;
    uint32_t size = (uint32_t)(unsigned char)body[1] | ((uint32_t)(unsigned char)body[2] << 8) |
                    ((uint32_t)(unsigned char)body[3] << 16) | ((uint32_t)(unsigned char)body[4] << 24);
    if ((size_t)size > body.size() - 5) {
        err = "the shadNet server sent something this launcher does not understand";
        return false;
    }
    std::vector<Entry> friends;
    std::vector<std::string> sent, received;
    /* python's _fields(body[5:5 + size]): the entries are their own message, so they are parsed as
       one — starting the scan at body[0] would read the code byte and the size as field keys. */
    const std::string entries = body.substr(5, (size_t)size);
    parse_entries(entries, entries.size(), friends, sent, received, err);
    if (!err.empty()) return false;
    for (const Entry &entry : friends) {
        Entry copy = entry;
        copy.section = LBPPC_FRIENDS_LIST;
        list.push_back(copy);
    }
    for (const std::string &name : received) list.push_back({name, 0, LBPPC_FRIENDS_RECEIVED});
    for (const std::string &name : sent) list.push_back({name, 0, LBPPC_FRIENDS_SENT});
    /* online first, then by name: the order the Windows launcher draws */
    std::stable_sort(list.begin(), list.end(), [](const Entry &a, const Entry &b) {
        if (a.section != b.section) return a.section < b.section;
        if (a.section != LBPPC_FRIENDS_LIST) return false;
        if (a.online != b.online) return a.online > b.online;
        for (size_t i = 0; i < a.name.size() && i < b.name.size(); ++i) {
            int la = std::tolower((unsigned char)a.name[i]);
            int lb = std::tolower((unsigned char)b.name[i]);
            if (la != lb) return la < lb;
        }
        return a.name.size() < b.name.size();
    });
    return true;
}

/* ---- one operation ---- */

bool session_open(const Config &cfg, Conn &c, int64_t deadline, std::string &err)
{
    if (!conn_open(cfg.server, c, deadline, err)) {
        err = "Cannot reach the shadNet server " + cfg.server + ": " + err;
        return false;
    }
    Packet info;
    if (!read_packet(c, info, deadline, err)) {
        conn_close(c);
        return false;
    }
    if (info.kind != kServerInfo) {
        err = cfg.server + " does not look like a shadNet server.";
        conn_close(c);
        return false;
    }
    return true;
}

bool session_login(const Config &cfg, Conn &c, std::vector<Entry> &list, int64_t deadline,
                   std::string &err)
{
    std::string message;
    put_string(message, 1, cfg.name);
    put_string(message, 2, cfg.password);
    if (!send_request(c, kLogin, 1, message, deadline, err)) return false;
    std::string body;
    if (!await_reply(c, kLogin, 1, body, deadline, err)) return false;
    if (!reply_ok(body, err)) return false;
    if (!parse_login(body, list, err)) return false;
    /* The game's version, said once: shadNet matches players by it. The answer is not needed. */
    std::string version;
    put_string(version, 1, "LBPPC 0.2.1 launcher");
    if (!send_request(c, kSetClientVersion, 2, version, deadline, err)) return false;
    return true;
}

bool do_op(Op op, const std::string &target, const Config &cfg, std::vector<Entry> &list,
           std::string &status, std::string &action, std::string &err)
{
    if (cfg.server.empty() || cfg.name.empty() || cfg.password.empty()) {
        err = "No account.";
        return false;
    }
    const int64_t deadline = now_ms() + kDeadlineMs;

    Conn conn;
    if (!session_open(cfg, conn, deadline, err)) return false;
    if (!session_login(cfg, conn, list, deadline, err)) {
        conn_close(conn);
        return false;
    }
    if (op != OP_REFRESH) {
        const uint16_t command = op == OP_ADD ? kAddFriend : kRemoveFriend;
        std::string message;
        put_string(message, 1, target);
        std::string body;
        bool ok = send_request(conn, command, 3, message, deadline, err) &&
                  await_reply(conn, command, 3, body, deadline, err) && reply_ok(body, err);
        conn_close(conn);
        if (!ok) return false;
        /* A second connection reads the list as the server has it after the change - the first
           one's Login reply predates it. */
        if (!session_open(cfg, conn, deadline, err)) return false;
        if (!session_login(cfg, conn, list, deadline, err)) {
            conn_close(conn);
            return false;
        }
    }
    conn_close(conn);

    status = "Signed in as " + cfg.name + ".";
    if (op == OP_ADD)
        action = "Request sent to " + target + ". They show as a friend once they accept.";
    else if (op == OP_REMOVE)
        action = "Removed " + target + ".";
    return true;
}

void worker(Op op, std::string target, uint64_t generation)
{
    Config cfg;
    {
        std::lock_guard<std::mutex> lock(g_mu);
        cfg = g_cfg;
        if (op == OP_REFRESH)
            set_status_locked("Signing in...");
        else
            set_status_locked("Working...");
        g_action.clear();
        g_state = LBPPC_FRIENDS_BUSY;
    }

    std::vector<Entry> list;
    std::string status, action, err;
    const bool ok = do_op(op, target, cfg, list, status, action, err);

    std::lock_guard<std::mutex> lock(g_mu);
    g_running = false;
    if (generation != g_generation || g_abort.load()) {
        /* Another account took over (or the launcher is going away): this answer belongs to the
           old one. The UI polls the state, sees IDLE and asks for the new account's list. */
        if (g_state == LBPPC_FRIENDS_BUSY) {
            g_state = LBPPC_FRIENDS_IDLE;
            set_status_locked("");
        }
        return;
    }
    if (!ok) {
        g_state = LBPPC_FRIENDS_ERROR;
        set_status_locked(err);
        g_action.clear();
        return;
    }
    g_list.swap(list);
    ++g_version;
    g_state = LBPPC_FRIENDS_READY;
    set_status_locked(status);
    if (op != OP_REFRESH) g_action = action;
}

bool start_worker(Op op, const std::string &target)
{
    if (g_running) return false;
    if (g_thread.joinable()) g_thread.detach(); /* finished: it touches nothing after unlocking */
    g_running = true;
    const uint64_t generation = g_generation;
    g_thread = std::thread(worker, op, target, generation);
    return true;
}

} // namespace

/* ---- the API ---- */

void lbppc_friends_configure(const char *server, const char *name, const char *password)
{
    std::lock_guard<std::mutex> lock(g_mu);
    Config next;
    next.server = server ? server : "";
    next.name = name ? name : "";
    next.password = password ? password : "";
    const bool account_changed = next.name != g_cfg.name || next.server != g_cfg.server;
    g_cfg = next;
    ++g_generation;
    g_abort.store(false);
    if (account_changed) {
        g_list.clear();
        ++g_version;
        g_action.clear();
        g_state = LBPPC_FRIENDS_IDLE;
        set_status_locked("");
    }
}

int lbppc_friends_refresh(void)
{
    std::lock_guard<std::mutex> lock(g_mu);
    /* the previous change's line goes the moment a new operation starts: lbppc_friends_status()
       prefers it, so a stale one would hide the failure below */
    g_action.clear();
    if (g_cfg.name.empty() || g_cfg.password.empty()) {
        set_status_locked("No account.");
        return -1;
    }
    if (!start_worker(OP_REFRESH, "")) return -1;
    return 0;
}

int lbppc_friends_change(int change, const char *name)
{
    const std::string target = name ? name : "";
    std::lock_guard<std::mutex> lock(g_mu);
    g_action.clear();
    if (g_cfg.name.empty() || g_cfg.password.empty()) {
        set_status_locked("No account.");
        return -1;
    }
    if (!valid_name(target) || same_name(target, g_cfg.name)) {
        set_status_locked("Type another player's online name.");
        return -1;
    }
    if (g_running) {
        set_status_locked("The list is busy - try again in a moment.");
        return -1;
    }
    if (!start_worker(change ? OP_ADD : OP_REMOVE, target)) return -1;
    return 0;
}

void lbppc_friends_shutdown(void)
{
    std::thread thread;
    {
        std::lock_guard<std::mutex> lock(g_mu);
        g_abort.store(true);
        if (g_thread.joinable()) thread = std::move(g_thread);
    }
    if (thread.joinable()) thread.join();
}

int lbppc_friends_state(void)
{
    std::lock_guard<std::mutex> lock(g_mu);
    return g_state;
}

int lbppc_friends_status(char *out, size_t cap)
{
    if (!out || !cap) return -1;
    std::lock_guard<std::mutex> lock(g_mu);
    const std::string &text = g_action.empty() ? g_status : g_action;
    const size_t n = text.size() < cap - 1 ? text.size() : cap - 1;
    memcpy(out, text.data(), n);
    out[n] = '\0';
    return 0;
}

unsigned lbppc_friends_version(void)
{
    std::lock_guard<std::mutex> lock(g_mu);
    return g_version;
}

int lbppc_friends_count(void)
{
    std::lock_guard<std::mutex> lock(g_mu);
    return (int)g_list.size();
}

int lbppc_friends_at(int index, char *name, size_t cap, int *section, int *online)
{
    std::lock_guard<std::mutex> lock(g_mu);
    if (index < 0 || (size_t)index >= g_list.size()) return -1;
    const Entry &entry = g_list[(size_t)index];
    if (name && cap) {
        const size_t n = entry.name.size() < cap - 1 ? entry.name.size() : cap - 1;
        memcpy(name, entry.name.data(), n);
        name[n] = '\0';
    }
    if (section) *section = entry.section;
    if (online) *online = entry.online;
    return 0;
}
