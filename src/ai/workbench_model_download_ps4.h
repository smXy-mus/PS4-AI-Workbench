#ifndef WORKBENCH_MODEL_DOWNLOAD_PS4_H
#define WORKBENCH_MODEL_DOWNLOAD_PS4_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef void (*WbModelDownloadProgress)(uint64_t received,uint64_t total,void *user);
int wb_model_download_https_verified(const char *url,const char *filename,uint64_t expected_size,
 const char *expected_sha256,WbModelDownloadProgress progress,void *user);
int wb_model_download_catalog(const char *model_id,WbModelDownloadProgress progress,void *user);
/* Cooperative cancellation; the current partial file is retained for resume. */
void wb_model_download_cancel(void);
void wb_model_download_clear_cancel(void);
#ifdef __cplusplus
}
#endif
#endif
