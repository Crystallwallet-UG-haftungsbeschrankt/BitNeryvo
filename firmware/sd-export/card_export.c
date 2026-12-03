/* Copyright Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS. */
#include "card_export.h"
#include "sparrow_files.h"
#include "fs/bw_export_fs.h"
#include <string.h>

typedef struct {
    char directory[9];
    unsigned files_written;
    bw_card_authorized authorized;
} export_job;

static bool write_file(unsigned index, const char *data, size_t length, void *context) {
    export_job *job = context;
    if (index != job->files_written || !job->authorized()) return false;
    /* Formatting and public packet validation precede the first media access. */
    if (index == 0 && !bw_export_fs_open(job->authorized, job->directory)) return false;
    if (!bw_export_fs_file(index, data, length)) return false;
    ++job->files_written;
    return true;
}

bw_card_result bw_card_export(const bwt_hd_public *account, const char *packet,
                              size_t length, bw_card_authorized authorized, char directory[9]) {
    if (!directory) return BW_CARD_FAILED;
    directory[0] = 0;
    if (!authorized || !authorized()) return BW_CARD_FAILED;
    export_job job = {.authorized=authorized};
    bool ok = bw_sparrow_files(account, packet, length, write_file, &job);
    bw_export_fs_close();
    if (!ok || job.files_written != 6 || !authorized()) return BW_CARD_FAILED;
    memcpy(directory, job.directory, sizeof(job.directory));
    return BW_CARD_OK;
}
