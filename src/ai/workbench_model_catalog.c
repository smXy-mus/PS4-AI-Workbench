#include "workbench_model_catalog.h"

#include <string.h>

/* Sizes are rounded planning estimates, not integrity checks. Exact GGUF
 * artifacts must be verified separately by byte count and SHA-256 before use. */
static const WbModelCatalogEntry k_models[] = {
    {
        "qwen3-4b-instruct-2507",
        "Qwen3-4B-Instruct-2507",
        "unsloth/Qwen3-4B-Instruct-2507-GGUF",
        "Qwen3-4B-Instruct-2507-Q4_K_M.gguf",
        "Q4_K_M",
        UINT64_C(2500000000),
        4096u,
        WB_MODEL_KIND_GENERAL | WB_MODEL_KIND_CODING
    },
    {
        "deepseek-coder-6.7b-instruct",
        "DeepSeek-Coder-6.7B-Instruct",
        "tensorblock/deepseek-coder-6.7b-instruct-GGUF",
        "deepseek-coder-6.7b-instruct-Q4_K_M.gguf",
        "Q4_K_M",
        UINT64_C(3802000000),
        4096u,
        WB_MODEL_KIND_CODING
    }
};

size_t wb_model_catalog_count(void) {
    return sizeof(k_models) / sizeof(k_models[0]);
}

const WbModelCatalogEntry *wb_model_catalog_get(size_t index) {
    if (index >= wb_model_catalog_count()) {
        return NULL;
    }
    return &k_models[index];
}

const WbModelCatalogEntry *wb_model_catalog_find(const char *id) {
    size_t i;
    if (id == NULL || id[0] == '\0') {
        return NULL;
    }
    for (i = 0; i < wb_model_catalog_count(); ++i) {
        if (strcmp(k_models[i].id, id) == 0) {
            return &k_models[i];
        }
    }
    return NULL;
}
