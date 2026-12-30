#ifndef WORKBENCH_MODEL_BACKEND_H
#define WORKBENCH_MODEL_BACKEND_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define WB_MODEL_BACKEND_NAME_MAX 48
#define WB_MODEL_INFO_NAME_MAX 96
#define WB_MODEL_INFO_REVISION_MAX 64

typedef enum {
    WB_MODEL_OK = 0,
    WB_MODEL_INVALID_ARGUMENT,
    WB_MODEL_INVALID_STATE,
    WB_MODEL_BACKEND_ERROR,
    WB_MODEL_BUFFER_TOO_SMALL
} WbModelResult;

typedef enum {
    WB_MODEL_POLL_PENDING = 0,
    WB_MODEL_POLL_COMPLETE,
    WB_MODEL_POLL_FAILED
} WbModelPollState;

typedef struct {
    char backend_name[WB_MODEL_BACKEND_NAME_MAX];
    char model_name[WB_MODEL_INFO_NAME_MAX];
    char model_revision[WB_MODEL_INFO_REVISION_MAX];
    size_t model_file_bytes;
    size_t estimated_runtime_bytes;
    unsigned context_tokens;
    unsigned capabilities;
} WbModelInfo;

enum {
    WB_MODEL_CAP_CHAT = 1u << 0,
    WB_MODEL_CAP_TOOL_CALLS = 1u << 1,
    WB_MODEL_CAP_CANCELLATION = 1u << 2
};

typedef struct {
    const char *messages_json;
    const char *tools_json; /* NULL disables tools. */
    unsigned max_tokens;
} WbModelCompletionRequest;

/* A backend implementation owns its runtime and all model memory. poll()
 * writes one NUL-terminated output fragment per call. A COMPLETE result ends
 * the active request; PENDING keeps it active; FAILED ends it with an error.
 * Implementations must bound all work and must not access workspace files. */
typedef struct {
    int (*initialize)(void *context, const char *model_path,
                      const char *runtime_options_json);
    int (*get_model_info)(void *context, WbModelInfo *info);
    int (*begin_completion)(void *context,
                            const WbModelCompletionRequest *request);
    int (*poll_completion)(void *context, char *output,
                           size_t output_capacity, WbModelPollState *state);
    int (*cancel_completion)(void *context);
    void (*shutdown)(void *context);
} WbModelBackendOps;

/* Zero-initialize this structure before the first initialize() call. */
typedef struct {
    const WbModelBackendOps *ops;
    void *context;
    int initialized;
    int completion_active;
} WbModelBackend;

WbModelResult wb_model_backend_initialize(WbModelBackend *backend,
                                           const WbModelBackendOps *ops,
                                           void *context,
                                           const char *model_path,
                                           const char *runtime_options_json);
WbModelResult wb_model_backend_get_info(WbModelBackend *backend,
                                         WbModelInfo *info);
WbModelResult wb_model_backend_begin(WbModelBackend *backend,
                                      const WbModelCompletionRequest *request);
WbModelResult wb_model_backend_poll(WbModelBackend *backend, char *output,
                                     size_t output_capacity,
                                     WbModelPollState *state);
WbModelResult wb_model_backend_cancel(WbModelBackend *backend);
void wb_model_backend_shutdown(WbModelBackend *backend);

#ifdef __cplusplus
}
#endif

#endif
