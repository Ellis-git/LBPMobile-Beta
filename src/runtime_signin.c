/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The lbppc.com sign-in behind runtime_signin.h: a listener thread on 127.0.0.1 (the redirect the
   browser comes back to, as scripts/lbppc_signin.py does on the PC), PKCE S256, the session in
   <base>/user/account.json, and the game's online environment from it. Mobile only - the PC
   launcher signs in through scripts/lbppc_signin.py, and the desktop build of this file is the
   stub below so tests and the Windows menu stay untouched. */
#include "runtime_signin.h"

#if defined(__ANDROID__) || defined(ANDROID)
#define LBPPC_SIGNIN_MOBILE 1
#elif defined(__APPLE__)
#include <TargetConditionals.h>
#if TARGET_OS_IPHONE
#define LBPPC_SIGNIN_MOBILE 1
#endif
#endif

#ifndef LBPPC_SIGNIN_MOBILE
void lbppc_signin_set_base(const char *base) { (void)base; }
int lbppc_signin_begin(void (*open_url)(const char *, void *), void *user)
{ (void)open_url; (void)user; return -1; }
int lbppc_signin_state(void) { return LBPPC_SIGNIN_IDLE; }
const char *lbppc_signin_status(void) { return ""; }
int lbppc_signin_signed_in(void) { return 0; }
const char *lbppc_signin_username(void) { return ""; }
void lbppc_signin_load(void) { }
const char *lbppc_signin_game_password(void) { return 0; }
void lbppc_signin_sign_out(void) { }
int lbppc_signin_apply_env(void) { return -1; }
#else

#include "runtime_signin_https.h"
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define AUTH "https://auth.lbppc.com"
#define CLIENT_ID "lbppc-launcher"
#define SCOPE_ENCODED "openid+offline_access+game"
#define TOKEN_PREFIX "lbppc-token:"
#define SIGN_IN_TIMEOUT 300      /* seconds the browser has to come back (lbppc_signin.py) */
#define REFRESH_MARGIN (15 * 60) /* refresh an access token with less than this left */
#define ACCESS_CAP 4096
#define REFRESH_CAP 1024

static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static char g_base[512];
static char g_account_path[600];
static char g_refresh[REFRESH_CAP];
static char g_username[128];
static char g_access[ACCESS_CAP];
static long long g_access_expires; /* CLOCK_MONOTONIC seconds; 0 = none in memory */
static char g_password[ACCESS_CAP + 32];
static char g_status[320];
static int g_state = LBPPC_SIGNIN_IDLE;
static int g_loaded;
static unsigned g_generation; /* bumped by sign_out: an exchange started before it is stale */

static long long mono_seconds(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec;
}

/* ---------------------------------------------------------------- session file */

/* The flat string values of a one-level JSON object: the token and userinfo replies and
   account.json alike. \" and \\ are unescaped; the values this reads never contain quotes. */
static int json_string(const char *json, const char *key, char *out, size_t cap)
{
    char pat[64];
    const char *p;
    size_t j = 0;
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    p = strstr(json, pat);
    if (!p) return 0;
    p += strlen(pat);
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    if (*p != ':') return 0;
    p++;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    if (*p != '"') return 0;
    p++;
    while (*p && *p != '"' && j + 1 < cap) {
        if (*p == '\\' && p[1]) p++;
        out[j++] = *p++;
    }
    out[j] = 0;
    return j > 0;
}

static int json_int(const char *json, const char *key, int *out)
{
    char pat[64], buf[32];
    const char *p;
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    p = strstr(json, pat);
    if (!p) return 0;
    p += strlen(pat);
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    if (*p != ':') return 0;
    p++;
    {
        size_t n = 0;
        while ((*p == '-' || (*p >= '0' && *p <= '9')) && n + 1 < sizeof(buf)) buf[n++] = *p++;
        buf[n] = 0;
        if (!n) return 0;
        *out = atoi(buf);
        return 1;
    }
}

/* Reads <base>/user/account.json into g_refresh/g_username (caller holds g_lock). */
static int account_read(void)
{
    char buf[1600];
    char refresh[REFRESH_CAP], name[128];
    size_t n;
    FILE *f = fopen(g_account_path, "rb");
    if (!f) return 0;
    n = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    buf[n] = 0;
    if (!json_string(buf, "refresh_token", refresh, sizeof(refresh)) || !refresh[0]) return 0;
    if (!json_string(buf, "username", name, sizeof(name))) name[0] = 0;
    snprintf(g_refresh, sizeof(g_refresh), "%s", refresh);
    snprintf(g_username, sizeof(g_username), "%s", name);
    return 1;
}

/* Writes <base>/user/account.json through a temp file, so a session is never half written
   (caller holds g_lock). The online name is [A-Za-z0-9_-] on lbppc.com, so no escaping is
   needed; anything else is dropped rather than written out as broken JSON. */
static void account_write(void)
{
    char dir[600], tmp[640];
    char name[128];
    size_t i, j = 0;
    FILE *f;
    for (i = 0; g_username[i] && j + 1 < sizeof(name); i++) {
        unsigned char c = (unsigned char)g_username[i];
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
            c == '-' || c == '_')
            name[j++] = (char)c;
    }
    name[j] = 0;
    snprintf(dir, sizeof(dir), "%s/user", g_base);
    mkdir(dir, 0700);
    snprintf(tmp, sizeof(tmp), "%s.tmp", g_account_path);
    f = fopen(tmp, "wb");
    if (!f) return;
    fprintf(f, "{\"refresh_token\":\"%s\",\"username\":\"%s\"}", g_refresh, name);
    fclose(f);
    rename(tmp, g_account_path);
}

static void account_remove(void)
{
    if (g_account_path[0]) remove(g_account_path);
}

/* ------------------------------------------------------------- small helpers */

static void random_bytes(unsigned char *out, size_t n)
{
    FILE *f = fopen("/dev/urandom", "rb");
    size_t got = 0;
    if (f) {
        got = fread(out, 1, n, f);
        fclose(f);
    }
    while (got < n) { /* no /dev/urandom: weak, but the state check still gates the callback */
        out[got] = (unsigned char)(rand() ^ (mono_seconds() >> (got & 7)));
        got++;
    }
}

/* base64url without padding, as RFC 7636 and Python's base64.urlsafe_b64encode do. */
static void b64url(const unsigned char *in, size_t n, char *out)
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

/* ---------------------------------------------------------------- HTTPS exchange */

/* "grant_type=<grant>&client_id=lbppc-launcher", then form_add() the remaining fields
   (form-urlencoded, as urllib.parse.urlencode does). Returns the used length. */
static size_t form_start(char *out, size_t cap, const char *grant)
{
    size_t n = (size_t)snprintf(out, cap, "client_id=%s", CLIENT_ID);
    if (grant && n < cap)
        n += (size_t)snprintf(out + n, cap - n, "&grant_type=%s", grant);
    if (n >= cap) n = cap ? cap - 1 : 0;
    return n;
}

static size_t form_add(char *out, size_t cap, size_t n, const char *key, const char *value)
{
    const unsigned char *p;
    if (n >= cap) return n;
    n += (size_t)snprintf(out + n, cap - n, "&%s=", key);
    for (p = (const unsigned char *)value; *p && n + 4 < cap; p++) {
        if ((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9') ||
            *p == '-' || *p == '_' || *p == '.' || *p == '~')
            out[n++] = (char)*p;
        else
            n += (size_t)snprintf(out + n, cap - n, "%%%02X", *p);
    }
    if (n < cap) out[n] = 0;
    return n;
}

/* Serializes the use of the refresh token: Ory Hydra treats one used twice as stolen, so two
   refreshes must never overlap. Separate from g_lock so a refresh's HTTPS wait (up to 15 s) never
   blocks the UI's status polls. */
static pthread_mutex_t g_net = PTHREAD_MUTEX_INITIALIZER;

/* Forgets a session that lbppc.com has ended (caller holds g_lock). */
static void forget_locked(void)
{
    g_refresh[0] = 0;
    g_access[0] = 0;
    g_password[0] = 0;
    g_access_expires = 0;
    g_username[0] = 0;
    account_remove();
}

/* Brings g_access up to date from g_refresh: Ory Hydra rotates the refresh token and treats one
   used twice as stolen, so a new one is saved at once. A sign-in that has ended is forgotten; a
   server that cannot be reached keeps the session and says so. Caller must NOT hold g_lock - this
   holds it only around the data, never across the HTTPS call. Returns 0 with g_access fresh. */
static int refresh_session(char *err, size_t cap)
{
    char form[REFRESH_CAP * 3 + 128];
    char json[8192];
    char access[ACCESS_CAP], rotated[REFRESH_CAP], held[REFRESH_CAP];
    int expires = 3600;
    int fresh, post, rc = -1;
    size_t n;

    pthread_mutex_lock(&g_net);
    pthread_mutex_lock(&g_lock);
    snprintf(held, sizeof(held), "%s", g_refresh);
    fresh = g_access[0] && g_access_expires - mono_seconds() > REFRESH_MARGIN;
    pthread_mutex_unlock(&g_lock);
    if (!held[0]) {
        pthread_mutex_unlock(&g_net);
        snprintf(err, cap, "Not signed in.");
        return -1;
    }
    if (fresh) {
        pthread_mutex_unlock(&g_net);
        return 0;
    }

    n = form_start(form, sizeof(form), "refresh_token");
    n = form_add(form, sizeof(form), n, "refresh_token", held);
    (void)n;
    post = lbppc_https_post(AUTH "/oauth2/token", form, json, sizeof(json), err, cap);

    pthread_mutex_lock(&g_lock);
    if (strcmp(held, g_refresh) != 0) {
        /* the session was signed out or replaced while we waited: this reply is stale */
        if (post == 0) snprintf(err, cap, "The sign-in changed. Try again.");
    } else if (post != 0) {
        if (strstr(err, "invalid_grant") || strstr(err, "invalid_request") ||
            strstr(err, "unauthorized_client")) {
            /* the sign-in has ended here: sign in again (lbppc_signin.py's _forget) */
            forget_locked();
            snprintf(err, cap, "Your sign-in has ended. Sign in again.");
            g_state = LBPPC_SIGNIN_ERROR;
            snprintf(g_status, sizeof(g_status), "%s", err);
        }
    } else if (!json_string(json, "access_token", access, sizeof(access)) || !access[0]) {
        snprintf(err, cap, "lbppc.com did not send a sign-in.");
    } else {
        json_int(json, "expires_in", &expires);
        if (expires <= 0) expires = 3600;
        snprintf(g_access, sizeof(g_access), "%s", access);
        g_access_expires = mono_seconds() + expires;
        g_password[0] = 0; /* rebuilt from g_access on the next game_password() */
        if (json_string(json, "refresh_token", rotated, sizeof(rotated)) && rotated[0]) {
            snprintf(g_refresh, sizeof(g_refresh), "%s", rotated);
            account_write();
        }
        rc = 0;
    }
    pthread_mutex_unlock(&g_lock);
    pthread_mutex_unlock(&g_net);
    return rc;
}

/* ---------------------------------------------------------------- listener thread */

struct signin_run {
    int fd;
    int port;
    unsigned generation; /* g_generation when the sign-in began */
    char verifier[128]; /* PKCE code_verifier, base64url */
    char state[64];     /* the one state the browser must come back with */
    char redirect[80];  /* http://127.0.0.1:<port>/callback */
};

/* The browser's page back: like scripts/lbppc_signin.py's, says what happened and nothing else. */
static void html_reply(int fd, int status, const char *title, const char *text)
{
    char page[1024];
    char esc[512];
    size_t i, j = 0;
    for (i = 0; text[i] && j + 7 < sizeof(esc); i++) {
        const char *rep = 0;
        if (text[i] == '&') rep = "&amp;";
        else if (text[i] == '<') rep = "&lt;";
        else if (text[i] == '>') rep = "&gt;";
        if (rep) {
            size_t n = strlen(rep);
            if (j + n + 1 >= sizeof(esc)) break;
            memcpy(esc + j, rep, n);
            j += n;
        } else
            esc[j++] = text[i];
    }
    esc[j] = 0;
    snprintf(page, sizeof(page),
             "<!doctype html><meta charset=\"utf-8\"><title>LBPPC: %s</title>"
             "<body style=\"font-family:system-ui,sans-serif;background:#161a2a;color:#f0f0e8;"
             "display:grid;place-items:center;height:90vh\"><div><h1>%s</h1><p>%s</p></div>",
             title, title, esc);
    {
        char head[256];
        int n = snprintf(head, sizeof(head),
                         "HTTP/1.1 %d %s\r\nContent-Type: text/html; charset=utf-8\r\n"
                         "Content-Length: %zu\r\nCache-Control: no-store\r\n"
                         "Referrer-Policy: no-referrer\r\nConnection: close\r\n\r\n",
                         status, status == 200 ? "OK" : (status == 400 ? "Bad Request" : "Not Found"),
                         strlen(page));
        if (n > 0) (void)!write(fd, head, (size_t)n);
    }
    (void)!write(fd, page, strlen(page));
}

/* "GET /callback?state=..&code=.." -> the value of key, percent-decoded. */
static int query_get(const char *query, const char *key, char *out, size_t cap)
{
    size_t n = 0;
    if (!query) return 0;
    while (*query) {
        const char *end = strchr(query, '&');
        size_t len = end ? (size_t)(end - query) : strlen(query);
        size_t klen = strlen(key);
        if (len > klen + 1 && !strncmp(query, key, klen) && query[klen] == '=') {
            const char *v = query + klen + 1;
            size_t vn = len - klen - 1;
            size_t i;
            for (i = 0; i < vn && n + 1 < cap; i++) {
                if (v[i] == '%' && i + 2 < vn) {
                    char hex[3] = {v[i + 1], v[i + 2], 0};
                    out[n++] = (char)strtol(hex, 0, 16);
                    i += 2;
                } else if (v[i] == '+')
                    out[n++] = ' ';
                else
                    out[n++] = v[i];
            }
            out[n] = 0;
            return n > 0;
        }
        if (!end) break;
        query = end + 1;
    }
    return 0;
}

/* Constant-time, as hmac.compare_digest does in lbppc_signin.py. */
static int state_matches(const char *a, const char *b)
{
    unsigned diff = (unsigned)(strlen(a) ^ strlen(b));
    size_t i, n = strlen(a);
    for (i = 0; i < n; i++) diff |= (unsigned)((unsigned char)a[i] ^ (unsigned char)b[i]);
    return diff == 0;
}

static void *signin_thread(void *arg)
{
    struct signin_run *run = (struct signin_run *)arg;
    char code[512] = "", failure[288] = "";
    long long deadline = mono_seconds() + SIGN_IN_TIMEOUT;
    int done = 0;

    while (!done) {
        fd_set rfds;
        struct timeval tv;
        int r, cfd;
        if (mono_seconds() > deadline) {
            snprintf(failure, sizeof(failure), "The sign-in took too long. Try again.");
            break;
        }
        FD_ZERO(&rfds);
        FD_SET(run->fd, &rfds);
        tv.tv_sec = 0;
        tv.tv_usec = 500000;
        r = select(run->fd + 1, &rfds, 0, 0, &tv);
        if (r < 0) {
            if (errno == EINTR) continue;
            snprintf(failure, sizeof(failure), "The sign-in listener failed: %s", strerror(errno));
            break;
        }
        if (r == 0) continue;
        cfd = accept(run->fd, 0, 0);
        if (cfd < 0) continue;
        {
            struct timeval io;
            char req[8192];
            char target[1024];
            char st[64] = "", codev[512] = "", ecode[128] = "", edesc[256] = "";
            const char *path, *query;
            size_t have = 0;
            io.tv_sec = 10;
            io.tv_usec = 0;
            setsockopt(cfd, SOL_SOCKET, SO_RCVTIMEO, &io, sizeof(io));
            while (have + 1 < sizeof(req)) {
                ssize_t got = recv(cfd, req + have, sizeof(req) - 1 - have, 0);
                if (got <= 0) break;
                have += (size_t)got;
                req[have] = 0;
                if (strstr(req, "\r\n\r\n")) break;
            }
            req[have] = 0;
            if (sscanf(req, "GET %1023s", target) != 1) {
                html_reply(cfd, 404, "Not found", "");
                close(cfd);
                continue;
            }
            path = target;
            query = 0;
            {
                char *mark = strchr(target, '?');
                if (mark) {
                    static char qbuf[1024];
                    *mark = 0;
                    snprintf(qbuf, sizeof(qbuf), "%s", mark + 1);
                    query = qbuf;
                }
            }
            if (strcmp(path, "/callback") != 0) {
                html_reply(cfd, 404, "Not found", "");
                close(cfd);
                continue;
            }
            query_get(query, "state", st, sizeof(st));
            if (!state_matches(st, run->state)) {
                /* another app's browser or a replayed link: not our sign-in, keep waiting */
                html_reply(cfd, 400, "Not signed in", "This link is not for this sign-in.");
                close(cfd);
                continue;
            }
            query_get(query, "code", codev, sizeof(codev));
            query_get(query, "error", ecode, sizeof(ecode));
            query_get(query, "error_description", edesc, sizeof(edesc));
            if (codev[0]) {
                snprintf(code, sizeof(code), "%s", codev);
                html_reply(cfd, 200, "Signed in",
                           "You can close this tab and go back to LBPMobile.");
            } else {
                snprintf(failure, sizeof(failure), "%s",
                         edesc[0] ? edesc : (ecode[0] ? ecode : "Sign-in was cancelled."));
                html_reply(cfd, 200, "Not signed in", failure);
            }
            close(cfd);
            done = 1;
        }
    }
    close(run->fd);

    if (!failure[0] && code[0]) {
        char form[1600];
        char json[8192];
        char err[288] = "";
        char access[ACCESS_CAP], refresh[REFRESH_CAP], name[128];
        int expires = 3600;
        size_t n;
        n = form_start(form, sizeof(form), "authorization_code");
        n = form_add(form, sizeof(form), n, "code", code);
        n = form_add(form, sizeof(form), n, "redirect_uri", run->redirect);
        n = form_add(form, sizeof(form), n, "code_verifier", run->verifier);
        (void)n;
        if (lbppc_https_post(AUTH "/oauth2/token", form, json, sizeof(json), err, sizeof(err)) != 0 ||
            !json_string(json, "access_token", access, sizeof(access)) || !access[0] ||
            !json_string(json, "refresh_token", refresh, sizeof(refresh)) || !refresh[0]) {
            if (!err[0]) snprintf(err, sizeof(err), "lbppc.com did not send a sign-in.");
            snprintf(failure, sizeof(failure), "%s", err);
        } else {
            json_int(json, "expires_in", &expires);
            if (expires <= 0) expires = 3600;
            /* the name for the UI: a failure here fails the sign-in, as in lbppc_signin.py */
            name[0] = 0;
            if (lbppc_https_get(AUTH "/userinfo", access, json, sizeof(json), err, sizeof(err)) != 0)
                snprintf(failure, sizeof(failure), "%s", err);
            else
                json_string(json, "preferred_username", name, sizeof(name));
            if (!failure[0]) {
                pthread_mutex_lock(&g_lock);
                if (run->generation != g_generation) {
                    /* the player signed out while the browser was finishing: drop the reply */
                    pthread_mutex_unlock(&g_lock);
                } else {
                    snprintf(g_refresh, sizeof(g_refresh), "%s", refresh);
                    snprintf(g_access, sizeof(g_access), "%s", access);
                    snprintf(g_username, sizeof(g_username), "%s", name);
                    g_access_expires = mono_seconds() + expires;
                    g_password[0] = 0;
                    account_write();
                    g_state = LBPPC_SIGNIN_SIGNED_IN;
                    snprintf(g_status, sizeof(g_status), "Signed in through lbppc.com as %s.",
                             name[0] ? name : "your account");
                    pthread_mutex_unlock(&g_lock);
                }
            }
        }
    }
    if (failure[0]) {
        pthread_mutex_lock(&g_lock);
        g_state = LBPPC_SIGNIN_ERROR;
        snprintf(g_status, sizeof(g_status), "%s", failure);
        pthread_mutex_unlock(&g_lock);
    }
    free(run);
    return 0;
}

/* ---------------------------------------------------------------- public entry points */

void lbppc_signin_set_base(const char *base)
{
    if (!base || !base[0]) return;
    pthread_mutex_lock(&g_lock);
    snprintf(g_base, sizeof(g_base), "%s", base);
    {
        size_t n = strlen(g_base);
        while (n > 1 && g_base[n - 1] == '/') g_base[--n] = 0;
    }
    snprintf(g_account_path, sizeof(g_account_path), "%s/user/account.json", g_base);
    pthread_mutex_unlock(&g_lock);
}

int lbppc_signin_begin(void (*open_url)(const char *, void *), void *user)
{
    struct signin_run *run;
    unsigned char rnd[48];
    char challenge[64];
    char url[1024];
    static const int ports[] = {47613, 47614, 47615};
    int i, fd = -1;
    pthread_t thread;

    if (!open_url) return -1;
    pthread_mutex_lock(&g_lock);
    if (g_state == LBPPC_SIGNIN_WAITING) {
        pthread_mutex_unlock(&g_lock);
        return -1;
    }
    pthread_mutex_unlock(&g_lock);

    run = (struct signin_run *)calloc(1, sizeof(*run));
    if (!run) return -1;
    random_bytes(rnd, 48);
    b64url(rnd, 48, run->verifier);
    random_bytes(rnd, 24);
    b64url(rnd, 24, run->state);
    lbppc_https_sha256_b64url(run->verifier, challenge);

    /* the first free registered port, exactly as scripts/lbppc_signin.py does */
    for (i = 0; i < 3 && fd < 0; i++) {
        struct sockaddr_in addr;
        int one = 1;
        fd = socket(AF_INET, SOCK_STREAM, 0);
        if (fd < 0) break;
        memset(&addr, 0, sizeof(addr));
        addr.sin_family = AF_INET;
        addr.sin_port = htons((unsigned short)ports[i]);
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
        if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) != 0 || listen(fd, 1) != 0) {
            close(fd);
            fd = -1;
        } else
            run->port = ports[i];
    }
    if (fd < 0) {
        free(run);
        pthread_mutex_lock(&g_lock);
        g_state = LBPPC_SIGNIN_ERROR;
        snprintf(g_status, sizeof(g_status),
                 "The launcher could not open a local port for the sign-in "
                 "(47613 to 47615 are in use).");
        pthread_mutex_unlock(&g_lock);
        return -1;
    }
    run->fd = fd;
    snprintf(run->redirect, sizeof(run->redirect), "http://127.0.0.1:%d/callback", run->port);

    pthread_mutex_lock(&g_lock);
    g_state = LBPPC_SIGNIN_WAITING;
    snprintf(g_status, sizeof(g_status), "Finish signing in in your browser...");
    run->generation = g_generation;
    pthread_mutex_unlock(&g_lock);

    if (pthread_create(&thread, 0, signin_thread, run) != 0) {
        close(fd);
        free(run);
        pthread_mutex_lock(&g_lock);
        g_state = LBPPC_SIGNIN_ERROR;
        snprintf(g_status, sizeof(g_status), "The sign-in could not start.");
        pthread_mutex_unlock(&g_lock);
        return -1;
    }
    pthread_detach(thread);

    /* the same authorize request lbppc_signin.py builds (RFC 8252, loopback redirect) */
    snprintf(url, sizeof(url),
             AUTH "/oauth2/auth?client_id=%s&response_type=code&scope=" SCOPE_ENCODED
             "&redirect_uri=http%%3A%%2F%%2F127.0.0.1%%3A%d%%2Fcallback&state=%s"
             "&code_challenge=%s&code_challenge_method=S256",
             CLIENT_ID, run->port, run->state, challenge);
    open_url(url, user);
    return 0;
}

int lbppc_signin_state(void)
{
    int state;
    pthread_mutex_lock(&g_lock);
    state = g_state;
    pthread_mutex_unlock(&g_lock);
    return state;
}

const char *lbppc_signin_status(void)
{
    static char published[320];
    pthread_mutex_lock(&g_lock);
    memcpy(published, g_status, sizeof(published));
    published[sizeof(published) - 1] = 0;
    pthread_mutex_unlock(&g_lock);
    return published;
}

int lbppc_signin_signed_in(void)
{
    int in;
    pthread_mutex_lock(&g_lock);
    in = g_refresh[0] != 0;
    pthread_mutex_unlock(&g_lock);
    return in;
}

const char *lbppc_signin_username(void)
{
    static char published[128];
    pthread_mutex_lock(&g_lock);
    memcpy(published, g_username, sizeof(published));
    published[sizeof(published) - 1] = 0;
    pthread_mutex_unlock(&g_lock);
    return published;
}

static void *refresh_thread(void *arg)
{
    char err[288];
    (void)arg;
    refresh_session(err, sizeof(err));
    return 0;
}

void lbppc_signin_load(void)
{
    pthread_t thread;
    pthread_mutex_lock(&g_lock);
    if (g_loaded || !g_account_path[0]) {
        pthread_mutex_unlock(&g_lock);
        return;
    }
    g_loaded = 1;
    if (!account_read()) {
        pthread_mutex_unlock(&g_lock);
        return;
    }
    g_state = LBPPC_SIGNIN_SIGNED_IN;
    snprintf(g_status, sizeof(g_status), "Signed in through lbppc.com as %s.",
             g_username[0] ? g_username : "your account");
    pthread_mutex_unlock(&g_lock);
    /* the access token is memory-only: warm it off the UI thread */
    if (pthread_create(&thread, 0, refresh_thread, 0) == 0) pthread_detach(thread);
}

const char *lbppc_signin_game_password(void)
{
    char err[288];
    int signed_in;
    pthread_mutex_lock(&g_lock);
    signed_in = g_refresh[0] != 0;
    pthread_mutex_unlock(&g_lock);
    if (!signed_in) return 0;
    if (refresh_session(err, sizeof(err)) != 0) return 0;
    pthread_mutex_lock(&g_lock);
    if (!g_access[0]) {
        pthread_mutex_unlock(&g_lock);
        return 0;
    }
    snprintf(g_password, sizeof(g_password), TOKEN_PREFIX "%s", g_access);
    pthread_mutex_unlock(&g_lock);
    return g_password;
}

static void *revoke_thread(void *arg)
{
    char *refresh = (char *)arg;
    char form[REFRESH_CAP * 3 + 128], out[1024], err[288];
    size_t n;
    n = form_start(form, sizeof(form), 0);
    n = form_add(form, sizeof(form), n, "token", refresh);
    n = form_add(form, sizeof(form), n, "token_type_hint", "refresh_token");
    (void)n;
    (void)lbppc_https_post(AUTH "/oauth2/revoke", form, out, sizeof(out), err, sizeof(err));
    free(refresh);
    return 0;
}

void lbppc_signin_sign_out(void)
{
    char *ended = 0;
    pthread_t thread;
    pthread_mutex_lock(&g_lock);
    if (g_refresh[0]) ended = strdup(g_refresh); /* best effort: the revoke below is not required */
    g_refresh[0] = 0;
    g_access[0] = 0;
    g_password[0] = 0;
    g_username[0] = 0;
    g_access_expires = 0;
    account_remove();
    g_state = LBPPC_SIGNIN_IDLE;
    g_generation++; /* an exchange still in flight may no longer commit */
    snprintf(g_status, sizeof(g_status), "Signed out.");
    pthread_mutex_unlock(&g_lock);
    if (ended) {
        if (pthread_create(&thread, 0, revoke_thread, ended) == 0)
            pthread_detach(thread);
        else
            free(ended);
    }
}

int lbppc_signin_apply_env(void)
{
    char err[288];
    char password[ACCESS_CAP + 32];
    char name[128];
    int ok = -1;
    if (refresh_session(err, sizeof(err)) != 0) return -1;
    pthread_mutex_lock(&g_lock);
    if (g_refresh[0] && g_access[0]) {
        /* lbppc_launcher.py's env map for the official server (scripts/online_accounts.py):
           shadNet gets a fresh access token as a password and checks it with lbppc.com. */
        snprintf(password, sizeof(password), TOKEN_PREFIX "%s", g_access);
        snprintf(name, sizeof(name), "%s", g_username);
        ok = 0;
    }
    pthread_mutex_unlock(&g_lock);
    if (ok == 0) {
        setenv("LBPPC_SERVER", "https://play.lbppc.com", 1);
        setenv("BB_SHADNET_NPID", name, 1);
        setenv("BB_SHADNET_PASSWORD", password, 1);
        setenv("BB_SHADNET_SERVER", "shadnet.lbppc.com:31313", 1);
        setenv("BB_SHADNET_TLS", "1", 1);
        setenv("BB_SHADNET_WEBAPI", "https://api.lbppc.com", 1);
        if (name[0]) setenv("BB_USER_NAME", name, 1);
    }
    return ok;
}
#endif /* LBPPC_SIGNIN_MOBILE */
