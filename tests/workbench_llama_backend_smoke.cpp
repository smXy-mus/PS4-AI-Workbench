#include "workbench_llama_backend.h"

int main(void) {
    WbModelBackend backend = {};
    const WbModelResult result = wb_model_backend_initialize_llama(
        &backend, "/this/path/does/not/exist.gguf", nullptr);
    if (result != WB_MODEL_BACKEND_ERROR || backend.initialized) return 1;
    wb_model_backend_destroy_llama(&backend);
    return 0;
}
