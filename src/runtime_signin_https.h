/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The HTTPS half of the lbppc.com sign-in (runtime_signin.c): cpp-httplib with OpenSSL, TLS with
   the ISRG roots the lbppc.com certificates chain to (scripts/tls_trust.py) - a phone's OpenSSL has
   no system trust store it can read, and iOS has none at all. Plain C so runtime_signin.c stays C. */
#ifndef LBPPC_RUNTIME_SIGNIN_HTTPS_H
#define LBPPC_RUNTIME_SIGNIN_HTTPS_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif

/* SHA-256 of the ASCII text, base64url without padding (PKCE's S256 challenge): 43 chars + NUL. */
void lbppc_https_sha256_b64url(const char *text, char *out);

/* POST a form (application/x-www-form-urlencoded) to an https:// URL: 0 with the reply body in out,
   -1 with the reason in err ("invalid_grant", "lbppc.com could not be reached: ...", "HTTP 500"). */
int lbppc_https_post(const char *url, const char *form, char *out, size_t out_cap,
                     char *err, size_t err_cap);

/* GET with "Authorization: Bearer <bearer>": same results as lbppc_https_post. */
int lbppc_https_get(const char *url, const char *bearer, char *out, size_t out_cap,
                    char *err, size_t err_cap);

#ifdef __cplusplus
}
#endif
#endif
