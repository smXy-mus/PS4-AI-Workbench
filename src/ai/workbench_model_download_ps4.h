#ifndef WORKBENCH_MODEL_DOWNLOAD_PS4_H
#define WORKBENCH_MODEL_DOWNLOAD_PS4_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*WbModelDownloadProgress)(uint64_t received, uint64_t total, void *user);

/* Downloads an opaque model asset over verified HTTPS into
 * /data/ai-workbench/models. Keeps a .part file on interruption and resumes
 * with HTTP Range next time. Returns 0 only after HTTP completion, optional
 * exact-size validation, fsync, and atomic rename. This does not validate a
 * model-specific checksum or make the asset loadable by any runtime. */
int wb_model_download_https(const char *url,
                            const char *filename,
                            uint64_t expected_size,
                            WbModelDownloadProgress progress,
                            void *user);

#ifdef __cplusplus
}
#endif
#endif
