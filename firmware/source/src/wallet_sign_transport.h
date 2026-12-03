#ifndef BW_WALLET_SIGN_TRANSPORT_H
#define BW_WALLET_SIGN_TRANSPORT_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define BW_SIGN_HEADER_SIZE 20u
#define BW_SIGN_MAX_REQUEST_PAYLOAD 256u
#define BW_SIGN_MAX_RESPONSE_PAYLOAD 1024u
#define BW_SIGN_MAX_REQUEST 276u
#define BW_SIGN_MAX_RESPONSE 1044u
#define BW_SIGN_MAX_UPLOAD 16384u
#define BW_SIGN_BUFFER_CAPACITY 16816u
#define BW_SIGN_SESSION_MS UINT32_C(60000)

enum bw_sign_mode { BW_SIGN_MODE_UPLOAD=1, BW_SIGN_MODE_RESULT=2 };
enum bw_sign_state { BW_SIGN_IDLE=0, BW_SIGN_RECEIVING=1,
    BW_SIGN_COMMITTED=2, BW_SIGN_RESULT=3, BW_SIGN_DONE=4, BW_SIGN_ERROR=5 };
enum bw_sign_op { BW_SIGN_INFO=1, BW_SIGN_STATUS=2, BW_SIGN_CANCEL=4,
    BW_SIGN_BEGIN=16, BW_SIGN_CHUNK=17, BW_SIGN_COMMIT=18, BW_SIGN_READ=19 };
enum bw_sign_status { BW_SIGN_OK=0, BW_SIGN_NOT_AUTHORIZED=1,
    BW_SIGN_BAD_REQUEST=2, BW_SIGN_BAD_SESSION=3,
    BW_SIGN_REPLAY=4, BW_SIGN_UNSUPPORTED=5 };

/* Secure-only context: never copy this buffer or struct into an NS mailbox.
 * Calls are serialized on Secure core0. Session IDs come from a fresh,
 * boot-local counter, never from USB/host data. */
typedef struct {
    uint8_t buffer[BW_SIGN_BUFFER_CAPACITY];
    uint8_t expected_sha256[32];
    uint32_t session_id, last_request_id, started_ms;
    uint32_t expected_length, buffer_length, read_offset;
    enum bw_sign_mode mode;
    enum bw_sign_state state;
    bool open, established, upload_used, input_consumed;
} bw_sign_transport;

/* UPLOAD wipes all previous state. RESULT only resumes a locally published
 * result from the same Secure context and preserves its original-PSBT SHA. */
bool bw_sign_start(bw_sign_transport *p, uint32_t session_id, uint32_t now_ms,
                   enum bw_sign_mode mode);
/* Normal post-COMMIT link loss preserves COMMITTED/RESULT bytes but invalidates
 * the current wire session. All other disconnects wipe. */
void bw_sign_disconnect(bw_sign_transport *p);
/* Wipe everything on errors, timeout, cancel, or final result-port closure. */
void bw_sign_close(bw_sign_transport *p);
void bw_sign_tick(bw_sign_transport *p, uint32_t now_ms);
enum bw_sign_state bw_sign_get_state(const bw_sign_transport *p);
/* One complete, non-overlapping BNV2 request frame. Malformed frames close
 * and wipe without response. Returns 0 if closed/error/insufficient capacity. */
size_t bw_sign_handle(bw_sign_transport *p, const uint8_t *request,
                      size_t request_length, uint8_t *response,
                      size_t response_capacity, uint32_t now_ms);
/* Local signer access only after a validated COMMIT and closed wire session.
 * consume wipes the upload
 * and preserves original-SHA metadata before result buffer becomes writable. */
const uint8_t *bw_sign_committed_input(const bw_sign_transport *p, size_t *length);
bool bw_sign_consume_input(bw_sign_transport *p);
uint8_t *bw_sign_result_buffer(bw_sign_transport *p, size_t *capacity);
bool bw_sign_publish_result(bw_sign_transport *p, size_t length,
                            const uint8_t original_sha256[32]);

#endif
