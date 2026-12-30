/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Signing in to an LBPPC account through lbppc.com on a phone (docs/accounts/DESIGN.md): the OAuth 2
   authorization code + PKCE flow of scripts/lbppc_signin.py, so the launcher never sees the password.
   The app listens on 127.0.0.1:47613 to 47615 - the redirect URIs registered for client
   lbppc-launcher - opens lbppc.com in the system browser, and exchanges the code the browser brings
   back over HTTPS (runtime_signin_https.cpp: cpp-httplib + OpenSSL, TLS with the ISRG roots the
   lbppc.com certificates chain to; a phone has no system trust store OpenSSL can read). The session
   lives in <base>/user/account.json as {"refresh_token","username"}: the Qt launcher, the game menu
   and the iOS sign-in screen share that one file. POSIX only - SDL, Qt and ImGui are deliberately not
   used here, so every front end can host it. */
#ifndef LBPPC_RUNTIME_SIGNIN_H
#define LBPPC_RUNTIME_SIGNIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* lbppc_signin_state()'s values. */
#define LBPPC_SIGNIN_IDLE 0        /* nothing running */
#define LBPPC_SIGNIN_WAITING 1     /* the browser is open; the listener waits for it to come back */
#define LBPPC_SIGNIN_SIGNED_IN 2   /* a session is stored */
#define LBPPC_SIGNIN_ERROR 3       /* the last attempt failed; lbppc_signin_status() says why */

/* Points the session at <base>/user/account.json (the base is copied). Call once, before anything
   else; the directory is made when the session is written. */
void lbppc_signin_set_base(const char *base);

/* Starts a sign-in. open_url(url, user) shows lbppc.com's authorize page in the system browser; it is
   called on the calling thread (the UI thread), after the listener is bound. Returns 0 once the
   listener thread runs, -1 with a message in lbppc_signin_status() when no local port could be had.
   A sign-in already waiting is not started twice. */
int lbppc_signin_begin(void (*open_url)(const char *url, void *user), void *user);

/* What the UI shows: one of LBPPC_SIGNIN_* and the status line ("Finish signing in in your
   browser...", "Signed in through lbppc.com as <name>.", or the failure). The string stays valid
   until the next call to any lbppc_signin_* function. */
int lbppc_signin_state(void);
const char *lbppc_signin_status(void);

/* The stored session: 1 when signed in, 0 otherwise, and the online name ("" when signed out). */
int lbppc_signin_signed_in(void);
const char *lbppc_signin_username(void);

/* Reads <base>/user/account.json once: remembers the name and refreshes the access token in the
   background, so a player who signed in before is signed in again with no browser at all. */
void lbppc_signin_load(void);

/* "lbppc-token:<fresh access token>" for shadNet (the game gives it in place of a password), or NULL
   when signed out. A token with under 15 minutes left is refreshed first (one HTTPS call). Valid
   until the next lbppc_signin_* call. */
const char *lbppc_signin_game_password(void);

/* Forgets the session here and asks lbppc.com to end it (best effort: forgotten here either way). */
void lbppc_signin_sign_out(void);

/* Sets the game's online environment from the session, the way the desktop launcher does
   (lbppc_launcher.py's env map): LBPPC_SERVER, BB_SHADNET_NPID/PASSWORD/SERVER/WEBAPI/TLS and
   BB_USER_NAME - the official server, whose shadNet checks the tokens with lbppc.com (a custom
   server is mapped by the Qt launcher itself, which knows the server setting). Returns 0 when
   signed in, -1 when not (nothing is set then). */
int lbppc_signin_apply_env(void);

#ifdef __cplusplus
}
#endif
#endif
