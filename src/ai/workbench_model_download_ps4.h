#ifndef WORKBENCH_MODEL_DOWNLOAD_PS4_H
#define WORKBENCH_MODEL_DOWNLOAD_PS4_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*WbModelDownloadProgress)(uint64_t received, uint64_t total, void *user);

/* Downloads a GGUF over verified HTTPS into /data/ai-workbench/models.
 * Keeps a .part file on interruption and resumes with HTTP Range next time.
 * Returns 0 only after HTTP completion, expected-size validation (when nonzero),
 * GGUF magic validation, fsync, and atomic rename. Does not bypass TLS checks. */
int wb_model_download_https(const char *url,
                            const char *filename,
                            uint64_t expected_size,
                            WbModelDownloadProgress progress,
                            void *user);

#ifdef __cplusplus
}
#endif
#endif
