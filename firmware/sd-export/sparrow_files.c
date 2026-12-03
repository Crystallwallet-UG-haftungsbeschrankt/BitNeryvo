/* Copyright Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS. */
#include "sparrow_files.h"
#include "bw_descriptor_checksum.h"
#include "crypto/bn_sha2.h"
#include <stdio.h>
#include <string.h>

static void hash_hex(const char *data, size_t length, char hex[65]) {
    static const char digits[] = "0123456789abcdef";
    uint8_t bytes[32];
    bn_sha256_raw((const uint8_t *)data, length, bytes);
    for (size_t i = 0; i < sizeof(bytes); ++i) {
        hex[2*i] = digits[bytes[i] >> 4];
        hex[2*i+1] = digits[bytes[i] & 15];
    }
    hex[64] = 0;
}

static bool make_descriptor(char out[BWT_HD_DESCRIPTOR_CAPACITY], const bwt_hd_public *pub,
                            const char *branch) {
    int n = snprintf(out, BWT_HD_DESCRIPTOR_CAPACITY, "wpkh([%s/84h/0h/0h]%s/%s/*)",
                     pub->master_fingerprint, pub->account_tpub, branch);
    return n > 0 && n < (int)BWT_HD_DESCRIPTOR_CAPACITY &&
           descriptor_finish(out, BWT_HD_DESCRIPTOR_CAPACITY);
}

bool bw_sparrow_files(const bwt_hd_public *pub, const char *packet, size_t length,
                      bw_sparrow_file_sink sink, void *context) {
    if (!pub || !packet || !sink || length == 0 || length > 1024) return false;
    const char *fp = pub->master_fingerprint, *xpub = pub->account_tpub;
    if (!memchr(fp, 0, sizeof(pub->master_fingerprint)) || strlen(fp) != 8 ||
        strspn(fp, "0123456789abcdef") != 8 ||
        !memchr(xpub, 0, sizeof(pub->account_tpub)) || strncmp(xpub, "xpub", 4) ||
        strlen(xpub) < 100 ||
        xpub[strspn(xpub, "123456789ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz")] != 0)
        return false;
    char receive[BWT_HD_DESCRIPTOR_CAPACITY], change[BWT_HD_DESCRIPTOR_CAPACITY];
    char sparrow[BWT_HD_DESCRIPTOR_CAPACITY], line[513];
    if (!make_descriptor(receive, pub, "0") || !make_descriptor(change, pub, "1") ||
        !make_descriptor(sparrow, pub, "<0;1>") ||
        strncmp(receive, pub->receive_descriptor, sizeof(receive)) ||
        strncmp(change, pub->change_descriptor, sizeof(change))) return false;
    const char *const parts[] = {"BWT-PUB-2\nFPR=", fp, "\nXPUB=", xpub,
                                "\nRECEIVE=", receive, "\nCHANGE=", change, "\nEND\n"};
    size_t pos = 0;
    for (size_t i = 0; i < sizeof(parts)/sizeof(parts[0]); ++i) {
        size_t n = strlen(parts[i]);
        if (n > length-pos || memcmp(packet+pos, parts[i], n)) return false;
        pos += n;
    }
    if (pos != length) return false;
    int n = snprintf(line, sizeof(line), "%s\n\n%s\n", receive, change);
    if (n < 1 || n >= (int)sizeof(line) || !sink(0, line, (size_t)n, context)) return false;
    const char *const lines[] = {sparrow, receive, change, xpub};
    for (unsigned i = 0; i < 4; ++i) {
        n = snprintf(line, sizeof(line), "%s\n", lines[i]);
        if (n < 1 || n >= (int)sizeof(line) || !sink(i+1, line, (size_t)n, context)) return false;
    }
    char packet_hash[65], descriptor_hash[65];
    hash_hex(packet, length, packet_hash);
    hash_hex(sparrow, strlen(sparrow), descriptor_hash);
    /* Windows USB helper emits CRLF only for its JSON manifest. */
    n = snprintf(line, sizeof(line),
        "{\r\n  \"format\": \"BWT-PUB-2\",\r\n  \"network\": \"mainnet\",\r\n"
        "  \"account_path\": \"m/84h/0h/0h\",\r\n  \"master_fingerprint\": \"%s\",\r\n"
        "  \"packet_sha256\": \"%s\",\r\n  \"packet_bytes\": %u,\r\n"
        "  \"sparrow_import_file\": \"sparrow-descriptor.txt\",\r\n"
        "  \"sparrow_descriptor_sha256\": \"%s\",\r\n"
        "  \"scope\": \"public watch-only; no Sparrow import or firmware attestation proven\"\r\n}\r\n",
        fp, packet_hash, (unsigned)length, descriptor_hash);
    return n > 0 && n < (int)sizeof(line) && sink(5, line, (size_t)n, context);
}
