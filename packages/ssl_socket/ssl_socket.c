/* TLS client sessions over a connected socket, on ESP-IDF's Mbed TLS, for
   ssl_socket.rb.

   A session is an Mbed TLS context and its configuration, certificates and
   key, kept in an IO::Buffer the SSLSocket owns (espinel_ssl_session_size
   bytes; it never moves, so the contexts may point into it). What Mbed TLS
   allocates for it (the record buffers, about 20 KB) is freed by close, or
   by espinel_ssl_free, which the socket's finalizer calls once the GC finds
   it unreachable. Nothing is kept here between calls but in that buffer,
   so every program that calls it at once has its own. With no CA given,
   the peer is verified against ESP-IDF's certificate bundle
   (CONFIG_MBEDTLS_CERTIFICATE_BUNDLE), which lives in flash.

   The records go through the socket's descriptor with send and recv; a
   descriptor in non-blocking mode (Spinel's sockets can be) is waited on
   with select. Calls answer a count, or a negative error: Mbed TLS's own,
   or SSL_ERR_TIMEOUT when timeout_ms (-1 for none) runs out; the session's
   message tells why. */
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include "esp_crt_bundle.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "mbedtls/error.h"
#include "mbedtls/net_sockets.h"
#include "mbedtls/pk.h"
#include "mbedtls/platform_util.h"
#include "mbedtls/ssl.h"
#include "mbedtls/x509_crt.h"

#define SSL_ERR_TIMEOUT (-0x10101)
#define SSL_ERR_HANDLE  (-0x10102)
#define SSL_ERR_NO_MEM  (-0x10103)
#define SSL_ERR_STATE   (-0x10104)

typedef struct {
  bool open;         /* between a handshake and close: the contexts hold memory */
  int fd;
  int64_t deadline;  /* of the call under way; 0 for none */
  char message[256]; /* why the last call failed */
  mbedtls_ssl_context ssl;
  mbedtls_ssl_config conf;
  mbedtls_x509_crt ca, own;
  mbedtls_pk_context key;
} session_t;

int espinel_ssl_session_size(void) { return sizeof(session_t); }

/* why the session's last call failed */
const char *espinel_ssl_message(session_t *s) { return s->message; }

static int fail(session_t *s, int err, const char *what) {
  char text[128];
  if (err == SSL_ERR_TIMEOUT) snprintf(text, sizeof text, "timed out");
  else if (err == SSL_ERR_HANDLE) snprintf(text, sizeof text, "closed");
  else if (err == SSL_ERR_NO_MEM) snprintf(text, sizeof text, "out of memory");
  else if (err == SSL_ERR_STATE) snprintf(text, sizeof text, "already connected");
  else mbedtls_strerror(err, text, sizeof text);
  snprintf(s->message, sizeof s->message, "%s: %s", what, text);
  return err;
}

int espinel_ssl_timed_out(int err) { return err == SSL_ERR_TIMEOUT; }

/* ---- the descriptor ---- */

/* until fd is ready (write or read) or the call's deadline */
static int wait_fd(session_t *s, bool write) {
  fd_set set;
  struct timeval tv, *tvp = NULL;
  FD_ZERO(&set);
  FD_SET(s->fd, &set);
  if (s->deadline) {
    int64_t left = s->deadline - esp_timer_get_time();
    if (left <= 0) return SSL_ERR_TIMEOUT;
    tv.tv_sec = left / 1000000;
    tv.tv_usec = left % 1000000;
    tvp = &tv;
  }
  int rc = select(s->fd + 1, write ? NULL : &set, write ? &set : NULL, NULL, tvp);
  if (rc == 0) return SSL_ERR_TIMEOUT;
  return rc < 0 ? MBEDTLS_ERR_NET_POLL_FAILED : 0;
}

static int bio_error(void) {
  if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) return 1;
  if (errno == EPIPE || errno == ECONNRESET) return MBEDTLS_ERR_NET_CONN_RESET;
  return 0;
}

/* A blocking descriptor would sit in send or recv past the deadline, so
   with one the descriptor is waited on first. */
static int bio_send(void *p, const unsigned char *buf, size_t n) {
  session_t *s = p;
  for (;;) {
    int rc;
    if (s->deadline && (rc = wait_fd(s, true)) != 0) return rc;
    rc = send(s->fd, buf, n, 0);
    if (rc >= 0) return rc;
    int e = bio_error();
    if (e < 0) return e;
    if (e == 0) return MBEDTLS_ERR_NET_SEND_FAILED;
    if (!s->deadline && (rc = wait_fd(s, true)) != 0) return rc;
  }
}

static int bio_recv(void *p, unsigned char *buf, size_t n) {
  session_t *s = p;
  for (;;) {
    int rc;
    if (s->deadline && (rc = wait_fd(s, false)) != 0) return rc;
    rc = recv(s->fd, buf, n, 0);
    if (rc >= 0) return rc;
    int e = bio_error();
    if (e < 0) return e;
    if (e == 0) return MBEDTLS_ERR_NET_RECV_FAILED;
    if (!s->deadline && (rc = wait_fd(s, false)) != 0) return rc;
  }
}

static void set_deadline(session_t *s, int timeout_ms) {
  s->deadline = timeout_ms < 0 ? 0 : esp_timer_get_time() + (int64_t)timeout_ms * 1000;
}

/* ---- sessions ---- */

/* What Mbed TLS holds for s; s itself is the caller's memory */
static void session_free(session_t *s) {
  mbedtls_ssl_free(&s->ssl);
  mbedtls_ssl_config_free(&s->conf);
  mbedtls_x509_crt_free(&s->ca);
  mbedtls_x509_crt_free(&s->own);
  mbedtls_pk_free(&s->key);
  s->open = false;
}

/* PEM as Mbed TLS takes it: with its terminating NUL counted */
static int parse_crt(mbedtls_x509_crt *crt, const char *pem, size_t n) {
  unsigned char *buf = malloc(n + 1);
  if (!buf) return SSL_ERR_NO_MEM;
  memcpy(buf, pem, n);
  buf[n] = '\0';
  int rc = mbedtls_x509_crt_parse(crt, buf, strstr((char *)buf, "-----BEGIN") ? n + 1 : n);
  free(buf);
  return rc < 0 ? rc : 0;
}

static int parse_key(mbedtls_pk_context *key, const char *pem, size_t n) {
  unsigned char *buf = malloc(n + 1);
  if (!buf) return SSL_ERR_NO_MEM;
  memcpy(buf, pem, n);
  buf[n] = '\0';
  int rc = mbedtls_pk_parse_key(key, buf, strstr((char *)buf, "-----BEGIN") ? n + 1 : n, NULL, 0);
  mbedtls_platform_zeroize(buf, n + 1);
  free(buf);
  return rc;
}

/* why the peer's certificate was refused, after a failed handshake */
static void verify_message(session_t *s) {
  uint32_t flags = mbedtls_ssl_get_verify_result(&s->ssl);
  if (flags == 0 || flags == (uint32_t)-1) return;
  size_t len = strlen(s->message);
  char info[160];
  mbedtls_x509_crt_verify_info(info, sizeof info, "", flags);
  for (char *p = info; *p; p++)
    if (*p == '\n') *p = *(p + 1) ? ';' : '\0';
  snprintf(s->message + len, sizeof s->message - len, " (%s)", info);
}

/* Handshakes s (espinel_ssl_session_size bytes) over the connected socket
   fd. host names the server for SNI and the certificate check (NULL for
   neither); ca (PEM, empty for the bundle), cert and key (empty for none)
   are the context's. Answers 0, s open. */
int espinel_ssl_connect(session_t *s, int fd, const char *host, int verify, const char *ca, size_t ca_n,
                        const char *cert, size_t cert_n, const char *key, size_t key_n, int timeout_ms) {
  if (s->open) return fail(s, SSL_ERR_STATE, "SSL");
  /* the bundle logs every verdict; the exception carries the refusals */
  esp_log_level_set("esp-x509-crt-bundle", ESP_LOG_NONE);
  memset(s, 0, sizeof *s);
  s->open = true;
  s->fd = fd;
  mbedtls_ssl_init(&s->ssl);
  mbedtls_ssl_config_init(&s->conf);
  mbedtls_x509_crt_init(&s->ca);
  mbedtls_x509_crt_init(&s->own);
  mbedtls_pk_init(&s->key);

  const char *what = "SSL configuration";
  int rc = mbedtls_ssl_config_defaults(&s->conf, MBEDTLS_SSL_IS_CLIENT, MBEDTLS_SSL_TRANSPORT_STREAM,
                                       MBEDTLS_SSL_PRESET_DEFAULT);
  if (!rc) {
    mbedtls_ssl_conf_authmode(&s->conf, verify ? MBEDTLS_SSL_VERIFY_REQUIRED : MBEDTLS_SSL_VERIFY_NONE);
    if (ca_n > 0) {
      what = "CA certificate";
      if (!(rc = parse_crt(&s->ca, ca, ca_n))) mbedtls_ssl_conf_ca_chain(&s->conf, &s->ca, NULL);
    } else if (verify) {
      what = "certificate bundle";
      rc = esp_crt_bundle_attach(&s->conf);
    }
  }
  if (!rc && cert_n > 0) {
    what = "certificate";
    rc = parse_crt(&s->own, cert, cert_n);
    if (!rc) {
      what = "key";
      rc = parse_key(&s->key, key, key_n);
    }
    if (!rc) rc = mbedtls_ssl_conf_own_cert(&s->conf, &s->own, &s->key);
  }
  if (!rc) {
    what = "SSL setup";
    rc = mbedtls_ssl_setup(&s->ssl, &s->conf);
  }
  if (!rc && host) {
    what = "SSL hostname";
    rc = mbedtls_ssl_set_hostname(&s->ssl, host);
  }
  if (!rc) {
    what = "SSL handshake";
    mbedtls_ssl_set_bio(&s->ssl, s, bio_send, bio_recv, NULL);
    set_deadline(s, timeout_ms);
    while ((rc = mbedtls_ssl_handshake(&s->ssl)) == MBEDTLS_ERR_SSL_WANT_READ || rc == MBEDTLS_ERR_SSL_WANT_WRITE) {}
  }
  if (rc) {
    fail(s, rc, what);
    /* the bundle's callback refuses a chain without saying why */
    if (rc == MBEDTLS_ERR_X509_FATAL_ERROR && verify && ca_n == 0)
      snprintf(s->message, sizeof s->message,
               "SSL handshake: the server's certificate is not signed by a CA in ESP-IDF's bundle");
    else verify_message(s);
    session_free(s);
    return rc;
  }
  return 0;
}

int espinel_ssl_write(session_t *s, const unsigned char *data, size_t n, int timeout_ms) {
  if (!s->open) return fail(s, SSL_ERR_HANDLE, "SSL write");
  set_deadline(s, timeout_ms);
  size_t done = 0;
  while (done < n) {
    int rc = mbedtls_ssl_write(&s->ssl, data + done, n - done);
    if (rc == MBEDTLS_ERR_SSL_WANT_READ || rc == MBEDTLS_ERR_SSL_WANT_WRITE) continue;
    if (rc < 0) return fail(s, rc, "SSL write");
    done += rc;
  }
  return (int)done;
}

/* ---- reading ---- */

/* Up to max bytes into buf, waiting for the first; 0 at the end (the
   peer's close_notify, or the connection closed) */
int espinel_ssl_read(session_t *s, unsigned char *buf, size_t max, int timeout_ms) {
  if (!s->open) return fail(s, SSL_ERR_HANDLE, "SSL read");
  if (max == 0) return 0;
  set_deadline(s, timeout_ms);
  for (;;) {
    int rc = mbedtls_ssl_read(&s->ssl, buf, max);
    if (rc == MBEDTLS_ERR_SSL_WANT_READ || rc == MBEDTLS_ERR_SSL_WANT_WRITE) continue;
#ifdef MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET
    if (rc == MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET) continue;
#endif
    if (rc == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY || rc == MBEDTLS_ERR_NET_CONN_RESET) rc = 0;
    if (rc < 0) return fail(s, rc, "SSL read");
    return rc;
  }
}

/* decrypted bytes waiting, readable without the socket */
int espinel_ssl_pending(session_t *s) { return s->open ? (int)mbedtls_ssl_get_bytes_avail(&s->ssl) : 0; }

/* Mbed TLS's verification flags for the peer's certificate (0: verified) */
int espinel_ssl_verify_result(session_t *s) { return s->open ? (int)mbedtls_ssl_get_verify_result(&s->ssl) : -1; }

const char *espinel_ssl_version(session_t *s) { return s->open ? mbedtls_ssl_get_version(&s->ssl) : ""; }

const char *espinel_ssl_cipher(session_t *s) { return s->open ? mbedtls_ssl_get_ciphersuite(&s->ssl) : ""; }

/* Sends close_notify (without waiting long for it to go) and frees the
   session; the socket is the caller's to close. */
int espinel_ssl_close(session_t *s) {
  if (!s->open) return 0;
  set_deadline(s, 1000);
  mbedtls_ssl_close_notify(&s->ssl);
  session_free(s);
  return 0;
}

/* Frees the session without a word to the peer: the socket's finalizer
   calls it, when the descriptor may already be closed, or another
   socket's. */
int espinel_ssl_free(session_t *s) {
  if (s->open) session_free(s);
  return 0;
}
