/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The launcher's friends list on shadNet (docs/online.md): the same account and protocol the game
   signs in with, and the same list lbppc_launcher.py's FriendsPanel draws - the players who may join
   this player's game (signaling_handler.cpp's join protection).

   One connection per operation: sign in, read or change the list, close. shadNet takes one sign-in
   per account, so the session is never held while the game runs (the launcher pauses it then) - the
   server still holds a closed session for about 75 s, which is why a refresh that overlaps the game
   opening answers "signed in already".

   POSIX sockets; the tls:// address of the official server needs OpenSSL (LBPPC_HAVE_OPENSSL), with
   the same embedded Let's Encrypt roots the sign-in's HTTPS uses. A plain "host[:port]" address
   works anywhere. No SDL, Qt or ImGui: every front end can host it. */
#ifndef LBPPC_RUNTIME_FRIENDS_H
#define LBPPC_RUNTIME_FRIENDS_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* lbppc_friends_state()'s values. */
#define LBPPC_FRIENDS_IDLE 0     /* nothing ran yet, or there is no account */
#define LBPPC_FRIENDS_BUSY 1     /* a refresh or a change is running in the background */
#define LBPPC_FRIENDS_READY 2    /* the list in lbppc_friends_at() is current */
#define LBPPC_FRIENDS_ERROR 3    /* the last operation failed; lbppc_friends_status() says why */

/* lbppc_friends_at()'s sections, in the order the UI draws them. */
#define LBPPC_FRIENDS_RECEIVED 0 /* requests to answer: accept with change(1), decline with change(0) */
#define LBPPC_FRIENDS_LIST 1     /* the friends themselves, online first */
#define LBPPC_FRIENDS_SENT 2     /* requests waiting: cancel with change(0) */

/* Points the next operations at one account: server is shadNet's address, "host[:port]" (31313 by
   default) or "tls://host[:port]"; name "" means no account. password is copied here, on the calling
   thread - a password through lbppc.com is a fresh access token, and refreshing one is an HTTPS
   call, so the caller resolves it before it hands the account over. Changing the account drops the
   list of the old one and ignores a worker still running for it. */
void lbppc_friends_configure(const char *server, const char *name, const char *password);

/* Reads the list in the background: state goes BUSY, then READY with the list or ERROR with the
   reason. Returns 0 when a worker was started, -1 when one is already running or there is no
   account. */
int lbppc_friends_refresh(void);

/* Sends a friend request (change != 0) or removes a friend, declines a request to answer or
   cancels one sent (change == 0), then reads the list again. Returns 0 when a worker was started,
   -1 with the reason in lbppc_friends_status() otherwise (no account, a list already busy, a name
   that is not a player's). */
int lbppc_friends_change(int change, const char *name);

/* Stops starting work and waits for the worker in flight, so a launcher that is going away does
   not leave it calling back into a dead one. */
void lbppc_friends_shutdown(void);

int lbppc_friends_state(void);

/* The line the UI shows: "Signing in...", "Signed in as <name>.", the reason it failed, or the
   result of the last change ("Removed <name>."). Copies into out (cap bytes, always
   0-terminated); returns 0. */
int lbppc_friends_status(char *out, size_t cap);

/* Bumped whenever the list itself changes, so a polling UI can skip the copies. */
unsigned lbppc_friends_version(void);

int lbppc_friends_count(void);

/* The entry at index: the name (copied, cap bytes, always 0-terminated), its section and, for a
   friend, whether they are online. Returns 0, or -1 when the index is out of range. */
int lbppc_friends_at(int index, char *name, size_t cap, int *section, int *online);

#ifdef __cplusplus
}
#endif
#endif
