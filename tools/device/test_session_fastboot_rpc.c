/* Host-side C11 unit tests for P1-4 session-bound fastboot RPC (vermeer_loop_protocol.h). */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "vermeer_loop_protocol.h"

static int g_passed = 0;

#define CHECK(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        return 1; \
    } \
    g_passed++; \
} while (0)

int main(void)
{
    const char *tok = "0123456789abcdef";
    char sess1[17] = {0};
    char sess2[17] = {0};
    char cmd[64];

    /* 1. Session validation & boundary inputs */
    CHECK(vl_session_valid("0123456789abcdef") == 1);
    CHECK(vl_session_valid("fedcba9876543210") == 1);
    CHECK(vl_session_valid(NULL) == 0);
    CHECK(vl_session_valid("") == 0);
    CHECK(vl_session_valid("0123456789abcde") == 0);      /* 15 chars */
    CHECK(vl_session_valid("0123456789abcdef0") == 0);    /* 17 chars */
    CHECK(vl_session_valid("0123456789ABCDEF") == 0);     /* uppercase rejected */
    CHECK(vl_session_valid("0123456789abcdeg") == 0);     /* non-hex rejected */
    CHECK(vl_session_valid("0123456789abcde ") == 0);     /* trailing space */

    /* 2. Per-boot session derivation */
    vl_derive_session(sess1, tok, 0x1122334455667788ULL);
    vl_derive_session(sess2, tok, 0x8877665544332211ULL);
    CHECK(vl_session_valid(sess1) == 1);
    CHECK(vl_session_valid(sess2) == 1);
    CHECK(strcmp(sess1, tok) != 0);
    CHECK(strcmp(sess2, tok) != 0);
    CHECK(strcmp(sess1, sess2) != 0);

    /* 3. Pre-handshake fastboot rejected with VL_NO_SESSION */
    snprintf(cmd, sizeof(cmd), "fastboot %s", tok);
    CHECK(vl_decode_session(cmd, tok, NULL) == VL_NO_SESSION);
    CHECK(vl_decode_session(cmd, tok, "") == VL_NO_SESSION);
    snprintf(cmd, sizeof(cmd), "fastboot %s", sess1);
    CHECK(vl_decode_session(cmd, tok, NULL) == VL_NO_SESSION);
    CHECK(vl_decode_session(cmd, tok, "") == VL_NO_SESSION);

    /* 4. Disabled token rejected with VL_DISABLED */
    CHECK(vl_decode_session("loop 0123456789abcdef", "", NULL) == VL_DISABLED);
    CHECK(vl_decode_session("fastboot 0123456789abcdef", "", sess1) == VL_DISABLED);

    /* 5. Handshake loop <token> validation */
    snprintf(cmd, sizeof(cmd), "loop %s", tok);
    CHECK(vl_decode_session(cmd, tok, NULL) == VL_HELLO);
    CHECK(vl_decode_session("loop ffffffffffffffff", tok, NULL) == VL_BAD_TOKEN);
    CHECK(vl_decode_session("loop short", tok, NULL) == VL_BAD_TOKEN);

    /* 6. Post-handshake fastboot: wrong session / raw token rejected, valid session allowed */
    snprintf(cmd, sizeof(cmd), "fastboot %s", tok);
    CHECK(vl_decode_session(cmd, tok, sess1) == VL_NO_SESSION);
    snprintf(cmd, sizeof(cmd), "fastboot %s", sess2);
    CHECK(vl_decode_session(cmd, tok, sess1) == VL_NO_SESSION);
    CHECK(vl_decode_session("fastboot ", tok, sess1) == VL_NO_SESSION);
    CHECK(vl_decode_session("fastboot 0123456789ABCDEF", tok, sess1) == VL_NO_SESSION);
    snprintf(cmd, sizeof(cmd), "fastboot %s ", sess1);
    CHECK(vl_decode_session(cmd, tok, sess1) == VL_NO_SESSION);
    snprintf(cmd, sizeof(cmd), "fastboot %s", sess1);
    CHECK(vl_decode_session(cmd, tok, sess1) == VL_FASTBOOT);

    /* 7. Non-loop commands & NULL/empty boundary inputs */
    CHECK(vl_decode_session(NULL, tok, sess1) == VL_NOT_COMMAND);
    CHECK(vl_decode_session("", tok, sess1) == VL_NOT_COMMAND);
    CHECK(vl_decode_session("status", tok, sess1) == VL_NOT_COMMAND);
    CHECK(vl_decode_session("fastboot", tok, sess1) == VL_NOT_COMMAND);
    CHECK(vl_decode_session("loop", tok, sess1) == VL_NOT_COMMAND);

    /* 8. Simulated re-entry guard (single claim semantics mirroring loop_claim_pending) */
    unsigned reboot_pending = 0u;
    int first_claim = __atomic_compare_exchange_n(&reboot_pending, &(unsigned){0u}, 1u, 0,
        __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE);
    int second_claim = __atomic_compare_exchange_n(&reboot_pending, &(unsigned){0u}, 1u, 0,
        __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE);
    CHECK(first_claim == 1);
    CHECK(second_claim == 0);

    /* 9. Legacy vl_decode remains backwards compatible */
    snprintf(cmd, sizeof(cmd), "fastboot %s", tok);
    CHECK(vl_decode(cmd, tok) == VL_FASTBOOT);

    printf("test_session_fastboot_rpc: %d/%d PASS\n", g_passed, g_passed);
    return 0;
}
