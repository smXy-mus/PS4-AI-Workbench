#ifndef WORKBENCH_LLAMA_BACKEND_H
#define WORKBENCH_LLAMA_BACKEND_H

#include "workbench_model_backend.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Create/destroy the pinned llama.cpp GGUF backend context. The model is
 * loaded from a verified local GGUF path; this backend never downloads files. */
void * wb_llama_backend_create(void);
void wb_llama_backend_destroy(void * context);
const WbModelBackendOps * wb_llama_backend_ops(void);

WbModelResult wb_model_backend_initialize_llama(
    WbModelBackend * backend, const char * model_path,
    const char * runtime_options_json);
void wb_model_backend_destroy_llama(WbModelBackend * backend);

#ifdef __cplusplus
}
#endif

#endif
